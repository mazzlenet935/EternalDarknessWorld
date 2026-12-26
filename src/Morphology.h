#pragma once
#include "Anatomy.h"
namespace edw::morphology {
struct Profile{
    const char* name;
    float height,width,lower,upper,spread;
};
// Vertical center and radii in local ECC units. All profiles use the same peak projection.
inline constexpr Profile profiles[]={
    {"NATURAL", .066f,.145f,.151f,.188f,0},
    {"REDONDO", .073f,.137f,.151f,.151f,0},
    {"GOTA", .040f,.135f,.115f,.225f,0},
    {"ELEVADO", .101f,.134f,.154f,.130f,0},
    {"ANCHO", .063f,.178f,.135f,.171f,.006f},
    {"ESTRECHO", .069f,.108f,.140f,.170f,-.004f},
    {"BAJO", .019f,.140f,.128f,.218f,.005f},
    {"LATERAL", .059f,.127f,.147f,.176f,.020f}
};
inline constexpr int count=int(std::size(profiles));
inline float chestWeight(Vec p,int type,int gap){
    auto& f=profiles[std::clamp(type,0,count-1)];
    float u=(std::abs(p.x)-(.091f+f.spread+.004f*gap))/f.width;
    float v=(p.y-f.height)/(p.y<f.height?f.lower:f.upper);
    return anatomy::ease(1-u*u-v*v)*anatomy::ease(-p.z/.092f);
}
// Use the same bind-space field for skin, clothing and decals. No changes to
// bone lengths or vertical joint positions, even for extreme combinations.
inline Vec compose(int bone,Vec point,int muscle,int fat){
    if((!muscle&&!fat)||bone==10)return point;
    using anatomy::band;using anatomy::ease;
    Vec q=anatomy::rest(bone,point);
    float x=std::abs(q.x),sign=q.x<0?-1.f:1.f,y=q.y,z=q.z;
    float m=muscle*.1f,f=fat*.1f;
    float soft=f>0?f:.27f*f;
    float strength=m>0?m:.45f*m;
    float front=ease(-z/1.5f),rear=ease(z/1.5f);
    if(bone==4||bone==7||bone==33||bone==34||bone==35||bone==36||bone==39){
        float waist=band(y,20.7f,6.5f),belly=band(y,20.05f,6.2f);
        float upper=band(y,26.5f,5.7f),pec=band(y,26,2.55f);
        float hips=band(y,17,3.9f),neck=band(y,30,1.7f);
        float abdomen=band(x,0,3.1f);
        q.x*=1+soft*(.88f*waist+.30f*upper+.295f*hips+.17f*neck)
                +strength*(.215f*upper+.10f*band(y,24,3.8f)+.06f*hips+.14f*neck);
        q.z+=soft*(front*(-2.86f*belly-.52f*upper-.58f*hips)+rear*(1.05f*waist+.51f*upper+.80f*hips));
        q.z+=strength*(rear*(.58f*upper+.27f*hips)-front*(.72f*pec*band(x,1.55f,1.9f)+.18f*waist));
        float definition=std::max(m,0.f)*(1-ease(f));
        float segments=band(y,24,1.04f)+band(y,22.5f,1.04f)+band(y,21,1.04f);
        q.z-=definition*front*.21f*band(x,.83f,1.08f)*segments*abdomen;
        q.z+=definition*rear*.13f*band(x,1.65f,1.4f)*upper;
    }
    if(bone==33||bone==34||bone==35||(bone>=36&&bone<=41)){
        float thigh=band(y,13.9f,4.25f),calf=band(y,7,3.6f);
        float radius=thigh*(.34f*strength+.54f*soft)+calf*(.32f*strength+.27f*soft);
        q.x+=sign*radius*ease(x/2.9f)*1.65f;
        q.z+=radius*z*.93f;
    }
    if((bone>=15&&bone<=17)||(bone>=21&&bone<=23)){
        float shoulder=band(y,27.65f,2.55f),arm=band(y,25.35f,2.63f);
        float forearm=band(y,21,3.45f);
        float radius=strength*(.36f*shoulder+.38f*arm+.22f*forearm)
                    +soft*(.24f*shoulder+.36f*arm+.22f*forearm);
        float clearance=std::max(0.f,f)*(.68f+1.18f*ease((28.f-y)/8.f))
                       +std::max(0.f,m)*(.46f+.19f*band(y,25,4.4f));
        q.x+=sign*((x-3.92f)*radius+clearance*ease((29.45f-y)/2.2f));
        q.z+=z*radius;
    }
    return anatomy::local(bone,q);
}
}
