#pragma once
#include "World.h"
namespace edw::fluid {
enum class CameraMode{Behind,Front,First};
inline CameraMode nextCamera(CameraMode m){return CameraMode((int(m)+1)%3);}
inline Vec lookDirection(float yaw,float pitch){return {std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};}
inline Vec cameraDirection(CameraMode mode,float yaw,float pitch){
    auto d=lookDirection(yaw,pitch);if(mode==CameraMode::Front){d.x=-d.x;d.z=-d.z;}return d;
}
// Keep the requested zoom independent of temporary wall collisions.
struct CameraZoom {
    static constexpr int maxStep=23;
    int step=8,remainder=0;
    float wanted(CameraMode mode)const{
        return mode==CameraMode::First?0.f:1.1f+.5f*(step-1);
    }
    CameraMode wheel(CameraMode mode,int delta){
        // High-resolution wheels can report fractions of a 120-unit detent.
        remainder+=delta;
        int ticks=remainder/120;
        remainder%=120;
        if(!ticks)return mode;
        int next=std::clamp((mode==CameraMode::First?0:step)-ticks,0,maxStep);
        if(!next)return CameraMode::First;
        step=next;
        return mode==CameraMode::First?CameraMode::Behind:mode;
    }
};
struct CameraView{Vec eye,target;};
struct CameraRig {
    float height{},distance=4.6f;bool ready=false;
    float obstruction(const World& w,Vec target,Vec dir,float wanted) const{
        if(!w.terrain)return wanted;
        // A small camera probe, not only a ray through the center of the camera.
        for(float d=.10f;d<=wanted;d+=.055f){
            Vec p{target.x-dir.x*d,target.y-dir.y*d,target.z-dir.z*d};
            for(Vec q: {Vec{0,0,0},Vec{.13f,0,0},Vec{-.13f,0,0},Vec{0,.13f,0},Vec{0,-.13f,0},Vec{0,0,.13f},Vec{0,0,-.13f}})
                if(w.terrain->solidAt(p.x+q.x,p.y+q.y,p.z+q.z))return std::max(.02f,d-.10f);
        }
        return wanted;
    }
    CameraView view(const World& w,CameraMode mode,float yaw,float pitch)const{
        Vec d=cameraDirection(mode,yaw,pitch);
        float h=ready?height:w.player.y+1.38f;
        Vec target{w.player.x,h,w.player.z};
        if(mode==CameraMode::First){
            return {target,{target.x+d.x,target.y+d.y,target.z+d.z}};
        }
        float dist=obstruction(w,target,d,distance);
        return {{target.x-d.x*dist,target.y-d.y*dist,target.z-d.z*dist},target};
    }
    void update(const World& w,float targetHeight,Vec dir,float dt,float wanted=4.6f){
        if(!ready||std::abs(height-targetHeight)>3.f){height=targetHeight;distance=wanted;ready=true;}
        else height=approach(height,targetHeight,13.f,dt);
        // Keep the focus inside the free volume even when descending next to overhangs.
        if(w.terrain&&w.terrain->solidAt(w.player.x,height,w.player.z))height=targetHeight;
        float next=approach(distance,wanted,12.f,dt);
        distance=obstruction(w,{w.player.x,height,w.player.z},dir,next);
    }
};
}
