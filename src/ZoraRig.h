#pragma once
#include "Appearance.h"
#include <string_view>
namespace edw::zora {
// Zora.fbx 6100, Objects/Model and Connections/OO. Pivots retargeted
// to EDW rest coordinates. Keep clip IDs stable in the legacy sampler.
struct Joint {std::string_view name;int parent,driver;Vec pivot;};
inline constexpr Joint joints[]={
    {"Hips",-1,33,{0.0000f,18.0000f,0.0000f}},
    {"Spine",0,3,{0.0000f,20.0000f,0.0000f}},
    {"Spine1",1,4,{0.0000f,22.8000f,0.0000f}},
    {"Spine2",2,4,{0.0000f,25.6000f,0.0000f}},
    {"Neck",3,7,{0.0000f,30.0000f,0.0000f}},
    {"Head",4,10,{0.0000f,31.5000f,0.0000f}},
    {"HeadTop_End",5,10,{0.0000f,37.5000f,0.0000f}},
    {"LeftEye",5,10,{1.0000f,34.0000f,-2.0000f}},
    {"RightEye",5,10,{-1.0000f,34.0000f,-2.0000f}},
    {"LeftShoulder",3,4,{1.4000f,28.6000f,0.0000f}},
    {"LeftArm",9,15,{3.7500f,28.5000f,0.0000f}},
    {"LeftForeArm",10,16,{3.7500f,23.0000f,0.0000f}},
    {"LeftHand",11,17,{3.7500f,18.0000f,0.0000f}},
    {"LeftHandThumb1",12,17,{3.7500f,17.0000f,-0.9500f}},
    {"LeftHandThumb2",13,17,{3.7500f,16.6333f,-0.9500f}},
    {"LeftHandThumb3",14,17,{3.7500f,16.2667f,-0.9500f}},
    {"LeftHandThumb4",15,17,{3.7500f,15.9000f,-0.9500f}},
    {"LeftHandIndex1",12,17,{3.7500f,16.3500f,-0.6300f}},
    {"LeftHandIndex2",17,17,{3.7500f,15.7967f,-0.6300f}},
    {"LeftHandIndex3",18,17,{3.7500f,15.2433f,-0.6300f}},
    {"LeftHandIndex4",19,17,{3.7500f,14.6900f,-0.6300f}},
    {"LeftHandMiddle1",12,17,{3.7500f,16.3500f,-0.1900f}},
    {"LeftHandMiddle2",21,17,{3.7500f,15.7367f,-0.1900f}},
    {"LeftHandMiddle3",22,17,{3.7500f,15.1233f,-0.1900f}},
    {"LeftHandMiddle4",23,17,{3.7500f,14.5100f,-0.1900f}},
    {"LeftHandRing1",12,17,{3.7500f,16.3500f,0.2300f}},
    {"LeftHandRing2",25,17,{3.7500f,15.7833f,0.2300f}},
    {"LeftHandRing3",26,17,{3.7500f,15.2167f,0.2300f}},
    {"LeftHandRing4",27,17,{3.7500f,14.6500f,0.2300f}},
    {"LeftHandPinky1",12,17,{3.7500f,16.3500f,0.6500f}},
    {"LeftHandPinky2",29,17,{3.7500f,15.8967f,0.6500f}},
    {"LeftHandPinky3",30,17,{3.7500f,15.4433f,0.6500f}},
    {"LeftHandPinky4",31,17,{3.7500f,14.9900f,0.6500f}},
    {"RightShoulder",3,4,{-1.4000f,28.6000f,0.0000f}},
    {"RightArm",33,21,{-3.7500f,28.5000f,0.0000f}},
    {"RightForeArm",34,22,{-3.7500f,23.0000f,0.0000f}},
    {"RightHand",35,23,{-3.7500f,18.0000f,0.0000f}},
    {"RightHandThumb1",36,23,{-3.7500f,17.0000f,-0.9500f}},
    {"RightHandThumb2",37,23,{-3.7500f,16.6333f,-0.9500f}},
    {"RightHandThumb3",38,23,{-3.7500f,16.2667f,-0.9500f}},
    {"RightHandThumb4",39,23,{-3.7500f,15.9000f,-0.9500f}},
    {"RightHandIndex1",36,23,{-3.7500f,16.3500f,-0.6300f}},
    {"RightHandIndex2",41,23,{-3.7500f,15.7967f,-0.6300f}},
    {"RightHandIndex3",42,23,{-3.7500f,15.2433f,-0.6300f}},
    {"RightHandIndex4",43,23,{-3.7500f,14.6900f,-0.6300f}},
    {"RightHandMiddle1",36,23,{-3.7500f,16.3500f,-0.1900f}},
    {"RightHandMiddle2",45,23,{-3.7500f,15.7367f,-0.1900f}},
    {"RightHandMiddle3",46,23,{-3.7500f,15.1233f,-0.1900f}},
    {"RightHandMiddle4",47,23,{-3.7500f,14.5100f,-0.1900f}},
    {"RightHandRing1",36,23,{-3.7500f,16.3500f,0.2300f}},
    {"RightHandRing2",49,23,{-3.7500f,15.7833f,0.2300f}},
    {"RightHandRing3",50,23,{-3.7500f,15.2167f,0.2300f}},
    {"RightHandRing4",51,23,{-3.7500f,14.6500f,0.2300f}},
    {"RightHandPinky1",36,23,{-3.7500f,16.3500f,0.6500f}},
    {"RightHandPinky2",53,23,{-3.7500f,15.8967f,0.6500f}},
    {"RightHandPinky3",54,23,{-3.7500f,15.4433f,0.6500f}},
    {"RightHandPinky4",55,23,{-3.7500f,14.9900f,0.6500f}},
    {"LeftUpLeg",0,36,{1.8000f,17.0000f,0.0000f}},
    {"LeftLeg",57,37,{1.8000f,10.0000f,0.0000f}},
    {"LeftFoot",58,38,{1.8000f,2.5000f,0.5000f}},
    {"LeftToeBase",59,38,{1.8000f,0.7000f,-1.9000f}},
    {"LeftToe_End",60,38,{1.8000f,0.4000f,-3.2000f}},
    {"RightUpLeg",0,39,{-1.8000f,17.0000f,0.0000f}},
    {"RightLeg",62,40,{-1.8000f,10.0000f,0.0000f}},
    {"RightFoot",63,41,{-1.8000f,2.5000f,0.5000f}},
    {"RightToeBase",64,41,{-1.8000f,0.7000f,-1.9000f}},
    {"RightToe_End",65,41,{-1.8000f,0.4000f,-3.2000f}},
};
inline constexpr size_t count=std::size(joints);
using Pose=std::array<blank::BonePose,count>;
using Palette=std::array<blank::Affine,count>;
inline int find(std::string_view name){
    if(name.starts_with("mixamorig:"))name.remove_prefix(10);
    for(int i=0;i<int(count);++i)if(joints[i].name==name)return i;
    return -1;
}
// A local animation layer over existing clips. FK includes all fingers,
// toe chains and eyes, even when the source clip drives only their parents.
// Bind-space centers measured at each web and fingertip. Mirror only X.
inline Vec fingerPivot(size_t body,int digit,int segment,bool left){
    struct Axis {float x,z,tx,ty,tz;};
    static constexpr Axis axes[4][5]={
        {{3.73f,-1.16f,3.66f,16.27f,-1.43f},{3.89f,-1.14f,3.87f,15.35f,-.92f},{4.05f,-.4f,3.87f,15.24f,-.53f},{3.84f,.14f,3.74f,15.24f,.11f},{3.58f,.59f,3.57f,15.49f,.63f}},
        {{3.51f,-.98f,3.53f,15.96f,-1.34f},{3.91f,-.53f,4.1f,14.63f,-.61f},{3.93f,-.11f,4.18f,14.38f,-.1f},{3.88f,.31f,4.17f,14.53f,.37f},{3.77f,.66f,3.91f,15.14f,.72f}},
        {{3.27f,-.96f,3.24f,15.97f,-1.3f},{3.62f,-.51f,3.76f,14.63f,-.61f},{3.67f,-.08f,3.82f,14.42f,-.11f},{3.59f,.32f,3.83f,14.53f,.36f},{3.44f,.66f,3.6f,15.14f,.71f}},
        {{3.49f,-1.15f,3.5f,16.3f,-1.44f},{3.87f,-.67f,4.07f,14.65f,-.65f},{3.89f,-.26f,4.14f,14.42f,-.13f},{3.9f,.22f,4.14f,14.56f,.34f},{3.77f,.53f,3.87f,15.21f,.66f}}
    };
    const auto& a=axes[body][digit];
    float root=digit?lowpoly::fingerLine(body,digit):17.25f;
    constexpr float along[]={0,.45f,.76f,1};
    Vec v=blank::mix({a.x,root,a.z},{a.tx,a.ty,a.tz},along[segment]);
    if(!left)v.x=-v.x;
    return v;
}
inline Palette evaluate(const lowpoly::Matrices& base,const Pose& pose,const appearance::Appearance& look,bool bindSpace=false){
    Palette delta{},out{};
    for(size_t i=0;i<count;++i){
        const auto& j=joints[i];const auto& p=pose[i];
        Vec origin=j.pivot;
        const auto& s=appearance::shapes[look.body];
        if(i<=3)origin.y=s.hip.y+(s.shoulder.y-s.hip.y)*(.22f*float(i));
        else if(i==4||i==5)origin=appearance::bindPivot(j.driver,look);
        else if(i==9||i==33)origin.y=s.shoulder.y;
        else if((i>=13&&i<=32)||(i>=37&&i<=56)){
            int first=i<33?13:37;
            int digit=(int(i)-first)/4;
            origin=fingerPivot(look.body,digit,(int(i)-first)%4,first==13);
        }
        else if((i>=10&&i<=12)||(i>=34&&i<=36)||(i>=57&&i<=59)||(i>=62&&i<=64))
            origin=appearance::bindPivot(j.driver,look);
        else if(i>=60){
            const auto& foot=joints[i<62?59:64];
            origin=blank::add(origin,blank::sub(appearance::bindPivot(foot.driver,look),foot.pivot));
        }
        Vec pivot=bindSpace?origin:appearance::deform(origin,look,j.driver);
        blank::Affine local{blank::rotate({p.scale.x,0,0},p.rotation),
            blank::rotate({0,p.scale.y,0},p.rotation),blank::rotate({0,0,p.scale.z},p.rotation),{}};
        local.t=blank::sub(blank::add(pivot,p.position),blank::vector(local,pivot));
        delta[i]=j.parent<0?local:blank::compose(delta[j.parent],local);
        out[i]=blank::compose(base[j.driver],delta[i]);
    }
    return out;
}
inline void apply(lowpoly::Matrices& m,const Palette& pose){
    for(int i:{0,1,3,4,5,10,11,12,34,35,36,57,58,59,62,63,64})
        m[joints[i].driver]=pose[i];
}
// Optional distal animation layer in bind coordinates. Shared by skin
// and fitted gloves, with continuous interpolation between phalanges.
struct Grip {
    Palette delta{};
    float left=0,right=0;
    void build(float l,float r,size_t body=0){
        left=l;right=r;
        Pose p{};
        for(int hand:{12,36}){
            float amount=hand==12?left:-right;
            for(int digit=0;digit<5;++digit){
                int first=hand+1+4*digit;
                if(!digit)p[first].rotation.x=std::abs(amount)*18.f;
                p[first].rotation.z=amount*(digit?20.f:9.f);
                p[first+1].rotation.z=amount*(digit?23.f:12.f);
                p[first+2].rotation.z=amount*(digit?13.f:7.f);
            }
        }
        appearance::Appearance look;look.body=body;
        // Grip runs before stature and morphs are applied to the mesh.
        delta=evaluate(lowpoly::Matrices{},p,look,true);
    }
    Vec bend(int bone,Vec local,size_t body=0)const{
        if((bone!=17&&bone!=23)||(bone==17?left:right)<=0)return local;
        Vec v=anatomy::rest(bone,local);
        if(v.y>17.25f)return local;
        int first=bone==17?13:37;
        auto at=[&](int start){
            int digit=(start-first)/4;
            Vec root=fingerPivot(body,digit,0,bone==17);
            Vec axis=blank::sub(fingerPivot(body,digit,3,bone==17),root);
            Vec d=blank::sub(v,root);
            float t=(d.x*axis.x+d.y*axis.y+d.z*axis.z)/(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
            int k=t<.25f?0:t<.61f?1:2;
            float weight=anatomy::ease((t-(k==0?0.f:k==1?.33f:.65f))/(k==0?.16f:.23f));
            Vec a=k?blank::point(delta[start+k-1],v):v;
            return blank::mix(a,blank::point(delta[start+k],v),weight);
        };
        int digit=lowpoly::handDigit(v,body);
        if(digit<0)return local;
        float root=digit?lowpoly::fingerLine(body,digit):17.25f;
        float influence=anatomy::ease((root-v.y)/.32f);
        return anatomy::local(bone,blank::mix(v,at(first+4*digit),influence));
    }
};
// Spread flexion between lumbar and thoracic pivots while preserving
// the net rotation of the head, arms and hand attachments.
inline void crouch(lowpoly::Matrices& m,const appearance::Appearance& a,float flex){
    if(std::abs(flex)<.001f)return;
    Pose p{};
    p[1].rotation.x=.42f*flex;
    p[2].rotation.x=.36f*flex;
    p[3].rotation.x=-.78f*flex;
    zora::apply(m,evaluate(m,p,a));
}
// Use the same flexion correction for preview, assigned actions and locomotion.
inline lowpoly::Matrices fittedPose(const blank::Pose& pose,const appearance::Appearance& look){
    // Follow each humerus independently, including forward raises. Move
    // the whole chain in thorax space so the grip remains attached.
    auto m=appearance::transforms(pose,look);
    auto up=lowpoly::unit(m[4].y);
    for(int arm:{15,21}){
        float cosine=lowpoly::dot(up,lowpoly::unit(m[arm].y));
        float lift=anatomy::ease((.64f-cosine)/1.54f);
        Vec offset=blank::mul(m[4].y,lift*(look.body==0?.68f:.92f));
        for(int i=arm;i<=25;++i){
            if(i!=arm&&blank::bones[i].parent<arm)break;
            m[i].t=blank::add(m[i].t,offset);
        }
    }
    float bend=std::max(pose[37].rotation.x,pose[40].rotation.x);
    float flex=std::clamp(pose[3].rotation.x+pose[4].rotation.x,-32.f,32.f);
    crouch(m,look,anatomy::ease((bend-52.f)/58.f)*flex);
    return m;
}
}

