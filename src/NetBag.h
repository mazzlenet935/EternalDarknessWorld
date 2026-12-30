#pragma once
#include "Adventure.h"
#include <sstream>
namespace edw::net {
struct BagRecord{
    adventure::Bag bag;
    std::array<int64_t,voxel::StockSize> stock{};
    int food=0;
    bool read(const std::string& data){
        if(data.size()>60000||(!data.starts_with("EDW_BAG_5 ")&&!data.starts_with("EDW_BAG_6 ")))return false;
        std::istringstream in(data);
        if(!bag.load(in)||!(in>>food)||food<0||food>1000000)return false;
        for(auto& n:stock)if(!(in>>n)||n<0||n>1000000000)return false;
        in>>std::ws;return in.eof();
    }
};
inline std::string pack(const adventure::Bag& bag,const voxel::Terrain& t){
    std::ostringstream out;bag.save(out);out<<'\n'<<t.food;
    for(auto n:t.stock)out<<' '<<n;
    return out.str();
}
}
