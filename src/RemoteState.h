#pragma once
#include <utility>
#include <map>
#include <deque>
#include <string>
#include <cstdint>
namespace edw::net {
struct Cast {uint64_t id;float x,y,z,yaw,pitch,charge;int side;};
struct RemoteState {
    std::map<uint64_t,float> health;
    std::map<uint64_t,std::string> fabrics,outfits;
    std::map<uint64_t,std::pair<int,int>> equipment;
    std::deque<Cast> casts;
};
}
