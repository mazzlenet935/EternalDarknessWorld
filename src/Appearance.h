#pragma once
#include "LowPoly.h"
#include <array>
#include <random>
#include <iomanip>
namespace edw::appearance {
enum Morph : size_t {Height,Build,Shoulders,Waist,Hips,Head,Arms,Legs,EyeSize,EyeSpacing,MorphCount};
inline constexpr const char* morphLabels[]={"ALTURA","CONSTITUCION","HOMBROS","CINTURA","CADERAS","CABEZA","BRAZOS","PIERNAS","TAMANO OJOS","SEPARACION"};
inline constexpr float low[]={.86f,.78f,.75f,.75f,.75f,.83f,.8f,.8f,.7f,.78f};
inline constexpr float high[]={1.14f,1.25f,1.28f,1.26f,1.28f,1.17f,1.24f,1.24f,1.3f,1.22f};
inline constexpr Vec skinPalette[]={{1.f,1.f,1.f},{.96f,.79f,.67f},{.85f,.62f,.45f},{.72f,.48f,.32f},{.51f,.32f,.23f},{.31f,.20f,.16f},{.68f,.72f,.78f},{.59f,.47f,.68f}};
inline constexpr Vec hairPalette[]={{.16f,.12f,.21f},{.08f,.065f,.055f},{.34f,.18f,.10f},{.75f,.49f,.23f},{.9f,.86f,.77f},{.54f,.54f,.62f},{.57f,.16f,.20f},{.30f,.18f,.58f}};
inline constexpr Vec clothPalette[]={{.20f,.15f,.28f},{.10f,.12f,.15f},{.70f,.71f,.77f},{.40f,.12f,.18f},{.16f,.35f,.40f},{.29f,.37f,.18f},{.65f,.49f,.26f},{.31f,.21f,.55f}};
inline constexpr Vec eyePalette[]={{.20f,.13f,.33f},{.30f,.17f,.08f},{.11f,.39f,.55f},{.18f,.39f,.21f},{.65f,.44f,.13f},{.59f,.14f,.16f},{.65f,.72f,.83f},{.13f,.14f,.17f}};
struct Appearance {
    size_t body=0,hair=0,cloth=0,skin=0,hairColor=0,clothColor=0,eyeColor=0;
    bool eyes=false;
    std::array<float,MorphCount> morph{1,1,1,1,1,1,1,1,1,1};
};
inline float stature(const Appearance& a){
    return a.morph[Height]*(a.body==lowpoly::age16?.94f:a.body==lowpoly::age35?1.025f:1.f);
}
inline bool valid(const Appearance& a){
    if(a.body>=lowpoly::bodyCount||a.hair>lowpoly::hairCount||a.cloth>3||a.skin>7||a.hairColor>7||a.clothColor>7||a.eyeColor>7)return false;
    for(size_t i=0;i<MorphCount;++i)if(!std::isfinite(a.morph[i])||a.morph[i]<low[i]||a.morph[i]>high[i])return false;
    return true;
}
inline bool read(std::istream& f,Appearance& a){
    std::string tag;Appearance p;int eyes;
    if(!(f>>tag>>p.body>>p.hair>>p.cloth>>p.skin>>p.hairColor>>p.clothColor>>p.eyeColor>>eyes)||tag!="EDW_APPEARANCE_1"||(eyes!=0&&eyes!=1))return false;
    // Disk IDs 0..9 belong to the original catalog, including the old male ID 2.
    if(p.body>12)return false;
    if(p.body==11)p.body=lowpoly::age16;
    else if(p.body==12)p.body=lowpoly::age35;
    else p.body=(p.body==1||p.body==10||(p.body>=5&&p.body<=7))?lowpoly::age25:0;
    p.eyes=eyes==1;for(float& v:p.morph)if(!(f>>v))return false;
    if(!valid(p))return false;
    a=p;return true;
}
inline bool write(std::ostream& f,const Appearance& a){
    if(!valid(a))return false;
    f<<"EDW_APPEARANCE_1\n"<<(a.body==lowpoly::age16?11:a.body==lowpoly::age35?12:a.body)<<' '<<a.hair<<' '<<a.cloth<<' '<<a.skin<<' '<<a.hairColor<<' '<<a.clothColor<<' '<<a.eyeColor<<' '<<int(a.eyes)<<'\n'<<std::setprecision(8);
    for(float v:a.morph)f<<v<<' ';
    f<<'\n';return bool(f);
}
inline float region(float y,float center,float radius){float t=std::clamp(1.f-std::abs(y-center)/radius,0.f,1.f);return t*t*(3.f-2.f*t);}
inline Vec deform(Vec q,const Appearance& a){
    // Shared continuous warp on absolute bind positions, applied to body, clothes, hair
    // and skeletal pivots. The neutral setting is exactly the original mesh.
    float y=q.y;float build=a.morph[Build];
    float shoulder=region(y,28.f,8.f),waist=region(y,21.f,5.f),hips=region(y,17.f,7.f),head=std::clamp((y-29.f)/4.f,0.f,1.f);
    float arm=region(y,21.f,12.f)*std::clamp((std::abs(q.x)-2.7f)/2.5f,0.f,1.f),leg=std::clamp((17.f-y)/7.f,0.f,1.f);
    float xscale=1+(build-1)*(1-head*.45f)+(a.morph[Shoulders]-1)*shoulder+(a.morph[Waist]-1)*waist+(a.morph[Hips]-1)*hips+(a.morph[Head]-1)*head+(a.morph[Arms]-1)*arm+(a.morph[Legs]-1)*leg;
    float zscale=1+(build-1)*.65f+(a.morph[Waist]-1)*waist*.5f+(a.morph[Hips]-1)*hips*.6f+(a.morph[Head]-1)*head*.6f+(a.morph[Arms]-1)*arm*.5f+(a.morph[Legs]-1)*leg*.5f;
    return {q.x*xscale,(q.y+.2f)*stature(a)-.2f,q.z*zscale};
}
inline lowpoly::Matrices transforms(const blank::Pose& pose,const Appearance& appearance){
    lowpoly::Matrices matrices{};
    for(size_t i=0;i<blank::boneCount;++i){
        const auto& b=blank::bones[i];const auto& p=pose[i];Vec r=blank::add(b.rotation,p.rotation),pivot=deform(b.pivot,appearance);
        Vec pos=blank::sub(deform(blank::add(b.pivot,p.position),appearance),pivot);
        blank::Affine m{blank::rotate({p.scale.x,0,0},r),blank::rotate({0,p.scale.y,0},r),blank::rotate({0,0,p.scale.z},r),{}};
        m.t=blank::sub(blank::add(pivot,pos),blank::vector(m,pivot));
        matrices[i]=b.parent<0?m:blank::compose(matrices[size_t(b.parent)],m);
    }
    return matrices;
}
inline Vec point(const lowpoly::Matrices& matrices,int bone,Vec local,const Appearance& a){
    Vec q=blank::point(matrices[bone],deform(blank::add(blank::bones[bone].pivot,blank::mul(local,16.f)),a));
    return {-q.x*blank::modelScale,(q.y+.2f)*blank::modelScale,-q.z*blank::modelScale};
}
// Both halves of a joint use the same rest-space weights, including fitted clothes.
inline Vec surfacePoint(const lowpoly::Matrices& m,int bone,Vec local,const Appearance& a){
    Vec rest=blank::add(blank::bones[bone].pivot,blank::mul(local,16.f));
    auto blend=[&](int upper,int lower,float t){
        t=std::clamp(t,0.f,1.f);t=t*t*(3-2*t);
        auto p=deform(rest,a);
        // Preserve the radius of the joint instead of collapsing it under
        // linear matrix blending. Interpolate the pivot separately so authored
        // translations and custom rig adjustments remain supported.
        Vec pivot=deform(blank::bones[lower].pivot,a);
        Vec centerA=blank::point(m[upper],pivot),centerB=blank::point(m[lower],pivot);
        Vec da=blank::vector(m[upper],blank::sub(p,pivot));
        Vec db=blank::vector(m[lower],blank::sub(p,pivot));
        Vec d=blank::mix(da,db,t);
        float la=std::sqrt(lowpoly::dot(da,da)),lb=std::sqrt(lowpoly::dot(db,db));
        float len=std::sqrt(lowpoly::dot(d,d)),wanted=la+(lb-la)*t;
        if(len>1e-5f)d=blank::mul(d,std::min(1.65f,wanted/len));
        Vec q=blank::add(blank::mix(centerA,centerB,t),d);
        return Vec{-q.x*blank::modelScale,(q.y+.2f)*blank::modelScale,-q.z*blank::modelScale};
    };
    // Shared continuous weights across both sides of each articulation.
    // Use actual authored pivots rather than unrelated hard-coded centers.
    auto joint=[&](int parent,int child,float above,float below){
        float y=blank::bones[child].pivot.y;
        return blend(parent,child,(y+above-rest.y)/(above+below));
    };
    // The imported deltoid is continuous with the upper chest. Rotate
    // its outer cap with the arm even above the stock shoulder pivot.
    if((bone==4||bone==15||bone==21)&&rest.y>25.5f){
        int arm=rest.x>0?15:21;
        float cap=(std::abs(rest.x)-2.65f)/2.45f;
        if(bone==4)cap*=anatomy::ease((rest.y-27.f)/2.f);
        if(bone==arm)cap=std::max(cap,(29.3f-rest.y)/3.8f);
        if(cap>0)return blend(4,arm,cap);
    }
    // Both sides of the groin ring must share the same inner-thigh falloff.
    if((bone==33||bone==36||bone==39)&&rest.y<19.f&&rest.y>14.f){
        int thigh=bone==33?(rest.x>=0?36:39):bone;
        float side=anatomy::ease((std::abs(rest.x)-.18f)/1.52f);
        side+= (1-side)*anatomy::ease((15.6f-rest.y)/1.6f);
        // Keep the seat with the pelvis when the thigh swings forward.
        float rear=anatomy::ease(rest.z/1.2f);
        float amount=(19.f-rest.y)/5.f;
        amount-=rear*.28f*anatomy::band(rest.y,16.9f,2.1f);
        return blend(33,thigh,side*std::clamp(amount,0.f,1.f));
    }
    if((bone==7||bone==10)&&rest.y>=30.4f&&rest.y<32.4f)return blend(7,10,(rest.y-30.4f)/2.f);
    if((bone==4||bone==7)&&rest.y>29.f)return blend(4,7,(rest.y-29.f)/1.4f);
    if(bone>=36&&bone<=41){
        int thigh=bone<39?36:39;

        if(bone!=thigh+2&&std::abs(rest.y-10.f)<3.f)return joint(thigh,thigh+1,3.f,3.f);
        if(bone!=thigh&&rest.y<4.f)return joint(thigh+1,thigh+2,1.5f,2.f);
    }
    if((bone==4||bone==33)&&rest.y>=19&&rest.y<24)return blend(4,33,(24-rest.y)/5);
    if((bone>=15&&bone<=17)||(bone>=21&&bone<=23)){
        int arm=bone<21?15:21;
        if(bone==arm&&rest.y>25.5f){
            float outer=anatomy::ease((std::abs(rest.x)-3.25f)/1.5f);
            float socketWeight=anatomy::ease((3.85f-std::abs(rest.x))/1.15f)*anatomy::ease((rest.y-25.5f)/1.1f);
            return blend(4,arm,(29.4f-rest.y+outer*1.38f)/3.9f-.32f*socketWeight);
        }
        if(bone!=arm+2&&std::abs(rest.y-23.f)<2.5f)return joint(arm,arm+1,2.5f,2.5f);
        if(bone!=arm&&rest.y<19.1f)return joint(arm+1,arm+2,1.1f,1.5f);
    }
    return point(m,bone,local,a);
}
// Transport the smooth bind normal through the same nonlinear surface
// deformation as the vertex, using two local tangent derivatives.
inline Vec surfaceNormal(const lowpoly::Matrices& m,int bone,Vec local,Vec normal,const Appearance& a,Vec center){
    Vec n=lowpoly::unit(normal);
    Vec axis=std::abs(n.y)<.9f?Vec{0,1,0}:Vec{1,0,0};
    Vec u=lowpoly::unit(lowpoly::cross(axis,n));
    Vec v=lowpoly::cross(n,u);
    constexpr float eps=.001f;
    Vec du=blank::sub(surfacePoint(m,bone,blank::add(local,blank::mul(u,eps)),a),center);
    Vec dv=blank::sub(surfacePoint(m,bone,blank::add(local,blank::mul(v,eps)),a),center);
    Vec cross=lowpoly::cross(du,dv);
    float length=std::sqrt(lowpoly::dot(cross,cross));
    if(length<1e-10f)return lowpoly::normal(m,bone,normal);
    return blank::mul(cross,1.f/length);
}
inline float footHeight(const lowpoly::Mesh& mesh,const lowpoly::Matrices& matrices,const Appearance& a){
    float y=100;for(auto& t:mesh)if(t.bone==38||t.bone==41)for(auto p:t.points)y=std::min(y,point(matrices,t.bone,p,a).y);return y<99?y:0;
}
template<class RNG> void randomize(Appearance& a,RNG& rng){
    auto index=[&](int max){return size_t(std::uniform_int_distribution<int>(0,max)(rng));};
    a.body=index(1);a.hair=index(8);a.cloth=1+index(2);a.skin=1+index(6);a.hairColor=index(7);a.clothColor=index(7);a.eyeColor=index(7);a.eyes=true;
    for(size_t i=0;i<MorphCount;++i)a.morph[i]=std::uniform_real_distribution<float>(1+(low[i]-1)*.6f,1+(high[i]-1)*.6f)(rng);
}
}
