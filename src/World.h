#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <memory>
#include "VoxelWorld.h"
namespace edw {
struct Vec { float x{},y{},z{}; };
struct Box { Vec p, size; };
inline float ground(float x,float z) { return .17f*std::sin(x*.31f)*std::sin(z*.25f); }
struct Input { float forward{}, side{}, yaw{}; bool sprint{}, jump{}; float pitch{}; bool leftAim{},rightAim{},crouch{}; };
struct World {
    Vec player{0,0,0}; float vy{}, facing{}, walk{}, magic{}, slash{};
    bool grounded=true;
    static constexpr float Gravity=13.5f,JumpHeight=2.2f;
    bool airJumpUsed=false,jumpWasDown=false,jumpChain=false;
    float jumpOriginY=0;
    void resetJump(){vy=0;grounded=true;airJumpUsed=jumpWasDown=jumpChain=false;}
    float gaitPhase{}, motionBlend{}, runBlend{}, airBlend{}, airTime{}, aimYaw{},aimPitch{},leftArm{},rightArm{},motionTime{};
    std::vector<Box> obstacles;
    std::unique_ptr<voxel::Terrain> terrain;
    bool flying=false;
    float crouchBlend{};
    static constexpr float StandingHeight=1.69f,CrouchingHeight=1.22f;
    static float heightAt(float blend){return StandingHeight+(CrouchingHeight-StandingHeight)*blend;}
    float bodyHeight()const{return heightAt(crouchBlend);}
    World(bool voxels=false) {
        if(voxels){terrain=std::make_unique<voxel::Terrain>();terrain->generate();player={.5f,5.f,.5f};return;}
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
    bool collides(float x,float y,float z,float height=-1.f)const {
        if(height<0)height=bodyHeight();
        if(!terrain)return false;
        for(auto& b:terrain->dynamicBoxes)if(voxel::intersects(b,x,y+.015f,z,.31f,height-.02f))return true;
        int x0=int(std::floor(x-.31f)),x1=int(std::floor(x+.31f-.001f)),y0=int(std::floor(y+.015f)),y1=int(std::floor(y+height)),z0=int(std::floor(z-.31f)),z1=int(std::floor(z+.31f-.001f));
        for(int a=x0;a<=x1;++a)for(int b=y0;b<=y1;++b)for(int c=z0;c<=z1;++c){
            voxel::I p{a,b,c};if(a<voxel::Min||a>=voxel::Max||c<voxel::Min||c>=voxel::Max||b<voxel::Bottom)return true;
            if(!voxel::solid(terrain->get(p)))continue;auto it=terrain->matter.find(p);if(it==terrain->matter.end())return true;
            auto lo=[](float q,int n){return std::clamp(int(std::floor((q-n)*16)),0,15);};
            for(int i=lo(x-.31f,a);i<=lo(x+.31f-.001f,a);++i)for(int j=lo(y+.015f,b);j<=lo(y+height,b);++j)for(int k=lo(z-.31f,c);k<=lo(z+.31f-.001f,c);++k)
                if(it->second.test(voxel::idx(i,j,k)))return true;
        }
        return false;
    }
    bool blocked(float x,float z) const {
        if(terrain)return x<voxel::Min+.34f||x>=voxel::Max-.34f||z<voxel::Min+.34f||z>=voxel::Max-.34f||(!flying&&collides(x,player.y,z));
        if(std::abs(x)>39 || std::abs(z)>39) return true;
        for(auto& b:obstacles)
            if(std::abs(x-b.p.x)<b.size.x*.5f+.34f &&
               std::abs(z-b.p.z)<b.size.z*.5f+.34f &&
               player.y<b.p.y+b.size.y-.03f &&
               player.y+bodyHeight()>b.p.y) return true;
        return false;
    }
    void step(Input in,float dt) {
        dt=std::clamp(dt,0.f,.05f);
        float f=in.forward,s=in.side,len=std::sqrt(f*f+s*s);
        if(len>1){f/=len;s/=len;}
        float dx=std::sin(in.yaw)*f+std::cos(in.yaw)*s;
        float dz=std::cos(in.yaw)*f-std::sin(in.yaw)*s;
        // Ctrl lowers the body gradually; never stand up into a ceiling.
        float desired=(in.crouch&&!flying)?1.f:0.f;
        float nextCrouch=crouchBlend+(desired-crouchBlend)*(1.f-std::exp(-15.f*dt));
        if(std::abs(nextCrouch-desired)<.005f)nextCrouch=desired;
        if(flying||nextCrouch>=crouchBlend||!collides(player.x,player.y,player.z,heightAt(nextCrouch)))crouchBlend=nextCrouch;
        bool sprint=in.sprint&&crouchBlend<.01f&&!in.crouch;
        float speed=(sprint?6.4f:3.4f)*(1.f-.53f*crouchBlend);
        aimYaw=in.yaw;aimPitch=in.pitch;motionTime+=dt;
        float blendAim=1.f-std::exp(-17.f*dt);
        leftArm+=(float(in.leftAim)-leftArm)*blendAim;rightArm+=(float(in.rightAim)-rightArm)*blendAim;
        if(len>.01f||in.leftAim||in.rightAim){
            float wanted=(in.leftAim||in.rightAim)?in.yaw:std::atan2(dx,dz);
            float turn=std::remainder(wanted-facing,6.2831853f);
            facing+=turn*(1.f-std::exp(-14.f*dt));walk+=dt*speed*2.5f;
        }
        else walk=0;
        float lastX=player.x,lastZ=player.z;
        auto horizontal=[&](float x,float z){
            if(!blocked(x,z)){player.x=x;player.z=z;return;}
            if(terrain&&grounded&&!flying&&std::hypot(x-player.x,z-player.z)>.00001f){
                for(float h=1.f/16;h<=.26f;h+=1.f/16){if(collides(player.x,player.y+h,player.z))break;
                    if(!collides(x,player.y+h,z)){player={x,player.y+h,z};return;}}
            }
        };
        horizontal(player.x+dx*speed*dt,player.z);
        horizontal(player.x,player.z+dz*speed*dt);
        bool pressed=in.jump&&!jumpWasDown;jumpWasDown=in.jump;
        if(grounded){airJumpUsed=false;jumpChain=false;}
        if(!flying&&pressed&&(grounded||!airJumpUsed)){
            if(grounded){jumpOriginY=player.y;jumpChain=true;}else airJumpUsed=true;
            vy=std::sqrt(2.f*Gravity*JumpHeight);grounded=false;
        }
        if(flying){airJumpUsed=false;jumpChain=false;}

        float previousY=player.y;
        if(terrain){
            if(flying){vy=0;grounded=false;}
            else{
                float next=player.y+vy*dt-.5f*Gravity*dt*dt;vy-=Gravity*dt;
                if(collides(player.x,next,player.z)){
                    float lo=0,hi=1;for(int i=0;i<12;++i){float m=(lo+hi)*.5f;if(collides(player.x,player.y+(next-player.y)*m,player.z))hi=m;else lo=m;}
                    player.y+=(next-player.y)*lo;grounded=vy<0;if(grounded&&!terrain->creative&&vy<-9&&(!jumpChain||player.y<jumpOriginY-.5f))terrain->health=std::max(0.f,terrain->health-(-vy-9)*.6f);vy=0;
                }else{player.y=next;grounded=vy<=0&&collides(player.x,player.y-.025f,player.z);}
                if(player.y<voxel::Bottom){player={.5f,5.f,.5f};resetJump();}
            }
        }else{
        player.y+=vy*dt-.5f*Gravity*dt*dt;vy-=Gravity*dt;
        float floor=ground(player.x,player.z);
        for(auto& b:obstacles) {
            float top=b.p.y+b.size.y;
            if(previousY>=top-.01f && vy<=0 &&
               std::abs(player.x-b.p.x)<b.size.x*.5f+.25f &&
               std::abs(player.z-b.p.z)<b.size.z*.5f+.25f) floor=std::max(floor,top);
        }
        grounded=player.y<=floor;
        if(grounded){player.y=floor;vy=0;}
        }
        if(grounded){airJumpUsed=false;jumpChain=false;}
        float moved=std::hypot(player.x-lastX,player.z-lastZ);
        float drive=dt>0?std::clamp(moved/(speed*dt),0.f,1.f):0.f;
        float alpha=1.f-std::exp(-12.f*dt);
        motionBlend+=(drive-motionBlend)*alpha;
        runBlend+=((sprint?1.f:0.f)-runBlend)*alpha;
        if(grounded) gaitPhase=std::fmod(gaitPhase+moved/((1.35f+runBlend*.72f)*(1.f-.34f*crouchBlend)),1.f);
        airBlend+=((grounded?0.f:1.f)-airBlend)*alpha;
        if(!grounded)airTime+=dt;else if(airBlend<.01f)airTime=0;
        magic=std::max(0.f,magic-dt); slash=std::max(0.f,slash-dt);
    }
};
}
