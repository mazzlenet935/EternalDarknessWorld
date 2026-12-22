#pragma once
#include "World.h"
namespace edw::fluid {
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
    void update(const World& w,float targetHeight,Vec dir,float dt,float wanted=4.6f){
        if(!ready||std::abs(height-targetHeight)>3.f){height=targetHeight;distance=wanted;ready=true;}
        else height=approach(height,targetHeight,13.f,dt);
        // Keep the focus inside the free volume even when descending next to overhangs.
        if(w.terrain&&w.terrain->solidAt(w.player.x,height,w.player.z))height=targetHeight;
        float safe=obstruction(w,{w.player.x,height,w.player.z},dir,wanted);
        distance=std::min(safe,approach(distance,wanted,5.f,dt));
    }
};
}
