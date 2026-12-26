#pragma once
#include "Anatomy.h"
namespace edw::morphology {
struct Profile{
    const char* name;
    float height,width,lower,upper,spread,drop;
};
// Vertical center and radii in local ECC units. All profiles use the same peak projection.
inline constexpr Profile profiles[]={
    {"NATURAL", .043f,.148f,.135f,.214f,0,1.f},
    {"REDONDO", .056f,.143f,.151f,.179f,0,.68f},
    {"GOTA", .028f,.141f,.116f,.240f,0,1.18f},
    {"ELEVADO", .084f,.139f,.154f,.155f,0,.38f},
    {"ANCHO", .042f,.178f,.142f,.202f,.006f,.94f},
    {"ESTRECHO", .046f,.119f,.145f,.203f,-.004f,.89f},
    {"BAJO", .014f,.146f,.126f,.244f,.005f,1.32f},
    {"LATERAL", .041f,.134f,.149f,.204f,.020f,.98f}
};
inline constexpr int count=int(std::size(profiles));
inline float chestAxis(float x){
    // Smooth the medial crease so the two sides share a tangent at the sternum.
    float a=std::abs(x);return a<.028f?.014f+a*a/ .056f:a;
}
inline float chestWeight(Vec p,int type,int gap){
    auto& f=profiles[std::clamp(type,0,count-1)];
    float u=(chestAxis(p.x)-(.091f+f.spread+.004f*gap))/f.width;
    float v=(p.y-f.height)/(p.y<f.height?f.lower:f.upper);
    // Broader lower pole, gradual transition to the clavicle.
    u/=1.f-.12f*std::clamp(v,-1.f,1.f);
    float t=std::max(0.f,1-u*u-v*v);
    return t*t*(2.f-t)*anatomy::ease(-p.z/.092f);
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
        float waist=band(y,21.2f,7.3f);
        float apron=band(y,19.1f,3.45f),flank=band(y,19.8f,4.65f);
        float belly=.79f*band(y,20.8f,6.85f)+.25f*apron;
        float upper=band(y,26.5f,5.7f),pec=band(y,26,2.55f);
        float hips=band(y,17,3.9f),neck=band(y,30,1.7f);
        float abdomen=band(x,0,3.1f);
        q.x*=1+soft*(.54f*waist+.27f*upper+.17f*hips+.16f*neck+.16f*flank)
                +strength*(.215f*upper+.10f*band(y,24,3.8f)+.06f*hips+.14f*neck);
        // Subcutaneous layer around the trunk, with extra lower abdominal
        // weight and softer, wider flanks as adiposity increases.
        float center=band(x,0,4.5f);
        q.x+=soft*sign*ease(x/2.1f)*(.49f*waist+.22f*upper-.29f*band(y,17.65f,1.8f));
        q.z+=soft*(front*(-belly*(1.60f+1.20f*center)-.48f*upper-.44f*hips)
                    +rear*(.84f*waist+.46f*upper+.68f*hips+.31f*flank));
        float heavy=std::max(0.f,f)*std::max(0.f,f);
        q.y-=heavy*(.59f*front*center*apron+.22f*rear*hips);
        q.z-=heavy*.32f*front*apron*center;
        q.z+=strength*(rear*(.58f*upper+.27f*hips)-front*(.72f*pec*band(x,1.55f,1.9f)+.18f*waist));
        float definition=std::max(m,0.f)*(1-ease(f));
        float segments=band(y,24,1.04f)+band(y,22.5f,1.04f)+band(y,21,1.04f);
        q.z-=definition*front*.21f*band(x,.83f,1.08f)*segments*abdomen;
        q.z+=definition*rear*.13f*band(x,1.65f,1.4f)*upper;
    }
    if(bone==33||bone==34||bone==35||(bone>=36&&bone<=41)){
        float thigh=band(y,14.55f,4.48f),calf=band(y,7,3.6f);
        float radius=thigh*(.34f*strength+.54f*soft)+calf*(.32f*strength+.27f*soft);
        q.x+=sign*radius*ease(x/2.9f)*1.48f;
        q.x-=sign*std::max(0.f,f)*thigh*.17f*band(x,.48f,1.35f)*ease(x/.52f);
        q.z+=radius*z*.93f;
    }
    if((bone>=15&&bone<=17)||(bone>=21&&bone<=23)){
        float shoulder=band(y,27.65f,2.55f),arm=band(y,25.35f,2.63f);
        float forearm=band(y,21,3.45f);
        float radius=strength*(.36f*shoulder+.38f*arm+.22f*forearm)
                    +soft*(.22f*shoulder+.29f*arm+.18f*forearm+.13f*band(y,24,5.7f));
        float clearance=std::max(0.f,f)*(.68f+1.18f*ease((28.f-y)/8.f))
                       +std::max(0.f,m)*(.46f+.19f*band(y,25,4.4f));
        q.x+=sign*((x-3.92f)*radius+clearance*ease((29.45f-y)/2.2f));
        q.z+=z*radius;
    }
    return anatomy::local(bone,q);
}
}
