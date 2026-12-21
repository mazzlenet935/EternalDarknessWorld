#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace edw {
struct Vec { float x{},y{},z{}; };
struct Box { Vec p, size; };
inline float ground(float x,float z) { return .17f*std::sin(x*.31f)*std::sin(z*.25f); }
struct Input { float forward{}, side{}, yaw{}; bool sprint{}, jump{}; };
struct World {
    Vec player{0,0,0}; float vy{}, facing{}, walk{}, magic{}, slash{};
    bool grounded=true;
    float gaitPhase{}, motionBlend{}, runBlend{}, airBlend{}, airTime{};
    std::vector<Box> obstacles;
    World() {
        for(int i=0;i<7;++i) {
            float z=6.f+i*3.1f;
            obstacles.push_back({{-4.2f,0,z},{1.15f,3.2f,1.15f}});
            obstacles.push_back({{4.2f,0,z},{1.15f,3.2f,1.15f}});
        }
        obstacles.push_back({{0,0,28},{8,3,1.2f}});
        obstacles.push_back({{-6,0,13},{2,1.1f,2}});
        obstacles.push_back({{7,0,20},{2.3f,1.4f,2}});
        player.y=ground(0,0);
    }
    bool blocked(float x,float z) const {
        if(std::abs(x)>39 || std::abs(z)>39) return true;
        for(auto& b:obstacles)
            if(std::abs(x-b.p.x)<b.size.x*.5f+.34f &&
               std::abs(z-b.p.z)<b.size.z*.5f+.34f &&
               player.y<b.p.y+b.size.y-.03f &&
               player.y+1.7f>b.p.y) return true;
        return false;
    }
    void step(Input in,float dt) {
        dt=std::clamp(dt,0.f,.05f);
        float f=in.forward,s=in.side,len=std::sqrt(f*f+s*s);
        if(len>1){f/=len;s/=len;}
        float dx=std::sin(in.yaw)*f+std::cos(in.yaw)*s;
        float dz=std::cos(in.yaw)*f-std::sin(in.yaw)*s;
        float speed=in.sprint?6.4f:3.4f;
        if(len>.01f){ facing=std::atan2(dx,dz);walk+=dt*speed*2.5f; }
        else walk=0;
        float lastX=player.x,lastZ=player.z;
        if(!blocked(player.x+dx*speed*dt,player.z)) player.x+=dx*speed*dt;
        if(!blocked(player.x,player.z+dz*speed*dt)) player.z+=dz*speed*dt;
        if(in.jump&&grounded){vy=5.1f;grounded=false;}
        float previousY=player.y;
        vy-=13.5f*dt; player.y+=vy*dt;
        float floor=ground(player.x,player.z);
        for(auto& b:obstacles) {
            float top=b.p.y+b.size.y;
            if(previousY>=top-.01f && vy<=0 &&
               std::abs(player.x-b.p.x)<b.size.x*.5f+.25f &&
               std::abs(player.z-b.p.z)<b.size.z*.5f+.25f) floor=std::max(floor,top);
        }
        grounded=player.y<=floor;
        if(grounded){player.y=floor;vy=0;}
        float moved=std::hypot(player.x-lastX,player.z-lastZ);
        float drive=dt>0?std::clamp(moved/(speed*dt),0.f,1.f):0.f;
        float alpha=1.f-std::exp(-12.f*dt);
        motionBlend+=(drive-motionBlend)*alpha;
        runBlend+=((in.sprint?1.f:0.f)-runBlend)*alpha;
        if(grounded) gaitPhase=std::fmod(gaitPhase+dt*drive*(1.f+runBlend*.5f),1.f);
        airBlend+=((grounded?0.f:1.f)-airBlend)*alpha;
        if(!grounded)airTime+=dt;else if(airBlend<.01f)airTime=0;
        magic=std::max(0.f,magic-dt); slash=std::max(0.f,slash-dt);
    }
};
}
