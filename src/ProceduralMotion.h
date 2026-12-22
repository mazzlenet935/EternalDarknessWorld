#pragma once
#include "Appearance.h"
namespace edw::procedural {
constexpr float Pi=3.14159265358979323846f;
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float length(Vec a){return std::sqrt(dot(a,a));}
inline Vec unit(Vec a,Vec fallback={0,-1,0}){float n=length(a);return n>1e-5f?blank::mul(a,1/n):fallback;}
inline Vec cross(Vec a,Vec b){return lowpoly::cross(a,b);}
inline float angleDiff(float a,float b){return std::remainder(a-b,2*Pi);}
inline bool descendant(int child,int parent){
    for(int i=child;i>=0;i=blank::bones[i].parent)if(i==parent)return true;return false;
}
inline Vec pivot(const lowpoly::Matrices& m,int bone,const appearance::Appearance& a){
    return blank::point(m[bone],appearance::deform(blank::bones[bone].pivot,a));
}
inline Vec rotateAxis(Vec v,Vec axis,float c,float s){
    return blank::add(blank::add(blank::mul(v,c),blank::mul(cross(axis,v),s)),blank::mul(axis,dot(axis,v)*(1-c)));
}
// Rotate one joint and its entire hierarchy in absolute model space; preserves attached clothing and accessories.
inline void orient(lowpoly::Matrices& m,int joint,Vec origin,Vec from,Vec to,float weight=1){
    from=unit(from);to=unit(to);float cos=std::clamp(dot(from,to),-1.f,1.f);Vec axis=cross(from,to);float n=length(axis);
    if(n<1e-5f){if(cos>0)return;axis=unit(cross(from,std::abs(from.x)<.8f?Vec{1,0,0}:Vec{0,0,1}));}
    else axis=blank::mul(axis,1/n);
    float angle=std::acos(cos)*std::clamp(weight,0.f,1.f),c=std::cos(angle),s=std::sin(angle);
    for(int i=joint;i<int(blank::boneCount);++i)if(descendant(i,joint)){
        auto& b=m[i];b.x=rotateAxis(b.x,axis,c,s);b.y=rotateAxis(b.y,axis,c,s);b.z=rotateAxis(b.z,axis,c,s);
        b.t=blank::add(origin,rotateAxis(blank::sub(b.t,origin),axis,c,s));
    }
}
inline blank::Pose gait(const World& w){
    blank::Pose p{};float move=w.motionBlend,run=w.runBlend,air=w.airBlend,phase=w.gaitPhase*2*Pi,crouch=w.crouchBlend;
    float breathe=std::sin(w.motionTime*2.1f),stride=std::sin(phase)*move*(1-air);
    p[2].position.y=-.36f*move+.24f*std::cos(phase*2)*move*(1-air)+.075f*breathe-.45f*crouch/blank::modelScale;
    p[4].rotation.x=(3+run*9)*move*(1-air)+24.f*crouch;
    p[4].rotation.y=4.f*stride;
    p[4].rotation.z=2.f*stride;
    p[15].rotation.x=-(24+run*17)*stride;p[21].rotation.x=(24+run*17)*stride;
    p[16].rotation.x=-5-12*move;p[22].rotation.x=-5-12*move;
    p[15].rotation.z=-2.f;p[21].rotation.z=2.f;
    p[36].rotation.x=18.f*stride;p[39].rotation.x=-18.f*stride;
    // Authored clockwise X: positive knee flexion points shins backward.
    p[37].rotation.x=std::max(0.f,-stride)*35;p[40].rotation.x=std::max(0.f,stride)*35;
    // Compact airborne pose with independent knees, rather than replaying a jump clip.
    p[36].rotation.x+=-21*air;p[39].rotation.x+=14*air;
    p[37].rotation.x+=34*air;p[40].rotation.x+=28*air;
    p[36].rotation.x-=36.f*crouch;p[39].rotation.x-=36.f*crouch;
    p[37].rotation.x+=72.f*crouch;p[40].rotation.x+=72.f*crouch;
    p[15].rotation.x+=-12*air;p[21].rotation.x+=-12*air;
    float head=angleDiff(w.aimYaw,w.facing)*180/Pi;
    p[8].rotation.y=std::clamp(-head,-62.f,62.f);
    p[8].rotation.x=std::clamp(w.aimPitch*180/Pi,-45.f,38.f);
    return p;
}
inline Vec aimDirection(const World& w){
    float y=angleDiff(w.aimYaw,w.facing),p=w.aimPitch;
    // Convert EDW forward +Z and right +X to authored -Z / -X.
    return {-std::sin(y)*std::cos(p),-std::sin(p),-std::cos(y)*std::cos(p)};
}
inline void aimArm(lowpoly::Matrices& m,const appearance::Appearance& a,int upper,int lower,int hand,Vec direction,float strength){
    if(strength<.001f)return;
    Vec shoulder=pivot(m,upper,a),elbow=pivot(m,lower,a);
    orient(m,upper,shoulder,blank::sub(elbow,shoulder),direction,strength);
    elbow=pivot(m,lower,a);Vec wrist=pivot(m,hand,a);
    orient(m,lower,elbow,blank::sub(wrist,elbow),blank::add(direction,{0,.055f,0}),strength);
    wrist=pivot(m,hand,a);Vec tip=blank::vector(m[hand],{0,-1,0});
    orient(m,hand,wrist,tip,direction,strength*.85f);
}
// Find a nearby microvoxel surface, not the top of a potentially hollow block.
inline float surfaceNear(const World& w,float x,float z,const voxel::Terrain* terrain=nullptr){
    if(!terrain)terrain=w.terrain.get();if(!terrain)return ground(x,z);
    float top=w.player.y+.40f,bottom=w.player.y-.75f;
    for(float y=top;y>=bottom;y-=1.f/32)if(terrain->solidAt(x,y,z)&&!terrain->solidAt(x,y+.035f,z))return y+.032f;
    return w.player.y;
}
inline void legIK(lowpoly::Matrices& m,const appearance::Appearance& a,int hip,int knee,int foot,Vec target,float weight){
    Vec h=pivot(m,hip,a),k=pivot(m,knee,a),f=pivot(m,foot,a);
    float l1=length(blank::sub(k,h)),l2=length(blank::sub(f,k));Vec dir=unit(blank::sub(target,h));
    float dist=std::clamp(length(blank::sub(target,h)),std::abs(l1-l2)+.02f,(l1+l2)*.998f);
    Vec pole={0,0,-1};pole=unit(blank::sub(pole,blank::mul(dir,dot(pole,dir))),{0,1,0});
    float along=(l1*l1+dist*dist-l2*l2)/(2*dist),bend=std::sqrt(std::max(0.f,l1*l1-along*along));
    Vec solvedK=blank::add(h,blank::add(blank::mul(dir,along),blank::mul(pole,bend)));
    Vec solvedF=blank::add(h,blank::mul(dir,dist));
    orient(m,hip,h,blank::sub(k,h),blank::sub(solvedK,h),weight);
    k=pivot(m,knee,a);f=pivot(m,foot,a);orient(m,knee,k,blank::sub(f,k),blank::sub(solvedF,k),weight);
    f=pivot(m,foot,a);orient(m,foot,f,blank::vector(m[foot],{0,1,0}),{0,1,0},weight);
}
inline lowpoly::Matrices solve(const World& w,const appearance::Appearance& a,const voxel::Terrain* terrain=nullptr){
    auto m=appearance::transforms(gait(w),a);
    if(w.grounded&&!w.flying){
        float cy=std::cos(w.facing),sy=std::sin(w.facing),weight=1.f-w.airBlend;
        for(int side=0;side<2;++side){
            int hip=side?39:36,knee=side?40:37,foot=side?41:38;
            float ph=std::fmod(w.gaitPhase+side*.5f,1.f);
            // Rearward stance and raised forward swing, with smooth endpoint transitions.
            float t=ph<.58f?ph/.58f:(ph-.58f)/.42f;
            float smooth=t*t*(3-2*t);float stride=(.19f+.12f*w.runBlend)*w.motionBlend*(1.f-.45f*w.crouchBlend);
            float z=(ph<.58f?1-2*smooth:-1+2*smooth)*stride;
            float lift=ph<.58f?0.f:std::sin(Pi*t)*(.10f+.08f*w.runBlend)*w.motionBlend*(1.f-.40f*w.crouchBlend);
            Vec rest=appearance::deform(blank::bones[foot].pivot,a);float x=-rest.x*blank::modelScale;
            float wx=w.player.x+x*cy+z*sy,wz=w.player.z-x*sy+z*cy;
            float dy=std::clamp(surfaceNear(w,wx,wz,terrain)-w.player.y,-.36f,.30f);
            Vec target{rest.x,rest.y+(dy+lift)/blank::modelScale,rest.z-z/blank::modelScale};
            legIK(m,a,hip,knee,foot,target,weight);
        }
    }
    Vec dir=aimDirection(w);aimArm(m,a,15,16,17,dir,w.leftArm);aimArm(m,a,21,22,23,dir,w.rightArm);
    return m;
}
inline bool armBone(int bone){return descendant(bone,15)||descendant(bone,21);}
}
