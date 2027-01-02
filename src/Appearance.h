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
inline Vec deform(Vec q,const Appearance& a,int bone=-1){
    // Shared continuous warp on absolute bind positions, applied to body, clothes, hair
    // and skeletal pivots. The neutral setting is exactly the original mesh.
    float y=q.y;float build=a.morph[Build];
    float shoulder=region(y,28.f,8.f),waist=region(y,21.f,5.f),hips=region(y,17.f,7.f),head=anatomy::ease(lowpoly::headWeight(q,a.body));
    shoulder*=1-anatomy::ease((y-lowpoly::neckBase(q,a.body)+.25f)/.65f);
    float arm=region(y,21.f,12.f)*std::clamp((std::abs(q.x)-2.7f)/2.5f,0.f,1.f),leg=std::clamp((17.f-y)/7.f,0.f,1.f);
    // Arm shafts share the shoulder translation, never the changing torso radius.
    if((bone>=15&&bone<=17)||(bone>=21&&bone<=23)){
        constexpr float attachment=1.f;
        float weight=anatomy::ease((27.8f-y)/2.5f);
        waist*=1-weight;hips*=1-weight;leg*=1-weight;
        shoulder+=(attachment-shoulder)*weight;
        arm+=(1-arm)*weight;
    }
    float xscale=1+(build-1)*(1-head*.45f)+(a.morph[Shoulders]-1)*shoulder+(a.morph[Waist]-1)*waist+(a.morph[Hips]-1)*hips+(a.morph[Head]-1)*head+(a.morph[Arms]-1)*arm+(a.morph[Legs]-1)*leg;
    float zscale=1+(build-1)*.65f+(a.morph[Waist]-1)*waist*.5f+(a.morph[Hips]-1)*hips*.6f+(a.morph[Head]-1)*head*.6f+(a.morph[Arms]-1)*arm*.5f+(a.morph[Legs]-1)*leg*.5f;
    return {q.x*xscale,(q.y+.2f)*stature(a)-.2f,q.z*zscale};
}
inline Vec bindPivot(int id,const Appearance& a){
    const auto& s=shapes[a.body];
    Vec p=blank::bones[id].pivot;
    switch(id){
        case 7:return {0,lowpoly::neckBase({},a.body),.21f};
        case 8:case 9:case 10:return {0,lowpoly::jaw({},a.body)-.20f,.19f};
        case 15:case 21:p=s.shoulder;break;
        case 16:case 22:p=s.elbow;break;
        case 17:case 23:p=s.wrist;break;
        case 36:case 39:p=s.hip;break;
        case 37:case 40:p=s.knee;break;
        case 38:case 41:p=s.ankle;break;
        case 3:case 33:p.y=s.hip.y+1.4f;return p;
        case 4:p.y=s.hip.y+(s.shoulder.y-s.hip.y)*.58f;return p;
        default:return p;
    }
    if((id>=21&&id<=23)||id>=39)p.x=-p.x;
    return p;
}
inline Vec jointCenter(int id,const Appearance& a){return deform(bindPivot(id,a),a,id);}
inline lowpoly::Matrices transforms(const blank::Pose& pose,const Appearance& appearance){
    lowpoly::Matrices matrices{};
    for(size_t i=0;i<blank::boneCount;++i){
        const auto& b=blank::bones[i];const auto& p=pose[i];Vec r=blank::add(b.rotation,p.rotation),origin=bindPivot(int(i),appearance),pivot=deform(origin,appearance,int(i));
        Vec pos=blank::sub(deform(blank::add(origin,p.position),appearance,int(i)),pivot);
        blank::Affine m{blank::rotate({p.scale.x,0,0},r),blank::rotate({0,p.scale.y,0},r),blank::rotate({0,0,p.scale.z},r),{}};
        m.t=blank::sub(blank::add(pivot,pos),blank::vector(m,pivot));
        matrices[i]=b.parent<0?m:blank::compose(matrices[size_t(b.parent)],m);
    }
    return matrices;
}
inline Vec point(const lowpoly::Matrices& matrices,int bone,Vec local,const Appearance& a){
    Vec q=blank::point(matrices[bone],deform(blank::add(blank::bones[bone].pivot,blank::mul(local,16.f)),a,bone));
    return {-q.x*blank::modelScale,(q.y+.2f)*blank::modelScale,-q.z*blank::modelScale};
}
// Both halves of a joint use the same rest-space weights, including fitted clothes.
inline Vec surfacePoint(const lowpoly::Matrices& m,int bone,Vec local,const Appearance& a){
    Vec rest=blank::add(blank::bones[bone].pivot,blank::mul(local,16.f));
    auto blend=[&](int upper,int lower,float t){
        if(t<=0)return point(m,upper,anatomy::local(upper,rest),a);
        if(t>=1)return point(m,lower,anatomy::local(lower,rest),a);
        float smooth=t*t*(3-2*t);
        t=(upper==33&&(lower==36||lower==39)) ? .68f*t+.32f*smooth:smooth;
        auto p=deform(rest,a,bone);
        // Preserve the radius of the joint instead of collapsing it under
        // linear matrix blending. Interpolate the pivot separately so authored
        // translations and custom rig adjustments remain supported.
        Vec pivot=jointCenter(lower,a);
        Vec centerA=blank::point(m[upper],pivot),centerB=blank::point(m[lower],pivot);
        Vec da=blank::vector(m[upper],blank::sub(p,pivot));
        Vec db=blank::vector(m[lower],blank::sub(p,pivot));
        Vec d=blank::mix(da,db,t);
        float la=std::sqrt(lowpoly::dot(da,da)),lb=std::sqrt(lowpoly::dot(db,db));
        float len=std::sqrt(lowpoly::dot(d,d)),wanted=la+(lb-la)*t;
        if(len>1e-5f)d=blank::mul(d,1+(std::min(1.45f,wanted/len)-1)*.34f);
        // Preserve the thickness perpendicular to a flexing hinge. Avoid
        // inflating the lengthwise component on either side of the bend.
        if(lower==37||lower==40||lower==16||lower==22||lower==38||lower==41){
            // Restore cross-sectional volume perpendicular to the hinge.
            // Limit expansion on the compressed side of a folded limb.
            Vec axis=blank::mix(m[upper].z,m[lower].z,t);
            float radius=std::sqrt(lowpoly::dot(axis,axis));
            if(radius>.08f&&radius<1.f){
                float dz=p.z-pivot.z;
                float inside=anatomy::ease(.5f+.5f*dz*(lower==37||lower==40?1.f:-1.f));
                float gain=(lower==38||lower==41)?.42f:(lower==37||lower==40?.57f-.22f*inside:.67f-.35f*inside);
                float thickness=dz*(1.f-radius)*gain;
                d=blank::add(d,blank::mul(axis,thickness/radius));
            }
        }
        Vec q=blank::add(blank::mix(centerA,centerB,t),d);
        return Vec{-q.x*blank::modelScale,(q.y+.2f)*blank::modelScale,-q.z*blank::modelScale};
    };
    // Evaluate attachment weights before morphing. The same material point
    // keeps its weights as the stature, build, hips and shoulder width change.
    const auto& s=shapes[a.body];
    float x=std::abs(rest.x),y=rest.y;
    if((bone==4||bone==7||bone==10)&&y>29.f){
        float head=lowpoly::headWeight(rest,a.body);
        if(head>=1)return point(m,10,anatomy::local(10,rest),a);
        if(x<1.64f||head>0){
            float neck=(.5f+(y-lowpoly::neckBase(rest,a.body))/.82f)*anatomy::ease((1.64f-x)/.55f);
            if(neck>=1)return blend(7,10,head);
            Vec base=blend(4,7,neck);
            if(head<=0)return base;
            return blank::mix(base,point(m,10,anatomy::local(10,rest),a),anatomy::ease(head));
        }
    }
    if(bone==4||bone==7||bone==15||bone==21){
        int arm=rest.x>=0?15:21;
        float dy=s.shoulder.y-y;
        // Let the socket share the clavicle, then lock the shaft to the
        // humerus before reaching the elbow. Keep axillary seams shared.
        float length=s.shoulder.y-s.elbow.y;
        float start=a.body==0?.29f:.19f;
        float end=a.body==0?(bone==arm?.56f:.65f):(a.body==lowpoly::age16?.55f:.39f);
        if(dy<end*length&&x>1.7f){
            float edge=lowpoly::armEdge(rest,a.body);
            float lateral=(x-1.7f-.45f*(edge-lowpoly::collars[a.body].socket))/(s.shoulder.x-(a.body==0?.86f:.35f));
            float w=std::clamp(lateral,0.f,1.f);
            float u=std::clamp((dy/length-start)/(end-start),0.f,1.f);
            float shaft=.4f*u+.6f*anatomy::ease(u);
            w+=((bone==arm?1.f:0.f)-w)*shaft;
            return blend(4,arm,w);
        }
    }
    if(bone==4||bone==33||bone==36||bone==39){
        float dy=s.hip.y-y;
        if(dy>=-1.55f&&dy<5.f){
            // The inner seam belongs to the pelvis. The two thighs swing
            // independently as soon as their surfaces separate.
            float medial=std::clamp(x/1.92f,0.f,1.f);
            medial+=(1-medial)*anatomy::ease((dy-.3f)/3.0f);
            float rear=anatomy::ease((rest.z-s.hip.z)/1.8f);
            // The anterior thigh travels with the femur earlier than the seat.
            float front=anatomy::ease((s.hip.z-rest.z)/1.45f);
            float crease=lowpoly::legLine(rest,a.body)-y;
            float weight=(dy+1.55f)/(5.55f+.65f*rear-.88f*front);
            weight+=.065f*front*anatomy::ease(crease/1.5f)*anatomy::ease((4.f-dy)/2.f);
            return blend(33,rest.x>=0?36:39,medial*std::clamp(weight,0.f,1.f));
        }
        if(dy< -1.55f)return blend(33,4,(-dy-1.55f)/(25.6f-s.hip.y-1.55f));
        if(bone==33||bone==4)return point(m,rest.x>=0?36:39,anatomy::local(rest.x>=0?36:39,rest),a);
    }
    if(bone>=36&&bone<=41){
        int thigh=bone<39?36:39;
        if(y<s.ankle.y+1.25f){
            // The instep and heel follow the foot, never drag the shin.
            float sole=anatomy::ease((std::abs(rest.z-s.ankle.z)-.48f)/1.18f);
            float foot=std::clamp((s.ankle.y+1.25f-y)/2.50f,0.f,1.f);
            return blend(thigh+1,thigh+2,foot+(1-foot)*sole*anatomy::ease(foot*2));
        }
        // A narrower transition behind the knee retains the inner crease.
        float rear=anatomy::ease((rest.z-s.knee.z)/1.15f);
        float span=3.38f-.96f*rear;
        return blend(thigh,thigh+1,.5f+(s.knee.y-y)/(2*span));
    }
    if((bone>=15&&bone<=17)||(bone>=21&&bone<=23)){
        int arm=bone<21?15:21;
        if(y<20.1f)return blend(arm+1,arm+2,(s.wrist.y+1.45f-y)/2.85f);
        float span=2.22f-.42f*anatomy::ease((s.elbow.z-rest.z)/.94f);
        return blend(arm,arm+1,.5f+(s.elbow.y-y)/(2*span));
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

