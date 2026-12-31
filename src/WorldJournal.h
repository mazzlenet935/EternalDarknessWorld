#pragma once
#include <array>
#include "SmoothTerrain.h"
#include <cmath>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace edw::net {
// History is scoped to a world, not to the session that initiated a change.
template<class Rule> class WorldJournal {
public:
    using Value=typename Rule::Value;
private:
    std::vector<Value> history;
public:
    const auto& entries()const{return history;}
    bool full()const{return history.size()>=Rule::limit;}
    void clear(){history.clear();}
    template<class Save>
    bool commit(const Value& value,Save save){
        if(full()||!Rule::valid(value))return false;
        history.push_back(value);
        try{if(save())return true;}catch(...){history.pop_back();throw;}
        history.pop_back();return false;
    }
    bool receive(std::string_view packet){
        Value value{};
        return Rule::decode(packet,value)&&commit(value,[]{return true;});
    }
    template<class Send> void replay(Send send)const{
        for(auto& value:history)send(Rule::encode(value));
    }
};
struct TerrainEdit {
    using Value=std::array<float,4>;
    static constexpr size_t limit=surfaceworld::Terrain::maxBrushes;
    static constexpr std::string_view prefix="DIG ";
    static bool valid(const Value& b){
        return surfaceworld::Terrain::inBounds({b[0],b[1],b[2]})&&b[1]>=surfaceworld::Terrain::bottom+3&&b[1]<=320&&surfaceworld::Terrain::validBrush(b[3]);
    }
    static std::string encode(const Value& b){
        return std::string(prefix)+std::string(reinterpret_cast<const char*>(b.data()),16);
    }
    static bool decode(std::string_view msg,Value& b){
        if(msg.size()!=prefix.size()+16||!msg.starts_with(prefix))return false;
        std::memcpy(b.data(),msg.data()+prefix.size(),16);
        return valid(b);
    }
};
}
