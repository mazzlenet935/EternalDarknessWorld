#pragma once
#include <enet/enet.h>
#include <string>
namespace ene {
struct Runtime { Runtime(); ~Runtime(); Runtime(const Runtime&)=delete; Runtime& operator=(const Runtime&)=delete; };
void send(ENetPeer* peer, const std::string& message);
}

