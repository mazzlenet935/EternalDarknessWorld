#include "Online.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstring>
#include "ene/network.hpp"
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
constexpr uint32_t Version=0x45445702;
// EDW/2, little-endian Windows, ten IEEE-754 floats. No struct padding on wire.
using Frame=std::array<uint8_t,54>;
Frame frame(uint64_t id,const Pose& p){
    Frame data{};
    const float values[]={p.x,p.y,p.z,p.yaw,p.phase,p.motion,p.run,p.air,p.crouch,p.vy};
    std::memcpy(data.data(),&Version,4);
    std::memcpy(data.data()+4,&id,8);
    std::memcpy(data.data()+12,values,40);
    data[52]=p.body; data[53]=p.skin;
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
    p={v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],packet.data[52],packet.data[53]};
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
Game::Game()=default;
Game::~Game()=default;
std::string Game::command(const std::string& action,const std::string& address){
    if(action=="leave"&&address.empty()){
        link.reset();actors.clear();synced=false;edits.clear();limit=0;denied=false;state.clear();return "MODO INDIVIDUAL";
    }
    if(action=="status")return state.empty()?"MODO INDIVIDUAL":state;
    if(action!="join"||address.empty())
        return "/ONLINE JOIN IP:PUERTO  /ONLINE STATUS  /ONLINE LEAVE";
    if(link)return "USA /ONLINE LEAVE ANTES DE CAMBIAR";
    try {
        auto next=std::make_unique<Link>();
        ENetAddress addr{ENET_HOST_ANY,Port};
        if(!resolve(address,addr))return "DIRECCION NO VALIDA";
        next->host=enet_host_create(nullptr,1,2,0,0);
        if(!next->host)return "ERROR UDP / REVISA EL PUERTO";
        next->host->maximumPacketSize=1024;
        next->host->maximumWaitingData=65536;
        next->server=enet_host_connect(next->host,&addr,2,Version);
        if(!next->server)return "NO SE PUDO CONECTAR";
        link=std::move(next);
        return state="CONECTANDO...";
    }catch(const std::exception&){return "ERROR AL INICIAR ENE";}
}
bool Game::carve(float x,float y,float z,float radius){
    if(!synced||edits.size()>=128||radius<.5f||radius>3.f)return false;
    float brush[]={x,y,z,radius};
    ene::send(link->server,"DIG "+std::string(reinterpret_cast<char*>(brush),16));
    return true;
}
void Game::tick(Pose local,float elapsed){
    if(!link)return;
    auto& l=*link;
    auto now=millis();
    auto fail=[&](){link.reset();actors.clear();synced=false;edits.clear();limit=0;denied=false;state="SIN CONEXION / REVISA SERVIDOR ENE";};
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
        if(!e.channelID&&e.packet->dataLength<=64)
            msg.assign(reinterpret_cast<char*>(e.packet->data),e.packet->dataLength);
        enet_packet_destroy(e.packet);
        if(msg=="ENE/2 WELCOME")ene::send(e.peer,"ENE/2 HELLO");
        if(msg.starts_with("ENE/2 SESSION ")&&!l.self){
            auto end=msg.data()+msg.size();
            auto r=std::from_chars(msg.data()+14,end,l.self);
            if(r.ec!=std::errc{}||r.ptr!=end||!l.self)return fail();
        }
        if(l.self&&!l.ready&&msg.starts_with("WORLD ")){
            std::istringstream in(msg.substr(6));
            if(!(in>>worldSeed>>limit)||!limit||limit>128)return fail();
            std::getline(in>>std::ws,serverName);
        }
        if(limit&&msg=="DIG REJECTED")denied=true;
        if(limit&&msg.size()==20&&msg.starts_with("DIG ")){
            if(edits.size()>=128)return fail();
            std::array<float,4> b;
            std::memcpy(b.data(),msg.data()+4,16);
            if(!(b[0]>=-48&&b[0]<48&&b[2]>=-48&&b[2]<48&&b[1]>=-97&&b[1]<=6&&b[3]>=.5f&&b[3]<=3))return fail();
            edits.push_back(b);
        }
        if(l.self&&limit&&msg=="EDW/2 READY"){synced=l.ready=true;l.last=millis();}
        if(l.ready&&msg=="ENE/2 PONG")l.last=millis();
        if(!l.ready||!update||!id||id==l.self)continue;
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
        p.phase=a.pose.phase+alpha*std::remainder(p.phase-a.pose.phase,1.f);
        p.phase-=std::floor(p.phase);
        a.pose=p;
    }
    if(now-l.sent>=50){
        l.sent=now;
        local.yaw=std::remainder(local.yaw,6.2831853f);
        if(l.ready)transmit(l.server,frame(l.self,local));
    }
    enet_host_flush(l.host);
    if(l.ready)state="ONLINE / "+serverName+" / "+std::to_string(actors.size()+1)+" DE "+std::to_string(limit);
}
}
