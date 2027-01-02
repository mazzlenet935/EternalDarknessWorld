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
    BrowZone,LashZone,WhiteZone,IrisZone,NoseZone,EarZone,MouthZone,ChinZone,HairZone,ClothZone,LinerZone,
    LidZone,EarInkZone,NeckZone,HipZone,ShoulderL,ShoulderR,ForeL,ForeR,PalmL,PalmR,
    ThumbL,ThumbR,ShinL,ShinR,FootL,FootR,
    ElbowL,ElbowR,KneeL,KneeR,ChestL,ChestR,GluteL,
    GluteR=20046,WristL,WristR,AnkleL,AnkleR,ToesL,ToesR,IndexL,IndexR,MiddleL,MiddleR,RingFingerL,RingFingerR,LittleL,LittleR,SocketL,SocketR,FaceZone,
    ScalpZone,Toe2L,Toe2R,Toe3L,Toe3R,Toe4L,Toe4R,Toe5L,Toe5R};
inline bool native(size_t id){return id>=HeadZone&&id<=Toe5R;}
inline constexpr size_t byPanel[]={HeadZone,NeckZone,TorsoZone,HipZone,LeftArmZone,ForeL,PalmL,RightArmZone,ForeR,PalmR,
    LeftLegZone,ShinL,FootL,RightLegZone,ShinR,FootR,ShoulderL,ShoulderR,ThumbL,ThumbR,
    ElbowL,ElbowR,KneeL,KneeR,ChestL,ChestR,GluteL,GluteR,WristL,WristR,AnkleL,AnkleR,ToesL,ToesR,IndexL,IndexR,MiddleL,MiddleR,RingFingerL,RingFingerR,LittleL,LittleR,SocketL,SocketR,FaceZone,
    ScalpZone,Toe2L,Toe2R,Toe3L,Toe3R,Toe4L,Toe4R,Toe5L,Toe5R};
