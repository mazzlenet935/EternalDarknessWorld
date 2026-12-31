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
    {"JADE",Gem,{.17f,.52f,.38f},2.2f,0,0,.24f,.40f,1},
    {"PIEL DE TIGRE",Cloth,{.87f,.49f,.21f},1.2f,.47f,.45f,.89f,.04f,.88f},
    {"PIEL DE LEOPARDO",Cloth,{.75f,.52f,.28f},1.1f,.52f,.49f,.86f,.05f,.85f},
    {"LATEX",Cloth,{.15f,.13f,.18f},.72f,.81f,.28f,.06f,.93f,.84f},
    {"BROCADO",Cloth,{.55f,.18f,.29f},.92f,.48f,.55f,.36f,.32f,.76f},
    {"SATEN",Cloth,{.67f,.34f,.58f},.4f,.9f,.92f,.18f,.47f,.57f},
    {"TERCIOPELO",Cloth,{.43f,.13f,.25f},.96f,.61f,.52f,.82f,.09f,.83f},
    {"GASA",Cloth,{.86f,.82f,.89f},.18f,.98f,1.f,.69f,.07f,.42f},
    {"CANAMO",Cloth,{.62f,.5f,.32f},.84f,.54f,.58f,.91f,.02f,.85f},
    {"ACOLCHADO",Cloth,{.31f,.42f,.55f},1.23f,.37f,.41f,.7f,.06f,.93f},
    {"COTA DE MALLA",Cloth,{.55f,.58f,.6f},2.9f,.32f,.09f,.34f,.43f,.95f},
    {"HIERRO",Plate,{.38f,.36f,.35f},4.1f,0,0,.63f,.23f,1},
    {"ACERO PULIDO",Plate,{.65f,.69f,.74f},3.95f,0,0,.1f,.81f,1},
    {"BRONCE",Plate,{.63f,.42f,.21f},4.35f,0,0,.38f,.44f,1},
    {"COBRE",Plate,{.77f,.39f,.23f},4.5f,0,0,.26f,.54f,1},
    {"ACERO DAMASCO",Plate,{.46f,.5f,.55f},4,0,0,.23f,.63f,1},
    {"ESCAMAS",Cloth,{.31f,.43f,.44f},2.45f,.21f,.12f,.37f,.36f,.97f},
    {"TIERRA",Block,{0.4540f,0.3132f,0.1965f},2.f,0,0,0.9152f,0.0475f,.85f},
    {"ROCA",Block,{0.3938f,0.3891f,0.3784f},2.f,0,0,0.8529f,0.0824f,.85f},
    {"MUSGO",Block,{0.2392f,0.3137f,0.0282f},2.f,0,0,0.8856f,0.0641f,.85f},
    {"CESPED",Block,{0.3283f,0.5212f,0.2023f},2.f,0,0,0.8536f,0.0820f,.85f},
    {"ARENA",Block,{0.8672f,0.7254f,0.4796f},2.f,0,0,0.8507f,0.0836f,.85f},
    {"ARCILLA",Block,{0.6909f,0.3787f,0.2499f},2.f,0,0,0.7195f,0.1571f,.85f},
    {"BARRO",Block,{0.3256f,0.2184f,0.1588f},2.f,0,0,0.2586f,0.4152f,.85f},
    {"GRAVA",Block,{0.4340f,0.3861f,0.3301f},2.f,0,0,0.8084f,0.1073f,.85f},
    {"NIEVE",Block,{0.8908f,0.9300f,0.9495f},2.f,0,0,0.6789f,0.1798f,.85f},
    {"CENIZA",Block,{0.4223f,0.3980f,0.4061f},2.f,0,0,0.9566f,0.0243f,.85f},
    {"OBSIDIANA",Block,{0.1866f,0.1594f,0.2217f},2.f,0,0,0.1295f,0.4875f,.85f},
    {"MARMOL",Block,{0.8676f,0.8421f,0.8149f},2.f,0,0,0.2733f,0.4069f,.85f},
    {"GRANITO",Block,{0.6181f,0.5750f,0.5435f},2.f,0,0,0.6101f,0.2183f,.85f},
    {"CALIZA",Block,{0.7908f,0.7282f,0.6027f},2.f,0,0,0.8186f,0.1016f,.85f},
    {"ARENISCA",Block,{0.7851f,0.5854f,0.3779f},2.f,0,0,0.7978f,0.1132f,.85f},
    {"CORTEZA",Block,{0.3664f,0.2490f,0.1740f},2.f,0,0,0.9087f,0.0511f,.85f},
    {"BAMBU",Block,{0.6320f,0.6281f,0.3336f},2.f,0,0,0.4313f,0.3185f,.85f},
    {"LADRILLO",Block,{0.7076f,0.3855f,0.2706f},2.f,0,0,0.8398f,0.0897f,.85f},
    {"CEMENTO",Block,{0.5956f,0.5917f,0.5637f},2.f,0,0,0.8800f,0.0672f,.85f},
    {"ADOQUIN",Block,{0.3980f,0.3838f,0.3627f},2.f,0,0,0.8035f,0.1101f,.85f},
    {"PAJA",Block,{0.7861f,0.6297f,0.3258f},2.f,0,0,0.9119f,0.0494f,.85f},
    {"YESO",Block,{0.8792f,0.8484f,0.7941f},2.f,0,0,0.8923f,0.0603f,.85f},
    {"CERAMICA",Block,{0.2589f,0.5399f,0.5674f},2.f,0,0,0.1932f,0.4518f,.85f},
    {"PAPEL",Cloth,{0.8951f,0.8263f,0.6718f},.7f,.73f,.8f,0.8830f,0.0655f,.85f},
    {"CUERDA",Block,{0.6495f,0.4947f,0.2927f},2.f,0,0,0.8810f,0.0666f,.85f},
    {"CARBON",Block,{0.1789f,0.1752f,0.1826f},2.f,0,0,0.7254f,0.1538f,.85f},
    {"TITANIO",Plate,{0.5566f,0.5726f,0.6401f},2.f,0,0,0.3087f,0.3871f,.85f},
    {"METAL OXIDADO",Plate,{0.5184f,0.3408f,0.2585f},2.f,0,0,0.6331f,0.2055f,.85f},
    {"CRISTAL",Gem,{0.9804f,0.9882f,1.0000f},2.f,0,0,0.0381f,0.5387f,.85f},
    {"PLUMAS",Cloth,{0.3086f,0.4762f,0.5007f},.7f,.73f,.8f,0.4927f,0.2841f,.85f},
    {"PIEL",Cloth,{0.7540f,0.5393f,0.4171f},.7f,.73f,.8f,0.5343f,0.2608f,.85f},
    {"HUESO",Block,{0.8479f,0.7838f,0.6389f},2.f,0,0,0.6300f,0.2072f,.85f},
    {"AGUA",Block,{0.8426f,0.9466f,0.9810f},2.f,0,0,0.0964f,0.5060f,.85f},
    {"HIELO",Gem,{0.5325f,0.7542f,0.8706f},2.f,0,0,0.3930f,0.3399f,.85f},
    {"MAGMA",Block,{0.3103f,0.1778f,0.0664f},2.f,0,0,0.7626f,0.1329f,.85f},
    {"SLIME",Block,{0.4862f,0.8227f,0.1592f},2.f,0,0,0.1776f,0.4605f,.85f},
    {"SANGRE",Block,{0.5049f,0.0491f,0.0745f},2.f,0,0,0.2037f,0.4459f,.85f},
    {"ACEITE",Block,{0.2390f,0.1830f,0.1935f},2.f,0,0,0.1372f,0.4832f,.85f},
    {"ACIDO",Block,{0.5887f,0.8208f,0.0761f},2.f,0,0,0.2248f,0.4341f,.85f},
    {"VENENO",Block,{0.4779f,0.1401f,0.6919f},2.f,0,0,0.3268f,0.3770f,.85f},
    {"MERCURIO",Block,{0.7428f,0.7696f,0.8117f},2.f,0,0,0.0804f,0.5150f,.85f},
    {"ENERGIA ESPIRITUAL",Block,{0.1372f,0.5897f,0.6515f},2.f,0,0,0.2071f,0.4440f,.85f},
    {"CRISTAL ESPIRITUAL",Gem,{0.3858f,0.2294f,0.6753f},2.f,0,0,0.1260f,0.4894f,.85f},
    {"METAL CELESTIAL",Plate,{0.5056f,0.4542f,0.6326f},2.f,0,0,0.2233f,0.4350f,.85f},
    {"PIEDRA LUNAR",Gem,{0.2760f,0.3385f,0.3980f},2.f,0,0,0.4482f,0.3090f,.85f},
    {"MATERIA OSCURA",Block,{0.1490f,0.0573f,0.2275f},2.f,0,0,0.1727f,0.4633f,.85f},
    {"ECTOPLASMA",Block,{0.1477f,0.6683f,0.5621f},2.f,0,0,0.2384f,0.4265f,.85f},
    {"SOMBRA",Block,{0.1036f,0.0923f,0.1696f},2.f,0,0,0.7349f,0.1485f,.85f},
    {"LUZ DIVINA",Block,{0.8675f,0.7379f,0.4332f},2.f,0,0,0.2169f,0.4386f,.85f},
    {"MATE",Block,{0.1550f,0.1650f,0.1800f},2.f,0,0,0.8899f,0.0616f,.85f}
};
inline constexpr int count=int(std::size(profiles));
inline constexpr int surfaceIndex[]={-1,41,44,27,43,43,-1,39,42,40,30,37,31,15,46,38,-1,-1,-1,-1,-1,45,-1,-1,-1,-1,28,29,33,32,-1,50,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,34,35,36,47,48,49,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68};
static_assert(std::size(surfaceIndex)==count && count<200);
inline constexpr const Profile& get(int id){return profiles[id>=0&&id<count?id:0];}
inline float flutter(const Profile& p){return p.flexibility*p.wind/(.55f+.45f*p.mass);}
inline const char* shapeName(Shape s){switch(s){case Cloth:return "TELA / FLEXIBLE";case Plate:return "PLACA / RIGIDO";case Gem:return "GEMA / RIGIDO";default:return "SOLIDO / RIGIDO";}}
// Bind-space collision envelope after body morphs. The skirt is not
// skinned to individual glute/thigh volume: its lower radius never contracts.
struct DrapeProfile {
    Vec waist{3.0f,2.0f,2.0f},hip{4.0f,2.9f,3.0f}; // width, front, rear
    float height=1.f,beltRear=0.f;
    static constexpr int sectors=32;
    std::array<float,sectors> waistArc{},hipArc{};
    bool directional=false;
    float radial(float angle,float y)const{
        float drop=std::max(0.f,19.65f-(y+.2f)/height+.2f);
        if(!directional){auto r=radius(y);float x=std::sin(angle),z=std::cos(angle),rz=z>=0?r.z:r.y;return 1.f/std::hypot(x/r.x,z/rz);}
        float index=(angle/6.2831853f+.5f)*sectors;index-=std::floor(index/sectors)*sectors;
        int i=int(index),j=(i+1)%sectors;float t=index-i;
        float w=waistArc[i]+(waistArc[j]-waistArc[i])*t,h=hipArc[i]+(hipArc[j]-hipArc[i])*t;
        return w+(h-w)*std::min(1.f,drop/2.4f)+.055f*std::min(13.f,drop);
    }
    Vec radius(float y)const{
        float drop=std::max(0.f,19.65f-(y+.2f)/height+.2f);
        float t=std::min(1.f,drop/3.4f),flare=std::min(drop,13.f);
        Vec r=blank::mix(waist,hip,t);
        return blank::add(r,{.12f*flare,.075f*flare,.075f*flare});
    }
    Vec skirt(Vec p)const{
        float y=(p.y+.2f)/height-.2f;
        if(y>=19.65f)return p;
        float minRadius=radial(std::atan2(p.x,p.z),p.y);
        float e=std::hypot(p.x,p.z)/std::max(.1f,minRadius);
        if(e<1.f&&e>1.e-5f){float w=std::clamp((19.65f-y)/.75f,0.f,1.f);w=w*w*(3.f-2.f*w);float expand=1.f+(1.f/e-1.f)*w;p.x*=expand;p.z*=expand;}
        return p;
    }
    float rearWall(Vec p,bool skirtPresent)const{
        float y=(p.y+.2f)/height-.2f;
        Vec r=radius(p.y);
        if(!skirtPresent){
            // For bare hips stop expanding below the gluteal region.
            float fade=std::clamp((y-11.5f)/4.f,0.f,1.f);
            r=blank::mix(waist,hip,fade);
        }
        float side=std::abs(p.x)/(r.x+.20f);
        float wall=side<1.f?(r.z+.18f)*std::sqrt(std::max(0.f,1.f-side*side)):0.f;
        if(directional){
            // Curved cross-section, not a full-width tunnel. Iterate the
            // angle of the rear point to find the local radial envelope.
            auto row=skirtPresent?p.y:std::max(p.y,(16.4f+.2f)*height-.2f);
            float a=std::atan2(p.x,std::max(.1f,wall));
            for(int i=0;i<3;++i){float rad=radial(a,row)+.18f;wall=std::sqrt(std::max(0.f,rad*rad-p.x*p.x));a=std::atan2(p.x,std::max(.01f,wall));}
        }
        // Include the measured belt/jewel envelope, with soft vertical edges.
        float beltWeight=std::clamp(1.f-std::max(0.f,std::abs(y-20.05f)-.65f)/1.2f,0.f,1.f);
        beltWeight=beltWeight*beltWeight*(3.f-2.f*beltWeight);
        float beltSide=std::abs(p.x)/std::max(.1f,waist.x+.25f);
        float bowl=beltRear*std::sqrt(std::max(0.f,1.f-beltSide*beltSide));
        wall=std::max(wall,bowl*beltWeight+wall*(1-beltWeight));
        return wall;
    }
};
// Invert the actual animated pelvis basis, including custom rig scale.
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct DrapeFrame{
    Vec origin,x,y,z,ix{},iy{},iz{};
    DrapeFrame(Vec p,Vec a,Vec b,Vec c):origin(p),x(a),y(b),z(c){
        auto yz=cross(y,z),zx=cross(z,x),xy=cross(x,y);float det=dot(x,yz);
        if(std::abs(det)>1.e-9f){ix=blank::mul(yz,1.f/det);iy=blank::mul(zx,1.f/det);iz=blank::mul(xy,1.f/det);}
    }
    Vec toLocal(Vec p)const{
        auto d=blank::sub(p,origin);
        return {dot(d,ix),dot(d,iy),dot(d,iz)};
    }
    Vec toWorld(Vec p)const{return blank::add(origin,blank::add(blank::mul(x,p.x),blank::add(blank::mul(y,p.y),blank::mul(z,p.z))));}
};
// Smoothly integrate the hanging length instead of translating each row by
// an unrelated sinusoid. All columns use the same continuous field.
inline Vec capePoint(Vec q,Vec wind,Vec lag,float clock,const Profile& p,bool closeDrape=false,float fall=0){
    float pin=closeDrape?28.35f:29.15f;
    float length=closeDrape?23.7f:24.5f;
    float t=std::clamp((pin-q.y)/length,0.f,1.f);
    if(t<=0||p.flexibility<=0)return q;
    float response=std::clamp(flutter(p),0.f,1.4f);
    float ax=std::clamp(wind.x*.11f+lag.x*23.f,-.55f,.55f)*response;
    float az=std::clamp((closeDrape?0.f:.12f)+wind.z*.13f+lag.z*29.f+std::max(0.f,lag.y)*19.f,-.42f,.65f)*response;
    float lift=std::clamp(fall,0.f,1.f)*std::min(2.15f,2.45f*std::sqrt(response));
    float x=0,y=0,z=0;constexpr int steps=8;
    for(int i=0;i<steps;++i){
        float s=t*(i+.5f)/steps;
        float wave=std::sin(clock*(2.3f-.9f*p.damping)-s*6.f+q.x*.19f);
        float a=(ax*s+.085f*response*wave*s*s);
        float b=(az*s+.13f*response*std::cos(clock*1.65f-s*5.f+q.x*.23f)*s*s);
        if(closeDrape)b*=.85f;
        b+=lift*std::sqrt(s);
        x+=std::sin(a);z+=std::sin(b)*std::cos(a);y+=1-std::cos(a)*std::cos(b);
    }
    float ds=length*t/steps;
    return {q.x+x*ds,q.y+y*ds+lag.y*16.f*response*t*t,q.z+z*ds};
}
}
