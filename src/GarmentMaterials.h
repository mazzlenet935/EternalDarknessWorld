#pragma once
#include "BaseBlank.h"
#include <array>
#include <algorithm>
#include <cmath>
namespace edw::materials {
enum Shape { Cloth, Plate, Gem, Block };
struct Profile {
    const char* name; Shape shape; Vec color;
    float mass, flexibility, wind, roughness, shine, damping;
};
// Relative game-simulation coefficients, not laboratory material constants.
// IDs are append-only: existing EDW_MODEL_8 selections retain their meaning.
inline constexpr Profile profiles[]={
    {"ORIGINAL",Cloth,{.45f,.45f,.45f},1,.55f,.65f,.65f,.06f,.75f},
    {"SEDA",Cloth,{.65f,.16f,.28f},.32f,.95f,1,.27f,.28f,.48f},
    {"GAMUZA",Cloth,{.48f,.29f,.16f},.75f,.57f,.63f,.90f,.015f,.85f},
    {"METAL",Plate,{.53f,.57f,.63f},3.8f,0,0,.22f,.55f,1},
    {"CUERO NEGRO",Cloth,{.12f,.13f,.15f},1.25f,.28f,.30f,.49f,.13f,.88f},
    {"CUERO CAFE",Cloth,{.40f,.24f,.13f},1.25f,.28f,.30f,.53f,.12f,.88f},
    {"POLIESTER",Cloth,{.20f,.40f,.55f},.48f,.76f,.88f,.40f,.10f,.61f},
    {"ALGODON",Cloth,{.79f,.73f,.61f},.65f,.72f,.77f,.77f,.035f,.78f},
    {"LANA",Cloth,{.46f,.42f,.51f},1.05f,.57f,.59f,.91f,.018f,.83f},
    {"LINO",Cloth,{.72f,.65f,.43f},.57f,.70f,.83f,.72f,.04f,.75f},
    {"ORO",Plate,{.78f,.59f,.26f},5.2f,0,0,.16f,.66f,1},
    {"DIAMANTE ROSA",Gem,{.92f,.20f,.48f},2.4f,0,0,.09f,.85f,1},
    {"PLATA",Plate,{.70f,.75f,.80f},4.3f,0,0,.17f,.60f,1},
    {"MADERA",Block,{.48f,.29f,.13f},1.6f,0,0,.76f,.04f,1},
    {"PELAJE",Cloth,{.65f,.36f,.19f},.85f,.65f,.64f,.96f,.01f,.90f},
    {"JADE",Gem,{.17f,.52f,.38f},2.2f,0,0,.24f,.40f,1}
};
inline constexpr int count=int(std::size(profiles));
inline constexpr const Profile& get(int id){return profiles[id>=0&&id<count?id:0];}
inline float flutter(const Profile& p){return p.flexibility*p.wind/(.55f+.45f*p.mass);}
inline const char* shapeName(Shape s){switch(s){case Cloth:return "TELA / FLEXIBLE";case Plate:return "PLACA / RIGIDO";case Gem:return "GEMA / RIGIDO";default:return "SOLIDO / RIGIDO";}}
// Smoothly integrate the hanging length instead of translating each row by
// an unrelated sinusoid. All columns use the same continuous field.
inline Vec capePoint(Vec q,Vec wind,Vec lag,float clock,const Profile& p,bool closeDrape=false){
    float pin=closeDrape?28.35f:29.15f;
    float length=closeDrape?23.7f:24.5f;
    float t=std::clamp((pin-q.y)/length,0.f,1.f);
    if(t<=0||p.flexibility<=0)return q;
    float response=std::clamp(flutter(p),0.f,1.4f);
    float ax=std::clamp(wind.x*.11f+lag.x*11.f,-.55f,.55f)*response;
    float az=std::clamp((closeDrape?0.f:.12f)+wind.z*.13f+lag.z*14.f,-.42f,.65f)*response;
    float x=0,y=0,z=0;constexpr int steps=12;
    for(int i=0;i<steps;++i){
        float s=t*(i+.5f)/steps;
        float wave=std::sin(clock*(2.3f-.9f*p.damping)-s*6.f+q.x*.19f);
        float a=(ax*s+.085f*response*wave*s*s);
        float b=(az*s+.13f*response*std::cos(clock*1.65f-s*5.f+q.x*.23f)*s*s);
        if(closeDrape)b*=.55f;
        x+=std::sin(a);z+=std::sin(b)*std::cos(a);y+=1-std::cos(a)*std::cos(b);
    }
    float ds=length*t/steps;
    return {q.x+x*ds,q.y+y*ds,q.z+z*ds};
}
}
