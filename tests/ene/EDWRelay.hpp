#pragma once
#include "stability.hpp"
#include "ServerWorld.hpp"
#include <array>
#include <cmath>
#include <cstring>

namespace ene {
// Only clients advertising EDW/2 on connect enter the presence room.
// Legacy ENE/2 clients keep their normal handshake and heartbeat.
class EDWRelay : public Stability {
    static constexpr uint32_t Version=0x45445702;
    using Frame=std::array<uint8_t,54>;
    struct Player {
        bool enabled=false;
        uint64_t session=0,seen=0;
        Frame pose{};
    };
    std::vector<Player> players;
    uint64_t sent=0;
    static bool valid(const ENetPacket& packet){
        if(packet.dataLength!=Frame{}.size()||std::memcmp(packet.data,&Version,4))return false;
        float v[10];
        std::memcpy(v,packet.data+12,40);
        for(float f:v)if(!std::isfinite(f)||std::abs(f)>10000)return false;
        for(int i=4;i<=8;++i)if(v[i]<0||v[i]>1)return false;
        return std::abs(v[9])<=500&&packet.data[53]<8;
    }
public:
    ServerWorld world;
    void reset(size_t count){
        Stability::reset(count);players.assign(count,{});sent=0;
    }
    template<class Log> void event(ENetHost* host,ENetEvent& e,Log log){
        auto i=size_t(e.peer-host->peers);
        auto& p=players[i];
        if(e.type==ENET_EVENT_TYPE_CONNECT){
            p={};p.enabled=e.data==Version;
        }
        Frame frame{};
        bool update=p.enabled&&at(i).ready&&e.type==ENET_EVENT_TYPE_RECEIVE
            &&e.channelID==1&&valid(*e.packet);
        if(update)std::memcpy(frame.data(),e.packet->data,frame.size());
        std::string request;
        if(p.session&&p.seen&&e.type==ENET_EVENT_TYPE_RECEIVE&&e.channelID==0&&e.packet->dataLength==20)
            request.assign(reinterpret_cast<char*>(e.packet->data),20);
        Stability::event(host,e,log);
        auto& s=at(i);
        if(!s.id){p={};return;}
        if(!p.enabled||!s.ready)return;
        if(!p.session){
            p.session=s.id;
            world.snapshot(players.size(),[&](const std::string& msg){send(e.peer,msg);});
        }
        if(!request.empty()){
            if(world.carve(request,p.pose.data())){
                for(size_t j=0;j<players.size();++j)
                    if(players[j].session&&players[j].session==at(j).id)send(host->peers+j,request);
            }else send(e.peer,"DIG REJECTED");
        }
        if(update){
            std::memcpy(frame.data()+4,&s.id,8);
            p.pose=frame;p.seen=millis();
        }
    }
    template<class Log> void tick(ENetHost* host,Log log){
        Stability::tick(host,log);
        auto now=millis();
        if(now-sent<50)return;
        sent=now;
        for(size_t i=0;i<players.size();++i){
            auto& p=players[i];
            if(!at(i).id){p={};continue;}
            if(!p.seen||now-p.seen>1500||at(i).id!=p.session)continue;
            for(size_t j=0;j<players.size();++j){
                if(i==j||!players[j].session||players[j].session!=at(j).id)continue;
                auto packet=enet_packet_create(p.pose.data(),p.pose.size(),0);
                if(packet&&enet_peer_send(host->peers+j,1,packet)!=0)enet_packet_destroy(packet);
            }
        }
        enet_host_flush(host);
    }
};
}
