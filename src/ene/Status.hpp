#pragma once
#include <enet/enet.h>
#include <array>
#include <cstring>

namespace ene {
using Probe=std::array<unsigned char,16>;
// Raw request on the game socket. No ENet connection, allocation or player slot.
inline int ENET_CALLBACK statusQuery(ENetHost* host,ENetEvent*){
    if(host->receivedDataLength!=sizeof(Probe)||std::memcmp(host->receivedData,"EDW?PING",8))return 0;
    Probe reply{};
    std::memcpy(reply.data(),host->receivedData,reply.size());
    reply[3]='!';
    ENetBuffer buffer{};buffer.data=reply.data();buffer.dataLength=reply.size();
    enet_socket_send(host->socket,&host->receivedAddress,&buffer,1);
    return 1;
}
}
