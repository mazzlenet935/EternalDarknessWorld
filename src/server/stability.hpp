#pragma once
#include "network.hpp"
#include <chrono>
#include <cstdint>
#include <vector>
#include <string>
namespace ene {
constexpr unsigned Kick=1, Timeout=2, Version=3, Rate=4;
inline uint64_t millis(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Session {uint64_t id=0,last=0,window=0;unsigned packets=0;bool ready=false,warned=false;};
class Stability {
 std::vector<Session> sessions; uint64_t sequence=0;
public:
 void reset(size_t count){sessions.assign(count,{});}
 const Session& at(size_t i)const{return sessions[i];}
 template<class Log> void event(ENetHost* host,ENetEvent& e,Log log){
 auto i=static_cast<size_t>(e.peer-host->peers);auto& s=sessions[i];auto now=millis();
 if(e.type==ENET_EVENT_TYPE_CONNECT){s={++sequence,now,now,0,false,false};enet_peer_timeout(e.peer,8,3000,5000);send(e.peer,"ENE/2 WELCOME");log("CONNECT #"+std::to_string(i));}
 else if(e.type==ENET_EVENT_TYPE_RECEIVE){
 std::string msg;if(e.packet->dataLength<=64)msg.assign(reinterpret_cast<char*>(e.packet->data),e.packet->dataLength);enet_packet_destroy(e.packet);
 if(now-s.window>=1000){s.window=now;s.packets=0;}
 if(++s.packets>40){enet_peer_disconnect_now(e.peer,Rate);log("RATE LIMIT #"+std::to_string(i));s={};return;}
 if(!s.ready&&msg=="ENE/2 HELLO"){s.ready=true;s.last=now;send(e.peer,"ENE/2 SESSION "+std::to_string(s.id));log("JOIN #"+std::to_string(i)+" session "+std::to_string(s.id));}
 else if(s.ready&&msg=="ENE/2 PING"){s.last=now;s.warned=false;send(e.peer,"ENE/2 PONG");}
 else if(!s.ready){enet_peer_disconnect_now(e.peer,Version);log("VERSION REJECT #"+std::to_string(i));s={};}
 }else if(e.type==ENET_EVENT_TYPE_DISCONNECT){log("LEAVE #"+std::to_string(i));s={};}
 }
 template<class Log> void tick(ENetHost* host,Log log){
 auto now=millis();for(size_t i=0;i<sessions.size();++i){auto& s=sessions[i];if(!s.id)continue;
 if(host->peers[i].state!=ENET_PEER_STATE_CONNECTED){s={};continue;}
 if(now-s.last>=5000){enet_peer_disconnect_now(&host->peers[i],Timeout);log("TIMEOUT #"+std::to_string(i));s={};}
 else if(now-s.last>=3000&&!s.warned){s.warned=true;log("HEARTBEAT WARNING #"+std::to_string(i));}
 }}
};
}

