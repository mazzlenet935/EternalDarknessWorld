#pragma once
#include "CreatorUI.h"
namespace edw::gizmo {
enum Tool{Move,Rotate,Scale,Select};
inline bool transforms(Tool tool){return tool!=Select;}
inline bool clickGesture(int x,int y,int sx,int sy){return std::abs(x-sx)<=4&&std::abs(y-sy)<=4;}
constexpr size_t none=size_t(-1);
struct Range{size_t first,last,id;std::array<Vec,3> axes;};
struct Handle{float x,y,dx,dy;int axis;float units;size_t owner=none;float cx=0,cy=0;};
inline float distance2(Handle h,float x,float y){
    x-=h.x;y-=h.y;
    float sq=h.dx*h.dx+h.dy*h.dy;
    float t=sq>0?std::clamp((x*h.dx+y*h.dy)/sq,0.f,1.f):0.f;
    x-=h.dx*t;y-=h.dy*t;return x*x+y*y;
}
inline bool intersect(Vec o,Vec d,Vec a,Vec b,Vec c,float& depth,Vec* weights=nullptr){
    auto u=blank::sub(b,a),v=blank::sub(c,a),p=lowpoly::cross(d,v);
    float det=lowpoly::dot(u,p);
    if(std::abs(det)<1.e-12f)return false;
    auto s=blank::sub(o,a);float x=lowpoly::dot(s,p)/det;
    if(x<0||x>1)return false;
    auto q=lowpoly::cross(s,u);float y=lowpoly::dot(d,q)/det;
    if(y<0||x+y>1)return false;
    float t=lowpoly::dot(v,q)/det;
    if(t<0||t>depth)return false;
    if(weights)*weights={1-x-y,x,y};
    depth=t;return true;
}
// Include skin and uneditable surfaces in the depth test to block picks through the body.
enum Target:size_t {HeadZone=20000,TorsoZone,RightArmZone,LeftArmZone,RightLegZone,LeftLegZone,
    BrowZone,LashZone,WhiteZone,IrisZone,NoseZone,EarZone,MouthZone,ChinZone,HairZone,ClothZone,LinerZone};
inline bool native(size_t id){return id>=HeadZone&&id<=LinerZone;}
inline size_t target(const lowpoly::Triangle& t,size_t body,bool original,const portrait::Style& style){
    if(original&&t.region==1){
        switch(t.feature){
        case portrait::Sclera:return WhiteZone;
        case portrait::Brow:return BrowZone;
        case portrait::Lash:return LashZone;
        case portrait::Oral:return MouthZone;
        case portrait::Ear:return style.type[portrait::EarKind]==4?HeadZone:EarZone;
        }
        if(style.type[portrait::EarKind]!=4)
            for(auto& a:t.ear)if(a[0]||a[1]||a[2])return EarZone;
        auto p=blank::add(blank::bones[t.bone].pivot,blank::mul(blank::add(t.points[0],blank::add(t.points[1],t.points[2])),16.f/3));
        const auto& h=portrait::heads[body];
        float x=std::abs(p.x-h.center)/h.scale,y=(p.y-h.y)/h.scale;
        if(p.z<-.6f){
            if(t.feature==portrait::LipSurface&&x<.56f&&std::abs(p.y-h.mouth)<.24f*h.scale)return MouthZone;
            if(x<.34f&&y>-.98f&&y<.09f)return NoseZone;
            if(y< -1.58f)return ChinZone;
            if(y>.25f&&y<.85f&&t.uv[0].v>1810*32&&t.uv[0].u>1260*32)return LinerZone;
        }
        return HeadZone;
    }
    for(int bone=t.bone;bone>0;bone=blank::bones[bone].parent)
        for(size_t i=1;i<7;++i)if(creator::anchors[i]==bone)return HeadZone+i-1;
    return TorsoZone;
}
struct EyeFace {size_t first;std::array<Vec,3> uv;};
inline size_t pick(const std::vector<Vec>& points,const std::vector<Range>& ranges,Vec o,Vec d,const std::vector<EyeFace>* eyes=nullptr){
    Vec weights{};size_t index=0,hit=none,range=0;float depth=1.e9f;
    for(size_t i=0;i+2<points.size();i+=3){
        if(!intersect(o,d,points[i],points[i+1],points[i+2],depth,&weights))continue;
        index=i;
        while(range<ranges.size()&&ranges[range].last<=i)++range;
        hit=range<ranges.size()&&ranges[range].first<=i?ranges[range].id:none;
    }
    if(hit==WhiteZone&&eyes)for(auto& face:*eyes)if(face.first==index){
        auto& uv=face.uv;
        Vec pos=blank::add(blank::mul(uv[0],weights.x),blank::add(blank::mul(uv[1],weights.y),blank::mul(uv[2],weights.z)));
        return lowpoly::dot(pos,pos)<=1?IrisZone:WhiteZone;
    }
    return hit;
}
inline creator::Layer transform(creator::Layer initial,Tool tool,Handle h,float dx,float dy,bool fine){
    if(!transforms(tool))return initial;
    float length=std::hypot(h.dx,h.dy);
    if(length<.001f||h.axis<0||h.axis>2)return initial;
    float amount=(dx*h.dx+dy*h.dy)/length*(fine?.2f:1.f);
    if(tool==Scale)initial.scale=std::clamp(initial.scale*std::exp(amount*.011f),.05f,5.f);
    else if(tool==Rotate){
        float* r[]={&initial.rx,&initial.ry,&initial.angle};
        *r[h.axis]=std::clamp(*r[h.axis]+amount*1.25f,-360.f,360.f);
    }else{
        float* p[]={&initial.x,&initial.y,&initial.z};
        *p[h.axis]=std::clamp(*p[h.axis]+amount*h.units,-4.f,4.f);
    }
    return initial;
}
}
