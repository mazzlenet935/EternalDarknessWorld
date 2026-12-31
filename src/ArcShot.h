#pragma once
#include "World.h"
namespace edw::archery {
struct Draw {
    int hand=0;
    float held=0;
    float tension()const{return fluid::attackCharge(held);}
    void cancel(){hand=0;held=0;}
};
struct Flight {
    Vec start{},velocity{},position{};
    float age=0,charge=0;
    bool active=true,harmful=false;
    static constexpr float stepTime=1.f/120;
    static Flight fire(Vec player,float yaw,float pitch,float tension,float height=1.4f){
        Flight a;
        a.start=a.position={player.x,player.y+height,player.z};
        a.charge=std::clamp(tension,0.f,1.f);
        float speed=5.f+27.f*a.charge;
        a.velocity={std::sin(yaw)*std::cos(pitch)*speed,-std::sin(pitch)*speed,std::cos(yaw)*std::cos(pitch)*speed};
        return a;
    }
    Vec point(float t)const{return {start.x+velocity.x*t,start.y+velocity.y*t-4.905f*t*t,start.z+velocity.z*t};}
    Vec direction()const{
        Vec d{velocity.x,velocity.y-9.81f*age,velocity.z};
        float n=std::max(.001f,std::hypot(d.x,d.y,d.z));
        return {d.x/n,d.y/n,d.z/n};
    }
    float damage()const{return 2.f+8.f*charge;}
    int step(const voxel::Terrain& terrain){
        if(!active)return -1;
        for(int k=0;k<5;++k){
            age+=stepTime/5;position=point(age);
            if(age>=7.f||terrain.solidAt(position.x,position.y,position.z)){active=false;return -1;}
            for(int i=0;i<int(terrain.mobs.size());++i){
                auto& target=terrain.mobs[i];float dy=position.y-target.y;
                if(target.hp<=0||dy<0||dy>1.82f)continue;
                float dx=position.x-target.x,dz=position.z-target.z;
                if(dx*dx+dz*dz<.16f){active=false;return i;}
            }
        }
        return -1;
    }
};
}
