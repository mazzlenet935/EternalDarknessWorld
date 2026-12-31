#pragma once
#include "stability.hpp"
#include "../SolarClock.h"
#include "../ene/Status.hpp"
#include "ServerWorld.hpp"
#include "Registry.hpp"
#include "CombatMotion.h"
#include "ArcShot.h"
#include "SharedFeatures.h"
#include "ContentPacks.h"
namespace ene {
class EDWRelay: public Stability{
    double sunOffset=0;
    static constexpr uint32_t Version=0x45445704;
    using Frame=std::array<uint8_t,74>;
    struct Player {
        uint64_t lastFixture=0;uint64_t moved=0;float lastPosition[3]{};uint64_t session=0,seen=0,login=0,spoke=0;
        std::string challenge;
        edw::replication::State shared;
        Frame pose{};
        Record record;
        float hp=20;bool immune=false;uint64_t lastAttack=0;std::array<uint64_t,2> lastOrb{};
    };
    std::vector<Player> players;
    uint64_t sent=0,saved=0,nextPingList=0;
    static bool valid(const ENetPacket& packet){
        if(packet.dataLength!=Frame{}.size()||std::memcmp(packet.data,&Version,4))return false;
        float v[10];std::memcpy(v,packet.data+12,40);
        for(float f:v)if(!std::isfinite(f)||std::abs(f)>10000)return false;
        for(int i=4;i<=8;++i)if(v[i]<0||v[i]>1)return false;
        return std::abs(v[9])<=500&&packet.data[53]<8&&packet.data[54]<=3;
    }
    void broadcast(ENetHost* h,const std::string& msg){
        for(size_t j=0;j<players.size();++j)if(players[j].session&&players[j].session==at(j).id)send(h->peers+j,msg);
    }
    static std::string label(const Player& p){return "NAME "+std::to_string(p.session)+" "+p.record.name;}
    void retire(ENetHost* h,size_t i){
        auto& p=players[i];
        auto session=p.session;p.record.save();p={};
        if(session)broadcast(h,"LEFT "+std::to_string(session));
    }
#include "SharedCombat.inl"
    bool changeFixture(Player& p,const std::string& msg)try{
        auto now=millis();
        if(!p.seen||now-p.seen>1500||p.hp<=0||now-p.lastFixture<180)return false;
        p.lastFixture=now;
        auto next=world.layout;auto& pos=p.record.pos;
        prepare();auto& terrain=*arena->terrain;
        bool moving=msg.starts_with("LIFT ");
        if(moving||msg.starts_with("PLACE ")){
            edw::fixtures::Unit u;u.owner=p.record.id;
            bool parsed=moving?edw::net::features::fields(msg.substr(5),u.id,u.kind,u.x,u.y,u.z):
                               edw::net::features::fields(msg.substr(6),u.kind,u.x,u.y,u.z);
            if(!parsed||
               std::hypot(u.x-pos[0],u.y-pos[1],u.z-pos[2])>5||!u.supported(terrain))return false;
            auto b=u.box();
            for(auto& other:players)if(other.session&&other.seen){
                auto& q=other.record.pos;
                if(edw::voxel::intersects(b,q[0],q[1],q[2],.32f,1.8f))return false;
            }
            if(moving?!next.relocate(u,p.record.id,p.record.admin,pos[0],pos[1],pos[2]):!next.add(u))return false;
        }else{
            uint64_t id;
            if(!edw::net::features::fields(msg.substr(7),id)||!next.remove(id,p.record.id,p.record.admin,pos[0],pos[1],pos[2]))return false;
        }
        edw::accounts::replace(world.directory()/"fixtures.edw",next.encode(true));
        world.layout=std::move(next);terrain.dynamicBoxes.clear();world.layout.append(terrain);return true;
    }catch(...){return false;}
public:
    edw::packs::Profile content;
    std::string welcome,worldId;
    bool whitelist=false,pluginMute=false;
    unsigned protection=0,idleMinutes=0;
    bool pvp=true,spawnNpcs=true,spawnMonsters=true,chatEnabled=true;
    unsigned attackCooldownMs=230,pvpDamagePercent=100,npcDamagePercent=100,chatCooldownMs=250;
    ServerWorld world;
    std::filesystem::path access,accounts;
    unsigned interval=15;
    bool allowed(const std::string& uuid)const{
        std::error_code ec;
        bool banned=std::filesystem::exists(access/"Banned"/uuid,ec);
        if(ec||banned)return false;
        return !whitelist||std::filesystem::exists(access/"Allowed"/uuid,ec)||std::filesystem::exists(access/"Admins"/uuid,ec);
    }
    void warmup(){prepare();}
    void reset(size_t count){nextPingList=0;actorsLoaded=false;arena.reset();appliedEdits=lastAI=0;Stability::reset(count);players.assign(count,{});saved=millis();}
    std::string display(size_t slot)const{
        auto& r=players[slot].record;return (r.admin?"[ADMIN] ":"")+r.name+" ("+r.user+")";
    }
    bool flush(){
        bool ok=saveActors();for(auto& p:players)if(!p.record.save())ok=false;return ok;
    }
    template<class Log>void console(ENetHost* host,std::string line,Log log){
        if(line.empty())return;
        if(line[0]=='/')line.erase(0,1);
        auto lower=[](std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c+=32;return s;};
        auto op=lower(line);
        if(op=="save"){log(flush()?"Guardado completo":"Error al guardar");return;}
        if(op=="list"){
            for(auto& p:players)if(p.session)log("#"+std::to_string(p.session)+" "+p.record.name+" @"+p.record.user+(p.record.admin?" ADMIN":" PLAYER"));
            return;
        }
        if(op.starts_with("say ")&&clean(line.substr(4))){broadcast(host,"SYS "+line.substr(4,180));log(line);return;}
        if(op.starts_with("ban ")||op.starts_with("pardon ")||op.starts_with("allow ")||
           op.starts_with("disallow ")||op.starts_with("builder set ")||op.starts_with("builder del ")){
            auto split=op.find(' ',op.starts_with("builder ")?8:0);
            auto verb=op.substr(0,split),target=op.substr(split+1);
            bool block=verb=="ban",enable=block||verb=="allow"||verb=="builder set";
            auto folder=access/((block||verb=="pardon")?"Banned":verb.starts_with("builder")?"Builders":"Allowed");
            std::string uuid;
            for(auto& p:players)if(p.session&&(target.starts_with("@")?"@"+p.record.user:lower(p.record.name))==target){
                uuid=p.record.id;break;
            }
            if(uuid.empty()&&target.size()==36&&target.find_first_not_of("0123456789abcdef-")==target.npos)uuid=target;
            if(uuid.empty()){log("Usa un jugador conectado o UUID");return;}
            try{
                std::filesystem::create_directories(folder);
                if(enable)edw::accounts::replace(folder/uuid,"1");else std::filesystem::remove(folder/uuid);
            }catch(...){log("Error al guardar permisos");return;}
            for(size_t i=0;i<players.size();++i){
                auto& p=players[i];if(!p.session||p.record.id!=uuid)continue;
                if(verb.starts_with("builder"))p.record.builder=enable;
                if(block||(verb=="disallow"&&whitelist&&!p.record.admin)){
                    enet_peer_disconnect_now(host->peers+i,Kick);retire(host,i);
                }
            }
            log(line);return;
        }
        if(op.starts_with("admin set ")||op.starts_with("admin del ")||op.starts_with("kick ")){
            bool kick=op.starts_with("kick "),enable=op.starts_with("admin set ");
            auto target=op.substr(kick?5:10);
            for(size_t i=0;i<players.size();++i){
                auto& p=players[i];if(!p.session||((target.starts_with("@")?"@"+p.record.user:lower(p.record.name))!=target))continue;
                if(kick){enet_peer_disconnect_now(host->peers+i,Kick);retire(host,i);log("Kick "+target);return;}
                if(!p.record.role(enable)){log("Error al guardar permisos");return;}
                send(host->peers+i,enable?"ROLE 1":"ROLE 0");log(line);return;
            }
            log("Jugador no conectado");return;
        }
        log("/ban /pardon /allow /disallow /builder set|del   nombre o UUID");
        log("/list   /admin set nombre   /admin del nombre   /save   /say texto   /kick nombre");
    }
    template<class Log>void event(ENetHost* h,ENetEvent& e,Log log){
        auto i=size_t(e.peer-h->peers);
        auto& p=players[i];
        if(e.type==ENET_EVENT_TYPE_CONNECT){
            retire(h,i);
            if(e.data!=Version){enet_peer_disconnect_now(e.peer,ene::Version);return;}
            p.login=millis();
        }
        Frame frame{};std::string msg;
        if(e.type==ENET_EVENT_TYPE_RECEIVE&&e.channelID==0&&e.packet->dataLength<=60004)
            msg.assign(reinterpret_cast<char*>(e.packet->data),e.packet->dataLength);
        bool update=p.session&&e.type==ENET_EVENT_TYPE_RECEIVE&&e.channelID==1&&valid(*e.packet);
        if(update)std::memcpy(frame.data(),e.packet->data,frame.size());
        Stability::event(h,e,log);
        auto& s=at(i);
        if(!s.id){retire(h,i);return;}
        if(!s.ready)return;
        if(!p.session){
            if(p.challenge.empty()){p.challenge=proof::nonce();send(e.peer,"PROVE "+p.challenge);return;}
            if(!msg.starts_with("AUTH "))return;
            auto id=proof::verify(p.challenge,msg.substr(5));
            auto cut=msg.find(' ',101);
            auto user=cut==msg.npos?std::string{}:msg.substr(101,cut-101);
            auto tag=cut==msg.npos?std::string{}:msg.substr(cut+1);
            bool ok=!id.empty()&&validName(tag)&&proof::valid(user);
            edw::accounts::Identity identity;
            if(ok&&!accounts.empty())try{identity=edw::accounts::Registry(accounts).find(user,id);}
            catch(...){log("Registro de cuentas no disponible");}
            for(auto& other:players)if(other.session&&(other.record.id==identity.uuid||_stricmp(other.record.name.c_str(),tag.c_str())==0))ok=false;
            if(!ok||!identity||!allowed(identity.uuid)||!p.record.open(world.directory(),access,identity,tag)){
                log("Login rechazado: nombre duplicado o perfil invalido");enet_peer_disconnect_now(e.peer,Kick);retire(h,i);return;
            }
            p.session=s.id;p.moved=millis();
            send(e.peer,content.wire());
            if(sunOffset!=0)send(e.peer,"SUN "+std::to_string(sunOffset));
            if(!worldId.empty())send(e.peer,"SCOPE "+worldId);
            if(!welcome.empty()&&welcome.size()<=160&&clean(welcome))send(e.peer,"SYS "+welcome);
            if(!p.record.style.empty())send(e.peer,"DRESS "+p.record.style);
            if(!p.record.fabric.empty())send(e.peer,"SEWN "+p.record.fabric);
            for(auto& other:players)if(other.session&&other.session!=s.id){
                send(e.peer,label(other));
                other.shared.snapshot([&](const auto& packet){send(e.peer,packet);});
            }
            broadcast(h,label(p));log("ONLINE "+tag+" "+identity.uuid.substr(0,12));
            send(e.peer,p.record.admin?"ROLE 1":"ROLE 0");
            send(e.peer,"SPAWN "+std::string(reinterpret_cast<const char*>(p.record.pos.data()),12)+p.record.bag);
            world.snapshot(players.size(),[&](const std::string& m){send(e.peer,m);});
            return;
        }
        if(update){
            std::memcpy(frame.data()+4,&s.id,8);p.pose=frame;p.seen=millis();
            float xyz[3];std::memcpy(xyz,frame.data()+12,12);
            for(int j=0;j<3;++j)if(std::abs(xyz[j]-p.lastPosition[j])>.1f){
                std::memcpy(p.lastPosition,xyz,12);p.moved=millis();break;
            }
            std::memcpy(p.record.pos.data(),frame.data()+12,12);p.record.dirty=true;
        }else if(auto m=edw::net::features::parse(msg);m.type){
            if(p.shared.receive(m,p.session,millis(),[&](const auto& packet){broadcast(h,packet);})){
                if(m.type->key=="LOOK"||m.type->key=="WEAR"){
                    auto& dst=m.type->key=="LOOK"?p.record.style:p.record.fabric;
                    if(dst!=m.body){dst=m.body;p.record.dirty=p.record.clothingChanged=true;}
                }
            }
        }else if((msg.starts_with("PLACE ")||msg.starts_with("LIFT ")||msg.starts_with("REMOVE "))&&msg.size()<100){
            bool ok=changeFixture(p,msg);
            if(msg.starts_with("PLACE "))send(e.peer,ok?"PLACED":"PLACE_FAILED");
            if(ok)broadcast(h,world.layout.encode(false));
            else send(e.peer,"SYS No se pudo colocar, mover o retirar la estructura");
        }else if(msg.starts_with("SWING ")&&msg.size()<100){
            attack(h,i,msg);
        }else if(msg.starts_with("VITAL ")&&msg.size()<60){
            float hp,maximum;int immune;
            std::istringstream in(msg.substr(6));
            if(in>>hp>>maximum>>immune&&hp>=0&&hp<=maximum&&maximum>=1&&maximum<=10000){
                p.hp=hp;p.immune=p.record.admin&&immune;
                p.shared.publish(edw::net::features::channel("LIFE"),p.session,std::to_string(hp/maximum),
                    millis(),[&](const auto& packet){broadcast(h,packet);});
            }
        }else if(msg.starts_with("BAG ")&&edw::net::BagRecord{}.read(msg.substr(4))){
            p.record.bag=msg.substr(4);p.record.dirty=true;
        }else if(chatEnabled&&!pluginMute&&msg.starts_with("CHAT ")&&msg.size()<=185&&clean(msg.substr(5))&&millis()-p.spoke>=chatCooldownMs){
            p.spoke=millis();broadcast(h,"CHAT "+std::to_string(s.id)+" "+msg.substr(5));log(p.record.name+" > "+msg.substr(5));
        }else if(msg.starts_with(edw::net::TerrainEdit::prefix)){
            edw::net::TerrainEdit::Value b{};
            auto clearFill=[&](){
                float extent=b[3]>edw::surfaceworld::Terrain::levelBrush?edw::surfaceworld::Terrain::levelBrush-b[3]:b[3];
                if(extent>0)return true;
                auto blocked=[&](float x,float y,float z){
                    return std::hypot(x-b[0],std::clamp(b[1],y,y+1.8f)-b[1],z-b[2])<.42f-extent;
                };
                for(auto& other:players)if(other.session&&other.seen){
                    auto& q=other.record.pos;if(blocked(q[0],q[1],q[2]))return false;
                }
                prepare();
                for(auto& m:arena->terrain->mobs)if(m.hp>0&&blocked(m.x,m.y,m.z))return false;
                for(auto& box:arena->terrain->dynamicBoxes)
                    if(edw::voxel::intersects(box,b[0],b[1]+extent,b[2],-extent,-2*extent))return false;
                return true;
            };
            if(p.seen&&edw::net::TerrainEdit::decode(msg,b)&&clearFill()&&
                (p.record.admin||(p.record.builder&&std::hypot(b[0]-.5f,b[2]-.5f)>=protection+(b[3]>edw::surfaceworld::Terrain::levelBrush?b[3]-edw::surfaceworld::Terrain::levelBrush:std::abs(b[3]))))&&world.carve(msg,p.pose.data()))broadcast(h,msg);
            else send(e.peer,"DIG REJECTED");
        }else if(msg.starts_with("CMD /")&&msg.size()<=184&&clean(msg.substr(4))){
            if(!p.record.admin)send(e.peer,"SYS Solo administradores");
            else{
                if(int hour=edw::sunclock::parse(msg.substr(4))){
                    sunOffset=edw::sunclock::offset(hour,edw::sunclock::utc());
                    broadcast(h,"SUN "+std::to_string(sunOffset));
                }
                send(e.peer,msg);
            }
        }
    }
    template<class Log>void tick(ENetHost* h,Log log){
        Stability::tick(h,log);
        auto now=millis();
        if(now-saved>=interval*1000ULL){if(!flush())log("Error de autoguardado");saved=now;}
        simulate(h,now);
        if(now>=nextPingList){
            nextPingList=now+1500;
            std::ostringstream list;list<<"RTT";
            for(size_t i=0;i<players.size();++i){
                auto& player=players[i];
                if(player.session&&player.session==at(i).id&&h->peers[i].lastRoundTripTime)
                    list<<' '<<player.session<<' '<<h->peers[i].roundTripTime;
            }
            broadcast(h,list.str());
        }
        if(now-sent<50)return;
        sent=now;
        for(size_t i=0;i<players.size();++i){
            auto& p=players[i];
            if(!at(i).id){if(p.session)retire(h,i);continue;}
            if(!p.session&&now-p.login>6000){enet_peer_disconnect_now(h->peers+i,Timeout);continue;}
            if(p.session&&idleMinutes&&now>p.moved+idleMinutes*60000ULL){
                enet_peer_disconnect_now(h->peers+i,Timeout);retire(h,i);continue;
            }
            if(p.session&&at(i).id==p.session)
                p.shared.flush(now,[&](const auto& packet){broadcast(h,packet);});
            if(!p.seen||now-p.seen>1500||at(i).id!=p.session)continue;
            for(size_t j=0;j<players.size();++j){
                if(i==j||!players[j].session||players[j].session!=at(j).id)continue;
                auto packet=enet_packet_create(p.pose.data(),p.pose.size(),0);
                if(packet&&enet_peer_send(h->peers+j,1,packet)!=0)enet_packet_destroy(packet);
            }
        }
        enet_host_flush(h);
    }
};
}
