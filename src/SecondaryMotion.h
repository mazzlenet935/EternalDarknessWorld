#pragma once
#include "Appearance.h"
#include "Morphology.h"

namespace edw::secondary {
// V68 Default Girl main.animation.json: Hair_Physics and parallel0.
// Filter in seconds and degrees. Semi-implicit steps keep the response
// bounded when rendering more slowly than the simulation.
struct Spring {
    float position{},velocity{},previous{};
    float follow(float target,float hz,float damping,float response,float dt){
        constexpr float tau=6.283185307f;
        const float w=tau*hz;
        int count=std::max(1,int(std::ceil(dt*240)));
        float h=dt/count,rate=(target-previous)/dt;
        for(int i=1;i<=count;++i){
            float input=previous+rate*h*i+response*damping*rate/w;
            velocity+=(w*w*(input-position)-2*damping*w*velocity)*h;
            position+=velocity*h;
        }
        previous=target;
        return position;
    }
};
struct Frame {
    Vec torso;
    float yaw,pitch,headYaw;
    size_t body,clip;
    bool preview;
    Vec pelvis{};float stride=0;
    bool airborne=false,flying=false;float crouch=0;
};
inline Frame capture(const lowpoly::Matrices& m,const appearance::Appearance& look,Vec origin,float yaw,float floor,size_t clip,bool preview){
    auto q=appearance::point(m,4,{0,.125f,0},look);
    float c=std::cos(yaw),s=std::sin(yaw);
    auto dir=lowpoly::unit(m[10].z);
    auto hip=appearance::point(m,33,{0,-.145f,.09f},look);
    auto left=appearance::point(m,36,{0,-.27f,0},look);
    auto right=appearance::point(m,39,{0,-.27f,0},look);
    return {blank::add(origin,{c*q.x+s*q.z,q.y+floor,c*q.z-s*q.x}),yaw,
            std::asin(std::clamp(dir.y,-1.f,1.f))*57.29578f,std::atan2(dir.x,dir.z),look.body,clip,preview,
            blank::add(origin,{c*hip.x+s*hip.z,hip.y+floor,c*hip.z-s*hip.x}),left.z-right.z};
}
// Collision proxies are built once per pose in the same space as the posed hair.
// Keep the scalp fixed. Only free lengths respond to gravity and body contact.
struct HairContacts {
    struct Capsule{Vec a,axis;float inv,r;};
    std::array<Capsule,7> bounds{};
    Vec down{},back{};
    void fit(const lowpoly::Matrices& m,const appearance::Appearance& a,int volume){
        auto at=[&](int bone,Vec v=Vec{}){return appearance::point(m,bone,v,a);};
        auto put=[&](int i,Vec from,Vec to,float r){
            Vec axis=blank::sub(to,from);
            bounds[i]={from,axis,1.f/std::max(1.e-6f,lowpoly::dot(axis,axis)),r};
        };
        float build=a.morph[appearance::Build],arm=a.morph[appearance::Arms];
        down=lowpoly::unit(blank::sub(at(10,{0,-.2f,0}),at(10)));
        back=lowpoly::unit(blank::sub(at(4,{0,0,.2f}),at(4)));
        put(0,at(10,{0,.14f,-.035f}),at(10,{0,.27f,-.035f}),.133f*a.morph[appearance::Head]);
        put(1,at(4,{0,-.26f,0}),at(4,{0,.19f,0}),.134f*build);
        put(2,at(15),at(21),.091f*build);
        put(3,at(15),at(16),.078f*arm);
        put(4,at(21),at(22),.078f*arm);
        put(5,at(36),at(39),.132f*build+volume*.009f);
        put(6,at(7),at(10),.081f*build);
    }
    Vec resolve(Vec p,Vec rest)const{
        float length=std::clamp(.29f-rest.y,0.f,1.5f);
        if(length<=.02f)return p;
        float rear=std::clamp((rest.z+.10f)*4.f,0.f,1.f);
        float free=std::min(1.f,length*2.f);
        Vec gravity=blank::sub({0,-1,0},down);
        p=blank::add(p,blank::mul(gravity,length*free*(.09f+.34f*rear)));
        // Relax flared ends towards the spine, keeping their authored separation.
        p=blank::sub(p,blank::mul(back,std::max(0.f,rest.z-.18f)*.36f*free));
        for(int pass=0;pass<2;++pass)for(auto& b:bounds){
            Vec v=blank::sub(p,b.a);
            Vec d=blank::sub(v,blank::mul(b.axis,std::clamp(lowpoly::dot(v,b.axis)*b.inv,0.f,1.f)));
            // A back lock crossing the center plane must leave through the
            // back, not emerge from the front of the torso after a sharp turn.
            if(rear>.75f&&(&b==&bounds[1]||&b==&bounds[5])){
                float depth=lowpoly::dot(d,back);
                float side2=std::max(0.f,lowpoly::dot(d,d)-depth*depth);
                if(side2<b.r*b.r&&depth>-b.r){
                    float target=std::sqrt(b.r*b.r-side2);
                    if(depth<target)p=blank::add(p,blank::mul(back,target-depth));
                    continue;
                }
            }
            float sq=lowpoly::dot(d,d);
            if(sq>=b.r*b.r)continue;
            float dist=std::sqrt(sq);
            Vec normal=dist>.0001f?blank::mul(d,1.f/dist):back;
            p=blank::add(p,blank::mul(normal,(b.r-dist)*std::min(1.f,length*5.f)));
        }
        return p;
    }
};
// Centroids measured on the imported meshes in bind space. The rear
// projection crosses the pelvis / torso split at Y=20 on both adult women.
inline float seatWeight(Vec q,size_t body){
    if(body==lowpoly::age16||q.z<=0)return 0;
    float center=body==0?19.25f:body==lowpoly::age35?21.5f:20.95f;
    float u=(std::abs(q.x)-1.38f)/2.03f,v=(q.y-center)/2.35f;
    return anatomy::ease(1-u*u-v*v)*anatomy::ease((q.z-.38f)/1.25f)*anatomy::ease((q.y-lowpoly::legLine(q,body))/.65f);
}
inline bool pelvisBone(int bone){return bone==4||bone==33||bone==34||bone==35||bone==36||bone==39;}
inline Vec gluteVolume(Vec p,int bone,int size,size_t body=lowpoly::age25){
    if(!size||p.z<=0||!pelvisBone(bone))return p;
    Vec q=anatomy::rest(bone,p);
    float volume=.0095f*size*seatWeight(q,body);
    p.z+=volume;
    p.x+=volume*.17f*(std::abs(q.x)-1.38f)*(q.x<0?-1.f:1.f)*anatomy::ease(std::abs(q.x)/.8f);
    return p;
}
// Attachment deformation is evaluated in unedited bind coordinates. The caller
// applies the user's placement afterwards so scaled and reflected parts retain
// their fixed attachment points.
inline blank::Affine rotation(Vec angles){
    return {blank::rotate({1,0,0},angles),blank::rotate({0,1,0},angles),
            blank::rotate({0,0,1},angles),{}};
}
inline Vec reflection(Vec p,bool mirror){if(mirror)p.x=-p.x;return p;}
inline blank::Affine attachmentEdit(Vec angles,float scale,Vec offset,bool mirror){
    auto axis=[&](Vec v){return reflection(blank::rotate(blank::mul(reflection(v,mirror),scale),angles),mirror);};
    return {axis({1,0,0}),axis({0,1,0}),axis({0,0,1}),reflection(offset,mirror)};
}
struct Appendages {
    Spring turn,lift,side,wingTurn,wingLift;
    float tailPhase=0,wingPhase=0,activity=0,verticalSpeed=0,sideSpeed=0;
    blank::Affine tailBase{},tailTip{},wing[2]{};
    void update(float dt,float yawRate,float vy,float lateral,float speed,bool airborne,bool flying){
        constexpr float tau=6.283185307f;
        float a=std::clamp((vy-verticalSpeed)/dt,-35.f,35.f);
        float s=std::clamp((lateral-sideSpeed)/dt,-30.f,30.f);
        verticalSpeed=vy;sideSpeed=lateral;
        float target=flying?1.f:airborne?.72f:std::clamp((std::abs(vy)-1.5f)*.10f,0.f,.45f);
        activity+=(target-activity)*(1.f-std::exp(-dt*7.f));
        tailPhase=std::fmod(tailPhase+tau*dt*(.62f+.05f*std::min(speed,8.f)),tau);
        wingPhase=std::fmod(wingPhase+tau*dt*(.55f+2.3f*activity),tau);
        float t=turn.follow(std::clamp(.075f*yawRate-1.5f*lateral-.17f*s,-28.f,28.f),1.7f,.65f,0,dt);
        float h=lift.follow(std::clamp(-2.0f*vy-.55f*a,-25.f,25.f),2.2f,.58f,0,dt);
        float z=side.follow(std::clamp(.05f*yawRate-1.1f*lateral-.12f*s,-18.f,18.f),1.8f,.65f,0,dt);
        float idle=std::sin(tailPhase);
        tailBase=rotation({.36f*h,.45f*t+2.f*idle,.35f*z+1.f*idle});
        tailTip=rotation({std::clamp(h+1.6f*std::sin(tailPhase-.9f),-30.f,30.f),
                          std::clamp(t+5.f*std::sin(tailPhase-.65f),-32.f,32.f),
                          std::clamp(z+3.f*std::sin(tailPhase-.65f),-22.f,22.f)});
        float wt=wingTurn.follow(std::clamp(.045f*yawRate-1.25f*lateral,-16.f,16.f),2.6f,.75f,0,dt);
        float wh=wingLift.follow(std::clamp(-1.15f*vy-.21f*a,-15.f,15.f),2.8f,.67f,0,dt);
        float flap=std::sin(wingPhase)*(4.5f+22.f*activity);
        float sweep=std::sin(wingPhase-.7f)*(2.5f+9.f*activity);
        for(int i=0;i<2;++i){
            float sign=i?1.f:-1.f;
            wing[i]=rotation({wh,sign*sweep+.52f*wt,-sign*flap+.40f*wt});
        }
    }
    Vec deform(Vec p,int bone,size_t slot,bool mpm,bool ysm,bool alignedWing=false)const{
        const int rootBone=slot==6?33:4;
        Vec local=lowpoly::rebase(p,bone,rootBone);
        if(slot==6){
            Vec pivot{0,-.158f,ysm?.085f:.118f};
            Vec d=blank::sub(local,pivot);
            float r2=lowpoly::dot(d,d);
            // A small, motionless socket; displacement increases towards the free end.
            float w=anatomy::ease((r2-.085f*.085f)/(.38f*.38f-.085f*.085f));
            float tip=anatomy::ease((r2-.20f*.20f)/(.60f*.60f-.20f*.20f));
            Vec moved=blank::mix(blank::vector(tailBase,d),blank::vector(tailTip,d),tip);
            return blank::add(p,blank::mul(blank::sub(moved,d),w));
        }
        if(slot==7){
            int i=local.x>=0?1:0;
            Vec pivot{i?.081f:-.081f,alignedWing?.16f:mpm?.006f:.175f,alignedWing?.106f:mpm?.097f:.206f};
            Vec d=blank::sub(local,pivot);
            float r2=lowpoly::dot(d,d);
            // Keep the center seam and proximal wing roots stable, including
            // designs authored as one mesh and individually placed wings.
            float w=anatomy::ease((r2-.08f*.08f)/(.32f*.32f-.08f*.08f))*
                    anatomy::ease((std::abs(local.x)-.055f)/.13f);
            return blank::add(p,blank::mul(blank::sub(blank::vector(wing[i],d),d),w));
        }
        return p;
    }
};
struct Rig {
    Spring hipLift,hipSide,hipStep,clothX,clothY,clothZ,hipBounce,hipDrift,torsoBounce,torsoBrake;
    float support=1;
    Vec clothLag{};
    Appendages appendages;
    Vec recoil{};
    float stepLag=0;
    Spring lift,speed,turn,tilt,chestY,chestRun,chestTurn;
    std::array<Spring,3> lagX{},lagZ{};
    // Cumulative integral of segment directions, sampled once per frame.
    std::array<Vec,5> curve{};
    blank::Affine breast{};
    Frame last{};
    float time=-1,flex=0,twist=0;
    void update(Frame frame,float now){
        float dt=now-time;
        Vec delta=blank::sub(frame.torso,last.torso);
        bool changed=frame.body!=last.body||frame.clip!=last.clip||frame.preview!=last.preview;
        if(time<0||dt<0||dt>.25f||changed||lowpoly::dot(delta,delta)>2.25f){
            *this=Rig{};time=now;last=frame;return;
        }
        if(dt<.00001f)return;
        float vy=std::clamp(delta.y/dt,-30.f,30.f);
        float ground=std::min(20.f,std::hypot(delta.x,delta.z)/dt);
        float yawRate=std::remainder(frame.yaw-last.yaw,6.283185307f)*57.29578f/dt;
        float headRate=yawRate+std::remainder(frame.headYaw-last.headYaw,6.283185307f)*57.29578f/dt;
        Vec velocity=blank::mul(blank::sub(frame.pelvis,last.pelvis),1.f/dt);
        float lateral=velocity.x*std::cos(frame.yaw)-velocity.z*std::sin(frame.yaw);
        appendages.update(dt,yawRate,std::clamp(velocity.y,-20.f,20.f),lateral,ground,frame.airborne,frame.flying);
        clothLag={clothX.follow(std::clamp(-lateral*.0034f-yawRate*.00007f,-.025f,.025f),2.8f,.65f,0,dt),
                  clothY.follow(std::clamp(-vy*.0038f,-.045f,.045f),3.2f,.65f,0,dt),
                  clothZ.follow(std::clamp(ground*.0031f,-.032f,.032f),2.6f,.65f,0,dt)};
        // High-pass velocity removes sustained motion. A second damped
        // response absorbs the impulse rather than snapping at a landing.
        support=1-.62f*std::clamp(frame.crouch,0.f,1.f);
        float verticalSpeed=std::clamp(velocity.y,-8.f,8.f);
        float up=hipLift.follow(verticalSpeed,3.4f,.64f,0,dt);
        float side=std::clamp(lateral-.001f*yawRate,-5.f,5.f);
        float sway=hipSide.follow(side,3.2f,.60f,0,dt);
        float step=hipStep.follow(frame.stride,3.5f,.46f,0,dt);
        float seat=hipBounce.follow(std::clamp(up-verticalSpeed,-5.f,5.f),4.1f,.43f,0,dt);
        float drift=hipDrift.follow(side-sway,3.6f,.52f,0,dt);
        recoil=blank::mul({std::clamp(.003f*drift,-.012f,.012f),
                std::clamp(.0044f*seat,-.021f,.021f),
                std::clamp(-.0019f*seat,-.009f,.009f)},support);
        stepLag=support*std::clamp((step-frame.stride)*.035f,-.010f,.010f);
        time=now;last=frame;
        float rise=std::clamp(vy,-9.f,9.f);
        float vertical=chestY.follow(rise,2.8f,.58f,0,dt);
        float forward=std::clamp(velocity.z*std::cos(frame.yaw)+velocity.x*std::sin(frame.yaw),-8.f,8.f);
        float horizontal=chestRun.follow(forward,2.6f,.66f,0,dt);
        float bounce=torsoBounce.follow(rise-vertical,3.7f,.39f,0,dt);
        float brake=torsoBrake.follow(forward-horizontal,3.2f,.49f,0,dt);
        flex=support*std::clamp(2.15f*bounce+.85f*brake,-10.f,10.f);
        twist=support*std::clamp(chestTurn.follow(std::clamp(-.012f*yawRate+.6f*drift,-12.f,12.f),3.4f,.52f,0,dt),-5.f,5.f);
        Vec angles{flex,twist,0};
        breast.x=blank::rotate({1-.0025f*flex,0,0},angles);
        breast.y=blank::rotate({0,1+.01f*flex,0},angles);
        breast.z=blank::rotate({0,0,1-.008f*flex},angles);
        float z=turn.follow(std::clamp(.05f*headRate,-60.f,60.f),1.2f,.4f,0,dt);
        float x=lift.follow(std::clamp(-5*vy,-10.f,150.f),1.5f,.6f,0,dt)
            +speed.follow(ground,1.45f,.46f,0,dt)+.6f*std::abs(z)
            +tilt.follow(std::clamp(frame.pitch,-10.f,32.f),1,.6f,0,dt);
        for(size_t i=0;i<4;++i){
            if(i){
                x=lagX[i-1].follow(x,2,.5f,.2f,dt);
                z=lagZ[i-1].follow(z,2,.5f,.2f,dt);
            }
            // Keep the hanging chain behind the neck even on jump takeoff.
            float a=std::clamp(x*1.38f,-7.f,50.f)*.017453293f;
            float b=std::clamp(z*1.45f,-34.f,34.f)*.017453293f;
            Vec direction{std::sin(b)*std::cos(a),1-std::cos(a)*std::cos(b),std::sin(a)};
            curve[i+1]=blank::add(curve[i],blank::mul(direction,.27f));
        }
    }
    Vec hair(Vec p)const{
        if(p.y>=.31f)return p;
        float d=std::min(4.f,(.31f-p.y)/.27f);
        unsigned i=std::min(3u,unsigned(d));
        Vec shift=blank::mix(curve[i],curve[i+1],d-i);
        float w=std::min(1.f,d*.96f);
        // Fringe stays close to the face. Side locks move less than rear locks.
        float back=std::clamp((p.z+.18f)*3.4f,0.f,1.f);
        shift.z*=back;shift.x*=.35f+.65f*back;
        shift.y*=.25f+.75f*back;
        return blank::add(p,blank::mul(shift,w));
    }
    Vec glutes(Vec p,int bone,int size,float mobile=1.f,size_t body=lowpoly::age25)const{
        if(p.z<=0||!pelvisBone(bone)||body==lowpoly::age16)return p;
        auto shaped=gluteVolume(p,bone,size,body);
        auto q=anatomy::rest(bone,p);
        float w=seatWeight(q,body)*(.65f+size*.065f);
        Vec d=recoil;d.y+=stepLag*std::clamp(q.x/1.2f,-1.f,1.f);
        return blank::add(shaped,blank::mul(d,w*std::clamp(mobile,0.f,1.f)));
    }
    Vec chest(Vec p,int size,bool female,int type=0,int gap=0,float mobile=1.f,size_t body=lowpoly::age25)const{
        if(p.z>=0||(!female&&!size)||body==lowpoly::age16)return p;
        // Legacy callers pass only the sex flag. Keep the profile origin
        // and the anatomical boundary on the same base mesh.
        const size_t shape=female?(body==lowpoly::age35?lowpoly::age35:lowpoly::age25):0;
        const float center=lowpoly::chestCenter(shape).y;
        Vec sample=p;
        sample.y=(p.y-(center-25.f)/16.f)*1.45f+.043f;
        auto& profile=morphology::profiles[std::clamp(type,0,morphology::count-1)];
        float u=(morphology::chestAxis(p.x)-(.091f+profile.spread+.004f*gap))/profile.width;
        float envelope=anatomy::ease(-lowpoly::chestLine(anatomy::rest(4,p),shape)/.29f);
        float w=envelope*morphology::chestWeight(sample,type,gap);
        // Redistribute the built-in projection instead of stacking a second peak.
        float original=envelope*morphology::chestWeight(sample,0,0);
        float volume=w*(female?.010f:.006f)*size+(female?.018f:0.f)*(w-original);
        float sag=profile.drop*.0032f*size;
        if(w==0&&volume==0)return p;
        p.z-=volume;
        p.x+=volume*.24f*u*(p.x<0?-1.f:1.f)*anatomy::ease(std::abs(p.x)/.055f);
        // Same bind-space coordinates for skin, fitted clothing and catalog tops.
        // Breast pivot relative to the Base Blank UpperBody pivot, in ECC units.
        Vec pivot{0,(center-25.f)/16.f+.055f,-.105f};
        auto offset=blank::sub(p,pivot);
        auto moved=blank::vector(breast,offset);
        Vec delta=blank::sub(moved,offset);
        delta.y-=.0014f*flex;
        delta.y+=.3f*stepLag*std::clamp(p.x/.09f,-1.f,1.f);
        delta.x+=.0016f*twist;
        delta=blank::mul(delta,std::clamp(mobile,0.f,1.f)*(female?.76f+.04f*size:.25f));
        delta.y-=sag;
        return blank::add(p,blank::mul(delta,w*std::min(1.f,-p.z*14.f)));
    }
};
}
