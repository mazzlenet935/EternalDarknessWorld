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
    {{3.59f,28.62f,.42f},{3.71f,23.12f,.12f},{3.76f,17.9f,.05f},{1.71f,18.94f,-.06f},{1.77f,10.35f,-.22f},{1.62f,2.42f,.15f}},
    {{3.10f,29.03f,.53f},{3.39f,23.32f,.04f},{3.75f,17.9f,-.06f},{1.65f,20.78f,-.24f},{1.59f,11.03f,.06f},{1.24f,2.4f,.17f}},
    {{3.34f,28.32f,.73f},{3.52f,22.91f,.11f},{3.71f,17.9f,-.04f},{1.79f,19.19f,.32f},{1.68f,10.55f,.44f},{1.44f,2.36f,.44f}},
    {{3.22f,29.24f,.41f},{3.37f,23.38f,-.08f},{3.76f,17.9f,-.08f},{1.68f,21.38f,-.29f},{1.61f,11.22f,.02f},{1.21f,2.41f,.13f}}
};
static_assert(std::size(shapes)==lowpoly::bodyCount);
}
namespace edw::lowpoly {
// Bind-space panels. The letter is shared by EAS, tailoring and mannequin labels.
inline constexpr int panelBones[]={10,7,4,33,15,16,17,21,22,23,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70};
inline constexpr const char* panelNames[]={"CRANEO","CUELLO","TORSO","CADERA","BRAZO IZQ","ANTEBRAZO IZQ","PALMA IZQ","BRAZO DER","ANTEBRAZO DER","PALMA DER","MUSLO IZQ","PANTORRILLA IZQ","PIE IZQ","MUSLO DER","PANTORRILLA DER","PIE DER","HOMBRO IZQ","HOMBRO DER","PULGAR IZQ","PULGAR DER",
    "CODO IZQ","CODO DER",
    "RODILLA IZQ","RODILLA DER",
    "PECTORAL IZQ","PECTORAL DER",
    "GLUTEO IZQ","GLUTEO DER",
    "MUNECA IZQ","MUNECA DER",
    "TOBILLO IZQ","TOBILLO DER",
    "DEDOS PIE IZQ","DEDOS PIE DER",
    "INDICE IZQ","INDICE DER",
    "MEDIO IZQ","MEDIO DER",
    "ANULAR IZQ","ANULAR DER",
    "MENIQUE IZQ","MENIQUE DER",
    "ORBITA IZQ","ORBITA DER","CARA"};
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
    float front=crotchY[id]-.24f+(waistY-crotchY[id]-.08f)*anatomy::ease((x-.25f)/2.86f);
    float rear=crotchY[id]-.48f+.65f*anatomy::ease((x-1.55f)/1.85f);
    return front+(rear-front)*anatomy::ease((p.z+.7f)/1.4f);
}
inline float chestLine(Vec p,size_t id){
    float x=(std::abs(p.x)-collars[id].socket*.48f)/(collars[id].socket*.52f);
    float y=(p.y-(appearance::shapes[id].shoulder.y-1.06f))/1.46f;
    return std::max(std::sqrt(x*x+y*y)-1.f,p.z+.56f);
}
inline float toeLine(size_t id){return id==0?-3.1f:-2.02f;}
inline float fingerLine(size_t id){return id==0?16.55f:16.2f;}
inline float eyeLine(Vec p,size_t id){
    float x=(std::abs(p.x)-(id==2?1.16f:1.04f))/.82f;
    float y=(p.y-(id==2?33.31f:id==3?33.92f:33.79f))/.61f;
    return std::max(std::sqrt(x*x+y*y)-1.f,p.z+.6f);
}
// Virtual keys >=42 never index the skeleton.
inline int panelKey(int b,Vec p,size_t id){
    const auto& r=appearance::shapes[id];auto h=collars[id];
    int side=p.x<0;
    if(p.y>=h.skull){
        if(eyeLine(p,id)<0)return 68+side;
        return p.z<-.55f&&p.y<h.skull+3.95f?70:10;
    }
    if(p.y>=h.neck)return 7;
    bool arm=p.y>=25?std::abs(p.x)>h.socket:b>=15&&b<=25;
    if(arm){
        if(p.y>=r.shoulder.y-1.05f)return 42+side;
        if(p.y>r.elbow.y+.45f)return 15+6*side;
        if(p.y>=r.elbow.y-.45f)return 46+side;
        if(p.y>r.wrist.y+.32f)return 16+6*side;
        if(p.y>=r.wrist.y-.32f)return 54+side;
        if(p.z<-.63f&&p.y>15.55f)return 44+side;
        if(p.y<fingerLine(id))return 60+side+2*(int(p.z>-.33f)+int(p.z>.04f)+int(p.z>.4f));
        return 17+6*side;
    }
    if(p.y>=waistY)return chestLine(p,id)<0?50+side:4;
    if(p.y>=legLine(p,id))return p.z>.05f?52+side:33;
    if(p.y>r.knee.y+.62f)return 36+3*side;
    if(p.y>=r.knee.y-.62f)return 48+side;
    if(p.y>r.ankle.y+.36f)return 37+3*side;
    if(p.y>=r.ankle.y-.36f)return 56+side;
    return p.z<toeLine(id)?58+side:38+3*side;
}
inline Vec panelCoords(Vec p,int b,size_t id,Vec* pivot=nullptr){
    const auto& r=appearance::shapes[id];auto h=collars[id];
    Vec high{0,h.neck,0},low{0,20,0};float width=h.socket;
    if(b==10){high.y=37.55f;low.y=h.skull;width=h.width;}
    if(b==7){low.y=h.neck;high.y=h.skull;width=.95f;}
    if(b==33){low.y=18;high.y=20;width=3;}
    if(b==15||b==21){high=r.shoulder;high.y=h.neck;low=r.elbow;width=.82f;}
    if(b==16||b==22){high=r.elbow;low=r.wrist;width=.65f;}
    if(b==17||b==23){high=low=r.wrist;low.y=14.3f;width=.52f;}
    if(b==36||b==39){high=r.hip;high.y=18;low=r.knee;width=1.37f;}
    if(b==37||b==40){high=r.knee;low=r.ankle;width=.94f;}
    if(b==38||b==41){high=low=r.ankle;low.y=0;low.z+=.85f;width=.86f;}
    if(b==15||b==21)high.y=r.shoulder.y-1.05f;
    if(b==42||b==43){high=low=r.shoulder;high.y=h.neck;low.y=r.shoulder.y-1.05f;width=.86f;}
    if(b==44||b==45){high=low=r.wrist;low.y=15.55f;high.z=low.z=-.99f;width=.36f;}
    if(b==4)low.y=waistY;
    if(b==33){low.y=legLine(p,id);high.y=waistY;}
    if(b==36||b==39){high.y=legLine(p,id);low.y+=.62f;}
    if(b==37||b==40){high.y-=.62f;low.y+=.36f;}
    if(b==15||b==21)low.y+=.45f;
    if(b==16||b==22){high.y-=.45f;low.y+=.32f;}
    if(b==17||b==23){high.y-=.32f;low.y=fingerLine(id);}
    auto joint=[&](Vec center,float radius,float w){
        high=low=center;high.y+=radius;low.y-=radius;width=w;
    };
    if(b==46||b==47)joint(r.elbow,.45f,.75f);
    if(b==48||b==49)joint(r.knee,.62f,1.15f);
    if(b==50||b==51)joint({h.socket*.48f,r.shoulder.y-1.06f,-1.6f},1.46f,1.1f);
    if(b==52||b==53){high=low=r.hip;high.y=waistY;low.y=legLine(p,id);width=1.6f;high.z=low.z=1;}
    if(b==54||b==55)joint(r.wrist,.32f,.53f);
    if(b==56||b==57)joint(r.ankle,.36f,.72f);
    if(b==58||b==59)joint({r.ankle.x,.6f,toeLine(id)-.45f},.6f,.9f);
    if(b>=60&&b<=67)joint({r.wrist.x,fingerLine(id)-.95f,-.52f+.37f*((b-60)/2)},.95f,.3f);
    if(b==68||b==69)joint({1.04f,id==2?33.31f:33.79f,-1.8f},.61f,.82f);
    if(b==70)joint({0,h.skull+1.975f,-1.4f},1.975f,h.width);
    float y=(p.y-low.y)/(high.y-low.y);
    auto mid=blank::mix(low,high,std::clamp(y,0.f,1.f));
    if((b>=21&&b<=23)||(b>=39&&b<=41)||(b>=42&&b%2))mid.x=-mid.x;
    if(pivot){
        *pivot=blank::mix(low,high,.5f);
        pivot->x=std::copysign(std::abs(pivot->x),mid.x);
    }
    return {(p.x-mid.x)/width,y,p.z-mid.z};
}
inline std::string panelLabel(int i){
    return std::string(i>=26?"A":"")+char('A'+i%26);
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
    std::array<float,26> cuts{waistY,rig.elbow.y-.45f,rig.elbow.y+.45f,rig.knee.y-.62f,rig.knee.y+.62f,
        rig.wrist.y-.32f,rig.wrist.y+.32f,rig.ankle.y-.36f,rig.ankle.y+.36f,fingerLine(id),h.skull+3.95f,15.55f,rig.shoulder.y-1.05f,25.f,h.neck,h.skull,rig.ankle.y,rig.knee.y,15.6f,rig.wrist.y,18.f,20.f,rig.hip.y,rig.elbow.y,26.f,rig.shoulder.y};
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
                bool arm=y>=25?std::abs(x)>h.socket:
                    (t.bone>=15&&t.bone<=25);
                if(y>=h.skull)f.bone=10;
                else if(y>=h.neck)f.bone=7;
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
            if(mid<rig.wrist.y&&t.bone>=15&&t.bone<=25){
                if(mid>=15.55f&&!split(ring,n,-.63f,2,emit)){emit(ring,n);return;}
                if(mid<fingerLine(id))for(float z:{-.33f,.04f,.4f})if(!split(ring,n,z,2,emit))break;
            }else if(mid<rig.ankle.y-.36f)split(ring,n,toeLine(id),2,emit);
            else if(mid>=17&&mid<waistY){
                auto pelvis=[&](Ring& part,int count){
                    if(split(part,count,0,3,emit))split(part,count,.05f,2,emit);
                    emit(part,count);
                };
                split(ring,n,0,1,pelvis);pelvis(ring,n);return;
            }else if(mid>=25&&mid<h.neck){
                auto chest=[&](Ring& part,int count){
                    split(part,count,0,4,emit);emit(part,count);
                };
                if(split(ring,n,-h.socket,1,emit)){
                    split(ring,n,0,1,chest);
                    if(split(ring,n,h.socket,1,chest)){emit(ring,n);return;}
                    chest(ring,n);return;
                }
            }else if(mid>=h.skull&&mid<h.skull+3.95f){
                split(ring,n,0,5,emit);split(ring,n,-.55f,2,emit);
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
