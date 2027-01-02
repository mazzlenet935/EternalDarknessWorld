#pragma once
#include "JRHCAdapter.h"
#include "HairTextures.h"
#include "Anatomy.h"
namespace edw::lowpoly {
inline constexpr const char* hairLabels[]={"PEINADO 1","PEINADO 2","PEINADO 3","PEINADO 4","PEINADO 5","PEINADO 6","PEINADO 7","PEINADO 8","MPM LONG","MPM THIN","MPM STYLED","MPM PONYTAIL",
    "JRHC 01 SIN PELO", "JRHC 02", "JRHC 03", "JRHC 04", "JRHC 05", "JRHC 06", "JRHC 07", "JRHC 08", "JRHC 09", "JRHC 10", "JRHC 11", "JRHC 12", "JRHC 13", "JRHC 14", "JRHC 15", "JRHC 16", "JRHC 17", "JRHC 18", "JRHC 19", "JRHC 20", "JRHC 21", "JRHC 22", "JRHC 23", "JRHC 24", "JRHC 25", "JRHC 26", "JRHC 27", "JRHC 28", "JRHC 29", "JRHC 30", "JRHC 31", "JRHC 32", "JRHC 33", "JRHC 34", "JRHC 35", "JRHC 36",
    "NPC M1","NPC M2","NPC M3","NPC M4","NPC F1","NPC F2"};
inline constexpr size_t hairCount=std::size(hairLabels);
static_assert(hairCount==12+std::size(jrhc::codes)+std::size(hairdata::skin));
// Render both sides of the original MPM 8x12 simple part. Keep the
// authored 0.748/0.75 pixel scale and move the original Z=3 pivot
// to the Base Blank nape. At Y=.25 both meshes have a rear depth of .141.
inline Mesh mpmHair(size_t style){
    Mesh mesh;
    auto p=[](float x,float y){return Vec{(x-4.f)*.748f/16.f,(4.f-y*.75f)/16.f, .141f};};
    for(int y=0;y<12;++y)for(int x=0;x<8;++x){
        int pixel=hairdata::mpm[style][8*y+x];
        if(!pixel)continue;
        auto add=[&](Vec a,Vec b,Vec c){
            Vec n=unit(cross(blank::sub(b,a),blank::sub(c,a)));
            mesh.push_back({10,0,{a,b,c},{n,n,n},pixel/255.f});
            n=blank::mul(n,-1.f);
            mesh.push_back({10,0,{a,c,b},{n,n,n},pixel/255.f});
        };
        Vec a=p(float(x),float(y)),b=p(float(x+1),float(y)),c=p(float(x+1),float(y+1)),d=p(float(x),float(y+1));
        add(a,b,c);add(a,c,d);
    }
    return mesh;
}
// Sample the two Minecraft head UV layers on the actual Base Blank surface.
// Subdivide before sampling so the original hairline survives large triangles.
inline Mesh skinHair(const Mesh& body,size_t style){
    Mesh mesh;
    auto emit=[&](auto& self,Vec a,Vec b,Vec c,int depth)->void{
        if(depth){
            auto ab=blank::mix(a,b,.5f),bc=blank::mix(b,c,.5f),ca=blank::mix(c,a,.5f);
            self(self,a,ab,ca,depth-1);self(self,ab,b,bc,depth-1);
            self(self,ca,bc,c,depth-1);self(self,ab,bc,ca,depth-1);return;
        }
        Vec mid=blank::mul(blank::add(a,blank::add(b,c)),1.f/3.f);
        float x=mid.x/.169f,y=(mid.y-.208f)/.196f,z=(mid.z+.0375f)/.182f;
        float d=std::max({std::abs(x),std::abs(y),std::abs(z),.001f});
        int u=8,v=8;float s=x,t=-y;
        if(std::abs(y)==d){u=y>0?8:16;v=0;t=-z;}
        else if(std::abs(x)==d){u=x>0?16:0;s=x>0?z:-z;}
        else if(z>0){u=24;s=-x;}
        auto pixel=[&](float q){return std::clamp(int(4+4*q/d),0,7);};
        int k=(v+pixel(t))*64+u+pixel(s);
        auto& tex=hairdata::skin[style];
        int value=tex[k+32]?tex[k+32]:tex[k];if(!value)return;
        Vec center{0,.208f,-.0375f};
        auto lift=[&](Vec p){return blank::mix(center,p,1.035f);};
        Vec n=unit(cross(blank::sub(b,a),blank::sub(c,a)));
        mesh.push_back({10,0,{lift(a),lift(b),lift(c)},{n,n,n},value/255.f});
    };
    for(auto& t:body)if(t.bone==10)emit(emit,t.points[0],t.points[1],t.points[2],2);
    return mesh;
}
}
namespace edw::appearance {
// Centers of the shoulder socket and limb cross-sections measured on the
// four imported meshes, in unscaled bind coordinates. Mirror X for right limbs.
// Mesh storage stays relative to the original bone origins (anatomy::rest).
struct Landmarks {Vec shoulder,elbow,wrist,hip,knee,ankle;};
inline constexpr Landmarks shapes[]={
    {{3.59f,28.62f,.42f},{3.71f,23.12f,.12f},{3.76f,18.61f,.05f},{1.71f,18.94f,-.06f},{1.77f,10.77f,-.25f},{1.62f,2.42f,.15f}},
    {{3.10f,29.03f,.53f},{3.39f,23.32f,.04f},{3.75f,18.61f,-.06f},{1.65f,20.78f,-.24f},{1.59f,12.14f,-.19f},{1.24f,2.4f,.17f}},
    {{3.34f,28.32f,.73f},{3.52f,22.91f,.11f},{3.71f,18.61f,-.04f},{1.79f,19.19f,.32f},{1.68f,11.38f,.15f},{1.44f,2.36f,.44f}},
    {{3.22f,29.24f,.41f},{3.37f,23.38f,-.08f},{3.76f,18.61f,-.08f},{1.68f,21.38f,-.29f},{1.61f,12.54f,-.28f},{1.21f,2.41f,.13f}}
};
static_assert(std::size(shapes)==lowpoly::bodyCount);
}
namespace edw::lowpoly {
// Bind-space panels. The letter is shared by EAS, tailoring and mannequin labels.
inline constexpr int panelBones[]={10,7,4,33,15,16,17,21,22,23,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79};
inline constexpr const char* panelNames[]={"CRANEO","CUELLO","TORSO","CADERA","BRAZO IZQ","ANTEBRAZO IZQ","PALMA IZQ","BRAZO DER","ANTEBRAZO DER","PALMA DER","MUSLO IZQ","PANTORRILLA IZQ","PIE IZQ","MUSLO DER","PANTORRILLA DER","PIE DER","HOMBRO IZQ","HOMBRO DER","PULGAR IZQ","PULGAR DER",
    "CODO IZQ","CODO DER",
    "RODILLA IZQ","RODILLA DER",
    "PECTORAL IZQ","PECTORAL DER",
    "GLUTEO IZQ","GLUTEO DER",
    "MUNECA IZQ","MUNECA DER",
    "TOBILLO IZQ","TOBILLO DER",
    "D. GORDO IZQ","D. GORDO DER",
    "INDICE IZQ","INDICE DER",
    "MEDIO IZQ","MEDIO DER",
    "ANULAR IZQ","ANULAR DER",
    "MENIQUE IZQ","MENIQUE DER",
    "ORBITA IZQ","ORBITA DER","CARA","CUERO CABELLUDO",
    "PIE 2 IZQ","PIE 2 DER","PIE 3 IZQ","PIE 3 DER",
    "PIE 4 IZQ","PIE 4 DER","PIE 5 IZQ","PIE 5 DER"};
static_assert(std::size(panelNames)==std::size(panelBones));
inline int panelIndex(int b){
    for(int i=0;i<int(std::size(panelBones));++i)if(panelBones[i]==b)return i;
    return -1;
}
struct Collar {float socket,neck,skull,width;};
inline constexpr Collar collars[]={{2.92f,30.5f,31.65f,1.73f},{2.43f,30.7f,31.55f,2.54f},
    {2.62f,29.95f,30.98f,2.85f},{2.37f,30.85f,31.7f,2.4f}};
// Shared waist in bind space. Keep the original bone indices for animation.
inline constexpr float waistY=23.12f;
inline constexpr float crotchY[]={18.09f,19.99f,18.38f,20.82f};
inline float legLine(Vec p,size_t id){
    float x=std::abs(p.x);
    // Inguinal crease rises diagonally toward the iliac crest. The rear
    // fold is lowest under the seat and turns up along the outer thigh.
    float u=std::clamp((x-.16f)/2.67f,0.f,1.f);
    float front=crotchY[id]-.32f+.36f*anatomy::ease((x-.17f)/.74f)+(waistY-crotchY[id]+.06f)*(.72f*u+.28f*anatomy::ease(u));
    float rear=crotchY[id]-.74f+.48f*anatomy::ease(std::abs(x-1.42f)/2.f);
    rear-=.32f*anatomy::ease((x-1.95f)/1.18f);
    float crease=front+(rear-front)*anatomy::ease((p.z+.78f)/1.04f);
    return crease-.32f*(1-anatomy::ease(x/.43f));
}
inline float seatTop(Vec p){
    float u=(std::abs(p.x)-1.45f)/1.95f;
    return waistY+anatomy::ease((p.z-.10f)/.92f)*std::max(0.f,.90f*(1-u*u));
}
inline float seatDivide(Vec p){
    return p.z-.05f-.43f*(1-anatomy::ease(std::abs(p.x)/.62f));
}
inline Vec chestCenter(size_t id){
    return {collars[id].socket*.49f,id==0?26.8f:id==3?28.05f:id==2?27.2f:27.82f,-1.8f};
}
inline float chestLine(Vec p,size_t id){
    auto c=chestCenter(id);
    float y=(p.y-c.y)/(p.y<c.y?1.17f:1.48f);
    float x=(std::abs(p.x)-c.x)/(c.x*(1.f-.07f*y));
    return std::max(std::sqrt(x*x+y*y)-1.f,p.z+.67f);
}
inline float armEdge(Vec p,size_t id){
    auto c=appearance::shapes[id].shoulder;
    // Midpoints of the empty axillary channels in the bind meshes.
    constexpr float channel[]={3.00f,2.27f,2.64f,2.32f};
    return collars[id].socket+(channel[id]-collars[id].socket)*std::clamp((c.y-p.y)/1.05f,0.f,1.f)
        -.38f*std::clamp((p.y-c.y)/(collars[id].neck-c.y),0.f,1.f);
}
// Digit valleys measured on each prepared bind mesh, from medial to lateral.
struct Digits{float knuckle,thumb,web[3],ball,toes[6];};
inline constexpr Digits digits[]={
    {16.36f,-1.05f,{-.68f,-.10f,.41f},-3.19f,{1.1f,1.66f,1.98f,2.26f,2.51f,2.84f}},
    {16.18f,-.84f,{-.33f,.11f,.52f},-2.20f,{.75f,1.28f,1.495f,1.695f,1.885f,2.14f}},
    {16.18f,-.82f,{-.32f,.12f,.51f},-2.08f,{.88f,1.46f,1.695f,1.91f,2.12f,2.37f}},
    {16.42f,-.96f,{-.44f,-.01f,.405f},-2.29f,{.62f,1.19f,1.425f,1.64f,1.85f,2.14f}}
};
inline float toeLine(size_t id){return digits[id].ball;}
inline float fingerLine(size_t id,int digit=1){
    // Ring and little fingers separate from the palm above the index web.
    constexpr float ring[]={16.36f,16.22f,16.22f,16.57f};
    constexpr float little[]={16.36f,16.39f,16.39f,16.65f};
    return digit==4?little[id]:digit==3?ring[id]:digits[id].knuckle;
}
inline float thumbEdge(Vec p,size_t id){
    return p.z-digits[id].thumb+(id==0?.20f:.14f)*(16.6f-p.y);
}
inline int handDigit(Vec p,size_t id){
    if(p.y<17.38f&&thumbEdge(p,id)<0&&p.y>(id?15.55f:16.26f))return 0;
    auto& w=digits[id].web;
    int digit=1+(p.z>w[0])+(p.z>w[1])+(p.z>w[2]);
    return p.y>=fingerLine(id,digit)?-1:digit;
}
// Rounded caps follow the outside of each hinge, narrowing on its fold.
inline float hingeHalf(Vec p,Vec center,int kind){
    float dz=std::clamp(p.z-center.z,-1.f,1.f);
    float x=std::abs(p.x)-center.x;
    if(kind==0)return .46f+.19f*dz-.08f*std::min(1.f,x*x);
    if(kind==1)return .55f-.17f*dz-.07f*std::min(1.f,x*x);
    return .33f+.16f*std::min(1.f,x*x)+.08f*dz;
}
inline float neckBase(Vec p,size_t id){
    float x=std::abs(p.x);
    return collars[id].neck+.14f+.64f*anatomy::ease((x-.58f)/.68f);
}
inline float jaw(Vec p,size_t id){
    constexpr float nape[]={32.22f,32.65f,31.95f,32.96f};
    constexpr float drop[]={1.28f,1.34f,1.13f,1.42f};
    float front=anatomy::ease((-p.z-.52f)/.58f);
    float flare=anatomy::ease((std::abs(p.x)-.56f)/.52f);
    return nape[id]-std::max(drop[id]*front,.68f*flare)-.26f*anatomy::ease((p.z-.72f)/.43f);
}
// The jaw projects in front of the throat. Give it the full cranial
// transform even where the chin is lower than the upper cervical joint.
inline float headWeight(Vec p,size_t id){
    float base=collars[id].neck+.55f;
    float vertical=std::clamp((p.y-base)/(jaw({},id)-base-.14f),0.f,1.f);
    if(vertical>=1.f)return 1.f;
    constexpr float chin[]={31.04f,31.45f,31.01f,31.74f};
    float forward=std::clamp((-p.z-.62f)/.44f,0.f,1.f);
    float side=std::clamp((std::abs(p.x)-.67f)/.51f,0.f,1.f);
    float rim=std::clamp((p.y-chin[id]+.48f)/.48f,0.f,1.f);
    return std::max(vertical,std::max(rim*forward,side*anatomy::ease((p.y-base)/.55f)));
}
inline float shoulderLine(Vec p,size_t id){
    auto s=appearance::shapes[id].shoulder;
    return s.y-1.35f-.64f*std::clamp((std::abs(p.x)-s.x+.45f)/1.1f,0.f,1.f);
}
inline float hairline(Vec p,size_t id){
    float temple=anatomy::ease((std::abs(p.x)-1.05f)/1.34f);
    float back=anatomy::ease((p.z+1.36f)/2.08f);
    return (id==2?35.31f:35.65f)-1.12f*temple-1.32f*back;
}
inline float cheek(Vec p){
    return p.z-.08f+.37f*anatomy::ease((std::abs(p.x)-1.68f)/.82f);
}
inline Vec orbit(size_t id){
    return {id==2?1.16f:id==3?.98f:1.04f,id==2?33.31f:id==3?33.92f:33.79f,-1.8f};
}
inline float eyeLine(Vec p,size_t id){
    auto c=orbit(id);float x=(std::abs(p.x)-c.x)/.61f;
    float y=(p.y-c.y-.045f*x)/.385f;
    return std::max(std::sqrt(x*x+y*y)-1.f,p.z+.6f);
}
// Virtual keys >=42 never index the skeleton.
inline int panelKey(int b,Vec p,size_t id){
    const auto& r=appearance::shapes[id];auto h=collars[id];
    int side=p.x<0;
    if(p.y>=jaw(p,id)){
        if(eyeLine(p,id)<0)return 68+side;
        if(p.y>=hairline(p,id))return 71;
        return cheek(p)<0?70:10;
    }
    if(p.y>=neckBase(p,id))return 7;
    bool arm=p.y>=25?std::abs(p.x)>armEdge(p,id):b>=15&&b<=25;
    if(arm){
        if(p.y>=shoulderLine(p,id))return 42+side;
        if(p.y>r.elbow.y+hingeHalf(p,r.elbow,0))return 15+6*side;
        if(p.y>=r.elbow.y-hingeHalf(p,r.elbow,0))return 46+side;
        if(p.y>r.wrist.y+.23f)return 16+6*side;
        if(p.y>=r.wrist.y-.23f)return 54+side;
        int digit=handDigit(p,id);
        if(digit==0)return 44+side;
        if(digit>0)return 58+2*digit+side;
        return 17+6*side;
    }
    if(p.y>=seatTop(p))return chestLine(p,id)<0?50+side:4;
    if(p.y>=legLine(p,id))return seatDivide(p)>0?52+side:33;
    if(p.y>r.knee.y+hingeHalf(p,r.knee,1))return 36+3*side;
    if(p.y>=r.knee.y-hingeHalf(p,r.knee,1))return 48+side;
    if(p.y>r.ankle.y+hingeHalf(p,r.ankle,2))return 37+3*side;
    if(p.y>=r.ankle.y-hingeHalf(p,r.ankle,2))return 56+side;
    if(p.z>=toeLine(id))return 38+3*side;
    int toe=0;
    while(toe<4&&std::abs(p.x)>digits[id].toes[toe+1])++toe;
    return (toe?70+2*toe:58)+side;
}
inline Vec panelCoords(Vec p,int b,size_t id,Vec* pivot=nullptr){
    const auto& r=appearance::shapes[id];auto h=collars[id];
    Vec high{0,h.neck,0},low{0,20,0};float width=h.socket;
    if(b==10)width=h.width;
    if(b==7){low.y=neckBase(p,id);high.y=jaw(p,id);width=.95f;}
    if(b==33){low.y=18;high.y=20;width=3;}
    if(b==15||b==21){high=r.shoulder;high.y=h.neck;low=r.elbow;width=.82f;}
    if(b==16||b==22){high=r.elbow;low=r.wrist;width=.65f;}
    if(b==17||b==23){high=low=r.wrist;low.y=14.3f;width=.52f;}
    if(b==36||b==39){high=r.hip;high.y=18;low=r.knee;width=1.37f;}
    if(b==37||b==40){high=r.knee;low=r.ankle;width=.94f;}
    if(b==38||b==41){high=low=r.ankle;low.y=0;low.z+=.85f;width=.86f;}
    if(b==15||b==21)high.y=shoulderLine(p,id);
    if(b==42||b==43){high=low=r.shoulder;high.y=h.neck;low.y=shoulderLine(p,id);width=.86f;}
    if(b==44||b==45){high=low=r.wrist;low.y=15.55f;high.z=low.z=-.99f;width=.36f;}
    if(b==4)low.y=seatTop(p);
    if(b==33){low.y=legLine(p,id);high.y=waistY;}
    if(b==36||b==39){high.y=legLine(p,id);low.y+=hingeHalf(p,r.knee,1);}
    if(b==37||b==40){high.y-=hingeHalf(p,r.knee,1);low.y+=hingeHalf(p,r.ankle,2);}
    if(b==15||b==21)low.y+=hingeHalf(p,r.elbow,0);
    if(b==16||b==22){high.y-=hingeHalf(p,r.elbow,0);low.y+=.23f;}
    if(b==17||b==23){high.y-=.23f;low.y=fingerLine(id);}
    auto joint=[&](Vec center,float radius,float w){
        high=low=center;high.y+=radius;low.y-=radius;width=w;
    };
    if(b==46||b==47)joint(r.elbow,hingeHalf(p,r.elbow,0),.75f);
    if(b==48||b==49)joint(r.knee,hingeHalf(p,r.knee,1),1.15f);
    if(b==50||b==51)joint(chestCenter(id),1.32f,1.1f);
    if(b==52||b==53){high=low=r.hip;high.y=seatTop(p);low.y=legLine(p,id);width=1.6f;high.z=low.z=1;}
    if(b==54||b==55)joint(r.wrist,.23f,.53f);
    if(b==56||b==57)joint(r.ankle,hingeHalf(p,r.ankle,2),.72f);
    if(b==58||b==59||b>=72){
        int j=b>=72?(b-70)/2:0;
        auto& xs=digits[id].toes;
        joint({(xs[j]+xs[j+1])*.5f,.55f,toeLine(id)-.32f},.55f,(xs[j+1]-xs[j])*.5f);
    }
    if(b==71)joint({0,35.88f,0},1.85f,h.width);
    if(b==10)joint({0,33.08f,1},1.2f,h.width);
    if(b>=60&&b<=67){
        int j=(b-60)/2;auto& w=digits[id].web;
        float z=j==0?w[0]-.2f:j==3?w[2]+.16f:(w[j-1]+w[j])*.5f;
        joint({r.wrist.x,fingerLine(id,j+1)-.85f,z},.85f,.25f);
    }
    if(b==68||b==69)joint(orbit(id),.385f,.61f);
    if(b==70)joint({0,h.skull+1.975f,-1.4f},1.975f,h.width);
    float y=(p.y-low.y)/(high.y-low.y);
    auto mid=blank::mix(low,high,std::clamp(y,0.f,1.f));
    if((b>=21&&b<=23)||(b>=39&&b<=41)||(b>=42&&b!=71&&b%2))mid.x=-mid.x;
    if(pivot){
        *pivot=blank::mix(low,high,.5f);
        pivot->x=std::copysign(std::abs(pivot->x),mid.x);
    }
    return {(p.x-mid.x)/width,y,p.z-mid.z};
}
inline std::string panelLabel(int i){
    return (i>=26?std::string(1,char(64+i/26)):std::string{})+char('A'+i%26);
}
inline std::string panelId(int b,Vec q){
    int i=panelIndex(b);if(i<0)return {};
    return panelLabel(i)+char('1'+(q.x>=0)+2*(q.z>=0));
}
// Clip in bind space before deformation. Shared edges use the same interpolation order.
// Preserve per-corner skinning separately from the section owning a triangle.
inline Mesh sectionBody(const Mesh& raw,size_t id){
    const auto& rig=appearance::shapes[id];
    auto h=collars[id];
    std::array<float,29> cuts{fingerLine(id,3),fingerLine(id,4),17.38f,waistY,rig.elbow.y-.45f,rig.elbow.y+.45f,rig.knee.y-.62f,rig.knee.y+.62f,
        rig.wrist.y-.23f,rig.wrist.y+.23f,rig.ankle.y-.36f,rig.ankle.y+.36f,fingerLine(id),h.skull+3.95f,15.55f,rig.shoulder.y-1.05f,25.f,h.neck,h.skull,rig.ankle.y,rig.knee.y,15.6f,rig.wrist.y,18.f,20.f,rig.hip.y,rig.elbow.y,26.f,rig.shoulder.y};
    std::sort(cuts.begin(),cuts.end());
    struct Corner{Vec p,n;unsigned char joint;std::array<unsigned char,3> tint;FaceUV uv;std::array<signed char,3> ear;};
    Mesh result;
    result.reserve(raw.size()+3000);
    for(const auto& t:raw){
        using Ring=std::array<Corner,20>;
        Ring poly{};
        int count=3;
        for(int k=0;k<3;++k)poly[k]={anatomy::rest(t.bone,t.points[k]),t.normals[k],t.joints[k],t.tint[k],t.uv[k],t.ear[k]};
        auto emit=[&](const auto& ring,int n){
            for(int k=2;k<n;++k){
                auto f=t;
                auto a=ring[0].p,b=ring[k-1].p,c=ring[k].p;
                auto normal=cross(blank::sub(b,a),blank::sub(c,a));
                if(dot(normal,normal)<1.e-16f)continue;
                float y=(a.y+b.y+c.y)/3.f;
                float x=(a.x+b.x+c.x)/3.f;
                bool arm=y>=25?std::abs(x)>armEdge({x,y,0},id):
                    (t.bone>=15&&t.bone<=25);
                Vec center{x,y,(a.z+b.z+c.z)/3.f};
                if(y>=jaw(center,id))f.bone=10;
                else if(y>=neckBase(center,id))f.bone=7;
                else if(arm)f.bone=(x>=0?15:21)+(y<rig.elbow.y)+(y<rig.wrist.y);
                else if(y>=18)f.bone=y>=20?4:33;
                else f.bone=(x>=0?36:39)+(y<rig.knee.y)+(y<rig.ankle.y);
                int i=0;
                for(int j:{0,k-1,k}){
                    auto& v=ring[j];
                    f.points[i]=anatomy::local(f.bone,v.p);f.normals[i]=v.n;
                    f.ear[i]=v.ear;f.uv[i]=v.uv;f.joints[i]=v.joint;f.tint[i++]=v.tint;
                }
                result.push_back(f);
            }
        };
        auto split=[&](Ring& ring,int& n,float plane,int lateral,auto& output){
            auto coord=[&](const Corner& c){if(lateral==3)return c.p.y-legLine(c.p,id);
                if(lateral==4)return chestLine(c.p,id);
                if(lateral==5)return eyeLine(c.p,id);
                if(lateral==6)return c.p.y-jaw(c.p,id);
                if(lateral==7)return c.p.y-neckBase(c.p,id);
                if(lateral==8)return c.p.y-hairline(c.p,id);
                if(lateral==9)return cheek(c.p);
                if(lateral==10)return thumbEdge(c.p,id);
                if(lateral==19)return c.p.y-seatTop(c.p);
                if(lateral==20)return seatDivide(c.p);
                if(lateral==17)return c.p.x+armEdge(c.p,id);
                if(lateral==18)return c.p.x-armEdge(c.p,id);
                if(lateral==21)return c.p.y-shoulderLine(c.p,id);
                if(lateral>=11){
                    int k=(lateral-11)/2;
                    Vec center=k==0?rig.elbow:k==1?rig.knee:rig.ankle;
                    return c.p.y-center.y+(lateral%2?1.f:-1.f)*hingeHalf(c.p,center,k);
                }
                return lateral==2?c.p.z:lateral?c.p.x:c.p.y;};
            bool lo=false,hi=false;
            for(int j=0;j<n;++j){lo|=coord(ring[j])<plane;hi|=coord(ring[j])>plane;}
            if(!hi)return false;
            if(!lo)return true;
            Ring lower{},upper{};int nl=0,nu=0;
            for(int j=0;j<n;++j){
                auto a=ring[j],b=ring[(j+1)%n];
                if(coord(a)<=plane)lower[nl++]=a;
                if(coord(a)>=plane)upper[nu++]=a;
                if(coord(a)>coord(b))std::swap(a,b);
                if(coord(a)<plane&&coord(b)>plane){
                    float w=(plane-coord(a))/(coord(b)-coord(a));
                    Corner cut=w<=.5f?a:b;
                    cut.p=blank::mix(a.p,b.p,w);
                    if(lateral<3)(lateral==2?cut.p.z:lateral?cut.p.x:cut.p.y)=plane;
                    cut.n=unit(blank::mix(a.n,b.n,w));
                    for(int axis=0;axis<3;++axis)cut.ear[axis]=static_cast<signed char>(std::lround(a.ear[axis]+w*(b.ear[axis]-a.ear[axis])));
                    cut.uv.u=uint16_t(std::lround(a.uv.u+w*(int(b.uv.u)-a.uv.u)));
                    cut.uv.v=uint16_t(std::lround(a.uv.v+w*(int(b.uv.v)-a.uv.v)));
                    for(int ch=0;ch<3;++ch)cut.tint[ch]=static_cast<unsigned char>(std::lround(a.tint[ch]+w*(b.tint[ch]-a.tint[ch])));
                    lower[nl++]=upper[nu++]=cut;
                }
            }
            output(lower,nl);ring=upper;n=nu;return true;
        };
        auto band=[&](Ring& ring,int n){
            float y=0;for(int j=0;j<n;++j)y+=ring[j].p.y;
            float mid=y/n;
            bool arm=t.bone>=15&&t.bone<=25;
            int hinge=arm&&std::abs(mid-rig.elbow.y)<1.25f?11:
                !arm&&std::abs(mid-rig.knee.y)<1.3f?13:
                !arm&&std::abs(mid-rig.ankle.y)<.9f?15:0;
            if(hinge){
                if(split(ring,n,0,hinge,emit))split(ring,n,0,hinge+1,emit);
                emit(ring,n);return;
            }
            if(mid<rig.wrist.y&&arm){
                if(mid<17.38f&&mid>=(id?15.55f:16.26f)&&!split(ring,n,0,10,emit)){emit(ring,n);return;}
                if(mid<fingerLine(id,4))for(float z:digits[id].web)if(!split(ring,n,z,2,emit))break;
            }else if(mid<rig.ankle.y-.36f){
                auto toes=[&](Ring& part,int count){
                    bool left=part[0].p.x>0;
                    for(int j=1;j<=4;++j){
                        float x=digits[id].toes[left?j:5-j];
                        if(!split(part,count,left?x:-x,1,emit))break;
                    }
                    emit(part,count);
                };
                bool instep=split(ring,n,toeLine(id),2,toes);
                if(!instep){toes(ring,n);return;}
            }
            else if(!arm&&mid>=17&&mid<25.f){
                auto pelvis=[&](Ring& part,int count){
                    // A curved boundary can intersect a clipped quad more than
                    // twice. Work on convex triangles to avoid folded fans.
                    for(int k=2;k<count;++k){
                        Ring tri{part[0],part[k-1],part[k]};int size=3;
                        if(mid>=waistY)split(tri,size,0,19,emit);
                        else if(split(tri,size,0,3,emit))split(tri,size,0,20,emit);
                        emit(tri,size);
                    }
                };
                split(ring,n,0,1,pelvis);pelvis(ring,n);return;
            }else if(mid>=25&&mid<h.neck){
                auto chest=[&](Ring& part,int count){
                    split(part,count,0,4,emit);emit(part,count);
                };
                auto cap=[&](Ring& part,int count){
                    split(part,count,0,21,emit);emit(part,count);
                };
                if(split(ring,n,0,17,cap)){
                    split(ring,n,0,1,chest);
                    if(split(ring,n,0,18,chest)){cap(ring,n);return;}
                    chest(ring,n);return;
                }
            }else if(mid>=h.neck){
                if(!split(ring,n,0,7,emit)||!split(ring,n,0,6,emit)){emit(ring,n);return;}
                auto lowerHead=[&](Ring& part,int count){
                    split(part,count,0,5,emit);split(part,count,0,9,emit);emit(part,count);
                };
                if(!split(ring,n,0,8,lowerHead)){lowerHead(ring,n);return;}
            }
            emit(ring,n);
        };
        for(float plane:cuts)if(!split(poly,count,plane,false,band))break;
        band(poly,count);
    }
    return result;
}
struct Catalog {
    Mesh chibi;
    std::array<Mesh,bodyCount> sections;
    std::array<Mesh,bodyCount> bodies;
    std::array<Mesh,hairCount> hair;
    std::array<Mesh,hairCount-8> fittedFemale;
    const Mesh& hairstyle(size_t body,size_t index)const{
        return femaleBody(body)&&index>=8?fittedFemale.at(index-8):hair.at(index);
    }
    std::array<Mesh,3> maleClothes,femaleClothes;
    explicit Catalog(const std::filesystem::path& base):chibi(load(base/"chibi.bin")){
        for(size_t i=0;i<bodyCount;++i){
            bodies[i]=load(base/(std::string(bodyFiles[i])+".bin"));
        }
        // Head_Skin UVs follow the indexed triangle corners of each imported GLB.
        // Read before slicing so new edges retain their interpolated texture coordinates.
        std::ifstream atlas(base/"portrait.uv",std::ios::binary);
        std::ifstream parts(base/"portrait.parts",std::ios::binary);
        for(size_t id:{age25,age16,age35}){
            size_t heads=0;
            for(auto& t:bodies[id])if(t.region==1){
                ++heads;
                int feature=parts.get();
                if(feature<0||feature>63)throw std::runtime_error("Invalid portrait part");
                t.feature=static_cast<unsigned char>(feature&7);
                // Upper bits identify movable ear corners. The sparse deltas
                // flatten the pinna to a cap bounded by the fixed attachment.
                for(int j=0;j<3;++j)if(feature&(8<<j)){
                    if(!parts.read(reinterpret_cast<char*>(t.ear[j].data()),3))
                        throw std::runtime_error("Incomplete ear binding");
                }
                for(auto& uv:t.uv){
                    auto pair=readU32(atlas);
                    uv={uint16_t(pair>>16),uint16_t(pair)};
                }
            }
            if(heads!=3824)throw std::runtime_error("Incorrect portrait mesh");
        }
        if(parts.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected ear data");
        if(atlas.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected portrait data");
        for(size_t i=0;i<bodyCount;++i)sections[i]=sectionBody(bodies[i],i);
        for(size_t i=0;i<8;++i)hair[i]=load(base/("hair"+std::to_string(i+1)+".bin"));
        for(size_t i=8;i<hair.size();++i){
            if(i>=48){
                hair[i]=skinHair(bodies[0],i-48);
                fittedFemale[i-8]=skinHair(bodies[1],i-48);
            }else{
                hair[i]=i<12?mpmHair(i-8):jrhc::generate(jrhc::codes[i-12]);
                auto& fitted=fittedFemale[i-8];fitted=hair[i];
                // The female head has the same height/depth but is 3% narrower.
                for(auto& t:fitted){
                    for(auto& p:t.points)p.x*=.164f/.1691f;
                    for(auto& n:t.normals)n=unit({n.x*.1691f/.164f,n.y,n.z});
                }
            }
        }
        for(size_t i=0;i<3;++i){
            maleClothes[i]=load(base/("cloth_male"+std::to_string(i+1)+".bin"));
            femaleClothes[i]=load(base/("cloth_female"+std::to_string(i+1)+".bin"));
            anatomy::prepare(maleClothes[i],false,false);
            anatomy::prepare(femaleClothes[i],true,false);
        }
    }
};
// Cast along the original face's forward (-Z) direction to attach procedural eyes
// to the actual selected head surface rather than hard-coding depth.
inline bool faceDepth(const Mesh& mesh,float x,float y,float& z){
    bool hit=false;z=std::numeric_limits<float>::infinity();
    for(auto& t:mesh)if(t.bone==10){
        const auto& a=t.points[0];const auto& b=t.points[1];const auto& c=t.points[2];
        float det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
        if(std::abs(det)<1e-9f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/det;
        float v=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/det;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f){z=std::min(z,u*a.z+v*b.z+(1-u-v)*c.z);hit=true;}
    }
    return hit;
}
}
