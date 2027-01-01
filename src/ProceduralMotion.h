#pragma once
#include "Identity.h"
#include "ZoraRig.h"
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
    return blank::point(m[bone],appearance::jointCenter(bone,a));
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
    p[4].rotation.y+=14.f*(w.leftAttack.extend()-w.rightAttack.extend());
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
    if(terrain->smooth){
        auto hit=World::footRay(*terrain,x,z,w.player.y);
        return hit.hit?hit.y:w.player.y;
    }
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
// Add only the support correction to the final animated ankles. The original
// clips retain their horizontal stride, timing, and toe-off on level ground.
struct ContactFilter{
    Vec start[2]{};
    World::Support support[2]{};
    float time=-1;
    float height[2]{},blend[2]{};
    Vec up[2]{{0,1,0},{0,1,0}};
};
inline void placeFeet(lowpoly::Matrices& m,const World& w,const appearance::Appearance& look,
                      const voxel::Terrain& terrain,ContactFilter& cache){
    bool active=w.grounded&&!w.flying&&!w.evading()&&w.windup<=0;
    if(!active)cache=ContactFilter{};
    float dt=w.motionTime-cache.time;
    float mix=cache.time<0||dt<0||dt>.16f?1.f:1.f-std::exp(-28.f*dt);
    cache.time=w.motionTime;
    float c=std::cos(w.facing),s=std::sin(w.facing),scale=blank::modelScale;
    Vec ankle[2]{};
    float pelvis=0;
    for(int i=0;i<2;++i){
        int bone=38+3*i;
        ankle[i]=pivot(m,bone,look);
        float x=-ankle[i].x*scale,z=-ankle[i].z*scale;
        auto hit=World::footRay(terrain,w.player.x+x*c+z*s,w.player.z-x*s+z*c,w.player.y);
        cache.start[i]={w.player.x+x*c+z*s,w.player.y+.38f,w.player.z-x*s+z*c};
        cache.support[i]=hit;
        if(!active)continue;
        float offset=hit.hit?std::clamp(hit.y-w.player.y,-.32f,.32f):0.f;
        float uneven=fluid::smooth(std::clamp((std::abs(offset)-.018f)/.055f,0.f,1.f));
        if(hit.hit)uneven=std::max(uneven,std::clamp((1-hit.up.y)*30.f,0.f,1.f));
        float phase=std::fmod(w.gaitPhase+i*.5f,1.f);
        float swing=phase<.58f?0.f:std::sin(Pi*(phase-.58f)/.42f)*w.motionBlend;
        float contact=uneven*(1-swing*swing)*(1-w.airBlend);
        cache.height[i]+=(offset-cache.height[i])*mix;
        cache.blend[i]+=(contact-cache.blend[i])*mix;
        cache.up[i]=unit(blank::add(cache.up[i],blank::mul(blank::sub(hit.up,cache.up[i]),mix)),{0,1,0});
        pelvis=std::min(pelvis,cache.height[i]*cache.blend[i]);
    }
    if(!active){cache.time=-1;return;}
    if(std::max(cache.blend[0],cache.blend[1])<.002f)return;
    pelvis=std::max(-.21f,pelvis*.94f);
    for(int j=0;j<int(blank::boneCount);++j)m[j].t.y+=pelvis/scale;
    for(int i=0;i<2;++i){
        int hip=36+i*3,foot=hip+2;
        Vec target=ankle[i];
        float stand=appearance::jointCenter(foot,look).y+cache.height[i]/scale;
        target.y+=(stand-target.y)*cache.blend[i];
        if(std::abs(pelvis)<.001f&&cache.blend[i]<.002f)continue;
        legIK(m,look,hip,hip+1,foot,target,std::max(cache.blend[i],std::clamp(-pelvis*12,0.f,1.f)));
        auto n=cache.up[i];
        Vec local{-n.x*c+n.z*s,n.y,-n.x*s-n.z*c};
        orient(m,foot,pivot(m,foot,look),blank::vector(m[foot],{0,1,0}),local,cache.blend[i]*.85f);
    }
}
inline void reachArm(lowpoly::Matrices& m,const appearance::Appearance& a,int upper,int lower,int hand,Vec target,float weight,float side){
    Vec h=pivot(m,upper,a),k=pivot(m,lower,a),f=pivot(m,hand,a);
    float l1=length(blank::sub(k,h)),l2=length(blank::sub(f,k));
    if(l1<.03f||l2<.03f)return;
    Vec dir=unit(blank::sub(target,h));
    float d=std::clamp(length(blank::sub(target,h)),std::abs(l1-l2)+.01f,(l1+l2)*.998f);
    Vec pole={side,0,-.25f};pole=unit(blank::sub(pole,blank::mul(dir,dot(pole,dir))),{0,0,-1});
    float along=(l1*l1+d*d-l2*l2)/(2*d),bend=std::sqrt(std::max(0.f,l1*l1-along*along));
    Vec elbow=blank::add(h,blank::add(blank::mul(dir,along),blank::mul(pole,bend)));
    Vec wrist=blank::add(h,blank::mul(dir,d));
    orient(m,upper,h,blank::sub(k,h),blank::sub(elbow,h),weight);
    k=pivot(m,lower,a);f=pivot(m,hand,a);orient(m,lower,k,blank::sub(f,k),blank::sub(wrist,k),weight);
    f=pivot(m,hand,a);orient(m,hand,f,blank::vector(m[hand],{0,-1,0}),blank::sub(target,f),weight*.65f);
}
inline const identity::Motion* findMotion(const identity::Catalog* bank,const std::string& name,bool combat=false){
    if(bank)for(auto& m:bank->motions)if(m.name==name&&m.allowed(combat))return &m;return nullptr;
}
// One-based IDs match the ECC bank, independent of translated labels.
struct Locomotion {int walk,run,fly,sneak,sneaking;};
inline constexpr Locomotion locomotion(bool female){
    return female?Locomotion{2,3,5,8,9}:Locomotion{13,14,16,18,19};
}
inline const identity::Motion* baseClip(const identity::Catalog* bank,int id,bool combat){
    if(!bank||id<1||size_t(id)>bank->motions.size())return nullptr;
    auto& clip=bank->motions[id-1];
    return clip.allowed(combat)?&clip:nullptr;
}
inline float crouchWeight(const World& w){
    return std::max(w.crouchBlend,w.takeoffBlend())*(1.f-w.airBlend);
}
inline float authoredWeight(const World& w){
    if(w.evasion==fluid::Evasion::Slide)return std::min(fluid::smooth(w.actionProgress()/.10f),fluid::smooth((1-w.actionProgress())/.12f));
    return w.grounded&&!w.evading()?crouchWeight(w):0.f;
}
inline lowpoly::Matrices solve(const World& w,const appearance::Appearance& a,const voxel::Terrain* terrain=nullptr,const identity::Catalog* bank=nullptr){
    auto pose=gait(w);float authored=0;
    if(w.evasion==fluid::Evasion::Slide){
        if(auto* clip=findMotion(bank,"Running Slide",w.combatMode)){authored=authoredWeight(w);pose=blank::blend(pose,clip->sample(w.actionProgress()*(clip->length-.0001f)),authored);}
    }else if(bank&&!w.evading()){
        auto ids=locomotion(lowpoly::femaleBody(a.body));
        auto sample=[&](int id,bool stride){
            auto c=baseClip(bank,id,w.combatMode);
            return c?c->sample(stride?w.gaitPhase*c->length:w.motionTime):pose;
        };
        auto clips=sample(1,false);
        float moving=w.motionBlend*(1-w.takeoffBlend());
        if(moving>.001f){
            auto cycle=sample(ids.walk,true);
            if(w.runBlend>.001f)cycle=blank::blend(cycle,sample(ids.run,true),w.runBlend);
            clips=blank::blend(clips,cycle,moving);
        }
        float crouch=crouchWeight(w);
        if(crouch>.001f){
            auto* stance=findMotion(bank,lowpoly::femaleBody(a.body)?"Default Girl sneak":"Default Boy sneak",w.combatMode);
            auto low=stance?stance->sample(0):sample(ids.sneak,false);
            if(moving>.001f)low=blank::blend(low,sample(ids.sneaking,true),moving);
            clips=blank::blend(clips,low,crouch);
        }
        float air=w.flying?1.f:w.airBlend;
        if(air>.001f)clips=blank::blend(clips,sample(ids.fly,false),air);
        // Keep head tracking, contact IK and combat on top of the authored stride.
        auto head=pose[8].rotation;
        // Keep the authored contact pose exact at the end of a crouch.
        float mix=.94f+.06f*crouch;
        pose=crouch>=1.f?clips:blank::blend(pose,clips,mix);
        pose[8].rotation.x+=head.x*mix;pose[8].rotation.y+=head.y*mix;
        authored=.70f+.30f*crouch;
    }
    auto m=zora::fittedPose(pose,a);
    if(w.grounded&&!w.flying&&!w.evading()){
        float cy=std::cos(w.facing),sy=std::sin(w.facing),weight=(1.f-w.airBlend)*(1.f-authored);
        for(int side=0;side<2;++side){
            int hip=side?39:36,knee=side?40:37,foot=side?41:38;
            float ph=std::fmod(w.gaitPhase+side*.5f,1.f);
            // Rearward stance and raised forward swing, with smooth endpoint transitions.
            float t=ph<.58f?ph/.58f:(ph-.58f)/.42f;
            float smooth=t*t*(3-2*t);float stride=(.19f+.12f*w.runBlend)*w.motionBlend*(1.f-.45f*w.crouchBlend);
            float z=(ph<.58f?1-2*smooth:-1+2*smooth)*stride;
            float lift=ph<.58f?0.f:std::sin(Pi*t)*(.10f+.08f*w.runBlend)*w.motionBlend*(1.f-.40f*w.crouchBlend);
            Vec rest=appearance::jointCenter(foot,a);float x=-rest.x*blank::modelScale;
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
            if(w.feet[side].ready&&w.feet[side].stance&&w.motionBlend>.10f&&(!w.terrain||!w.terrain->smooth)){
                float sx=std::clamp((surfaceNear(w,wx+.07f,wz,terrain)-surfaceNear(w,wx-.07f,wz,terrain))/.14f,-.55f,.55f);
                float sz=std::clamp((surfaceNear(w,wx,wz+.09f,terrain)-surfaceNear(w,wx,wz-.09f,terrain))/.18f,-.55f,.55f);
                Vec normal{sx*cy-sz*sy,1,sx*sy+sz*cy};
                orient(m,foot,pivot(m,foot,a),blank::vector(m[foot],{0,1,0}),normal,weight*.65f);
            }
        }
    }
    Vec dir=aimDirection(w);
    if(!w.evading()){
        auto hand=[&](const fluid::Attack& attack,bool left,float aim){
            int upper=left?15:21,lower=left?16:22,tip=left?17:23;float side=left?1.f:-1.f;
            if(!attack.active()){aimArm(m,a,upper,lower,tip,dir,aim);return;}
            float x=attack.extend(),weight=attack.weight();
            float y=angleDiff(attack.heading,w.facing),pitch=attack.pitch;
            Vec front{-std::sin(y)*std::cos(pitch),-std::sin(pitch),-std::cos(y)*std::cos(pitch)};
            // Both hands have mirrored wind-up, flexed elbow and forward extension.
            Vec arm=blank::mix({side*.42f,-.72f,.38f},front,x);
            Vec shoulder=pivot(m,upper,a),elbow=pivot(m,lower,a);
            orient(m,upper,shoulder,blank::sub(elbow,shoulder),arm,weight);
            elbow=pivot(m,lower,a);Vec wrist=pivot(m,tip,a);
            Vec fore=blank::mix({-side*.20f,.50f,-.85f},front,x);
            orient(m,lower,elbow,blank::sub(wrist,elbow),fore,weight);
        };
        hand(w.leftAttack,true,w.leftArm);hand(w.rightAttack,false,w.rightArm);
    }
    return m;
}
inline bool armBone(int bone){return descendant(bone,15)||descendant(bone,21);}
}
