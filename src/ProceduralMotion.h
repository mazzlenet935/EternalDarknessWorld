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
    p[2].position.y=-.36f*move+.24f*std::cos(phase*2)*move*(1-air)+.075f*breathe-(.45f*crouch+.12f*w.landingBlend+w.lowProfile*.50f)/blank::modelScale;
    p[4].rotation.x=(3+run*9)*move*(1-air)+24.f*crouch;
    p[4].rotation.y=4.f*stride;
    p[4].rotation.z=2.f*stride-8.f*w.localSide*move;
    p[15].rotation.x=-(24+run*17)*stride*w.localForward;p[21].rotation.x=(24+run*17)*stride*w.localForward;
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
    if(w.evading()){
        float t=w.actionProgress(),envelope=std::sin(Pi*t),b=std::min(1.f,envelope*2.5f);
        blank::Pose q=p;
        if(w.evasion==fluid::Evasion::Roll){
            // Full forward somersault about the pelvis, tucking limbs during the rotation.
            q[2].rotation.x=360.f*fluid::smooth(t);
            q[2].position.y=-.44f/blank::modelScale;
            q[4].rotation.x=32;q[36].rotation.x=q[39].rotation.x=-78;
            q[37].rotation.x=q[40].rotation.x=115;
            q[15].rotation.x=q[21].rotation.x=-65;q[16].rotation.x=q[22].rotation.x=-80;
            p=blank::blend(p,q,b);p[2].rotation.x=q[2].rotation.x;
        }else if(w.evasion==fluid::Evasion::Slide){
            q[2].position.y=-.55f/blank::modelScale;q[4].rotation.x=-24;
            q[36].rotation.x=-78;q[37].rotation.x=32;q[39].rotation.x=-54;q[40].rotation.x=92;
            q[15].rotation.x=-25;q[21].rotation.x=22;
            p=blank::blend(p,q,b);
        }else{
            q[2].position.y=-.19f/blank::modelScale;
            q[4].rotation.z=-20.f*(w.actionX*std::cos(w.facing)-w.actionZ*std::sin(w.facing));
            q[36].rotation.x=-32;q[39].rotation.x=16;q[37].rotation.x=55;q[40].rotation.x=32;
            p=blank::blend(p,q,b);
        }
    }
    p[4].rotation.y+=-18.f*w.meleeAttack.pose(.13f,.25f,.52f);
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
    if(w.grounded&&!w.flying&&!w.evading()){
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
            if(w.feet[side].ready){
                Vec pos=w.feet[side].point;
                float lx=(pos.x-w.player.x)*cy-(pos.z-w.player.z)*sy;
                float lz=(pos.x-w.player.x)*sy+(pos.z-w.player.z)*cy;
                // Maintain morph-specific stance width while tracking the world-space anchor.
                target={-lx/blank::modelScale+rest.x-(side?-1.8f:1.8f),
                    rest.y+std::clamp(pos.y-w.player.y,-.38f,.34f)/blank::modelScale,
                    rest.z-lz/blank::modelScale};
                wx=pos.x;wz=pos.z;
            }
            legIK(m,a,hip,knee,foot,target,weight);
            if(w.feet[side].ready&&w.feet[side].stance&&w.motionBlend>.10f){
                float sx=std::clamp((surfaceNear(w,wx+.07f,wz,terrain)-surfaceNear(w,wx-.07f,wz,terrain))/.14f,-.55f,.55f);
                float sz=std::clamp((surfaceNear(w,wx,wz+.09f,terrain)-surfaceNear(w,wx,wz-.09f,terrain))/.18f,-.55f,.55f);
                Vec normal{sx*cy-sz*sy,1,sx*sy+sz*cy};
                orient(m,foot,pivot(m,foot,a),blank::vector(m[foot],{0,1,0}),normal,weight*.65f);
            }
        }
    }
    Vec dir=aimDirection(w);
    if(!w.evading()){
        if(w.magicAttack.active()){
            float k=w.magicAttack.pose(.18f,.28f,.64f);
            float y=angleDiff(w.magicAttack.heading,w.facing),p=w.magicAttack.pitch;
            Vec cast{-std::sin(y)*std::cos(p),-std::sin(p)+std::max(0.f,-k)*.65f,-std::cos(y)*std::cos(p)};
            float strength=fluid::smooth(w.magicAttack.time/.10f)*(1-fluid::smooth((w.magicAttack.time-.43f)/.21f));
            aimArm(m,a,15,16,17,cast,strength);
        }else aimArm(m,a,15,16,17,dir,w.leftArm);
        if(w.meleeAttack.active()){
            float k=w.meleeAttack.pose(.13f,.25f,.52f);
            float sweep=angleDiff(w.meleeAttack.heading,w.facing)+k*1.08f;
            Vec strike{-std::sin(sweep),.18f-.40f*k,-std::cos(sweep)};
            float strength=fluid::smooth(w.meleeAttack.time/.06f)*(1-fluid::smooth((w.meleeAttack.time-.31f)/.21f));
            aimArm(m,a,21,22,23,strike,strength);
        }else aimArm(m,a,21,22,23,dir,w.rightArm);
    }
    return m;
}
inline bool armBone(int bone){return descendant(bone,15)||descendant(bone,21);}
}
