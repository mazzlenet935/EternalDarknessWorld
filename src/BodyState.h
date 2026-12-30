#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace edw::body {
enum Zone {Torso,Arms,Legs};
struct Injuries {
    std::array<float,3> severity{};
    void hurt(Zone zone,float damage,float maxHp){
        if(damage>0)severity[zone]=std::min(1.f,severity[zone]+damage*3/std::max(1.f,maxHp));
    }
    void tick(float dt){
        for(auto& wound:severity)wound=std::max(0.f,wound-dt/120.f);
    }
    float movement()const{return 1-.28f*severity[Legs]-.08f*severity[Torso];}
    float grip()const{return 1-.35f*severity[Arms]-.12f*severity[Torso];}
    float mark(float y,float x)const{
        float lateral=std::abs(x);
        if(lateral>.17f&&y>.39f&&y<.73f&&std::abs(y-.61f+x*.19f)<.026f)return severity[Arms];
        if(y<.48f&&std::abs(y-.27f-x*.31f)<.035f)return severity[Legs];
        if(lateral<.16f&&std::abs(y-.69f+x*.42f)<.028f)return severity[Torso];
        return 0;
    }
};
}
