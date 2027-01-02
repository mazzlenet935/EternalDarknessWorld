#pragma once
#include "EASEditor.h"
#include "ZoraRig.h"
namespace edw::character {
// character(3).fbx 6100. LimbNode hierarchy and rest positions (cm).
// Keep the animation channel IDs shared with the weighted EDW meshes.
struct Joint {const char* name;int id,parent;Vec bind;};
inline constexpr Joint skeleton[]={
    {"Hips",2,0,{-0.00000f,104.22585f,1.55423f}},
    {"Spine",3,2,{-0.00000f,114.40744f,1.55423f}},
    {"Spine1",4,3,{-0.00000f,124.50413f,0.69731f}},
    {"Spine2",5,4,{-0.00000f,133.60817f,-0.64904f}},
    {"Neck",7,5,{-0.00000f,150.27761f,-3.17992f}},
    {"Head",10,7,{-0.00000f,159.89844f,-1.51187f}},
    {"HeadTop_End",42,10,{-0.00000f,177.74025f,0.88228f}},
    {"LeftEye",43,10,{3.07414f,166.40596f,7.71662f}},
    {"RightEye",44,10,{-3.06099f,166.40843f,7.71665f}},
    {"LeftShoulder",26,5,{4.57045f,144.53688f,-3.31646f}},
    {"LeftArm",15,26,{15.15241f,144.00448f,-5.56006f}},
    {"LeftForeArm",16,15,{42.99203f,143.89978f,-5.59828f}},
    {"LeftHand",17,16,{71.32573f,144.04068f,-5.35596f}},
    {"LeftHandThumb1",45,17,{73.79932f,142.43602f,-2.86681f}},
    {"LeftHandThumb2",46,45,{76.94328f,140.53206f,-0.99048f}},
    {"LeftHandThumb3",47,46,{79.63977f,138.91726f,0.53389f}},
    {"LeftHandThumb4",48,47,{81.62327f,137.74025f,1.60454f}},
    {"LeftHandIndex1",49,17,{80.44247f,143.49417f,-3.28867f}},
    {"LeftHandIndex2",50,49,{84.09125f,143.51297f,-3.26366f}},
    {"LeftHandIndex3",51,50,{87.00613f,143.52802f,-3.24226f}},
    {"LeftHandIndex4",52,51,{89.40064f,143.54049f,-3.21887f}},
    {"LeftHandMiddle1",53,17,{80.86658f,144.01225f,-5.54850f}},
    {"LeftHandMiddle2",54,53,{84.51663f,144.00385f,-5.55421f}},
    {"LeftHandMiddle3",55,54,{87.53904f,143.99701f,-5.55264f}},
    {"LeftHandMiddle4",56,55,{90.31865f,143.99073f,-5.55114f}},
    {"LeftHandRing1",57,17,{80.43770f,143.96918f,-7.41362f}},
    {"LeftHandRing2",58,57,{83.59930f,143.99224f,-7.40226f}},
    {"LeftHandRing3",59,58,{86.52046f,144.01360f,-7.38902f}},
    {"LeftHandRing4",60,59,{89.14065f,144.03267f,-7.38184f}},
    {"LeftHandPinky1",61,17,{79.41095f,143.52533f,-9.35480f}},
    {"LeftHandPinky2",62,61,{82.99250f,143.54619f,-9.35478f}},
    {"LeftHandPinky3",63,62,{85.12907f,143.55864f,-9.35469f}},
    {"LeftHandPinky4",64,63,{87.07570f,143.56997f,-9.35510f}},
    {"RightShoulder",27,5,{-4.56997f,144.53708f,-3.31649f}},
    {"RightArm",21,27,{-15.16376f,143.98447f,-5.49715f}},
    {"RightForeArm",22,21,{-43.00505f,143.95701f,-5.39703f}},
    {"RightHand",23,22,{-71.31912f,143.96104f,-5.01077f}},
    {"RightHandThumb1",65,23,{-73.74930f,142.44175f,-2.32971f}},
    {"RightHandThumb2",66,65,{-77.01721f,140.55701f,-0.35183f}},
    {"RightHandThumb3",67,66,{-79.59541f,139.07127f,1.22360f}},
    {"RightHandThumb4",68,67,{-81.54220f,137.94576f,2.36854f}},
    {"RightHandIndex1",69,23,{-80.39901f,143.49862f,-2.63573f}},
    {"RightHandIndex2",70,69,{-84.09452f,143.50740f,-2.58014f}},
    {"RightHandIndex3",71,70,{-86.98774f,143.51428f,-2.53650f}},
    {"RightHandIndex4",72,71,{-89.36800f,143.51994f,-2.50065f}},
    {"RightHandMiddle1",73,23,{-80.86255f,144.01649f,-4.88784f}},
    {"RightHandMiddle2",74,73,{-84.59992f,144.02094f,-4.82902f}},
    {"RightHandMiddle3",75,74,{-87.48305f,144.02437f,-4.78413f}},
    {"RightHandMiddle4",76,75,{-90.35373f,144.02779f,-4.73902f}},
    {"RightHandRing1",77,23,{-80.46625f,143.97342f,-6.76015f}},
    {"RightHandRing2",78,77,{-83.59258f,143.97502f,-6.72540f}},
    {"RightHandRing3",79,78,{-86.52055f,143.97651f,-6.69288f}},
    {"RightHandRing4",80,79,{-89.17809f,143.97786f,-6.66336f}},
    {"RightHandPinky1",81,23,{-79.47343f,143.52967f,-8.71892f}},
    {"RightHandPinky2",82,81,{-83.08399f,143.54150f,-8.67347f}},
    {"RightHandPinky3",83,82,{-85.20018f,143.54843f,-8.64678f}},
    {"RightHandPinky4",84,83,{-87.19311f,143.55496f,-8.62157f}},
    {"LeftUpLeg",36,2,{8.21052f,97.47746f,-0.04527f}},
    {"LeftLeg",37,36,{8.21052f,53.12190f,0.72088f}},
    {"LeftFoot",38,37,{8.21052f,8.69961f,-2.71186f}},
    {"LeftToeBase",85,38,{8.28662f,-0.00108f,7.88952f}},
    {"LeftToe_End",86,85,{8.23321f,-0.00672f,17.16173f}},
    {"RightUpLeg",39,2,{-8.20505f,97.47089f,-0.04547f}},
    {"RightLeg",40,39,{-8.20505f,53.09731f,0.69524f}},
    {"RightFoot",41,40,{-8.20505f,8.68909f,-2.65987f}},
    {"RightToeBase",87,41,{-8.27526f,-0.02856f,7.92365f}},
    {"RightToe_End",88,87,{-8.18316f,-0.01579f,17.19568f}},
};
static_assert(std::size(skeleton)==67&&eas::bones>88);
inline blank::Pose star(const appearance::Appearance& look){
    blank::Pose pose{};
    const auto& s=appearance::shapes[look.body];
    auto incline=[](Vec from,Vec to){return std::atan2(to.x-from.x,from.y-to.y)*57.29578f;};
    float upper=incline(s.shoulder,s.elbow),lower=incline(s.elbow,s.wrist);
    for(int side:{1,-1}){
        int a=side==1?15:21,l=side==1?36:39;
        pose[a].rotation.z=side*(upper-82);
        pose[a+1].rotation.z=side*(lower-upper);
        pose[a+2].rotation.z=-side*lower;
        pose[l].rotation.z=side*(incline(s.hip,s.knee)-31);
        pose[l+1].rotation.z=side*(incline(s.knee,s.ankle)-incline(s.hip,s.knee));
        pose[l+2].rotation.z=side*(31-incline(s.knee,s.ankle));
    }
    return pose;
}
inline Vec source(int id){
    for(auto& j:skeleton)if(j.id==id)return j.bind;
    return {};
}
inline void install(eas::Draft& d,const appearance::Appearance& look,bool neutral){
    auto& r=d.rig;
    r.deleted.fill(true);r.deleted[0]=false;
    for(auto& j:skeleton){
        int b=j.id;r.count=std::max(r.count,b+1);r.deleted[b]=false;
        r.aliases[b]=j.name;r.parent[b]=j.parent;
        if(b<eas::base)continue;
        int anchor=b<=44?10:b<65?17:b<85?23:b<87?38:41;
        if(b>=45&&b<85){
            int k=(b-45)%20;
            r.rest[b]=appearance::deform(zora::fingerPivot(look.body,k/4,k%4,b<65),look,anchor);
            r.bound[b]=true;continue;
        }
        Vec delta=blank::sub(j.bind,source(anchor));
        delta.z=-delta.z;
        Vec p=blank::add(appearance::bindPivot(anchor,look),blank::mul(delta,anchor==10?.34f:.20f));
        r.rest[b]=appearance::deform(p,look);r.bound[b]=true;
    }
    // Reserved slots remain available for user-created children.
    for(int b=r.count;b<eas::bones;++b)r.deleted[b]=false;
    if(neutral){
        auto pose=star(look);
        for(int b:{15,16,17,21,22,23,36,37,38,39,40,41})d.put(b,0,0,pose[b].rotation);
    }
    d.dirty=false;
}
}
