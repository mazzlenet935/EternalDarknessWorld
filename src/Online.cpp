#include "Online.h"
#include "SharedFeatures.h"
#include "NetIdentity.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstring>
#include "ene/network.hpp"
#include "ene/Status.hpp"
#include <future>
#include <chrono>
#include <exception>
#include <sstream>

namespace edw::net {
namespace {
uint64_t millis(){
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
constexpr uint16_t Port=27015;
constexpr uint32_t Version=0x45445704;
// EDW/4, little-endian Windows, ten IEEE-754 floats. No struct padding on wire.
using Frame=std::array<uint8_t,74>;
Frame frame(uint64_t id,const Pose& p){
    Frame data{};
    const float values[]={p.x,p.y,p.z,p.yaw,p.phase,p.motion,p.run,p.air,p.crouch,p.vy};
    std::memcpy(data.data(),&Version,4);
    std::memcpy(data.data()+4,&id,8);
    std::memcpy(data.data()+12,values,40);
    data[52]=p.body; data[53]=p.skin;std::memcpy(data.data()+54,&p.action,18);
    auto angle=[](float rad){return uint8_t(128+std::lround(std::clamp(rad,-1.27f,1.27f)*100.f));};
    data[72]=angle(p.lookOffset);data[73]=angle(p.lookPitch);
    return data;
}
bool decode(const ENetPacket& packet,uint64_t& id,Pose& p){
    if(packet.dataLength!=Frame{}.size()||std::memcmp(packet.data,&Version,4))return false;
    float v[10];
    std::memcpy(&id,packet.data+4,8);
    std::memcpy(v,packet.data+12,40);
    for(float f:v)if(!std::isfinite(f)||std::abs(f)>10000)return false;
    for(int i=4;i<=8;++i)if(v[i]<0||v[i]>1)return false;
    if(std::abs(v[9])>500||packet.data[53]>=8)return false;
    p={v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],packet.data[52],packet.data[53]};std::memcpy(&p.action,packet.data+54,18);
    p.lookOffset=(int(packet.data[72])-128)*.01f;p.lookPitch=(int(packet.data[73])-128)*.01f;
    return true;
}
void transmit(ENetPeer* peer,const Frame& data){
    auto packet=enet_packet_create(data.data(),data.size(),0);
    if(packet&&enet_peer_send(peer,1,packet)!=0)enet_packet_destroy(packet);
}
bool resolve(std::string name,ENetAddress& addr){
    auto pos=name.find(':');
    if(pos!=std::string::npos){
        auto end=name.data()+name.size();
        auto result=std::from_chars(name.data()+pos+1,end,addr.port);
        if(result.ec!=std::errc{}||result.ptr!=end||!addr.port)return false;
        name.resize(pos);
    }
    return !name.empty()&&name.size()<=253&&name.find_first_not_of(
      "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz.-")==std::string::npos
      &&enet_address_set_host(&addr,name.c_str())==0;
}
}
static int probe(const std::string& endpoint)try{
    ene::Runtime runtime;
    ENetAddress address{};address.port=Port;
    if(!resolve(endpoint,address))return -1;
    struct Socket {
        ENetSocket fd=enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
        ~Socket(){if(fd!=ENET_SOCKET_NULL)enet_socket_destroy(fd);}
    } socket;
    if(socket.fd==ENET_SOCKET_NULL)return -1;
    for(int attempt=0;attempt<2;++attempt){
        ene::Probe request{};std::memcpy(request.data(),"EDW?PING",8);
        auto start=millis();std::memcpy(request.data()+8,&start,8);
        ENetBuffer buf{};buf.data=request.data();buf.dataLength=request.size();
        if(enet_socket_send(socket.fd,&address,&buf,1)!=int(request.size()))return -1;
        request[3]='!';
        for(;;){
            auto elapsed=millis()-start;if(elapsed>=1200)break;
            enet_uint32 condition=ENET_SOCKET_WAIT_RECEIVE;
            if(enet_socket_wait(socket.fd,&condition,enet_uint32(1200-elapsed))<0||!(condition&ENET_SOCKET_WAIT_RECEIVE))break;
            ENetAddress source{};ene::Probe reply{};buf.data=reply.data();
            if(enet_socket_receive(socket.fd,&source,&buf,1)==int(reply.size())&&source.host==address.host&&
                source.port==address.port&&reply==request)return int(millis()-start);
        }
    }
    return -1;
}catch(...){return -1;}
int serverLatency(const std::string& address){
    struct Row {std::future<int> request;int result=-2;uint64_t next=0,last=0;};
    static std::map<std::string,Row> rows;
    auto now=millis();int busy=0;
    for(auto it=rows.begin();it!=rows.end();){
        auto& row=it->second;
        if(row.request.valid()){
            if(row.request.wait_for(std::chrono::seconds(0))==std::future_status::ready){
                row.result=row.request.get();row.next=now+5000;
            }else ++busy;
        }
        if(!row.request.valid()&&now-row.last>15000)it=rows.erase(it);else ++it;
    }
    auto& row=rows[address];row.last=now;
    if(!row.request.valid()&&now>=row.next&&busy<4){
        try{row.request=std::async(std::launch::async,probe,address);}
        catch(...){row.result=-1;row.next=now+5000;}
    }
    return row.result;
}
struct Game::Link {
    ene::Runtime runtime;
    ENetHost* host=nullptr;
    ENetPeer* server=nullptr;
    uint64_t last=millis(),ping=0,sent=0,self=0;
    bool ready=false;
    ~Link(){
        if(!host)return;
        for(size_t i=0;i<host->peerCount;++i)enet_peer_disconnect_now(host->peers+i,0);
        enet_host_destroy(host);
    }
};
struct Game::Account{proof::Key key;};
Game::Game():account(std::make_unique<Account>()){}
std::string Game::login(const std::string& user,const std::string& password){
    if(link||!account->key.open(user,password))return {};
    return proof::hex(account->key.pub);
}
bool Game::useKey(const proof::Key& key){
    if(link||key.user.empty())return false;
    account->key.clear();account->key=key;tag.clear();return true;
}
void Game::logout(){if(!link){account->key.clear();tag.clear();}}
bool Game::approve(const std::string& line){
    if(!synced||!privileged||line.size()>180)return false;
    ene::send(link->server,"CMD "+line);return true;
}
bool Game::sendText(const std::string& line){
    if(!synced||line.empty()||line.size()>180||line[0]=='/')return false;
    ene::send(link->server,"CHAT "+line);return true;
}
bool Game::publish(std::string_view key,const std::string& payload){
    if(!synced)return false;
    for(auto& c:features::channels.entries)if(c.key==key){
        if(c.flow!=replication::Flow::Cosmetic||!c.accepts(payload))return false;
        ene::send(link->server,std::string(key)+" "+payload);return true;
    }
    return false;
}
void Game::garments(const std::string& data){publish("WEAR",data);}
void Game::outfit(const std::string& model){publish("LOOK",model);}
void Game::hands(int right,int left){publish("HANDS",std::to_string(right)+" "+std::to_string(left));}
void Game::shoot(float yaw,float pitch,float tension,int side,bool combat,float height){
    if(synced)ene::send(link->server,"SWING "+std::to_string(combat?3:4)+" "+std::to_string(yaw)+" "+std::to_string(pitch)+" "+std::to_string(tension)+" "+std::to_string(side)+" "+std::to_string(height));
}
void Game::swing(float yaw,float pitch,float charge,bool spell,int side,bool peaceful){
    if(synced)ene::send(link->server,"SWING "+std::to_string(spell&&peaceful?2:int(spell))+" "+std::to_string(yaw)+" "+std::to_string(pitch)+" "+std::to_string(charge)+" "+std::to_string(side));
}
void Game::vitals(float hp,float maximum,bool immune){
    if(synced)ene::send(link->server,"VITAL "+std::to_string(hp)+" "+std::to_string(maximum)+" "+std::to_string(int(immune)));
}
void Game::inventory(const std::string& data){
    if(synced&&!data.empty()&&data.size()<=60000){
        ene::send(link->server,"BAG "+data);enet_host_flush(link->host);
    }
}
Game::~Game()=default;
std::string Game::command(const std::string& action,const std::string& address){
    if(action=="leave"&&address.empty()){
        if(link&&synced){
            enet_peer_disconnect_later(link->server,0);
            auto start=millis();ENetEvent evt{};
            while(millis()-start<250&&link->server->state!=ENET_PEER_STATE_DISCONNECTED){
                if(enet_host_service(link->host,&evt,10)>0&&evt.type==ENET_EVENT_TYPE_RECEIVE)enet_packet_destroy(evt.packet);
            }
        }
        link.reset();actors.clear();static_cast<RemoteState&>(*this)={};names.clear();latency.clear();layout={};layoutChanged=false;fighting.clear();mobFight={};synced=false;edits.clear();limit=0;denied=false;state.clear();return "MODO INDIVIDUAL";
    }
    if(action=="status")return state.empty()?"MODO INDIVIDUAL":state;
    if(action!="join"||address.empty())
        return "/ONLINE JOIN IP:PUERTO  /ONLINE STATUS  /ONLINE LEAVE";
    if(link)return "USA /ONLINE LEAVE ANTES DE CAMBIAR";
    try {
        if(tag.empty()||account->key.user.empty())return "PERFIL NO DISPONIBLE";
        content={};scope.clear();dress.clear();sewn.clear();stage=0;static_cast<RemoteState&>(*this)={};hits.clear();defeated.clear();receivedMobs=false;approved.clear();sunOffset=0;names.clear();latency.clear();layout={};layoutChanged=false;fighting.clear();mobFight={};speech.clear();messages.clear();privileged=false;initialBag.clear();self=0;
        auto next=std::make_unique<Link>();
        ENetAddress addr{ENET_HOST_ANY,Port};
        if(!resolve(address,addr))return "DIRECCION NO VALIDA";
        next->host=enet_host_create(nullptr,1,2,0,0);
        if(!next->host)return "ERROR UDP / REVISA EL PUERTO";
        next->host->maximumPacketSize=65536;
        next->host->maximumWaitingData=262144;
        next->server=enet_host_connect(next->host,&addr,2,Version);
        if(!next->server)return "NO SE PUDO CONECTAR";
        link=std::move(next);
        return state="CONECTANDO...";
    }catch(const std::exception&){return "ERROR AL INICIAR ENE";}
}
void Game::placeFixture(const fixtures::Unit& u){
    if(!synced||!u.valid())return;
    std::ostringstream out;out<<std::setprecision(9)<<"PLACE "<<u.kind<<' '<<u.x<<' '<<u.y<<' '<<u.z;
    ene::send(link->server,out.str());
}
void Game::moveFixture(const fixtures::Unit& u){
    if(!synced||!u.id||!u.valid())return;
    std::ostringstream out;out<<std::setprecision(9)<<"LIFT "<<u.id<<' '<<u.kind<<' '<<u.x<<' '<<u.y<<' '<<u.z;
    ene::send(link->server,out.str());
}
void Game::removeFixture(uint64_t id){
    if(synced&&id)ene::send(link->server,"REMOVE "+std::to_string(id));
}
bool Game::carve(float x,float y,float z,float radius){
    TerrainEdit::Value brush{x,y,z,radius};
    if(!synced||edits.full()||!TerrainEdit::valid(brush))return false;
    ene::send(link->server,TerrainEdit::encode(brush));
    return true;
}
void Game::tick(Pose local,float elapsed){
    if(!link)return;
    for(auto& [id,t]:fighting)t-=std::max(elapsed,0.f);
    std::erase_if(fighting,[](const auto& p){return p.second<=0;});
    for(auto& t:mobFight)t=std::max(0.f,t-std::max(elapsed,0.f));
    for(auto& b:speech)b.age+=elapsed;
    while(!speech.empty()&&speech.front().age>=6)speech.pop_front();
    auto& l=*link;
    auto now=millis();
    auto fail=[&](){link.reset();actors.clear();static_cast<RemoteState&>(*this)={};names.clear();latency.clear();layout={};layoutChanged=false;fighting.clear();mobFight={};synced=false;edits.clear();limit=0;denied=false;state="SIN CONEXION / REVISA SERVIDOR ENE";};
    ENetEvent e{};
    for(int n=0;n<128;++n){
        int result=enet_host_service(l.host,&e,0);
        if(result<0)return fail();
        if(!result)break;
        uint64_t id=0;
        Pose p;
        bool update=e.type==ENET_EVENT_TYPE_RECEIVE&&e.channelID==1&&decode(*e.packet,id,p);
        if(e.type==ENET_EVENT_TYPE_DISCONNECT)return fail();
        if(e.type!=ENET_EVENT_TYPE_RECEIVE)continue;
        std::string msg;
        if(!e.channelID&&e.packet->dataLength<=65536)
            msg.assign(reinterpret_cast<char*>(e.packet->data),e.packet->dataLength);
        if(e.channelID==1&&e.packet->dataLength==5+sizeof mobs&&!std::memcmp(e.packet->data,"MOBS ",5)){
            decltype(mobs) next{};
            std::memcpy(next.data(),e.packet->data+5,sizeof next);
            bool ok=true;for(auto& m:next)for(float x:m)if(!std::isfinite(x)||std::abs(x)>10000)ok=false;
            if(ok){mobs=next;receivedMobs=true;}
        }
        enet_packet_destroy(e.packet);
        if(l.self&&msg.starts_with("SUN ")){
            double offset=0;
            auto end=msg.data()+msg.size();auto r=std::from_chars(msg.data()+4,end,offset);
            if(r.ec==std::errc{}&&r.ptr==end&&std::isfinite(offset)&&std::abs(offset)<=1300.)sunOffset=offset;
        }
        if(!synced&&l.self){
            if(msg.starts_with("PACK1 "))content.parse(msg);
            if(msg.starts_with("SCOPE ")&&msg.size()==42&&msg.find_first_not_of("0123456789abcdef-",6)==msg.npos)scope=msg.substr(6);
            if(msg.starts_with("DRESS ")&&features::channel("LOOK").accepts(msg.substr(6)))dress=msg.substr(6);
            if(msg.starts_with("SEWN ")&&features::channel("WEAR").accepts(msg.substr(5)))sewn=msg.substr(5);
        }
        if(auto m=features::parse(msg);m.type){
            features::apply(*this,m,l.self,names);continue;
        }
        if(msg=="PLACED"||msg=="PLACE_FAILED"){placementReply=msg=="PLACED"?1:-1;continue;}
        if(msg.starts_with("FIX1 ")&&msg.size()<8192){
            std::istringstream input(msg);if(layout.decode(input,false))layoutChanged=true;
            continue;
        }
        if(msg.starts_with("FIGHT ")){
            uint64_t first,second;int npc;
            if(features::fields(msg.substr(6),first,second,npc)){
                for(auto id:{first,second})if(id&&names.contains(id))fighting[id]=6.f;
                if(npc>=0&&npc<int(mobFight.size()))mobFight[npc]=6.f;
            }
            continue;
        }
        if(msg.starts_with("RTT ")&&msg.size()<=4096){
            std::istringstream input(msg.substr(4));uint64_t actor;unsigned ms;
            while(input>>actor>>ms)if(names.contains(actor)&&ms<=60000)latency[actor]=ms;
            continue;
        }
        if(msg.starts_with("HURT ")){
            int source;float value;std::istringstream in(msg.substr(5));
            if(in>>source>>value&&source>=-1&&source<6&&value>0&&value<=100&&hits.size()<128)hits.emplace_back(source,value);
        }
        if(msg.starts_with("DEFEAT ")&&msg.size()==8&&msg[7]>='0'&&msg[7]<='5'&&defeated.size()<32)defeated.push_back(msg[7]-'0');
        if(msg=="ENE/2 WELCOME")stage=1;
        if(msg=="ENE/2 WELCOME")ene::send(e.peer,"ENE/2 HELLO");
        if(msg.starts_with("ENE/2 SESSION ")&&!l.self){
            auto end=msg.data()+msg.size();
            auto r=std::from_chars(msg.data()+14,end,l.self);
            if(r.ec!=std::errc{}||r.ptr!=end||!l.self)return fail();
        }
        if(l.self&&!l.ready&&msg.starts_with("PROVE ")){
            stage=2;auto response=account->key.sign(msg.substr(6),tag);
            if(response.empty())return fail();
            ene::send(e.peer,"AUTH "+response);self=l.self;
        }
        if(l.ready&&privileged&&msg.starts_with("CMD /")&&msg.size()<=184&&approved.size()<8)approved.push_back(msg.substr(4));
        if(msg=="ROLE 1"||msg=="ROLE 0")privileged=msg.back()=='1';
        if(!l.ready&&msg.starts_with("SPAWN ")&&msg.size()>=18){
            stage=3;std::memcpy(spawn.data(),msg.data()+6,12);initialBag=msg.substr(18);
            for(auto f:spawn)if(!std::isfinite(f)||std::abs(f)>10000)return fail();
        }
        if(msg.starts_with("SYS ")&&msg.size()<=184)messages.push_back(msg.substr(4));
        if(msg.starts_with("CHAT ")||msg.starts_with("NAME ")||msg.starts_with("LEFT ")){
            uint64_t who=0;const char* end=msg.data()+msg.size();
            auto res=std::from_chars(msg.data()+5,end,who);
            if(res.ec!=std::errc{}||!who)continue;
            if(msg.starts_with("LEFT ")){features::forget(*this,who);names.erase(who);latency.erase(who);fighting.erase(who);continue;}
            if(res.ptr==end||*res.ptr!=' '||end-res.ptr>181)continue;
            std::string text(res.ptr+1,end);
            if(msg.starts_with("NAME ")){if(names.size()<128)names[who]=text;}
            else if(names.contains(who)){
                messages.push_back(name(who)+": "+text);
                if(speech.size()>=96)speech.pop_front();
                speech.push_back({who,text,0});
            }
        }
        if(l.self&&!l.ready&&msg.starts_with("WORLD ")){
            std::istringstream in(msg.substr(6));
            if(!(in>>worldSeed>>limit)||!limit||limit>128)return fail();
            std::getline(in>>std::ws,serverName);
        }
        if(limit&&msg=="DIG REJECTED")denied=true;
        else if(limit&&msg.starts_with(TerrainEdit::prefix)&&!edits.receive(msg))return fail();
        if(l.self&&limit&&msg=="EDW/4 READY"){synced=l.ready=true;l.last=millis();}
        if(l.ready&&msg=="ENE/2 PONG")l.last=millis();
        if(!l.ready||!update||!names.contains(id)||id==l.self)continue;
        if(!actors.contains(id)&&actors.size()>=127)continue;
        auto& a=actors[id];
        if(!a.seen||std::hypot(a.pose.x-p.x,a.pose.y-p.y,a.pose.z-p.z)>4)a.pose=p;
        a.target=p;a.seen=now;
    }
    now=millis();
    if(now-l.last>=6000)return fail();
    if(l.self&&now-l.ping>=1000){ene::send(l.server,"ENE/2 PING");l.ping=now;}
    std::erase_if(actors,[&](const auto& pair){return now-pair.second.seen>1500;});
    float alpha=1-std::exp(-18.f*std::max(0.f,elapsed));
    for(auto& [id,a]:actors){
        Pose p=a.target;
        p.x=std::lerp(a.pose.x,p.x,alpha);p.y=std::lerp(a.pose.y,p.y,alpha);p.z=std::lerp(a.pose.z,p.z,alpha);
        p.yaw=a.pose.yaw+alpha*std::remainder(p.yaw-a.pose.yaw,6.2831853f);
        p.lookOffset=std::lerp(a.pose.lookOffset,p.lookOffset,alpha);
        p.lookPitch=std::lerp(a.pose.lookPitch,p.lookPitch,alpha);
        p.phase=a.pose.phase+alpha*std::remainder(p.phase-a.pose.phase,1.f);
        p.phase-=std::floor(p.phase);
        a.pose=p;
    }
    if(now-l.sent>=50){
        l.sent=now;
        local.yaw=std::remainder(local.yaw,6.2831853f);
        if(l.ready&&elapsed>=0)transmit(l.server,frame(l.self,local));
    }
    enet_host_flush(l.host);
    if(l.ready)state="ONLINE / "+serverName+" / "+std::to_string(actors.size()+1)+" DE "+std::to_string(limit);
}
}
