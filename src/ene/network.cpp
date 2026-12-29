#include "network.hpp"
#include <stdexcept>
namespace ene {
Runtime::Runtime(){if(enet_initialize()!=0) throw std::runtime_error("ENet initialization failed");}
Runtime::~Runtime(){enet_deinitialize();}
void send(ENetPeer* peer,const std::string& message){
 auto* packet=enet_packet_create(message.data(),message.size(),ENET_PACKET_FLAG_RELIABLE);
 if(packet && enet_peer_send(peer,0,packet)!=0) enet_packet_destroy(packet);
}
}