static_assert(std::size(byPanel)==std::size(lowpoly::panelBones)&&Toe5R-HeadZone==72);
inline int panel(size_t id){
    for(int i=0;i<int(std::size(byPanel));++i)if(byPanel[i]==id)return i;
    return -1;
}
inline bool hidden(const creator::Extras& e,size_t id){
    return native(id)&&((id>=ScalpZone?e.hiddenDigits:e.hiddenZones)&(uint64_t(1)<<((id-HeadZone)%64)));
}
inline void setHidden(creator::Extras& e,size_t id,bool hide){
    if(!native(id))return;
    auto& bits=id>=ScalpZone?e.hiddenDigits:e.hiddenZones;
    uint64_t bit=uint64_t(1)<<((id-HeadZone)%64);
    if(hide)bits|=bit;else bits&=~bit;
}
inline float mask(size_t id,Vec p,size_t body){
    auto h=portrait::heads[body];float x=(p.x-h.center)/h.scale,y=(p.y-h.y)/h.scale;
    auto disc=[](float x,float y){return anatomy::ease((1.16f-std::sqrt(x*x+y*y))/.37f);};
    float nose=disc(x/.345f,(y+.48f)/.58f);
    float lips=disc(x/.565f,(p.y-h.mouth)/(.253f*h.scale));
    float chin=disc(x/1.47f,(y+2.15f)/.66f)*(1-lips);
    if(p.z>-.59f)nose=lips=chin=0;
    if(id==NoseZone)return nose;
    if(id==MouthZone)return lips;
    if(id==ChinZone)return chin;
    if(id==HeadZone)return 1-std::max({nose,lips,chin});
    return 0;
}
inline size_t target(const lowpoly::Triangle& t,size_t body,bool original,const portrait::Style& style){
    auto p=anatomy::rest(t.bone,blank::mul(blank::add(t.points[0],blank::add(t.points[1],t.points[2])),1.f/3));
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
        auto h=portrait::heads[body];
        if(p.z<-.6f&&p.y>h.y+.22f*h.scale&&p.y<h.y+.87f*h.scale&&t.uv[0].v>1810*32&&t.uv[0].u>1260*32)return LidZone;
        for(auto z:{MouthZone,NoseZone,ChinZone})if(mask(z,p,body)>.5f)return z;
    }
    int index=lowpoly::panelIndex(lowpoly::panelKey(t.bone,p,body));
    return index<0?TorsoZone:byPanel[index];
}
inline Vec applyZone(Vec p,Vec center,const creator::Transform& edit,float weight){
    auto& a=edit.values;
    auto q=blank::sub(p,center);
    q=blank::rotate({q.x*a[6],q.y*a[7],q.z*a[8]},{a[3],a[4],a[5]});
    return blank::mix(p,blank::add(center,blank::add(q,{16*a[0],16*a[1],16*a[2]})),weight);
}
// Sample the same bind-space ownership field for skin and fitted clothing.
// Interpolation across the nearest grid cell feathers only the shared seam.
// All edits use the unmodified point so stacking edits cannot move a boundary.
inline Vec bodyEdit(Vec p,int bone,size_t body,const creator::Extras& e){
    Vec bind=p;
    std::array<int,8> owners{};
    std::array<float,8> weights{};
    bool ready=false;
    for(const auto& [id,edit]:e.zones){
        int i=panel(id);if(i<0)continue;
        if(!ready){
            float step=bind.y<3.f||(bone>=15&&bone<=25&&bind.y<18.f)?.05f:.20f;
            auto origin=[step](float v){return (std::floor(v/step-.5f)+.5f)*step;};
            Vec base{origin(bind.x),origin(bind.y),origin(bind.z)};
            Vec f=blank::mul(blank::sub(bind,base),1.f/step);
            for(int j=0;j<8;++j){
                Vec sample{base.x+(j&1?step:0),base.y+(j&2?step:0),base.z+(j&4?step:0)};
                owners[j]=lowpoly::panelKey(bone,sample,body);
                weights[j]=(j&1?f.x:1-f.x)*(j&2?f.y:1-f.y)*(j&4?f.z:1-f.z);
            }
            ready=true;
        }
        int key=lowpoly::panelBones[i];
        float w=0;
        for(int j=0;j<8;++j)if(owners[j]==key)w+=weights[j];
        if(key==33)w*=anatomy::ease((bind.y-lowpoly::legLine(bind,body))/.13f);
        if(key==50||key==51)w*=anatomy::ease(-lowpoly::chestLine(bind,body)/.11f);
        if(w<=0)continue;
        Vec pivot{};
        lowpoly::panelCoords({0,0,0},key,body,&pivot);
        p=blank::add(p,blank::sub(applyZone(bind,pivot,edit,anatomy::ease(w)),bind));
    }
    return p;
}
inline Vec faceEdit(Vec p,size_t body,size_t id,const creator::Extras& e){
    auto h=portrait::heads[body];
    for(auto& [key,edit]:e.zones){
        if(panel(key)>=0||key==IrisZone)continue;
        float weight=key==id?1.f:0.f;
        if((key==NoseZone||key==MouthZone||key==ChinZone)&&
            (id==NoseZone||id==MouthZone||id==ChinZone||id==HeadZone))weight=mask(key,p,body);
        if(key==EarZone&&id==EarZone)weight=anatomy::ease((std::abs(p.x-h.center)/h.scale-1.78f)/.42f);
        if(!weight)continue;
        float side=p.x<h.center?-1.f:1.f;
        Vec pivot{h.center,h.y-.52f*h.scale,-2.f};
        if(key==MouthZone)pivot.y=h.mouth;
        else if(key==ChinZone)pivot.y=h.chin+.5f;
        else if(key==EarZone||key==EarInkZone)pivot={h.center+side*2*h.scale,h.y,.25f};
        else if(key!=NoseZone)pivot={h.center+side*h.x,h.y+(key==BrowZone?.83f:key==WhiteZone?0.f:.4f)*h.scale,-1.9f};
        p=applyZone(p,pivot,edit,weight);
    }
    return p;
}
struct EyeFace {size_t first;std::array<Vec,3> uv;};
inline size_t pick(const std::vector<Vec>& points,const std::vector<Range>& ranges,Vec o,Vec d,const std::vector<EyeFace>* eyes=nullptr,size_t* picked=nullptr,Vec* bary=nullptr){
    Vec weights{};size_t index=0,hit=none,range=0;float depth=1.e9f;
    for(size_t i=0;i+2<points.size();i+=3){
        if(!intersect(o,d,points[i],points[i+1],points[i+2],depth,&weights))continue;
        index=i;
        while(range<ranges.size()&&ranges[range].last<=i)++range;
        hit=range<ranges.size()&&ranges[range].first<=i?ranges[range].id:none;
    }
    if(picked)*picked=index;
    if(bary)*bary=weights;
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
