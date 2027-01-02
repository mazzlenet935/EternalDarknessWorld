#pragma once
#include "LowPolyMesh.h"
namespace edw::portrait {
enum Part {Skin,Sclera,Lash,Iris,Brow,Ear,Oral,LipSurface};
enum Shape {BrowHeight,BrowTilt,LashLength,EyeWidth,EyeHeight,IrisSize,IrisAspect,NoseWidth,NoseLength,NoseTip,
            EarWidth,EarHeight,EarPoint,LipWidth,LipHeight,Smile,JawWidth,ChinLength,ChinWidth,
            BrowGap,BrowThickness,LashGap,EyeGap,EyeTilt,NoseHeight,NoseBridge,EarGap,EarTilt,EarLift,
            MouthHeight,LipDepth,JawDepth,ChinTip,Count};
enum Dye {Brows,Lashes,Whites,Irises,Lips,LegacyEar,LowerLip,LipEdge,Dyes};
enum Family {BrowKind,LashKind,EyeKind,NoseKind,EarKind,MouthKind,PaintKind,JawKind,Families};
inline constexpr int options[]={4,4,4,4,9,4,5,4};
struct Style {
    std::array<int,Families> type{};
    bool earLines=true;
    std::array<int,Count> shape{};
    std::array<int,Dyes> color{-1,-1,-1,-1,-1,-1,-1,-1};
    int texture=0;
    int liner=-1,linerStrength=10;
    enum Paint {LidInk,EarInk,Blush,Freckles,LipAlpha,PaintCount};
    std::array<int,PaintCount> tint{0x6a2313,0x6a2313,0xe97478,0x804626,0};
    std::array<int,PaintCount> opacity{10,10,0,0,10};
    bool operator==(const Style&)const=default;
    float amount(int field)const{return shape[field]*.1f;}
};
struct Landmarks {float x,y,rx,ry,mouth,chin,scale,center;};
inline constexpr Landmarks heads[]={
    {1.04f,33.79f,.325f,.41f,32.50f,30.43f,1,0},
    {1.04f,33.79f,.325f,.41f,32.50f,30.43f,1,0},
    {1.16f,33.31f,.435f,.55f,31.88f,29.58f,1.13f,.02f},
    {.98f,33.92f,.315f,.395f,32.69f,30.75f,.95f,0}
};
inline float fall(float d,float r){
    float t=std::max(0.f,1-std::abs(d)/r);
    return t*t*(3-2*t);
}
inline Vec deform(Vec p,size_t id,int part,const Style& s,std::array<signed char,3> offset={}){
    const auto& h=heads[id];
    float x=p.x-h.center,a=std::abs(x),sign=x<0?-1.f:1.f,k=h.scale;
    float dy=(p.y-h.y)/k,dx=(a-h.x)/k;
    auto v=[&](int i){return s.amount(i);};
    auto preset=[&](int field,float b,float c,float d){
        int mode=s.type[field];return mode==1?b:mode==2?c:mode==3?d:0.f;
    };
    if(offset[0]||offset[1]||offset[2]){
        Vec cap{offset[0]*.01f,offset[1]*.01f,offset[2]*.01f};
        if(s.type[EarKind]==4)return blank::add(p,cap);
        float rim=std::clamp(std::sqrt(lowpoly::dot(cap,cap))*1.85f/k,0.f,1.f);
        float peak=std::clamp((a/k-1.92f)*1.7f,0.f,1.f)*std::clamp((dy+.48f)*1.27f,0.f,1.f);
        float reach=preset(EarKind,.76f,1.33f,-.18f)+v(EarPoint)*.43f;
        // Concentrate the extension at the outer helix, keeping the root fixed.
        if(s.type[EarKind]>=5){
            constexpr Vec tips[]={{.81f,.18f,.38f},{.51f,.91f,.18f},{1.04f,-.18f,.42f},{.33f,.48f,.07f}};
            Vec tip=tips[s.type[EarKind]-5];
            float w=k*rim*peak*peak;
            p.x+=sign*w*tip.x;
            p.y+=w*tip.y;
            p.z+=w*tip.z;
        }
        p.x+=sign*k*rim*(.29f*v(EarWidth)+.29f*v(EarGap)+reach*peak);
        p.y+=k*rim*(dy*.46f*v(EarHeight)+.24f*v(EarLift)+peak*(.65f*reach+.35f*v(EarTilt)));
        p.z+=k*rim*(.25f*v(EarTilt)-.18f*v(EarGap)+peak*reach*.26f);
        return p;
    }
    if(p.z>-.6f)return p;
    if(part==Brow){
        float arch=preset(BrowKind,-.05f,.14f,.07f)*fall(dx-.18f,.53f);
        p.x+=sign*k*(.14f*v(BrowGap)+.075f*v(EyeGap));
        p.y+=k*(.17f*v(BrowHeight)+dx*(.21f*v(BrowTilt)+preset(BrowKind,0,.03f,.19f))
                +arch+(dy-.83f)*.38f*v(BrowThickness));
        return p;
    }
    if(part==Lash){
        p.y+=k*(v(LashLength)*.55f+preset(LashKind,-.43f,.55f,.22f))*std::max(0.f,dy-.25f);
        p.x+=sign*k*(.10f*v(LashGap)+std::max(0.f,dx-.35f)*(.35f*v(LashLength)+preset(LashKind,-.22f,.11f,.53f)));
    }
    float eye=fall(dx,1.14f)*fall(dy,1.03f);
    float gap=std::clamp((a/k-.15f)*3.f,0.f,1.f)*std::clamp((2.08f-a/k)*2.8f,0.f,1.f)
            *std::clamp((1.06f-std::abs(dy))*2.f,0.f,1.f);
    p.x+=sign*k*(dx*eye*(.42f*v(EyeWidth)+preset(EyeKind,.17f,-.13f,.12f))+.145f*v(EyeGap)*gap);
    p.y+=k*eye*(dy*(.49f*v(EyeHeight)+preset(EyeKind,-.22f,.29f,-.08f))
        +dx*(v(EyeTilt)*.3f+preset(EyeKind,.06f,0,.25f)));
    float nose=fall(a/k,.54f)*fall(dy+.59f,.65f);
    p.x+=x*nose*(.8f*v(NoseWidth)+preset(NoseKind,-.33f,.39f,-.12f));
    p.y+=k*nose*(-.18f*v(NoseLength)+.14f*v(NoseHeight)+preset(NoseKind,.07f,0,-.09f));
    p.z-=k*(nose*(.28f*v(NoseTip)+preset(NoseKind,-.10f,.06f,.16f))+.13f*v(NoseBridge)*fall(a/k,.34f)*fall(dy+.25f,.56f));
    float ly=(p.y-h.mouth)/k,lip=fall(a/k,.93f)*fall(ly,.52f);
    p.x+=x*lip*(.58f*v(LipWidth)+preset(MouthKind,.22f,-.22f,.08f));
    p.y+=k*lip*(ly*(.88f*v(LipHeight)+preset(MouthKind,-.32f,.46f,.1f))+a/k*(.66f*v(Smile)+preset(MouthKind,0,0,.32f))+.11f*v(MouthHeight));
    p.z-=k*lip*.10f*v(LipDepth);
    float chin=fall((p.y-h.chin)/k,1.9f),jaw=fall(dy+1.86f,1.18f);
    float front=std::clamp((-p.z-.6f)*1.7f,0.f,1.f);
    p.x+=x*front*((.16f*v(JawWidth)+preset(JawKind,.11f,-.09f,.05f))*jaw+
                   (.31f*v(ChinWidth)+preset(JawKind,.13f,-.16f,.08f))*chin);
    p.y-=k*front*(.31f*v(ChinLength)+preset(JawKind,-.06f,.15f,-.12f))*chin;
    p.z-=k*front*(jaw*.13f*v(JawDepth)+chin*.23f*v(ChinTip));
    return p;
}
// Project moved brows along the face depth axis onto deformed forehead triangles.
struct Forehead {
    std::vector<std::array<Vec,3>> faces;
    void build(const lowpoly::Mesh& mesh,size_t id,const Style& style){
        const auto& h=heads[id];
        for(const auto& t:mesh){
            if(t.region!=1||t.feature!=Skin)continue;
            auto rest=[&](int i){return blank::add(blank::bones[t.bone].pivot,blank::mul(t.points[i],16));};
            Vec p=rest(0);
            if(p.z>-.55f||p.y<h.y-.25f*h.scale||p.y>h.y+2.2f*h.scale)continue;
            // Detached lid lines occupy a separate UV island.
            if(t.uv[0].v>1810*32&&t.uv[0].u>1260*32)continue;
            faces.push_back({deform(p,id,Skin,style),deform(rest(1),id,Skin,style),deform(rest(2),id,Skin,style)});
        }
    }
    Vec fit(Vec p,float scale)const{
        float z=0;
        for(const auto& tri:faces){
            Vec a=tri[0],b=blank::sub(tri[1],a),c=blank::sub(tri[2],a),d=blank::sub(p,a);
            float det=b.x*c.y-b.y*c.x;
            if(std::abs(det)<1e-8f)continue;
            float u=(d.x*c.y-d.y*c.x)/det,w=(b.x*d.y-b.y*d.x)/det;
            if(u>=-.0001f&&w>=-.0001f&&u+w<=1.0001f)z=std::min(z,a.z+b.z*u+c.z*w);
        }
        if(z<0)p.z=z-.024f*scale;
        return p;
    }
};
// Interpolate these coordinates only on the original eye whites. Depth testing
// and the eye aperture occlude the moving iris without a second raised shell.
inline Vec eyeUV(Vec p,size_t id,const Style& s,Vec gaze){
    auto h=heads[id];
    float size=1+.47f*s.amount(IrisSize),ratio=1+.38f*s.amount(IrisAspect);
    float x=p.x-h.center;
    return {((std::abs(x)-h.x)-(x<0?-1.f:1.f)*gaze.x*13*h.scale)/(h.rx*size*ratio),
            (p.y-h.y-gaze.y*14*h.scale)/(h.ry*size),0};
}
}
