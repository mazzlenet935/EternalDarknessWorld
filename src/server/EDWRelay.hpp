#pragma once
#include "stability.hpp"
#include "ServerWorld.hpp"
#include "Registry.hpp"
#include "CombatMotion.h"
namespace ene {
class EDWRelay: public Stability{
    static constexpr uint32_t Version=0x45445703;
    using Frame=std::array<uint8_t,72>;
    struct Player {
        uint64_t session=0,seen=0,login=0,spoke=0;
        std::string challenge,outfit,equipment,garments;
        uint64_t lastLook=0,lastWear=0;
        Frame pose{};
        Record record;
        float hp=20;bool immune=false;uint64_t lastAttack=0;
    };
    std::vector<Player> players;
    uint64_t sent=0,saved=0;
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
public:
    bool pvp=true,spawnNpcs=true,spawnMonsters=true,chatEnabled=true;
    unsigned attackCooldownMs=230,pvpDamagePercent=100,npcDamagePercent=100,chatCooldownMs=250;
    ServerWorld world;
    std::filesystem::path access,accounts;
    unsigned interval=15;
    void warmup(){prepare();}
    void reset(size_t count){actorsLoaded=false;arena.reset();appliedEdits=lastAI=0;Stability::reset(count);players.assign(count,{});saved=millis();}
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
            if(!ok||!identity||!p.record.open(world.directory(),access,identity,tag)){
                log("Login rechazado: nombre duplicado o perfil invalido");enet_peer_disconnect_now(e.peer,Kick);retire(h,i);return;
            }
            p.session=s.id;
            for(auto& other:players)if(other.session&&other.session!=s.id){
                send(e.peer,label(other));
                if(!other.outfit.empty())send(e.peer,other.outfit);
                if(!other.garments.empty())send(e.peer,other.garments);
                if(!other.equipment.empty())send(e.peer,other.equipment);
            }
            broadcast(h,label(p));log("ONLINE "+tag+" "+identity.uuid.substr(0,12));
            send(e.peer,p.record.admin?"ROLE 1":"ROLE 0");
            send(e.peer,"SPAWN "+std::string(reinterpret_cast<const char*>(p.record.pos.data()),12)+p.record.bag);
            world.snapshot(players.size(),[&](const std::string& m){send(e.peer,m);});
            return;
        }
        if(update){
            std::memcpy(frame.data()+4,&s.id,8);p.pose=frame;p.seen=millis();
            std::memcpy(p.record.pos.data(),frame.data()+12,12);p.record.dirty=true;
        }else if(msg.starts_with("LOOK EDW_MODEL_8 ")&&msg.size()<=48005&&(!p.lastLook||millis()-p.lastLook>=200)){
            p.lastLook=millis();
            p.outfit="LOOK "+std::to_string(p.session)+" "+msg.substr(5);
            broadcast(h,p.outfit);
        }else if(msg.starts_with("WEAR ")&&msg.size()<=48005&&(!p.lastWear||millis()-p.lastWear>=200)){
            p.lastWear=millis();p.garments="WEAR "+std::to_string(p.session)+" "+msg.substr(5);
            broadcast(h,p.garments);
        }else if(msg.starts_with("HANDS ")&&msg.size()<40){
            int right,left;std::istringstream in(msg.substr(6));
            if(in>>right>>left&&edw::adventure::validItem(right)&&edw::adventure::validItem(left)){
                auto packet="HANDS "+std::to_string(p.session)+" "+std::to_string(right)+" "+std::to_string(left);
                if(p.equipment!=packet){p.equipment=packet;broadcast(h,packet);}
            }
        }else if(msg.starts_with("SWING ")&&msg.size()<100){
            attack(h,i,msg);
        }else if(msg.starts_with("VITAL ")&&msg.size()<60){
            float hp,maximum;int immune;
            std::istringstream in(msg.substr(6));
            if(in>>hp>>maximum>>immune&&hp>=0&&hp<=maximum&&maximum>=1&&maximum<=10000){
                p.hp=hp;p.immune=p.record.admin&&immune;
                broadcast(h,"LIFE "+std::to_string(p.session)+" "+std::to_string(hp/maximum));
            }
        }else if(msg.starts_with("BAG ")&&edw::net::BagRecord{}.read(msg.substr(4))){
            p.record.bag=msg.substr(4);p.record.dirty=true;
        }else if(chatEnabled&&msg.starts_with("CHAT ")&&msg.size()<=185&&clean(msg.substr(5))&&millis()-p.spoke>=chatCooldownMs){
            p.spoke=millis();broadcast(h,"CHAT "+std::to_string(s.id)+" "+msg.substr(5));log(p.record.name+" > "+msg.substr(5));
        }else if(msg.starts_with("DIG ")){
            if(p.seen&&p.record.admin&&world.carve(msg,p.pose.data()))broadcast(h,msg);
            else send(e.peer,"DIG REJECTED");
        }else if(msg.starts_with("CMD /")&&msg.size()<=184&&clean(msg.substr(4))){
            if(p.record.admin)send(e.peer,msg);else send(e.peer,"SYS Solo administradores");
        }
    }
    template<class Log>void tick(ENetHost* h,Log log){
        Stability::tick(h,log);
        auto now=millis();
        if(now-saved>=interval*1000ULL){if(!flush())log("Error de autoguardado");saved=now;}
        simulate(h,now);
        if(now-sent<50)return;
        sent=now;
        for(size_t i=0;i<players.size();++i){
            auto& p=players[i];
            if(!at(i).id){if(p.session)retire(h,i);continue;}
            if(!p.session&&now-p.login>6000){enet_peer_disconnect_now(h->peers+i,Timeout);continue;}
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
