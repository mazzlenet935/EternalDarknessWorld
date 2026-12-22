#pragma once
#include "World.h"
namespace edw::fluid {
inline int hitTarget(const World& w,bool magic,float yaw,float pitch){
    if(!w.terrain)return -1;
    const auto& t=*w.terrain;
    float range=magic?8.f:2.5f,threshold=magic?.93f:.48f;
    Vec source{w.player.x,w.player.y+w.bodyHeight()*.72f,w.player.z};
    Vec aim{std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
    int best=-1;float bestScore=1000.f;
    for(int i=0;i<int(t.mobs.size());++i){
        auto& m=t.mobs[i];if(m.hp<=0)continue;
        Vec v{m.x-source.x,m.y+.9f-source.y,m.z-source.z};
        float d=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);if(d>.001f&&d<=range){
            float alignment=(v.x*aim.x+v.y*aim.y+v.z*aim.z)/d;
            if(alignment<threshold||(!magic&&std::abs(v.y)>1.35f))continue;
            // Dynamic doors and microvoxel terrain occlude damage.
            bool blocked=false;
            for(float p=.06f;p<d-.16f;p+=.06f)if(t.solidAt(source.x+v.x*p/d,source.y+v.y*p/d,source.z+v.z*p/d)){blocked=true;break;}
            if(blocked)continue;
            float score=d+(1-alignment)*(magic?7.f:2.f);
            if(score<bestScore){bestScore=score;best=i;}
        }
    }
    return best;
}
struct MagicBolt {
    Vec pos{},dir{};float remaining{};bool active=false;
    void fire(const World& w,float yaw,float pitch){
        pos={w.player.x,w.player.y+w.bodyHeight()*.72f,w.player.z};
        dir={std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
        remaining=8.f;active=true;
    }
    int step(const voxel::Terrain& t,float dt){
        if(!active)return -1;
        float travel=std::min(remaining,20.f*dt);int count=std::max(1,int(std::ceil(travel/.045f)));float d=travel/count;
        for(int n=0;n<count;++n){
            pos={pos.x+dir.x*d,pos.y+dir.y*d,pos.z+dir.z*d};
            remaining-=d;
            if(t.solidAt(pos.x,pos.y,pos.z)){active=false;return -1;}
            for(int i=0;i<int(t.mobs.size());++i){const auto& m=t.mobs[i];
                if(m.hp>0&&std::hypot(pos.x-m.x,pos.z-m.z)<.38f&&pos.y>=m.y&&pos.y<=m.y+1.8f){active=false;return i;}
            }
        }
        if(remaining<=.001f)active=false;
        return -1;
    }
};
}
