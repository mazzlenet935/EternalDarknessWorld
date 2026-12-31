#pragma once
#include <cstdint>
#include <utility>
#include <cstddef>
namespace edw::worlds {
enum class Type {Legacy,Procedural,Story,Flat,Debug};
inline std::pair<float,float> storySite(std::size_t i){
    constexpr std::pair<float,float> sites[]={{-4,6},{6,9},{-9,-4},{0,26},{-19,-15},{19,-17}};
    return sites[i%6];
}
struct Rules {
    Type type=Type::Legacy;
    uint32_t seed=12345;
    bool debug()const{return type==Type::Debug;}
    bool planar()const{return type==Type::Flat||debug();}
    const char* name()const{
        constexpr const char* names[]={"NEBORA","PROCEDURAL","HISTORIA","PLANO","DEBUG"};
        return names[int(type)];
    }
};
}
