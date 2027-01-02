#pragma once
#include "Identity.h"
#include "GarmentMaterials.h"
#include "SecondaryMotion.h"
// Original EDW low-poly collection. Coordinates are authored in the Base Blank
// bind-space units; no geometry from third-party wardrobe assets is used.
namespace edw::original {
using identity::Part;
using identity::Triangle;
enum Fabric{Plain=0,Silk=1001,Suede=1002,Metal=1003,BlackLeather=1004,BrownLeather=1005,Polyester=1006,Cotton=1007,Wool=1008,Linen=1009,Gold=1010,PinkDiamond=1011,Silver=1012,Wood=1013,Fur=1014,Jade=1015,Tiger=1016,Leopard=1017,Latex=1018,Brocade=1019,Satin=1020,Velvet=1021,Gauze=1022,Hemp=1023,Quilt=1024,Mail=1025,Iron=1026,Steel=1027,Bronze=1028,Copper=1029,Damascus=1030,Scales=1031};
inline constexpr int fabricCount=materials::count;
inline constexpr auto fabricNames=[]{
    std::array<const char*,fabricCount> names{};
    for(int i=0;i<fabricCount;++i)names[i]=materials::profiles[i].name;
    return names;
}();
inline Fabric fabricPreset(int n){return n>0&&n<fabricCount?Fabric(1000+n):Plain;}
inline bool underwear(const Part& p){return p.name.starts_with("INTERIOR - ");}
inline bool crimson(const Part& p){return p.name.starts_with("SOMBRA CARMESI - ");}
inline bool flower(const Part& p){return p.name.starts_with("SACRED FLOWERS - ");}
inline bool obsidian(const Part& p){return p.name.starts_with("VIGILIA OBSIDIANA - ");}
inline bool umbral(const Part& p){return p.name.starts_with("CORAZON UMBRIO - ");}
inline bool vespero(const Part& p){return p.name.starts_with("VESPERO - ");}
inline bool heraldic(const Part& p){return obsidian(p)||umbral(p)||vespero(p);}
inline constexpr float pi=3.14159265358979323846f;
inline constexpr Vec ink{.12f,.16f,.19f},jade{.17f,.40f,.35f},gold{.78f,.59f,.26f},wine{.48f,.15f,.19f},ivory{.85f,.80f,.66f},leather{.35f,.20f,.12f},wood{.48f,.29f,.13f},fur{.65f,.36f,.19f},pink{.64f,.34f,.36f},silver{.62f,.68f,.73f};
inline Vec local(int bone,Vec p){return blank::mul(blank::sub(p,blank::bones[bone].pivot),1.f/16);}
struct Builder{
    Part part;
    explicit Builder(const char* name):part{name,{}}{}
    void tri(int b,Vec a,Vec c,Vec d,Vec color){if(lowpoly::dot(lowpoly::cross(blank::sub(c,a),blank::sub(d,a)),lowpoly::cross(blank::sub(c,a),blank::sub(d,a)))<1.e-8f)return;part.triangles.push_back({b,{local(b,a),local(b,c),local(b,d)},color});}
    void quad(int b,Vec a,Vec c,Vec d,Vec e,Vec col){tri(b,a,c,d,col);tri(b,a,d,e,col);}
    void box(int b,Vec center,Vec size,Vec color){
        Vec q[8];for(int i=0;i<8;++i)q[i]={center.x+size.x*(i&1?.5f:-.5f),center.y+size.y*(i&2?.5f:-.5f),center.z+size.z*(i&4?.5f:-.5f)};
        constexpr int f[6][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};
        for(auto& a:f)quad(b,q[a[0]],q[a[1]],q[a[2]],q[a[3]],color);
    }
    // Elliptical stack around a vertical axis. All rings are closed.
    struct Ring{float y,rx,rz,cx=0,cz=0;};
    void rings(int b,std::initializer_list<Ring> list,Vec c,int sides=12,bool caps=true){
        std::vector<Ring> r(list);auto pt=[&](const Ring& a,int i){float t=2*pi*i/sides;return Vec{a.cx+a.rx*std::cos(t),a.y,a.cz+a.rz*std::sin(t)};};
        for(size_t k=1;k<r.size();++k)for(int i=0;i<sides;++i)quad(b,pt(r[k-1],i),pt(r[k-1],i+1),pt(r[k],i+1),pt(r[k],i),c);
        if(caps&&r.size()>1)for(int i=0;i<sides;++i){tri(b,{r.front().cx,r.front().y,r.front().cz},pt(r.front(),i+1),pt(r.front(),i),c);tri(b,{r.back().cx,r.back().y,r.back().cz},pt(r.back(),i),pt(r.back(),i+1),c);}
    }
    // Oriented polygonal tube; used for straps, tails, poles, feathers and horns.
    void rod(int b,Vec a,Vec d,float ra,float rb,Vec c,int sides=8){
        auto n=lowpoly::unit(blank::sub(d,a));auto x=lowpoly::unit(lowpoly::cross(n,std::abs(n.y)>.9f?Vec{1,0,0}:Vec{0,1,0}));auto z=lowpoly::cross(n,x);
        auto pt=[&](Vec p,float r,int i){float t=2*pi*i/sides;return blank::add(p,blank::add(blank::mul(x,r*std::cos(t)),blank::mul(z,r*std::sin(t))));};
        for(int i=0;i<sides;++i){Vec p=pt(a,ra,i),q=pt(a,ra,i+1),u=pt(d,rb,i),v=pt(d,rb,i+1);quad(b,p,q,v,u,c);tri(b,a,q,p,c);tri(b,d,u,v,c);}
    }
    void leaf(int b,Vec a,Vec m,Vec d,float width,Vec c){
        auto v=lowpoly::unit(lowpoly::cross(blank::sub(d,a),Vec{0,0,1}));auto l=blank::add(m,blank::mul(v,width)),r=blank::sub(m,blank::mul(v,width));
        Vec top=blank::add(m,{0,0,.16f}),bottom=blank::sub(m,{0,0,.16f});
        for(auto q:{top,bottom}){tri(b,a,l,q,c);tri(b,l,d,q,c);tri(b,d,r,q,c);tri(b,r,a,q,c);}
    }
    void add(identity::Catalog& c,size_t slot){c.parts[slot].push_back(std::move(part));}
};
inline Part fitted(const char* name,int slot,int style,Vec color){Part p{name,{}};p.fittedSlot=slot;p.style=style;p.garmentColor=color;return p;}
// Raised material patches are cut from the same triangulated shell as the cloth.
struct CutVertex{Vec p,n,offset;unsigned char joint=0;};
using Polygon=std::vector<CutVertex>;
template<class Distance> inline Polygon clipBy(Polygon in,Distance distance){
    Polygon out;
    if(in.empty())return out;
    for(size_t i=0;i<in.size();++i){
        auto u=in[i],v=in[(i+1)%in.size()];float du=distance(u),dv=distance(v);
        if(du>=0)out.push_back(u);
        if((du>0&&dv<0)||(dv>0&&du<0)){
            // Always intersect from inside to outside for identical shared edge vertices.
            if(du<0){std::swap(u,v);std::swap(du,dv);}
            auto at=[&](float t){return CutVertex{blank::mix(u.p,v.p,t),blank::mix(u.n,v.n,t),blank::mix(u.offset,v.offset,t),t<=.5f?u.joint:v.joint};};
            float t=du/(du-dv);
            // Curved necklines and leg openings need the root on the actual edge.
            if(std::abs(distance(at(t)))>.0001f){
                float a=0,b=1;
                for(int j=0;j<17;++j){
                    if(distance(at(t))>=0)a=t;else b=t;
                    t=(a+b)*.5f;
                }
                t=a;
            }
            out.push_back(at(t));
        }
    }
    return out;
}
inline Polygon clip(Polygon in,float a,float b,float c){
    return clipBy(std::move(in),[&](const CutVertex& v){return a*v.p.x+b*v.p.y+c;});
}
inline void relief(Builder& b,int bone,const Polygon& poly,Vec color,float lift,unsigned char channel=1){
    if(poly.size()<3)return;
    auto top=[&](CutVertex u){Vec d=blank::mul(lowpoly::unit(u.n),lift);u.p=blank::add(u.p,d);u.offset=blank::add(u.offset,d);return u;};
    auto base=[&](CutVertex u){Vec d=blank::mul(lowpoly::unit(u.n),-.035f);u.p=blank::add(u.p,d);u.offset=blank::add(u.offset,d);return u;};
    auto emit=[&](CutVertex a,CutVertex c,CutVertex d,Vec col){
        size_t first=b.part.triangles.size();b.tri(bone,a.p,c.p,d.p,col);
        if(b.part.triangles.size()!=first){auto& t=b.part.triangles.back();t.channel=channel;t.joints={a.joint,c.joint,d.joint};t.shellOffset={blank::mul(a.offset,1.f/16),blank::mul(c.offset,1.f/16),blank::mul(d.offset,1.f/16)};}
    };
    for(size_t i=1;i+1<poly.size();++i)emit(top(poly[0]),top(poly[i]),top(poly[i+1]),color);
    for(size_t i=0;i<poly.size();++i){auto a=poly[i],d=poly[(i+1)%poly.size()];emit(base(a),base(d),top(d),blank::mul(color,.68f));emit(base(a),top(d),top(a),blank::mul(color,.68f));}

}
inline Polygon band(Polygon p,float lo,float hi){return clip(clip(std::move(p),0,1,-lo),0,-1,hi);}
inline Polygon stripe(Polygon p,float slope,float center,float width){
    return clip(clip(std::move(p),1,-slope,-center+width),-1,slope,center+width);
}
inline Polygon diamond(Polygon p,float x,float y,float w,float h){
    for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})p=clip(std::move(p),a/w,b/h,1-a*x/w-b*y/h);
    return p;
}
using Mark=std::array<float,2>;
inline Polygon markClip(Polygon p,std::initializer_list<Mark> shape,float cx,float cy,float scale){
    if(shape.size()<3)return {};
    std::vector<Mark> xy(shape);float centerX=0,centerY=0;
    for(auto& q:xy){q={cx+q[0]*scale,cy+q[1]*scale};centerX+=q[0];centerY+=q[1];}
    centerX/=xy.size();centerY/=xy.size();
    for(size_t i=0;i<xy.size()&&!p.empty();++i){
        auto a=xy[i],b=xy[(i+1)%xy.size()];
        float nx=a[1]-b[1],ny=b[0]-a[0],c=-nx*a[0]-ny*a[1];
        if(nx*centerX+ny*centerY+c<0){nx=-nx;ny=-ny;c=-c;}
        p=clip(std::move(p),nx,ny,c);
    }
    return p;
}
inline void dragonCrest(Builder& b,int bone,const Polygon& face,float x,float y,float scale,Vec edge){
    auto shape=[&](std::initializer_list<Mark> points,float lift=.20f,Vec color=Vec{}){
        if(color.x==0&&color.y==0&&color.z==0)color=edge;
        relief(b,bone,markClip(face,points,x,y,scale),color,lift,1);
    };
    // Angular heraldic dragon mask: a forehead scale, two brows, horns,
    // cheek plates, muzzle, fangs and whiskers. Dark gaps form the eyes.
    shape({{0,1.50f},{.55f,.70f},{0,.12f},{-.55f,.70f}},.26f);
    for(float side:{-1.f,1.f}){
        auto horn=[&](std::initializer_list<Mark> points,float lift=.20f){std::vector<Mark> q;for(auto p:points)q.push_back({p[0]*side,p[1]});
            if(q.size()==3)shape({q[0],q[1],q[2]},lift);
            else if(q.size()==4)shape({q[0],q[1],q[2],q[3]},lift);
        };
        horn({{.34f,.78f},{1.48f,2.10f},{1.18f,.70f},{.74f,.36f}},.28f);
        horn({{.18f,.33f},{1.37f,.76f},{1.07f,.38f},{.47f,.15f}},.23f);
        horn({{1.32f,.25f},{1.68f,-.42f},{.70f,-1.14f},{.92f,-.41f}},.21f);
        horn({{.10f,-.15f},{.70f,-.30f},{.56f,-.72f},{.14f,-.66f}},.24f);
        horn({{.55f,-.89f},{.89f,-.76f},{.65f,-1.52f}},.20f);
        horn({{1.02f,-.59f},{1.95f,-.90f},{1.86f,-1.03f},{.91f,-.82f}},.16f);
        horn({{1.00f,.72f},{1.93f,1.22f},{1.41f,.55f}},.17f);
    }
    shape({{-.45f,-.82f},{.45f,-.82f},{.28f,-1.30f},{-.28f,-1.30f}},.24f);
    shape({{-.30f,-1.48f},{.30f,-1.48f},{0,-1.77f}},.20f);
}
inline void rubyCrest(Builder& b,int bone,const Polygon& face,float x,float y,float scale){
    constexpr Vec brass{.68f,.53f,.32f},ruby{.82f,.12f,.35f},rose{.98f,.39f,.56f};
    auto stamp=[&](std::initializer_list<Mark> shape,Vec color,float lift){relief(b,bone,markClip(face,shape,x,y,scale),color,lift,1);};
    // Heart silhouette is split into convex lobes and a pointed lower stone.
    stamp({{-1.04f,.27f},{-.83f,.90f},{-.36f,1.00f},{0,.58f},{0,-.94f}},brass,.18f);
    stamp({{1.04f,.27f},{.83f,.90f},{.36f,1.00f},{0,.58f},{0,-.94f}},brass,.18f);
    stamp({{-.85f,.25f},{-.68f,.72f},{-.33f,.80f},{0,.40f},{0,-.75f}},ruby,.30f);
    stamp({{.85f,.25f},{.68f,.72f},{.33f,.80f},{0,.40f},{0,-.75f}},rose,.30f);
    stamp({{-.67f,.63f},{-.32f,.69f},{-.14f,.42f},{-.51f,.30f}},rose,.36f);
    stamp({{0,.40f},{.59f,.24f},{0,-.75f}},blank::mul(ruby,.75f),.38f);
}
// A solid beveled jewel, not a projected decal. The entire stone shares
// one skeletal anchor and its facet positions never follow chest curvature.
inline void solidHeart(Builder& b,int bone,Vec center,float size,float direction,float backing=.16f){
    constexpr Vec brass{.68f,.53f,.32f},ruby{.82f,.12f,.35f},rose{.98f,.39f,.56f};
    constexpr Mark outline[]={{0,.56f},{-.37f,.88f},{-.81f,.81f},{-1,.27f},{-.76f,-.12f},{0,-.98f},{.76f,-.12f},{1,.27f},{.81f,.81f},{.37f,.88f}};
    auto at=[&](Mark p,float scale,float depth){return blank::add(center,{p[0]*size*scale,p[1]*size*scale,direction*depth*size});};
    size_t first=b.part.triangles.size();
    for(int i=0;i<10;++i){auto a=outline[i],c=outline[(i+1)%10];
        b.quad(bone,at(a,1.08f,-backing/size),at(c,1.08f,-backing/size),at(c,1,.12f),at(a,1,.12f),brass);
        b.tri(bone,at(c,1.08f,-backing/size),at(a,1.08f,-backing/size),at({0,0},1,-backing/size),brass);
        b.quad(bone,at(a,1,.12f),at(c,1,.12f),at(c,.84f,.19f),at(a,.84f,.19f),brass);
        b.tri(bone,at(a,.84f,.19f),at(c,.84f,.19f),at({0,.07f},1,.48f),i%3==0?rose:i%3==1?ruby:blank::mul(ruby,.72f));
    }
    for(size_t i=first;i<b.part.triangles.size();++i){auto& t=b.part.triangles[i];t.channel=1;t.rigidDetail=true;t.detailAnchor=local(bone,center);t.materialPreset=(i-first)%6==5?11:10;}
}
inline float surfaceDepth(const lowpoly::Mesh& body,float y,float halfHeight,float halfWidth,bool rear){
    float d=1.1f;
    for(auto& t:body)if(t.bone==4||t.bone==7||t.bone==33)
        for(auto v:t.points){auto q=anatomy::rest(t.bone,v);
            if(std::abs(q.y-y)<halfHeight&&std::abs(q.x)<halfWidth)d=std::max(d,rear?q.z:-q.z);}
    return d;
}
inline bool shellDepth(const std::vector<Triangle>& shell,float x,float y,float direction,float& depth){
    bool found=false;depth=-1.e6f;
    for(auto& t:shell){if(t.channel||t.rigidDetail)continue;auto a=anatomy::rest(t.bone,t.points[0]),b=anatomy::rest(t.bone,t.points[1]),c=anatomy::rest(t.bone,t.points[2]);
        float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);if(std::abs(den)<1.e-7f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/den,v=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/den,w=1-u-v;
        if(std::min({u,v,w})<-.0001f)continue;
        float d=direction*(u*a.z+v*b.z+w*c.z);
        if(!found||d>depth)depth=d;found=true;
    }return found;
}
// Small cached bind-space depth map. Unlike shellDepth, includes trims,
 // ornaments and rigid gems: they are real contact surfaces, not decorative holes.
struct ContactDepth {
    static constexpr int nx=41,ny=53;
    static constexpr float step=.25f,x0=-5.f,y0=19.f;
    std::array<float,nx*ny> front{},rear{};
    void add(Vec a,Vec b,Vec c){
        Polygon triangle{{a,{},{}},{b,{},{}},{c,{},{}}};
        int ax=std::max(0,int(std::floor((std::min({a.x,b.x,c.x})-x0)/step))),bx=std::min(nx-1,int(std::floor((std::max({a.x,b.x,c.x})-x0)/step)));
        int ay=std::max(0,int(std::floor((std::min({a.y,b.y,c.y})-y0)/step))),by=std::min(ny-1,int(std::floor((std::max({a.y,b.y,c.y})-y0)/step)));
        for(int y=ay;y<=by;++y)for(int x=ax;x<=bx;++x){
            float px=x0+x*step,py=y0+y*step;
            auto q=clip(clip(clip(clip(triangle,1,0,-px),-1,0,px+step),0,1,-py),0,-1,py+step);
            for(auto& v:q){auto i=y*nx+x;front[i]=std::max(front[i],-v.p.z);rear[i]=std::max(rear[i],v.p.z);}
        }
    }
    float depth(float x,float y,bool back)const{
        if(x<x0||y<y0||x>=x0+nx*step||y>=y0+ny*step)return 0;
        const auto& grid=back?rear:front;
        float fx=(x-x0)/step-.5f,fy=(y-y0)/step-.5f;
        int ix=int(std::floor(fx)),iy=int(std::floor(fy));
        auto sample=[&](int a,int b){return grid[std::clamp(b,0,ny-1)*nx+std::clamp(a,0,nx-1)];};
        float u=fx-ix,v=fy-iy;
        float blend=(sample(ix,iy)*(1-u)+sample(ix+1,iy)*u)*(1-v)+(sample(ix,iy+1)*(1-u)+sample(ix+1,iy+1)*u)*v;
        return std::max(blend,sample(int((x-x0)/step),int((y-y0)/step)));
    }
};
inline bool foreheadAccessory(const Part& p,size_t slot){
    return !identity::armor(p)&&(slot==9||slot==10)&&p.name.find("CUERN")==std::string::npos&&p.name.find("HORN")==std::string::npos&&p.name.find("DIADEMA")==std::string::npos&&p.name.find("PASADOR")==std::string::npos&&p.name.find("BRAZALET")==std::string::npos&&p.name.find("PROTECTORES")==std::string::npos;
}
inline void editTriangle(Triangle& t,Vec offset,Vec angles,float scale){
    auto linear=[&](Vec v){return blank::rotate(blank::mul(v,scale),angles);};
    t.detailAnchor=blank::add(linear(t.detailAnchor),offset);
    for(int i=0;i<3;++i){
        t.points[i]=blank::add(linear(t.points[i]),offset);
        t.shellOffset[i]=linear(t.shellOffset[i]);
    }
}
inline void placeForehead(std::vector<Triangle>& mesh,const lowpoly::Mesh& body,int bone=10){
    if(mesh.empty())return;
    Vec lo{100,100,100},hi{-100,-100,-100};
    for(auto& t:mesh)for(auto v:t.points){auto q=anatomy::rest(t.bone,v);lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)};hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)};}
    Vec center=blank::mix(lo,hi,.5f);center.z=hi.z;
    float top=-100,bottom=100,left=100,right=-100,front=100;
    for(auto& t:body)if(t.bone==bone)for(auto v:t.points){
        auto q=anatomy::rest(bone,v);
        top=std::max(top,q.y);bottom=std::min(bottom,q.y);
        left=std::min(left,q.x);right=std::max(right,q.x);front=std::min(front,q.z);
    }
    if(top<bottom)return;
    float x=(left+right)*.5f,y=bottom+(top-bottom)*(bone==10?.73f:.5f);
    float z=100;
    for(auto& t:body)if(t.bone==bone)for(auto v:t.points){
        auto q=anatomy::rest(bone,v);
        if(std::abs(q.y-y)<1.f&&std::abs(q.x-x)<1.4f)z=std::min(z,q.z);
    }
    Vec dest{x,y,(z==100?front:z)-.10f};float scale=std::min(1.f,1.55f/std::max({.1f,hi.x-lo.x,hi.y-lo.y}));
    for(auto& t:mesh){int b=t.bone;for(auto& v:t.points)v=local(bone,blank::add(dest,blank::mul(blank::sub(anatomy::rest(b,v),center),scale)));if(t.rigidDetail)t.detailAnchor=local(bone,blank::add(dest,blank::mul(blank::sub(anatomy::rest(b,t.detailAnchor),center),scale)));t.bone=bone;t.joints={};t.shellOffset={};}
}
inline void mountedHeart(Builder& b,const std::vector<Triangle>& shell,int bone,float x,float y,float size,float direction,float extra=0){
    float center=0;if(!shellDepth(shell,x,y,direction,center)||center<=0)return;
    // A fitted metal seat starts on the actual plate, not the deepest
    // unrelated vertex of the chest/hips. Gem remains a rigid faceted solid.
    float top=center,low=center;
    for(float dx:{-1.f,-.5f,0.f,.5f,1.f})for(float dy:{-.9f,-.45f,0.f,.45f,.9f}){float d;
        if(shellDepth(shell,x+dx*size,y+dy*size,direction,d)&&d>0){top=std::max(top,d);low=std::min(low,d);}}
    // A missing front edge can expose the opposite shell during sampling.
    // The mount may enter the plate, never tunnel through the entire torso.
    low=std::max({low,center-.62f,.28f});
    float base=top+.015f+extra;
    size_t first=b.part.triangles.size();
    solidHeart(b,bone,{x,y,direction*base},size,direction,base-low+.23f);
    for(size_t i=first;i<b.part.triangles.size();++i)b.part.triangles[i].detailAnchor=local(bone,{x,y,direction*center});
}
inline bool necklace(const Part& p){return p.name=="COLLAR DE JADE"||p.name=="AMULETO LUNAR";}
// A hanging armor skirt is a separate hollow envelope, never a copy of
// the thighs. Sample hip dimensions from the actual body, then flare.
struct SkirtShape {
    float wx=2.6f,wz=1.7f,hx=3.5f,hz=2.3f;
    Vec point(float a,float t,float extra=0)const{
        float blend=std::min(1.f,t/.42f);
        // Take the widest hip section as a minimum; gravity continues the
        // fall almost vertically, rather than making a second bulging hip.
        float rx=wx+(hx-wx)*blend+.70f*t+extra;
        float rz=wz+(hz-wz)*blend+.42f*t+extra;
        return {rx*std::sin(a),19.65f-8.0f*t,rz*std::cos(a)};
    }
};
inline SkirtShape skirtShape(const lowpoly::Mesh& body,bool under){
    SkirtShape q;
    for(const auto& t:body)if(t.bone==4||t.bone==33||t.bone==36||t.bone==39)
        for(auto v:t.points){auto p=anatomy::rest(t.bone,v);
            if(p.y>19.4f&&p.y<21.f){q.wx=std::max(q.wx,std::abs(p.x));q.wz=std::max(q.wz,std::abs(p.z));}
            if(p.y>14.f&&p.y<19.5f){q.hx=std::max(q.hx,std::abs(p.x));q.hz=std::max(q.hz,std::abs(p.z));}
        }
    float pad=under?.48f:.32f;q.wx+=pad;q.wz+=pad;q.hx=std::max(q.wx,q.hx+pad);q.hz=std::max(q.wz,q.hz+pad);
    return q;
}
inline materials::DrapeProfile drapeProfile(const lowpoly::Mesh& body,const appearance::Appearance& look,int glutes,int muscle,int fat){
    materials::DrapeProfile d;d.height=look.morph[appearance::Height];
    auto base=skirtShape(body,true);
    auto w=appearance::deform({base.wx,19.65f,base.wz},look);
    auto h=appearance::deform({base.hx,16.3f,base.hz},look);
    d.waist={w.x,w.z,w.z};d.hip={h.x,h.z,h.z};
    std::vector<Vec> samples;
    for(const auto& t:body)if(t.bone==4||t.bone==33||t.bone==36||t.bone==39)for(auto v:t.points){
        auto r=anatomy::rest(t.bone,v);if(r.y<14.f||r.y>21.f)continue;
        auto shaped=secondary::gluteVolume(v,t.bone,glutes,look.body);
        shaped=morphology::compose(t.bone,shaped,muscle,fat);
        auto q=appearance::deform(anatomy::rest(t.bone,shaped),look);samples.push_back(q);
        auto& extent=r.y>=19.65f?d.waist:d.hip;
        extent.x=std::max(extent.x,std::abs(q.x)*1.07f+.35f);
        if(q.z>=0)extent.z=std::max(extent.z,q.z*1.10f+.40f);
        else extent.y=std::max(extent.y,-q.z*1.07f+.35f);
    }
    d.hip={std::max(d.waist.x,d.hip.x),std::max(d.waist.y,d.hip.y),std::max(d.waist.z,d.hip.z)};
    // Fit independent angular sectors to the actual anatomy. A wide rear
    // hip does not inflate the front and lateral radius of the whole skirt.
    for(int i=0;i<d.sectors;++i){
        float a=(float(i)/d.sectors-.5f)*2*pi,x=std::sin(a),z=std::cos(a);
        auto radius=[&](Vec r){return 1.f/std::hypot(x/r.x,z/(z>=0?r.z:r.y));};
        d.waistArc[i]=radius(d.waist)*.96f;d.hipArc[i]=std::max(d.waistArc[i],radius(d.hip)*.88f);
    }
    d.directional=true;
    for(auto q:samples){
        float drop=19.65f-(q.y+.2f)/d.height+.2f;
        if(drop<.15f)continue;
        float angle=std::atan2(q.x,q.z),index=(angle/(2*pi)+.5f)*d.sectors;
        int bin=int(std::floor(index));
        for(int j=-1;j<=2;++j){
            int i=(bin+j+d.sectors)%d.sectors;float dist=std::abs(index-(bin+j));
            float needed=std::hypot(q.x,q.z)+.17f-.12f*std::max(0.f,dist-1.f);
            float t=std::min(1.f,drop/2.4f),flare=.055f*drop;
            if(t<.28f){d.waistArc[i]=std::max(d.waistArc[i],needed-flare);d.hipArc[i]=std::max(d.hipArc[i],d.waistArc[i]);}
            else d.hipArc[i]=std::max(d.hipArc[i],d.waistArc[i]+(needed-flare-d.waistArc[i])/t);
        }
    }
    // Gentle transitions between neighboring sectors, preserving clearance.
    auto wArc=d.waistArc,hArc=d.hipArc;
    for(int i=0;i<d.sectors;++i){
        int l=(i+d.sectors-1)%d.sectors,r=(i+1)%d.sectors;
        d.waistArc[i]=std::max(wArc[i],(wArc[l]+2*wArc[i]+wArc[r])*.25f);
        d.hipArc[i]=std::max({hArc[i],(hArc[l]+2*hArc[i]+hArc[r])*.25f,d.waistArc[i]});
    }
    return d;
}
// A belt passes through a hollow bridge sewn at both ends, not a
// solid block across the waist. Loops follow the same pelvis as the garment.
inline void beltLoops(Builder& b,float rx,float rz,float y,Vec color){
    for(int i=0;i<6;++i){
        float a=(i+.5f)*2*pi/6;
        auto pt=[&](float side,float dy,float lift){return Vec{(rx+lift)*std::sin(a+side),y+dy,(rz+lift)*std::cos(a+side)};};
        size_t start=b.part.triangles.size();
        auto band=[&](float y0,float y1,float a0,float a1){b.quad(33,pt(-.065f,y0,a0),pt(.065f,y0,a0),pt(.065f,y1,a1),pt(-.065f,y1,a1),color);};
        band(-.76f,-.48f,.02f,.40f);band(-.48f,.48f,.40f,.40f);band(.48f,.76f,.40f,.02f);
        for(size_t j=start;j<b.part.triangles.size();++j)b.part.triangles[j].materialPreset=4;
    }
}
inline bool hood(const Part& p,size_t slot){return slot==8&&!p.mpm&&p.name.find("CAPUCHA")!=std::string::npos;}
inline void faulds(Builder& b,const Part& p,const lowpoly::Mesh& body,bool under){
    auto shape=skirtShape(body,under);
    Vec trim=umbral(p)?Vec{.68f,.53f,.32f}:Vec{.34f,.38f,.43f};
    auto ring=[&](float a,float t,float offset=0.f){return shape.point(a,t,offset);};
    auto quad=[&](Vec a,Vec c,Vec d,Vec e,Vec color,int channel){
        auto first=b.part.triangles.size();b.quad(33,a,c,d,e,color);
        for(size_t i=first;i<b.part.triangles.size();++i)b.part.triangles[i].channel=static_cast<unsigned char>(channel);
    };
    for(int i=0;i<36;++i)for(int r=0;r<8;++r){
        float a=2*pi*i/36,z=2*pi*(i+1)/36,t=r*.12f,u=(r+1)*.12f;
        size_t first=b.part.triangles.size();
        quad(ring(a,t,-.09f),ring(z,t,-.09f),ring(z,u,-.09f),ring(a,u,-.09f),blank::mul(p.garmentColor,.65f),0);
        for(size_t j=first;j<b.part.triangles.size();++j)b.part.triangles[j].materialPreset=8;
    }
    // Long articulated panels: constant-depth seams, a continuous silhouette,
    // narrow gold edges and shallow overlapping lame joints.
    for(int i=0;i<12;++i){
        float center=2*pi*(i+.5f)/12,span=pi/12;
        auto panel=[&](float u,float t,float lift=0.f){
            float a=center+span*u*(1.f-.07f*t);
            float end=t>.91f?(t-.91f)/.09f:0;
            auto q=ring(a,t,.11f+.08f*(1-u*u)+lift);
            q.y+=end*.42f*std::abs(u);
            return q;
        };
        for(int k=0;k<9;++k){
            float t=k/9.f,u=(k+1)/9.f;
            for(int j=0;j<4;++j){
                float x=-1+j*.5f,y=x+.5f;
                quad(panel(x,t),panel(y,t),panel(y,u),panel(x,u),p.garmentColor,0);
            }
            for(float side:{-1.f,1.f})
                quad(panel(side,t,.018f),panel(side*.94f,t,.018f),panel(side*.94f,u,.018f),panel(side,u,.018f),trim,1);
        }
        for(float t:{.34f,.67f})for(int j=0;j<4;++j){
            float x=-1+j*.5f,y=x+.5f;
            quad(panel(x,t-.018f,.025f),panel(y,t-.018f,.025f),panel(y,t,.025f),panel(x,t,.025f),trim,1);
        }
    }
    beltLoops(b,shape.wx,shape.wz,19.65f,trim);
}
inline void smoothGorget(Builder& b,const Part& p,const lowpoly::Mesh& body,bool under){
    float rx=1.1f,rz=.92f;
    for(auto& t:body)if(t.bone==7)for(auto v:t.points){auto q=anatomy::rest(7,v);if(q.y<31.05f){rx=std::max(rx,std::abs(q.x));rz=std::max(rz,std::abs(q.z));}}
    float pad=under?.28f:.18f;rx+=pad;rz+=pad;
    Vec trim=(umbral(p)||flower(p))?gold:silver;
    // Closed continuous band, rounded flared lip at both ends; no head triangles.
    b.rings(7,{{29.94f,rx+.24f,rz+.17f},{30.15f,rx+.05f,rz+.05f},{30.52f,rx,rz},{30.82f,rx+.02f,rz+.02f},{31.02f,rx+.12f,rz+.10f}},p.garmentColor,32,false);
    for(float y:{30.02f,30.86f}){size_t first=b.part.triangles.size();b.rings(7,{{y,rx+.22f,rz+.18f},{y+.14f,rx+.22f,rz+.18f}},trim,32,false);
        for(size_t k=first;k<b.part.triangles.size();++k)b.part.triangles[k].channel=1;}
}
inline void umbralMask(Builder& b,const lowpoly::Mesh& body){
    // Continuous fitted shell from the chin to beneath the eyes, with an
    // inset gold brow rim and centre ornament. Sample the actual head mesh.
    std::vector<Triangle> head;
    float bottom=100,top=0,width=0;
    for(auto& t:body)if(t.bone==10){head.push_back({10,t.points,{}});for(auto v:t.points){auto q=anatomy::rest(10,v);bottom=std::min(bottom,q.y);top=std::max(top,q.y);width=std::max(width,std::abs(q.x));}}
    if(head.empty())return;
    const int cols=24,rows=12;float height=top-bottom;
    auto point=[&](int c,int r,float extra=0.f){
        float u=2.f*c/cols-1.f,t=float(r)/rows;
        float edge=std::abs(u);
        float y=bottom+height*(.015f+.088f*edge+(.408f-.046f*edge)*t);
        // Measure the jaw at this row. Keep cheek wings on the face even
        // when its width contracts sharply towards the chin.
        float lo=0,hi=width,d=0;
        for(int k=0;k<10;++k){
            float x=(lo+hi)*.5f;
            if(shellDepth(head,u<0?-x:x,y,-1,d))lo=x;else hi=x;
        }
        float x=u*lo*(.86f+.09f*t+.035f*std::max(0.f,5*t-4));
        float support=0;
        for(float h:{y,y+.085f})for(float f:{1.f,.96f})
            if(shellDepth(head,x*f,h,-1,d))support=std::max(support,d);
        return Vec{x,y,-support-.13f-extra-.24f*(1-edge)};
    };
    std::array<std::array<Vec,cols+1>,rows+1> grid{};
    for(int r=0;r<=rows;++r)for(int c=0;c<=cols;++c)grid[r][c]=point(c,r);
    for(int r=0;r<rows;++r)for(int c=0;c<cols;++c){
        int dx=std::abs(2*c+1-cols);
        bool edge=(r>=9&&r<=10&&dx<20)||(r>0&&r<=6&&dx>1&&dx<17-2*r);
        size_t first=b.part.triangles.size();
        b.quad(10,grid[r][c],grid[r][c+1],grid[r+1][c+1],grid[r+1][c],edge?gold:Vec{.10f,.12f,.15f});
        if(edge)for(size_t i=first;i<b.part.triangles.size();++i)b.part.triangles[i].channel=1;
    }
}
inline void umbralHood(Builder& b,const Part& p,const lowpoly::Mesh& body){
    float top=31.f,bottom=40.f,rx=0,loZ=0,hiZ=0;
    std::vector<Vec> head;
    for(auto& t:body)if(t.bone==10)for(auto v:t.points){auto q=anatomy::rest(10,v);head.push_back(q);rx=std::max(rx,std::abs(q.x));loZ=std::min(loZ,q.z);hiZ=std::max(hiZ,q.z);top=std::max(top,q.y);bottom=std::min(bottom,q.y);}
    if(head.empty())return;
    const float cz=(loZ+hiZ)*.5f-.15f;
    struct Ring{float y,x,z,c,opening;int bone;};
    std::vector<Ring> r={{28.70f,2.55f,2.03f,.05f,pi,4},{29.65f,2.24f,1.95f,.02f,pi,7},{30.35f,1.96f,1.85f,cz,2.05f,7}};
    constexpr int rows=18,sides=48;
    const float first=bottom-.30f,last=top+.90f;
    // A single smooth cowl, rather than independently fitted rings. Fit a
    // continuous dome around the entire skull and taper it into the neckline.
    auto silhouette=[](float u){
        if(u<=.48f)return .68f+.32f*anatomy::ease(u/.48f);
        float t=(u-.48f)/.52f;
        return std::sqrt(std::max(0.f,1.f-t*t));
    };
    float rz=std::max(hiZ-cz,cz-loZ),scale=1.f;
    for(auto q:head){
        float u=std::clamp((q.y-first)/(last-first),0.f,.999f);
        scale=std::max(scale,std::hypot(q.x/std::max(rx,.1f),(q.z-cz)/std::max(rz,.1f))/std::max(.15f,silhouette(u)));
    }
    float sx=rx*scale+.35f,sz=rz*scale+.46f;
    for(int k=0;k<rows;++k){
        float u=k/float(rows),y=first+(last-first)*u,f=silhouette(u);
        float opening=2.04f+.06f*std::sin(u*pi)+1.19f*anatomy::ease((u-.43f)/.38f);
        // A slightly projecting brow casts a shadow without a rigid visor.
        float brow=.25f*anatomy::band(u,.66f,.28f);
        r.push_back({y,sx*f,sz*f+brow,cz-brow*.55f,std::min(pi,opening),10});
    }
    r.push_back({last,0.f,0.f,cz,pi,10});
    auto at=[&](int row,int i,float inset=0.f){auto a=r[row];float angle=(i/float(sides)*2-1)*a.opening;return Vec{(a.x-inset)*std::sin(angle),a.y,a.c+(a.z-inset)*std::cos(angle)};};
    auto tr=[&](int a,int ai,int c,int ci,int d,int di,Vec color,int channel,float inset=0.f){
        size_t k=b.part.triangles.size();b.tri(r[a].bone,at(a,ai,inset),at(c,ci,inset),at(d,di,inset),color);
        if(b.part.triangles.size()>k){auto& t=b.part.triangles.back();t.joints={static_cast<unsigned char>(r[a].bone),static_cast<unsigned char>(r[c].bone),static_cast<unsigned char>(r[d].bone)};t.channel=channel;}
    };
    for(int row=0;row+1<int(r.size());++row)for(int i=0;i<sides;++i){
        Vec color=blank::mul(p.garmentColor,.94f+.06f*std::cos(i*.55f));
        tr(row,i,row,i+1,row+1,i+1,color,0);tr(row,i,row+1,i+1,row+1,i,color,0);
        // Same skinning at both sides of the gold-bound opening, no loose rods.
        if(row>=2&&row+1<int(r.size())-1&&r[row].opening<pi-.03f&&(i==0||i==sides-1)){
            int edge=i==0?0:sides,inner=i==0?1:sides-1;
            tr(row,edge,row+1,edge,row+1,inner,gold,1,-.035f);
            tr(row,edge,row+1,inner,row,inner,gold,1,-.035f);
        }
    }
}
// Closed chamfered boot envelope, measured from the actual foot instead of
// the toes. The broad outsole extends beneath the entire original mesh.
inline float bootTop(const Part& p){return p.style==0?2.60f:p.style==1?4.85f:7.45f;}
inline void footwear(Builder& b,const Part& p,const lowpoly::Mesh& body,bool under){
    bool armor=identity::armor(p);
    for(int bone:{38,41}){
        Vec lo{100,100,100},hi{-100,-100,-100};
        for(auto& t:body)if(t.bone==bone)for(auto q:t.points){
            q=anatomy::rest(bone,q);
            lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)};
            hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)};
        }
        if(lo.x>hi.x)continue;
        float x=(lo.x+hi.x)*.5f,z=(lo.z+hi.z)*.5f,pad=under?.56f:(armor?.28f:.24f);
        float rx=(hi.x-lo.x)*.5f+pad,rz=(hi.z-lo.z)*.5f+pad+.07f;
        auto ring=[&](float y,float a,float d,float cx,float cz){
            std::array<Vec,8> points{};constexpr float ux[]={-.72f,.72f,1,1,.72f,-.72f,-1,-1},uz[]={-1,-1,-.73f,.73f,1,1,.73f,-.73f};
            for(int i=0;i<8;++i)points[i]={cx+ux[i]*a,y,cz+uz[i]*d};return points;
        };
        auto sole=ring(lo.y-.26f,rx,rz,x,z),rim=ring(lo.y+.15f,rx,rz,x,z);
        auto vamp=ring(lo.y+1.08f,rx*.96f,rz*.96f,x,z);
        // Sample the exact calf cross-section, not its global bounds.
        auto calf=[&](float y,float extra){
            Vec min{100,100,100},max{-100,-100,-100};
            for(auto& t:body)if(t.bone==bone-1||t.bone==bone)for(int k=0;k<3;++k){
                Vec a=anatomy::rest(t.bone,t.points[k]),d=anatomy::rest(t.bone,t.points[(k+1)%3]);
                if((a.y<=y&&d.y>=y)||(d.y<=y&&a.y>=y)){
                    float u=std::abs(a.y-d.y)<1e-6f?0.f:(y-a.y)/(d.y-a.y);Vec q=blank::mix(a,d,u);
                    min.x=std::min(min.x,q.x);max.x=std::max(max.x,q.x);min.z=std::min(min.z,q.z);max.z=std::max(max.z,q.z);
                }
            }
            if(min.x>max.x)return ring(y,.85f+extra,.83f+extra,x,0);
            return ring(y,(max.x-min.x)*.55f+extra,(max.z-min.z)*.55f+extra,(min.x+max.x)*.5f,(min.z+max.z)*.5f);
        };
        auto ankle=calf(2.15f,pad+.11f);
        auto connect=[&](auto a,auto d,Vec c,int channel){
            size_t first=b.part.triangles.size();
            for(int i=0;i<8;++i){int j=(i+1)%8;b.quad(bone,a[i],a[j],d[j],d[i],c);}
            for(size_t i=first;i<b.part.triangles.size();++i){auto& t=b.part.triangles[i];t.channel=static_cast<unsigned char>(channel);
                for(int k=0;k<3;++k)if(anatomy::rest(bone,t.points[k]).y>2.15f)t.joints[k]=static_cast<unsigned char>(bone-1);}
        };
        size_t first=b.part.triangles.size();
        for(int i=0;i<8;++i)b.tri(bone,{x,lo.y-.26f,z},sole[(i+1)%8],sole[i],ink);
        for(size_t i=first;i<b.part.triangles.size();++i)b.part.triangles[i].channel=1;
        connect(sole,rim,obsidian(p)?Vec{.29f,.31f,.35f}:leather,1);connect(rim,vamp,p.garmentColor,0);connect(vamp,ankle,p.garmentColor,0);
        // One welded shaft from ankle to cuff; no independent skin-offset leg shell.
        float top=bootTop(p);auto prev=ankle;
        for(float y=2.65f;y<top-.45f;y+=.85f){auto next=calf(y,pad+.14f);connect(prev,next,p.garmentColor,0);prev=next;}
        auto cuff=calf(top-.30f,pad+.16f),end=calf(top,pad+.15f),inner=calf(top,-.025f);
        connect(prev,cuff,p.garmentColor,0);connect(cuff,end,crimson(p)?wine:obsidian(p)?Vec{.32f,.35f,.39f}:leather,1);connect(end,inner,p.garmentColor,0);
    }
}
// Shared edge lines for cut and contrasting binding in body space.
// Measure the underside on the bind mesh. A thigh vertex close to the
// midline can be well below the actual junction, especially on narrow rigs.
inline float inseamHeight(const lowpoly::Mesh& body){
    float bottom=22.f;
    for(const auto& t:body){
        if(t.bone!=33&&t.bone!=4&&t.bone!=36&&t.bone!=39)continue;
        Vec a=anatomy::rest(t.bone,t.points[0]);
        Vec u=blank::sub(anatomy::rest(t.bone,t.points[1]),a);
        Vec v=blank::sub(anatomy::rest(t.bone,t.points[2]),a);
        float det=u.x*v.z-u.z*v.x;
        if(std::abs(det)<1.e-8f)continue;
        float x=.01f-a.x;
        float i=(x*v.z+a.z*v.x)/det,j=(-a.z*u.x-x*u.z)/det;
        if(i<0||j<0||i+j>1)continue;
        float y=a.y+i*u.y+j*v.y;
        if(y>16.5f)bottom=std::min(bottom,y);
    }
    return bottom<22.f?bottom:20.f;
}
inline std::pair<float,float> innerEdges(int style,Vec c,float seam){
    // Keep a short, flat central section. Blend into the leg arc and
    // leave more coverage on the seat than on the front of the thigh.
    float x=std::clamp((std::abs(c.x)-.28f)/3.15f,0.f,1.f);
    float front=anatomy::ease(.5f-.45f*c.z);
    float side=21.65f,waist=23.36f;
    switch(style){
        case 33:side=21.48f;waist=23.60f;break;
        case 34:return {seam-1.42f+.34f*x*x,23.4f};
        case 35:side=22.13f;waist=22.86f+.44f*x;break;
        case 36:side=21.f;waist=23.12f;break;
        case 37:side=22.57f;waist=23.61f;break;
        case 38:side=22.24f;waist=22.98f+.43f*x;break;
    }

    float bias=style==38?.12f+.15f*front:(front-.5f)*.40f;
    float arc=anatomy::ease(x+3.f*bias*x*(1-x));
    float center=seam-.38f;
    return {center+(side-center)*std::clamp(arc,0.f,1.f),waist};
}
struct HemRange {float lo=-100,hi=100;};
inline HemRange pattern(const Part& p,int b,Vec v,float seam=20.f){
    // Clip the whole panel in bind space. Skinning weights only control motion.
    // Round the neckline near the centerline and carry sleeves across the
    // shoulder cap. Only the sports band has a strapless upper edge.
    float collar=30.03f+1.32f*anatomy::ease((std::abs(v.x)-.32f)/1.32f);
    if(identity::armor(p))collar+=.28f;
    if(!p.fittedSlot&&(flower(p)||underwear(p)||p.style==1)){
        bool arm=b==15||b==21;
        float hem=flower(p)?23.2f:underwear(p)&&p.style==31?24.f:lowpoly::waistY;
        float cuff=flower(p)?27.25f:26.85f;
        return {arm?cuff:hem,underwear(p)&&p.style==31?28.4f:collar};
    }
    if(underwear(p)){
        if(!p.fittedSlot)return p.style==31?HemRange{24,28.4f}:HemRange{lowpoly::waistY,collar};
        if(p.style==30||p.style>=33){auto [lo,hi]=innerEdges(p.style,v,seam);return {lo,hi};}
        return {p.style==31?16.35f:13.05f,23.36f};
    }
    
    if(p.fittedSlot==0)return {(b==16||b==22)?-100.f:lowpoly::waistY,collar};
    if(p.fittedSlot==10){
        if(p.style==0)return flower(p)?HemRange{22.9f,26.7f}:HemRange{25.9f,100};
        if(p.style==1)return {flower(p)?17.84f:18.2f,23.1f};
        return {-100,18.65f};
    }
    if(p.fittedSlot==14)return flower(p)?HemRange{19.18f,21.45f}:HemRange{19.25f,20.6f};
    if(p.fittedSlot==1){
        if(!flower(p)&&!heraldic(p))return {p.style==1?12.85f:2.3f,lowpoly::waistY};
        if(b==36||b==39){
            if(flower(p))return {-100,11.65f};
            if(heraldic(p))return p.name.ends_with("MUSLERAS")?HemRange{10.9f,100}:HemRange{-100,11.2f};
        }
    }
    if(p.fittedSlot==15)return {-100,flower(p)?31.1f:31.2f};
    return {};
}
// Skin is culled only under complete triangles. Partial triangles are clipped
// separately for the garment, keeping the exposed part of the body intact.
inline bool covers(const Part& p,const lowpoly::Triangle& t,bool partial=false,float seam=20.f){
    int b=t.bone;
    bool arm=b==15||b==21,fore=b==16||b==22,thigh=b==36||b==39,shin=b==37||b==40;
    switch(p.fittedSlot){
    case 0:
        if(b!=4&&b!=33&&b!=7&&!(arm||(!flower(p)&&!underwear(p)&&p.style==2&&fore)))return false;
        break;
    case 1:
        if(underwear(p)){if(b!=33&&b!=4&&!thigh)return false;}
        else if(heraldic(p)||flower(p)){if(!thigh&&!(shin&&!p.name.ends_with("MUSLERAS")))return false;}
        else if(b!=33&&b!=4&&!thigh&&!(p.style!=1&&shin))return false;
        break;
    case 2:return b==38||b==41||(shin&&std::all_of(t.points.begin(),t.points.end(),[&](Vec q){return anatomy::rest(b,q).y<=bootTop(p)-.18f;}));
    case 10:
        if(p.style>=3||!(p.style==0?arm:fore||(p.style==2&&!flower(p)&&(b==17||b==23))))return false;
        break;
    case 14:if(!p.triangles.empty()||(b!=4&&b!=33))return false;break;
    case 15:if(b!=7||!(flower(p)||heraldic(p)))return false;break;
    default:return false;
    }
    bool above=false,below=false;
    for(size_t i=0;i<3;++i){
        Vec v=anatomy::rest(b,t.points[i]);
        auto limits=pattern(p,b,v,seam);
        if(!partial&&(v.y<limits.lo||v.y>limits.hi))return false;
        above|=v.y>=limits.lo;below|=v.y<=limits.hi;
    }
    return above&&below;
}
inline float fabricFreedom(const Part& p,size_t slot,Vec rest){
    if(underwear(p)||p.replacesLegs)return 0;
    if(p.mpm)return slot==0||slot==1?.14f:slot==3||slot==13?.25f:0.f;
    if(flower(p)){
        if(slot==3)return anatomy::ease((19.6f-rest.y)/4.7f);
        if(slot==1)return .24f*anatomy::ease((9.1f-rest.y)/4.4f);
        if(slot==10&&p.style==0)return .16f;
    }
    if(slot==13&&heraldic(p))return anatomy::ease((28.f-rest.y)/10.f);
    if(slot==3&&(heraldic(p)||crimson(p)))return .60f*anatomy::ease((19.6f-rest.y)/5.f);
    if(identity::armor(p))return 0;
    if(p.fittedSlot==0&&p.style==2)return .72f*anatomy::ease((std::abs(rest.x)-2.7f)/1.25f)*anatomy::band(rest.y,20.7f,3.3f);
    if(slot==0)return .32f*anatomy::band(rest.y,20.8f,2.2f)+.25f*anatomy::band(rest.y,19.5f,1.9f)*anatomy::ease((std::abs(rest.x)-2.5f)/1.2f)+.16f*anatomy::ease((std::abs(rest.x)-3.f)/2.f);
    if(p.fittedSlot==1&&p.style==2)return .68f*anatomy::band(rest.y,12.f,7.8f)*anatomy::ease((std::abs(rest.x)-.24f)/.8f);
    if(slot==1)return .32f*anatomy::band(rest.y,10.f,8.f);
    if(slot==2||slot==10)return .10f;
    if(hood(p,slot))return .12f*anatomy::ease((rest.y-30.f)/5.f);
    if(slot==3)return anatomy::ease((19.f-rest.y)/7.f);
    if(slot==13)return anatomy::ease((28.f-rest.y)/8.f);
    return 0;
}
inline float clearance(const Part& p,Vec rest,bool under){
    if(underwear(p))return .007f;
    if(identity::armor(p)){
        float offset=under?.036f:.020f;
        if(flower(p)){
            if(p.fittedSlot==1)offset+=.046f*anatomy::ease((9.25f-rest.y)/4.5f)*anatomy::ease((rest.y-3.7f)/1.3f);
            if(p.fittedSlot==14)offset=.018f+.018f*anatomy::ease((20.7f-rest.y)/1.5f);
            if(p.fittedSlot==10&&p.style==0)offset+=.024f*anatomy::band(rest.y,26.6f,1.6f);
        }
        if(heraldic(p)&&p.fittedSlot==10&&p.style==2)return rest.y<17.5f?.005f:.009f;
        if(heraldic(p)&&p.fittedSlot==10&&p.style==0)
            offset+=(umbral(p)?.049f:.034f)*anatomy::band(rest.y,28.2f,1.65f)*anatomy::ease((std::abs(rest.x)-3.6f)/1.2f);
        return offset;
    }
    float base=p.fittedSlot==0&&p.style==2?.013f:.011f;
    return base+.015f*fabricFreedom(p,size_t(p.fittedSlot),rest);
}
inline std::vector<Triangle> fit(const Part&,const lowpoly::Mesh&,bool under=false,bool hideRear=false,bool skirt=false);
inline void umbralCape(Builder& b,const Part& p,const lowpoly::Mesh& body,bool under,bool skirt){
    auto chestPart=fitted(obsidian(p)?"VIGILIA OBSIDIANA - PETO":"CORAZON UMBRIO - PETO",0,1,{.105f,.115f,.14f});
    chestPart.materialPrimary=3;chestPart.materialSecondary=10;
    const auto chest=fit(chestPart,body,under,true,false);
    const float top=28.35f,length=heraldic(p)?23.7f:p.name=="CAPA DE VIAJERO"?10.f:p.name=="CAPA LUNAR"?14.f:19.f;
    constexpr int rows=32,cols=24;
    auto hips=skirtShape(body,true);
    float sideX=2.28f,pinDepth=0;
    while(sideX>1.3f&&!shellDepth(chest,sideX,top,1,pinDepth))sideX-=.12f;
    if(pinDepth<=0)pinDepth=surfaceDepth(body,top,.8f,2.6f,true);
    std::array<float,rows+1> depth{};
    // Measure once per row. A continuous fabric envelope follows the upper
    // back, then falls over the outermost skirt and continues under gravity.
    for(int k=0;k<=rows;++k){
        float t=float(k)/rows,y=top-length*t,d=0;
        if(y>=20.f){
            if(!shellDepth(chest,0,y,1,d))d=surfaceDepth(body,y,1.0f,2.8f,true)+.32f;
            d+=.12f;
        }else{
            d=surfaceDepth(body,std::max(y,14.f),1.2f,4.f,true)+.25f;
            if(skirt){
                float st=std::clamp((19.65f-y)/8.f,0.f,1.f);
                float outer=hips.point(0,st,.36f).z;
                d=std::max(d,outer);
            }
        }
        depth[k]=d;
    }
    // Anticipate the hip by a few rows and keep the lower cape tangent to
    // the skirt rather than curling inwards under it.
    auto raw=depth;
    for(int k=1;k<=rows;++k){
        float d=raw[k];
        for(int j=std::max(0,k-3);j<=std::min(rows,k+3);++j)d=std::max(d,raw[j]-.28f*std::abs(j-k));
        depth[k]=d;
    }
    raw=depth;
    for(int k=1;k<rows;++k)depth[k]=std::max(raw[k],(raw[k-1]+2*raw[k]+raw[k+1])*.25f);
    auto point=[&](int j,int k){
        float u=2.f*j/cols-1,t=float(k)/rows,y=top-length*t;
        float x=u*(sideX+1.12f*anatomy::ease(t*1.45f));
        float z=depth[k]-.18f*u*u+.075f*std::cos(u*5*pi)*anatomy::ease(t*4);
        float seat=0;
        if(k<=3){
            if(!shellDepth(chest,u*sideX,top,1,seat))seat=pinDepth;
            z=seat+.08f+(z-seat-.08f)*anatomy::ease(k/3.f);
        }
        return Vec{x,y,z};
    };
    for(int j=0;j<cols;++j)for(int k=0;k<rows;++k){
        size_t first=b.part.triangles.size();bool edge=j==0||j==cols-1;
        b.quad(4,point(j,k),point(j+1,k),point(j+1,k+1),point(j,k+1),edge?(umbral(p)?gold:obsidian(p)?silver:gold):p.garmentColor);
        if(edge)for(size_t i=first;i<b.part.triangles.size();++i){b.part.triangles[i].channel=1;b.part.triangles[i].materialPreset=obsidian(p)?12:10;}
    }
    // Seat and jewel are a single rigid assembly embedded in the true
    // chest shell. The fabric's corners meet the same surface, behind them.
    for(float side:{-1.f,1.f}){
        if(umbral(p))mountedHeart(b,chest,4,side*sideX,top,.49f,1,.06f);
        else{float d=pinDepth;shellDepth(chest,side*sideX,top,1,d);if(d<=0)d=pinDepth;Vec a{side*sideX,top,d};size_t first=b.part.triangles.size();b.rod(4,a,blank::add(a,{0,0,.22f}),.37f,.29f,obsidian(p)?silver:gold,10);for(size_t i=first;i<b.part.triangles.size();++i){auto& t=b.part.triangles[i];t.rigidDetail=true;t.detailAnchor=local(4,a);t.channel=1;t.materialPreset=obsidian(p)?0:10;}}
    }
}
// The fitted shell and its relief share bind positions and follow all body morphs.
inline constexpr Vec gunmetal{.145f,.14f,.165f},polish{.54f,.53f,.56f},velvet{.27f,.045f,.145f};
inline void vesperoHand(Builder& b,bool shield){
    int bone=shield?17:23;
    auto at=[&](float x,float y,float z){return blank::add(blank::bones[bone].pivot,{x,y-1.2f,z});};
    if(shield){
        b.rod(bone,at(0,0,-1),at(0,0,1),.22f,.22f,leather);
        for(float s:{-1.f,1.f})b.rod(bone,at(0,0,s),at(1.8f,0,s),.17f,.17f,gunmetal);
        // Curved kite shield with a raised keel and swept double rim.
        auto pt=[&](float a,float r){
            float u=std::sin(a),v=std::cos(a);
            return at(1.75f+.72f*r*u+1.15f*(1-r*r),r*(v>0?5.2f:6.2f)*v,r*3.3f*u*(1+.23f*v));
        };
        for(int i=0;i<24;++i){
            float a=i*pi/12,d=(i+1)*pi/12;
            b.tri(bone,pt(0,0),pt(a,.77f),pt(d,.77f),{.065f,.065f,.08f});
            for(float r:{.77f,.84f,.96f}){
                float h=r<.8f?.84f:r<.9f?.96f:1.f;
                b.quad(bone,pt(a,r),pt(a,h),pt(d,h),pt(d,r),r==.84f?gunmetal:polish);
            }
            b.tri(bone,at(1.8f,0,0),pt(d,1),pt(a,1),gunmetal);
        }
        for(float s:{-1.f,1.f})b.rod(bone,pt(0,0),pt(s>0?0:pi,1),.34f,.05f,silver,6);
        b.rod(bone,at(2.8f,0,0),at(3.3f,0,0),.72f,.32f,gold,6);
    }else{
        auto axis=[&](float t){return at(-.37f*t,-.63f*t,-.68f*t);};
        b.rod(bone,axis(-2),axis(13),.18f,.24f,gunmetal);
        b.rod(bone,axis(-1.6f),axis(1.6f),.25f,.25f,leather);
        for(float t:{-2.f,1.6f,9.f,13.f})b.rod(bone,axis(t),axis(t+.35f),.39f,.33f,polish);
        b.rod(bone,axis(13),axis(14.5f),.45f,.025f,silver);
        Vec n=lowpoly::unit(blank::sub(axis(1),axis(0))),u=lowpoly::unit(lowpoly::cross(n,{0,1,0})),v=lowpoly::cross(n,u);
        for(int i=0;i<6;++i){
            float a=i*pi/3;
            Vec radial=blank::add(blank::mul(u,std::cos(a)),blank::mul(v,std::sin(a)));
            auto tip=[&](float t,float r){return blank::add(axis(t),blank::mul(radial,r));};
            for(float s:{-1.f,1.f}){
                auto ridge=blank::add(tip(11,.82f),blank::mul(lowpoly::cross(n,radial),s*.2f));
                b.tri(bone,axis(9),tip(9.7f,1.52f),ridge,silver);
                b.tri(bone,tip(9.7f,1.52f),tip(11,1.24f),ridge,gunmetal);
                b.tri(bone,tip(11,1.24f),tip(12.5f,1.65f),ridge,gunmetal);
                b.tri(bone,tip(12.5f,1.65f),axis(13.25f),ridge,polish);
                b.tri(bone,axis(9),ridge,axis(13.25f),gunmetal);
            }
        }
    }
    for(auto& t:b.part.triangles){t.channel=t.color.x>.3f;t.materialPreset=t.color.x>.65f?10:3;}
}
// Resolve along the original panel normal even after a boot crossed it
// between frames. A rounded guard band softens the edge of the projection.
struct BootSweep {
    std::array<Vec,16> centers{};
    void set(int leg,Vec toe,Vec ankle,Vec knee){
        for(int i=0;i<8;++i)centers[8*leg+i]=i<2?blank::mix(toe,ankle,i*.5f):blank::mix(ankle,knee,(i-2)*.16f);
    }
    Vec outside(Vec p,float side,float radius)const{
        float limit=side*p.z;
        for(auto c:centers){
            float x=p.x-c.x,y=p.y-c.y,d2=x*x+y*y;
            float gap=radius*radius-d2;
            if(gap>0)limit=std::max(limit,side*c.z+std::sqrt(gap));
            else if(gap>-2.f*radius-1.f){
                float w=anatomy::ease(1.f+radius-std::sqrt(d2));
                limit=std::max(limit,side*(p.z+(c.z-p.z)*w));
            }
        }
        p.z=side*limit;return p;
    }
};
inline float flowerClearance(float y,float pad){
    return anatomy::ease((y-11.5f)/2.6f)*anatomy::ease((21.f-y)/1.55f)*
        (.58f+pad*anatomy::ease((19.65f-y)/1.65f));
}
inline void vesperoSkirt(Builder& b,const lowpoly::Mesh& body,bool under){
    auto shape=skirtShape(body,under);
    // The two hems use the exact same vertices as the last yoke row.
    auto seam=[&](int k,int row){
        float a=k<=16?-1.43f+2.86f*k/16:
            k<=24?1.43f+(pi-.33f-1.43f)*(k-16)/8:
            k<=40?pi-.33f+.66f*(k-24)/16:
            pi+.33f+(pi-1.43f-.33f)*(k-40)/8;
        float drop=row*.17f;
        auto q=shape.point(a,std::max(0.f,drop-.55f)/8.f,.018f);
        q.y=20.2f-drop;return q;
    };
    for(int j=0;j<6;++j)for(int i=0;i<48;++i){
        bool edge=j==0||j==5;
        b.quad(33,seam(i,j),seam((i+1)%48,j),seam((i+1)%48,j+1),seam(i,j+1),edge?gold:gunmetal);
        for(int n=1;n<=2;++n){auto& f=b.part.triangles[b.part.triangles.size()-n];f.channel=edge;f.materialPreset=4;}
    }
    for(bool front:{false,true}){
        auto point=[&](float u,float t){
            auto root=seam((front?24:0)+int((u+1)*8),6);
            if(t==0)return root;
            float a=(front?pi:0.f)+u*(front?.33f:1.43f);
            float drop=(root.y-3.65f-std::abs(u)*(front?1.9f:2.4f))*t;
            auto q=shape.point(a,std::min(1.f,(19.65f-root.y+drop)/8),.045f+.16f*anatomy::ease(t*6));
            q.y=root.y-drop;
            q.z+=(front?-1:1)*(.13f*std::cos(u*9)*t+.3f*t);
            return q;
        };
        for(int j=0;j<22;++j)for(int i=-8;i<8;++i){
            float u=i/8.f,t=j/22.f;
            bool trim=i==-8||i==7||j==21||(front&&(j%5==2)&&j>3);
            b.quad(33,point(u,t),point(u+.125f,t),point(u+.125f,t+1.f/22),point(u,t+1.f/22),trim?gold:velvet);
            if(trim)for(int k=1;k<=2;++k){auto& f=b.part.triangles[b.part.triangles.size()-k];f.channel=1;f.materialPreset=1;}
        }
    }
}
inline constexpr Vec peony{.61f,.035f,.24f},plum{.32f,.018f,.125f},pearl{.98f,.935f,.89f},brocade{.96f,.72f,.29f};
inline void flowerCrown(Builder& b,const lowpoly::Mesh& body){
    float top=0,low=100,rx=0,rz=0;
    std::vector<Vec> head;
    for(auto& t:body)if(t.bone==10)for(auto v:t.points){
        auto q=anatomy::rest(10,v);top=std::max(top,q.y);low=std::min(low,q.y);head.push_back(q);
    }
    if(head.empty())return;
    size_t first=b.part.triangles.size();
    float y=low+.73f*(top-low),nearZ=100,farZ=-100;
    for(auto q:head)if(q.y>=y-.4f){
        rx=std::max(rx,std::abs(q.x));nearZ=std::min(nearZ,q.z);farZ=std::max(farZ,q.z);
    }
    float centerZ=(nearZ+farZ)*.5f;
    rz=(farZ-nearZ)*.5f;
    // Wrap a band around the actual horizontal sections of the skull.
    // Each column has its own depth instead of inflating the whole ellipse.
    auto crown=[&](int i,float h,float extra){
        float angle=pi*(i%24)/12,dx=std::sin(angle),dz=-std::cos(angle);
        float radius=0;
        for(size_t j=0;j<head.size();j+=3){
            Vec edge[2];int n=0;
            for(int k=0;k<3;++k){
                auto u=head[j+k],v=head[j+(k+1)%3];
                if((u.y<h)!=(v.y<h)&&n<2)edge[n++]=blank::mix(u,v,(h-u.y)/(v.y-u.y));
            }
            if(n!=2)continue;
            auto cross=[&](Vec v){return v.x*dz-(v.z-centerZ)*dx;};
            float a=cross(edge[0]),d=cross(edge[1]);
            if(a*d>0||std::abs(a-d)<1.e-6f)continue;
            auto v=blank::mix(edge[0],edge[1],a/(a-d));
            radius=std::max(radius,v.x*dx+(v.z-centerZ)*dz);
        }
        if(radius<.1f)radius=.9f*std::hypot(rx*dx,rz*dz);
        return Vec{dx*(radius+.13f+extra),h,dz*(radius+.13f+extra)};
    };
    for(int i=0;i<24;++i){
        auto at=[&](int k,int row){
            if(row==7)return Vec{rx*.65f*std::sin(pi*k/12),top+.22f,-rz*.65f*std::cos(pi*k/12)};
            float h=y+(top-y-.02f)*row/6;
            return crown(k,h,0);
        };
        for(int j=0;j<7;++j){
            size_t n=b.part.triangles.size();bool rim=j==0||j==5;
            b.quad(10,at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1),rim?brocade:plum);
            if(rim)for(;n<b.part.triangles.size();++n)b.part.triangles[n].channel=1;
        }
    }
    b.rings(10,{{top+.18f,rx*.68f,rz*.68f},{top+.53f,1.68f,1.83f},{top+1.4f,1.52f,1.72f},{top+2.16f,1.14f,1.34f},{top+2.58f,.52f,.72f}},pearl,20);
    for(float side:{-1.f,1.f}){
        auto pin=[&](float t){return Vec{side*t*(rx+1.05f),top+1.19f+1.12f*t*t*t,.18f};};
        for(int i=0;i<8;++i){
            size_t n=b.part.triangles.size();
            b.rod(10,pin(i/8.f),pin((i+1)/8.f),.24f-.026f*i,.214f-.026f*i,{.24f,.085f,.044f},7);
            for(;n<b.part.triangles.size();++n)b.part.triangles[n].materialPreset=13;
        }
        for(float x:{.25f,.63f}){
            Vec a{side*x,top+.5f,-1.86f+x*x*.32f},m{side*x*.8f,top+1.42f,-1.75f+x*x*.29f};
            b.rod(10,a,m,.055f,.065f,silver,5);
            b.rod(10,m,{side*x*.4f,top+2.49f,-.93f},.065f,.025f,silver,5);
        }
    }
    size_t start=b.part.triangles.size();
    for(int i=0;i<24;++i){
        auto pt=[&](int j){return crown(j,y+(j%2?.92f:.34f),.055f);};
        b.rod(10,pt(i),pt(i+1),.046f,.046f,brocade,5);
    }
    Vec center=crown(0,y+.52f,.14f);
    for(int i=0;i<6;++i){
        float a=i*pi/3;Vec d{.57f*std::sin(a),.57f*std::cos(a),0};
        b.leaf(10,center,blank::add(center,blank::mul(d,.6f)),blank::add(center,d),.18f,brocade);
    }
    b.rod(10,center,blank::add(center,{0,0,-.28f}),.27f,.15f,pink,8);
    for(float s:{-1.f,1.f}){
        Vec a=crown(s>0?5:19,y,0),d=blank::add(a,{s*.1f,-2.4f,-.1f});
        b.rod(10,a,d,.046f,.04f,brocade,5);
        b.rod(10,d,blank::add(d,{0,-.61f,0}),.19f,.045f,jade,6);
    }
    for(size_t i=start;i<b.part.triangles.size();++i)b.part.triangles[i].channel=1;
    for(size_t i=first;i<b.part.triangles.size();++i)
        for(auto& v:b.part.triangles[i].points)v.z+=centerZ/16.f;
}
// One periodic grid, including the belt seat. Panel divisions are inlaid
// into the surface so they share vertices during cloth simulation.
inline void panelSkirt(Builder& b,const lowpoly::Mesh& body,bool under,bool shadow){
    auto shape=skirtShape(body,under);
    constexpr int cols=64,rows=24;
    auto at=[&](int col,int row){
        int i=col%cols;
        float angle=2*pi*i/cols,t=float(row)/rows;
        float front=std::max(0.f,-std::cos(angle)),back=std::max(0.f,std::cos(angle));
        float length=shadow?6.15f+1.7f*front*front+2.15f*back*back:
            4.55f+1.25f*front*front+.85f*back*back;
        float drop=length*t;
        float flare=shadow?.18f*t:.04f*t;
        auto q=shape.point(angle,drop/8.f,flare);
        if(shadow){
            q.x-=std::sin(angle)*(.09f+.51f*t);
        }else{
            q.x-=std::sin(angle)*(.22f+.45f*t);
            q.z-=std::cos(angle)*(.23f+.22f*t);
        }
        q.y+=.16f;
        return q;
    };
    for(int i=0;i<cols;++i)for(int j=0;j<rows;++j){
        int panel=(i+8)/16%4,k=(i+8)%16;
        bool side=panel%2!=0;
        bool piping=k==0||j==rows-1||j==0;
        Vec color;
        if(shadow){
            bool border=k==1||k==15||j==rows-2||j==3;
            color=piping?gunmetal:border?wine:(side?ink:Vec{.29f,.035f,.07f});
            if(j==1||j==2)color=leather;
            if(j==2&&i%4==0)color=silver;
        }else{
            color=piping?brocade:side?((j==8||j==9||j==15||j==16)?peony:pearl):(j<5?peony:plum);
            if(!side&&j==18)color=brocade;
        }
        size_t n=b.part.triangles.size();
        b.quad(33,at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1),color);
        for(;n<b.part.triangles.size();++n){
            auto& f=b.part.triangles[n];f.channel=piping||(shadow&&color.x==wine.x);
            f.materialPreset=shadow?(piping?3:4):1;
        }
    }
}
inline void tailoredPanels(Builder& b,const Part& p,const lowpoly::Mesh& body,bool under){
    auto shape=skirtShape(body,under);
    bool split=p.style==20,wrap=p.style==21;
    int panels=split?2:wrap?1:8;
    for(int k=0;k<panels;++k){
        auto at=[&](float u,float t){
            float a=split?k*pi+u*(1.57f-.48f*t):wrap?pi+u*3.52f:k*pi/4+u*.405f;
            float drop=split?15.1f-1.8f*u*u:wrap?7.6f+2.4f*u:6.8f-.84f*std::abs(u);
            auto v=shape.point(a,t*drop/8,(wrap?.18f*(u+1):.12f)+.15f*t);
            if(!wrap&&!split){v.x*=1+.035f*t*(1-u*u);v.z*=1+.035f*t*(1-u*u);}
            return v;
        };
        int half=wrap?24:split?12:4;
        for(int i=-half;i<half;++i)for(int j=0;j<16;++j){
            float u=float(i)/half,w=float(i+1)/half,t=j/16.f,h=(j+1)/16.f;
            bool edge=i==-half||i==half-1||j==15||j==0;
            b.quad(33,at(u,t),at(w,t),at(w,h),at(u,h),edge?gold:p.garmentColor);
            for(int n=1;n<=2;++n)b.part.triangles[b.part.triangles.size()-n].channel=edge;
        }
    }
}
inline std::vector<Triangle> fit(const Part& p,const lowpoly::Mesh& body,bool under,bool hideRear,bool skirt){
    std::vector<Triangle> out;
    if(p.fittedSlot<0)return out;
    bool armored=identity::armor(p), forged=heraldic(p), lunar=p.fittedSlot==0&&p.style==2&&!p.materialPrimary;
    Builder raised("RAISED DETAILS");
    if(p.fittedSlot==3&&(flower(p)||crimson(p))){
        panelSkirt(raised,body,under,crimson(p));return raised.part.triangles;
    }
    if(p.fittedSlot==3&&p.style>=20&&p.style<=22){
        tailoredPanels(raised,p,body,under);return raised.part.triangles;
    }
    if(flower(p)){
        if(p.fittedSlot==8){flowerCrown(raised,body);return raised.part.triangles;}

        if(p.fittedSlot==15){smoothGorget(raised,p,body,under);return raised.part.triangles;}
        if(p.fittedSlot==2){
            footwear(raised,p,body,under);
            for(auto& f:raised.part.triangles)if(f.channel)f.color=brocade;
            return raised.part.triangles;
        }
    }
    if(vespero(p)){
        if(p.fittedSlot==10&&p.style>=3){vesperoHand(raised,p.style==3);return raised.part.triangles;}
        if(p.fittedSlot==3){vesperoSkirt(raised,body,under);return raised.part.triangles;}
        if(p.fittedSlot==10&&p.style<2)for(float side:{-1.f,1.f}){
            bool shoulder=p.style==0;int bone=(side>0?15:21)+(shoulder?0:1);
            float x=std::abs(blank::bones[bone].pivot.x);
            auto pt=[&](float dx,float y,float z){return Vec{side*(x+dx),y,z};};
            for(int j=0;j<3;++j){
                float y=shoulder?29.f-j*1.03f:22.6f-j*1.25f;
                float w=shoulder?3.45f-.24f*j:1.95f-.17f*j;
                Vec root=pt(-.5f,y-.6f,-1.18f),tip=pt(w,y+1.18f,0),mid=pt(w*.55f,y,-1.46f);
                raised.leaf(bone,root,mid,tip,shoulder?1.05f:.73f,gunmetal);
                raised.rod(bone,root,mid,.12f,.16f,polish,5);
                raised.rod(bone,mid,tip,.16f,.02f,silver,5);
                raised.tri(bone,root,tip,pt(.2f,y+.25f,1.32f),silver);
                raised.tri(bone,mid,pt(.2f,y-.9f,1.32f),tip,gunmetal);
            }
            if(shoulder){
                raised.leaf(bone,pt(-.65f,28,-1.52f),pt(-.2f,30,-1.15f),pt(.85f,32.55f,-.7f),.55f,silver);
                raised.rod(bone,pt(0,28,-1.42f),pt(0,28,-1.85f),.42f,.23f,gold,8);
            }
        }
        for(auto& t:raised.part.triangles)t.channel=t.color.x>.25f;
    }
    // Scale authored loose garments against actual body geometry before
    // applying the user's morphs / rig. Preserve silhouettes and material IDs.
    if(!forged&&(p.fittedSlot==3||p.fittedSlot==14)&&!p.triangles.empty()){
        auto shape=skirtShape(body,under);
        float shoulders=3.4f,back=2.0f;
        for(auto& t:body)if(t.bone==4||t.bone==15||t.bone==21)for(auto v:t.points){
            auto q=anatomy::rest(t.bone,v);if(q.y>26.f&&q.y<30.f){shoulders=std::max(shoulders,std::abs(q.x));back=std::max(back,q.z);}
        }
        auto mapped=[&](int bone,Vec v){auto q=anatomy::rest(bone,v);
            if(p.fittedSlot==13){q.x*=shoulders/4.2f;q.z+=back-2.0f;}
            else{q.x*=shape.wx/3.9f;q.z*=shape.wz/2.4f;}
            return local(bone,q);
        };
        out=p.triangles;for(auto& t:out){for(auto& v:t.points)v=mapped(t.bone,v);if(t.rigidDetail)t.detailAnchor=mapped(t.bone,t.detailAnchor);}
        return out;
    }
    if(hood(p,8)&&p.fittedSlot==8&&!umbral(p)){umbralHood(raised,p,body);return raised.part.triangles;}
    if(p.fittedSlot==13){umbralCape(raised,p,body,under,skirt);return raised.part.triangles;}
    if(p.fittedSlot==15&&forged){smoothGorget(raised,p,body,under);return raised.part.triangles;}
    if(p.fittedSlot==2){footwear(raised,p,body,under);return raised.part.triangles;}
    if(p.fittedSlot==3&&forged){faulds(raised,p,body,under);return raised.part.triangles;}
    if(p.fittedSlot==8&&umbral(p)){if(p.style==1)umbralMask(raised,body);else umbralHood(raised,p,body);return raised.part.triangles;}
    using Key=joints::Key;
    struct Shared{Vec normal{};int joint=-1;};
    const float seam=p.fittedSlot==1&&underwear(p)?inseamHeight(body):20.f;
    std::map<Key,Shared> vertices;
    for(auto& t:body)if(covers(p,t,true,seam))for(int i=0;i<3;++i){
        auto& v=vertices[joints::key(anatomy::rest(t.bone,t.points[i]))];
        v.normal=blank::add(v.normal,t.normals[i]);
        int joint=lowpoly::vertexBone(t.bone,t.joints[i]);
        if(v.joint<0||joint<v.joint)v.joint=joint;
    }
    struct Edge{int bone;Vec a,b,da,db;unsigned char ja,jb;};
    std::map<std::pair<Key,Key>,Edge> edges;
    auto key=[](Vec q){return joints::key(q);};
    auto addHem=[&](const Edge& e){
        // Turn the open neckline, armhole, cuffs and waist inwards.
        Vec ia=blank::sub(e.a,blank::mul(e.da,1.12f)),ib=blank::sub(e.b,blank::mul(e.db,1.12f));
        Triangle a{e.bone,{local(e.bone,e.a),local(e.bone,e.b),local(e.bone,ib)},p.garmentColor,{e.ja,e.jb,e.jb}};
        Triangle b{e.bone,{local(e.bone,e.a),local(e.bone,ib),local(e.bone,ia)},p.garmentColor,{e.ja,e.jb,e.ja}};
        Vec da=blank::mul(e.da,1.f/16),db=blank::mul(e.db,1.f/16);
        a.shellOffset={da,db,blank::mul(db,-.12f)};b.shellOffset={da,blank::mul(db,-.12f),blank::mul(da,-.12f)};
        if(forged){a.channel=b.channel=1;a.color=b.color={.30f,.33f,.38f};}
        out.push_back(a);out.push_back(b);
    };
    for(auto& t:body){
        if(!covers(p,t,true,seam))continue;
        int b=t.bone;float y=(t.points[0].y+t.points[1].y+t.points[2].y)/3*16+blank::bones[b].pivot.y;
        Triangle q{b,{},p.garmentColor,t.joints};q.skinSource=size_t(&t-body.data());size_t firstRelief=raised.part.triangles.size();Polygon surface;
        for(size_t i=0;i<3;++i){
            auto v=t.points[i],rest=anatomy::rest(b,v);auto& shared=vertices.at(key(rest));
            auto normal=lowpoly::unit(shared.normal);
            q.joints[i]=static_cast<unsigned char>(shared.joint);
            q.shellOffset[i]=blank::mul(normal,clearance(p,rest,under));
            // Do not let opposing inner-thigh shells cross the midline.
            auto& dx=q.shellOffset[i].x;
            if(p.fittedSlot==1&&!armored&&rest.x*dx<0)
                dx=std::copysign(std::min(std::abs(dx),.10f*std::abs(rest.x)/16.f),dx);
            q.points[i]=blank::add(v,q.shellOffset[i]);
            surface.push_back({anatomy::rest(b,q.points[i]),normal,blank::mul(q.shellOffset[i],16.f),q.joints[i]});
        }
        auto cut=[&](Polygon poly,bool lower,float inset=0.f){
            return clipBy(std::move(poly),[&](const CutVertex& v){
                Vec base=blank::sub(v.p,v.offset);auto h=pattern(p,b,base,seam);
                return (lower?base.y-h.lo:h.hi-base.y)-inset;
            });
        };
        surface=cut(cut(std::move(surface),true),false);
        if(surface.size()<3)continue;
        for(size_t i=0;i<surface.size();++i){
            auto& u=surface[i];auto& v=surface[(i+1)%surface.size()];
            Key ka=key(u.p),kb=key(v.p);if(kb<ka)std::swap(ka,kb);
            std::pair<Key,Key> pair{ka,kb};
            if(ka!=kb&&!edges.erase(pair))edges.emplace(pair,Edge{b,u.p,v.p,u.offset,v.offset,u.joint,v.joint});
        }
        auto emitSurface=[&](const Polygon& poly,Vec color,unsigned char channel){
            for(size_t i=2;i<poly.size();++i){
                auto f=q;f.channel=channel;f.color=color;
                size_t k=0;
                for(auto j:{size_t(0),i-1,i}){
                    auto& v=poly[j];f.points[k]=local(b,v.p);f.joints[k]=v.joint;
                    f.shellOffset[k++]=blank::mul(v.offset,1.f/16);
                }
                auto normal=lowpoly::cross(blank::sub(f.points[1],f.points[0]),blank::sub(f.points[2],f.points[0]));
                if(lowpoly::dot(normal,normal)>1.e-20f)out.push_back(f);
            }
        };
        bool topTrim=!lunar&&!armored&&!underwear(p)&&p.fittedSlot==0&&(b==4||b==7)&&!p.name.starts_with("VIGILIA - ")&&!p.name.starts_with("UMBRIO - ");
        bool waistTrim=p.fittedSlot==1&&!forged&&!crimson(p)&&!underwear(p);
        if(!flower(p)&&!crimson(p)&&!forged&&(p.fittedSlot==10||p.fittedSlot==14)){
            if(p.fittedSlot==14||std::abs(y-(p.style==0?27.4f:20.5f))>.7f){q.color=wine;q.channel=1;}
        }
        if(flower(p)){
            auto trim=[&](float lo,float hi){relief(raised,b,band(surface,lo,hi),brocade,.115f);};
            if(p.fittedSlot==0){
                trim(23.3f,23.72f);trim(28.85f,29.14f);
                if(surface[0].p.z+surface[1].p.z+surface[2].p.z<0){
                    for(float side:{-1.f,1.f}){
                        relief(raised,b,stripe(band(surface,25.6f,29.6f),side*.69f,-side*17.7f,.13f),brocade,.14f);
                        relief(raised,b,stripe(band(surface,20.4f,25.6f),side*.36f,-side*7.15f,.085f),plum,.10f,0);
                    }
                    relief(raised,b,diamond(surface,0,25.65f,.72f,.82f),brocade,.21f);
                }
            }else if(p.fittedSlot==1){
                relief(raised,b,band(surface,9.1f,11.65f),plum,.045f,0);
                trim(4.6f,4.94f);trim(9.05f,9.35f);trim(11.1f,11.42f);
                if(surface[0].p.z<0)relief(raised,b,diamond(surface,blank::bones[b].pivot.x,10.2f,.51f,.76f),brocade,.21f);
            }else if(p.fittedSlot==10){
                if(p.style==0){trim(23.2f,23.5f);trim(26.35f,26.7f);relief(raised,b,band(surface,23.5f,24.8f),plum,.045f,0);}
                if(p.style==1){
                    relief(raised,b,band(surface,17.84f,18.58f),plum,.08f,0);
                    trim(17.84f,18.02f);
                    for(float h:{18.5f,19.4f,20.2f,21.f,21.8f,22.6f})trim(h,h+.18f);
                }
            }else if(p.fittedSlot==14){
                trim(19.18f,19.45f);trim(21.16f,21.45f);
                for(float side:{-1.f,1.f})
                    relief(raised,b,stripe(surface,side*2.15f,-side*42.1f,.18f),peony,.085f,0);
                if(surface[0].p.z<0)relief(raised,b,diamond(surface,0,20.22f,.64f,.79f),brocade,.24f);
            }
        }
        if(underwear(p)){
            // Split the fabric and elastic at a shared line, without stacked faces.
            Polygon middle=surface;
            for(bool lower:{true,false}){
                auto binding=clipBy(middle,[&](const CutVertex& v){
                    Vec base=blank::sub(v.p,v.offset);auto h=pattern(p,b,base,seam);
                    return .23f-(lower?base.y-h.lo:h.hi-base.y);
                });
                emitSurface(binding,ivory,1);
                middle=cut(std::move(middle),lower,.23f);
            }
            emitSurface(middle,p.garmentColor,0);
        }else if(waistTrim){
            emitSurface(cut(surface,false,.72f),q.color,q.channel);
            auto belt=clipBy(surface,[](const CutVertex& v){return v.p.y-v.offset.y-(lowpoly::waistY-.72f);});
            size_t firstBelt=out.size();
            emitSurface(belt,leather,1);
            for(size_t j=firstBelt;j<out.size();++j)out[j].materialPreset=4;
            for(float side:{-1.f,1.f})
                relief(raised,b,stripe(belt,0,side*1.65f,.105f),p.garmentColor,.045f,0);
        }else if(topTrim){
            emitSurface(band(surface,-100,lowpoly::waistY+.62f),gold,1);
            emitSurface(band(surface,lowpoly::waistY+.62f,28.6f),q.color,q.channel);
            emitSurface(band(surface,28.6f,100),gold,1);
        }else emitSurface(surface,q.color,q.channel);
        if(forged){
            // Segment the fitted steel into staggered, raised overlapping lames.
            // The dark face and narrow polished edging are separate recolorable surfaces.
            Vec edge=umbral(p)?Vec{.68f,.53f,.32f}:Vec{.36f,.39f,.43f};
            auto addRidge=[&](Polygon poly,float lift){relief(raised,b,poly,edge,lift,1);};
            if(p.fittedSlot==0&&b==4){
                auto front=band(surface,20.7f,29.0f);
                float depth=surface[0].p.z+surface[1].p.z+surface[2].p.z;
                if(depth<-.25f){
                    // Narrow frame around the crest; intentionally no crossing stripes.
                    for(float side:{-1.f,1.f}){
                        addRidge(stripe(band(front,21.0f,24.f),side*.34f,side*(-5.5f),.13f),.18f);
                        addRidge(stripe(band(front,27.7f,29.f),-side*.40f,side*13.1f,.12f),.18f);
                    }
                    if(umbral(p)){addRidge(diamond(front,0,23.0f,.52f,.90f),.22f);}
                    else if(vespero(p)){
                        for(float side:{-1.f,1.f}){
                            for(int j=0;j<4;++j){
                                float h=20.6f+j*1.04f;
                                addRidge(clip(clip(front,-side*.46f,1,-h),side*.46f,-1,h+.15f),.24f);
                            }
                            for(int j=0;j<5;++j)for(int k=0;k<4;++k)
                                addRidge(diamond(front,side*(.47f+.56f*k+.21f*(j%2)),25.35f+j*.56f,.22f,.24f),.14f);
                        }
                        relief(raised,b,diamond(front,0,28.15f,.42f,.67f),gold,.32f,1);
                    }else dragonCrest(raised,b,front,0,25.4f,1.15f,edge);
                }else if(depth>.25f){
                    if(umbral(p)){}
                    else if(!vespero(p))dragonCrest(raised,b,front,0,25.9f,.83f,edge);
                }
                addRidge(band(surface,20.2f,20.65f),.19f);
                addRidge(band(surface,28.65f,29.1f),.18f);
            }else if(p.fittedSlot==10){
                if(p.style==0){
                    for(float y:{26.0f,27.25f,28.5f}){
                        if(umbral(p)){float sign=b==15?1.f:-1.f;float slope=.48f*sign;
                            auto plate=[&](float lo,float hi){return clip(clip(surface,-slope,1,-lo+slope*sign*3.9f),slope,-1,hi-slope*sign*3.9f);};
                            relief(raised,b,plate(y,y+.98f),p.garmentColor,.26f,0);addRidge(plate(y,y+.14f),.34f);
                        }else{relief(raised,b,band(surface,y,y+.95f),p.garmentColor,.25f,0);addRidge(band(surface,y,y+.16f),.34f);}
                    }
                    if(umbral(p)&&surface[0].p.z+surface[1].p.z+surface[2].p.z<0){
                        float x=b==15?3.95f:-3.95f;
                        addRidge(diamond(surface,x,27.55f,.67f,.85f),.38f);
                        relief(raised,b,diamond(surface,x,27.55f,.37f,.50f),p.garmentColor,.45f,0);
                    }
                }else if(p.style==1){
                    for(float y:{18.5f,19.8f,21.1f,22.3f}){
                        if(umbral(p)){float sign=b==16?1.f:-1.f;float slope=-.55f*sign;
                            auto plate=[&](float lo,float hi){return clip(clip(surface,-slope,1,-lo+slope*sign*3.75f),slope,-1,hi-slope*sign*3.75f);};
                            relief(raised,b,plate(y,y+.75f),p.garmentColor,.20f,0);addRidge(plate(y,y+.14f),.27f);
                        }else{relief(raised,b,band(surface,y,y+.70f),p.garmentColor,.18f,0);addRidge(band(surface,y,y+.13f),.25f);}
                    }
                    if(umbral(p)&&surface[0].p.z+surface[1].p.z+surface[2].p.z<0){
                        float x=b==16?3.75f:-3.75f;
                        for(float y:{19.65f,21.6f})addRidge(diamond(surface,x,y,.53f,.78f),.30f);
                    }
                }else{
                    addRidge(band(surface,18.05f,18.28f),.09f);
                    if(b==17||b==23)addRidge(band(surface,17.35f,17.49f),.045f);
                }
            }else if(p.fittedSlot==1||p.fittedSlot==3){
                if(vespero(p)&&!p.name.ends_with("MUSLERAS")&&surface[0].p.z<0){
                    float cx=blank::bones[b].pivot.x;
                    relief(raised,b,diamond(surface,cx,10.1f,1.5f,1.75f),silver,.37f,1);
                    relief(raised,b,diamond(surface,cx,10.1f,1.23f,1.46f),gunmetal,.43f,0);
                    for(float side:{-1.f,1.f})relief(raised,b,diamond(surface,cx+side*.72f,10.1f,.15f,.2f),gold,.48f,1);
                }
                float lower=p.name.ends_with("MUSLERAS")?11.3f:2.85f,upper=p.name.ends_with("MUSLERAS")?17.8f:11.1f;
                for(float y=lower;y<(vespero(p)?upper-1.f:upper);y+=2.25f){
                    relief(raised,b,band(surface,y,y+1.1f),p.garmentColor,.16f,0);
                    addRidge(band(surface,y,y+.15f),.24f);
                }
            }else if(p.fittedSlot==14||p.fittedSlot==15){
                addRidge(band(surface,p.fittedSlot==14?19.5f:30.45f,p.fittedSlot==14?19.95f:30.75f),.19f);

            }
        }
        if(lunar&&b==4){
            relief(raised,b,band(surface,lowpoly::waistY,lowpoly::waistY+.82f),gold,.13f);
            relief(raised,b,band(surface,28.85f,29.55f),gold,.12f);
            if(surface[0].p.z+surface[1].p.z+surface[2].p.z<-.4f){
                // The two lapels run flush with the chest, including its changed curvature.
                auto front=band(surface,21.15f,29.f);
                for(float side:{-1.f,1.f})relief(raised,b,stripe(front,side*.235f,-side*4.9f,.27f),gold,.19f);
                for(int j=0;j<4;++j)relief(raised,b,diamond(surface,0,24.f+1.12f*j,.43f,.43f),gold,.22f);
            }
        }
        if(lunar&&(b==16||b==22))relief(raised,b,band(surface,18.05f,18.75f),gold,.13f);
        if(crimson(p)){
            auto border=[&](float lo,float hi){
                relief(raised,b,band(surface,lo,hi),wine,.105f);
                relief(raised,b,band(surface,hi-.095f,hi),silver,.145f);
            };
            bool front=surface[0].p.z+surface[1].p.z+surface[2].p.z<0;
            if(p.fittedSlot==0){
                border(28.85f,29.31f);border(lowpoly::waistY,lowpoly::waistY+.45f);
                for(float sign:{-1.f,1.f}){
                    relief(raised,b,stripe(band(surface,21.f,29.f),sign*.22f,-sign*3.7f,.17f),wine,.105f);
                    for(float h:{22.2f,23.8f,25.4f}){
                        auto panel=band(surface,h-.5f,h+.5f);
                        relief(raised,b,stripe(panel,sign*1.92f,sign*(1.55f-1.92f*h),.28f),gunmetal,.15f,0);
                    }
                }
                if(front){
                    relief(raised,b,diamond(surface,0,27.f,.96f,1.28f),silver,.18f);
                    relief(raised,b,diamond(surface,0,27.f,.72f,1.03f),wine,.24f);
                    for(float h:{22.2f,23.8f,25.4f})relief(raised,b,diamond(surface,0,h,.31f,.26f),silver,.2f);
                }
            }else if(p.fittedSlot==10){
                if(p.style==0){border(25.9f,26.35f);border(27.f,27.34f);}
                else{border(18.2f,18.65f);border(22.4f,22.95f);border(20.14f,20.4f);}
            }else if(p.fittedSlot==14){
                border(19.25f,19.54f);border(20.29f,20.6f);
                if(front)relief(raised,b,diamond(surface,0,19.92f,.82f,.57f),silver,.24f);
            }else if(p.fittedSlot==1&&front&&(b==36||b==39)){
                relief(raised,b,diamond(surface,blank::bones[b].pivot.x,11.32f,.85f,1.25f),wine,.13f);
                relief(raised,b,diamond(surface,blank::bones[b].pivot.x,11.32f,.55f,.92f),gunmetal,.16f,0);
            }
        }
        for(size_t j=firstRelief;j<raised.part.triangles.size();++j){
            raised.part.triangles[j].skinSource=q.skinSource;
            if(waistTrim)raised.part.triangles[j].materialPreset=4;
        }
    }
    if(umbral(p)&&p.fittedSlot==0){
        mountedHeart(raised,out,4,0,28.05f,1.03f,-1);
        if(!hideRear)mountedHeart(raised,out,4,0,27.15f,.84f,1);
    }
    if(umbral(p)&&p.fittedSlot==14)mountedHeart(raised,out,33,0,20.15f,.64f,-1,.12f);
    for(auto& [k,e]:edges)addHem(e);
    out.insert(out.end(),raised.part.triangles.begin(),raised.part.triangles.end());
    return out;
}
// Imported garments retain their source colors. Split the material using its
// dominant color family, with a geometric fallback for single-color meshes.
inline void assignChannels(identity::Part& p){
    if(p.triangles.empty()||p.materialPrimary)return;
    if(identity::armor(p)||(!p.mpm&&p.name.starts_with("FALDA"))){
        for(auto& t:p.triangles)t.channel=identity::armor(p)?(t.color.x>t.color.z*1.25f||t.color.x>.5f):(t.color.x==gold.x&&t.color.y==gold.y&&t.color.z==gold.z);
        return;
    }
    std::map<int,size_t> freq;
    auto key=[](Vec c){return int(c.x*7.99f)*64+int(c.y*7.99f)*8+int(c.z*7.99f);};
    for(auto& t:p.triangles)++freq[key(t.color)];
    int primary=std::max_element(freq.begin(),freq.end(),[](auto a,auto b){return a.second<b.second;})->first;
    Vec base{float(primary/64)/7,float(primary/8%8)/7,float(primary%8)/7};
    auto dist=[&](Vec c){return lowpoly::dot(blank::sub(c,base),blank::sub(c,base));};
    float largest=0;for(auto& t:p.triangles)largest=std::max(largest,dist(t.color));
    float minY=1000,maxY=-1000;for(auto& t:p.triangles)for(auto v:t.points){float y=v.y*16+blank::bones[t.bone].pivot.y;minY=std::min(minY,y);maxY=std::max(maxY,y);}
    for(auto& t:p.triangles){float y=(t.points[0].y+t.points[1].y+t.points[2].y)/3*16+blank::bones[t.bone].pivot.y;
        t.channel=largest>.07f?dist(t.color)>largest*.45f:y>minY+(maxY-minY)*.83f;}
    if(p.triangles.size()>1){
        if(std::none_of(p.triangles.begin(),p.triangles.end(),[](const auto& t){return t.channel==1;}))p.triangles.back().channel=1;
        if(std::none_of(p.triangles.begin(),p.triangles.end(),[](const auto& t){return t.channel==0;}))p.triangles.front().channel=0;
    }
}
inline Fabric fabric(const Part& p,const Triangle& t,int primary=0,int secondary=0){
    if(int choice=t.channel?secondary:primary;choice>0&&choice<fabricCount)return fabricPreset(choice);
    if(t.materialPreset>0&&t.materialPreset<fabricCount)return fabricPreset(t.materialPreset);
    if(int choice=t.channel?p.materialSecondary:p.materialPrimary;choice>0&&choice<fabricCount)return fabricPreset(choice);
    if(p.fittedSlot==0&&p.style==2&&!identity::armor(p))return t.channel?Metal:Silk;
    if(p.fittedSlot==1&&p.style==2&&!identity::armor(p))return t.channel?Suede:Silk;
    if(identity::armor(p))return t.color.z>.4f?Metal:BlackLeather;
    if(p.name.starts_with("FALDA"))return t.channel?fabricPreset(10):fabricPreset(8);
    if(!p.mpm&&p.fittedSlot==2)return t.channel?BrownLeather:BlackLeather;
    if(!p.mpm&&p.fittedSlot>=0)return t.channel?BrownLeather:Linen;
    return Plain;
}
inline Vec materialColor(const Triangle& t,int primary,int secondary,size_t palette){
    int color=t.channel?secondary:primary;
    if(color>=0){Vec c{float((color>>16)&255)/255,float((color>>8)&255)/255,float(color&255)/255};
        return blank::mul(c,.55f+.45f*std::max({t.color.x,t.color.y,t.color.z}));}
    if(!t.channel&&palette&&palette<=8)return blank::mul(appearance::clothPalette[palette-1],.45f+.55f*std::max({t.color.x,t.color.y,t.color.z}));
    return t.color;
}
inline void append(identity::Catalog& c){
    // Three original fitted options per garment slot.
    c.parts[0].push_back(fitted("TUNICA JADE",0,0,jade));c.parts[0].push_back(fitted("CHALECO VIAJERO",0,1,leather));c.parts[0].push_back(fitted("KIMONO LUNAR",0,2,wine));
    c.parts[1].push_back(fitted("PANTALON LIENZO",1,0,ink));c.parts[1].push_back(fitted("PANTALON CORTO",1,1,leather));c.parts[1].push_back(fitted("PANTALON SEDA",1,2,jade));
    c.parts[2].push_back(fitted("ZAPATOS VIAJERO",2,0,leather));c.parts[2].push_back(fitted("BOTAS CORTAS",2,1,ink));c.parts[2].push_back(fitted("BOTAS ALTAS",2,2,wine));
    for(int i=0;i<3;++i){Builder b(i==0?"FALDA CORTA":i==1?"FALDA PLEGADA":"FALDA CEREMONIAL");float bottom=i==0?14.f:i==1?11.f:7.5f;Vec co=i==0?jade:i==1?ink:wine;
        for(int k=0;k<10;++k){
            auto ring=[&](float t){return Builder::Ring{20.1f+(bottom-20.1f)*t,3.9f+(.9f+i*.55f)*t,2.4f+(1.f+i*.25f)*t};};
            b.rings(33,{ring(k/10.f),ring((k+1)/10.f)},co,24,false);
        }
        b.rings(33,{{19.6f,4.0f,2.5f},{20.5f,3.9f,2.4f}},gold,16,false);beltLoops(b,4.f,2.5f,20.f,co);b.part.fittedSlot=3;b.part.garmentColor=co;b.add(c,3);}
    // Ears, all attached to the head.
    for(int i=0;i<3;++i){Builder b(i==0?"OREJAS GATO":i==1?"OREJAS ZORRO":"OREJAS CONEJO");float h=i==0?4.f:i==1?5.3f:8.f;Vec co=i==0?ink:i==1?fur:ivory;
        for(float s:{-1.f,1.f}){Vec a{s*.9f,36.3f,.2f},d{s*(i==2?2.6f:4.4f),37.2f+h,.6f},m{s*2.5f,37.7f+h*.29f,.15f};
            b.leaf(10,a,m,d,i==2?1.1f:1.65f,co);b.leaf(10,blank::add(a,{0,.4f,-.20f}),blank::add(m,{0,.1f,-.24f}),blank::add(d,{0,-1.f,-.2f}),i==2?.55f:.85f,pink);}
        b.add(c,5);}
    // Tails are sculpted tapered polyhedral segments on pelvis.
    for(int i=0;i<3;++i){Builder b(i==0?"COLA FELINA":i==1?"COLA ZORRO":"COLA DRAGON");Vec co=i==0?ink:i==1?fur:jade;if(i<2)b.part.materialPrimary=14;Vec a{0,17.4f,1.9f},d{0,17.f,5.2f},e{1,18.5f,8.5f},f{2.5f,21.f,10.f};float rr=i==0?.55f:i==1?1.45f:1.1f;
        b.rod(33,a,d,.5f,rr,co);b.rod(33,d,e,rr,rr*.75f,co);b.rod(33,e,f,rr*.75f,.06f,i==1?ivory:co);
        if(i==2)for(int k=0;k<3;++k){float z=4.f+k*2.1f,y=17.3f+k*.9f;b.leaf(33,{0,y,z},{.1f,y+1.1f,z+.5f},{0,y+1.9f,z+1.2f},.48f,gold);}
        b.add(c,6);}
    // Three wing silhouettes, with feathers or membranous panels.
    for(int i=0;i<3;++i){Builder b(i==0?"ALAS MARFIL":i==1?"ALAS CUERVO":"ALAS DRAGON JADE");Vec co=i==0?ivory:i==1?ink:jade;
        for(float s:{-1.f,1.f}){Vec root{s*1.3f,27.8f,3.3f},joint{s*7.5f,33.f,5.5f},tip{s*13.6f,31.f,7.5f};b.rod(4,root,joint,.65f,.43f,co);b.rod(4,joint,tip,.43f,.12f,co);
            if(i<2){for(int k=0;k<7;++k){float t=k/6.f;Vec a=blank::mix(root,joint,t),m=blank::mix(a,tip,.36f+.18f*t),end{s*(4.5f+9.f*t),20.0f+5.f*t,5.0f+2.f*t};b.leaf(4,a,m,end,1.25f,co);}}
            else{Vec lower{s*9.f,20.4f,6.6f},mid{s*5.f,23.2f,5.6f};b.tri(4,root,joint,mid,co);b.tri(4,joint,tip,lower,co);b.tri(4,joint,lower,mid,co);b.rod(4,joint,lower,.28f,.08f,gold);b.rod(4,joint,mid,.25f,.08f,gold);}}
        b.add(c,7);}
    {Builder b("SOMBRERO DE PAJA");b.rings(10,{{37.4f,5.9f,5.1f},{37.8f,6.3f,5.5f},{40.9f,.8f,.8f}},gold,24);b.rings(10,{{38.f,5.85f,5.05f},{38.35f,5.3f,4.65f}},leather,24,false);b.add(c,8);}
    {Builder b("GORRO DE VIAJERO");b.rings(10,{{36.8f,3.6f,3.9f},{38.3f,3.7f,3.8f},{40.2f,2.9f,3.0f},{41.f,1.f,1.f}},jade,16);b.rings(10,{{36.8f,3.8f,4.f},{37.45f,3.8f,4.f}},gold,16,false);b.add(c,8);}
    {Builder b("SOMBRERO DE MAGO");b.rings(10,{{37.1f,5.3f,5.3f},{37.6f,5.3f,5.3f}},ink,20);b.rings(10,{{37.5f,3.5f,3.5f},{40.6f,2.8f,2.8f},{44.f,1.1f,1.1f,.9f},{46.5f,.05f,.05f,2.f}},wine,16);b.rings(10,{{38.1f,3.5f,3.5f},{38.8f,3.35f,3.35f}},gold,16,false);b.add(c,8);}
    {Builder b("SOMBRERO ANCHO");b.rings(10,{{37.2f,6.2f,5.7f},{37.7f,6.2f,5.7f}},ink,24);b.rings(10,{{37.5f,3.6f,3.6f},{40.5f,3.25f,3.2f}},wine,16);b.rings(10,{{38.0f,3.6f,3.6f},{38.55f,3.55f,3.55f}},gold,16,false);b.add(c,8);}
    {Builder b("CAPUCHA DE MONJE");b.rings(10,{{31.8f,3.75f,3.5f,0,.9f},{34.5f,3.85f,3.4f,0,.8f},{37.8f,3.6f,3.3f,0,.5f},{39.5f,1.1f,1.2f,0,.7f}},ink,14,false); // cut front opening
        b.part.triangles.erase(std::remove_if(b.part.triangles.begin(),b.part.triangles.end(),[](const Triangle& t){return (t.points[0].z+t.points[1].z+t.points[2].z)/3<-.085f&&(t.points[0].y+t.points[1].y+t.points[2].y)/3<.40f;}),b.part.triangles.end());b.part.fittedSlot=8;b.part.garmentColor=ink;b.add(c,8);}
    {Builder b("CUERNOS DE JADE");for(float s:{-1.f,1.f}){Vec a{s*2.f,36.8f,0},d{s*3.8f,40.f,1.f},e{s*3.2f,43.0f,1.2f};b.rod(10,a,d,1.15f,.68f,jade);b.rod(10,d,e,.68f,.04f,gold);}b.add(c,9);}
    {Builder b("DIADEMA LUNAR");b.rings(10,{{35.8f,3.45f,3.8f},{36.45f,3.45f,3.8f}},gold,16,false);b.leaf(10,{0,35.2f,-3.88f},{0,36.7f,-4.0f},{0,38.2f,-3.8f},.66f,jade);b.add(c,9);}
    {Builder b("PASADOR FLORAL");b.rod(10,{1.f,37.5f,-1.0f},{4.9f,38.8f,-1.3f},.17f,.17f,gold);for(int i=0;i<5;++i){float t=2*pi*i/5;b.leaf(10,{3.9f,38.3f,-1.5f},{3.9f+.75f*std::cos(t),38.3f+.75f*std::sin(t),-1.7f},{3.9f+1.4f*std::cos(t),38.3f+1.4f*std::sin(t),-1.5f},.42f,pink);}b.add(c,9);}
    {Builder b("BRAZALETES DORADOS");for(float s:{-1.f,1.f}){int bone=s>0?16:22;b.rings(bone,{{18.4f,1.7f,1.55f,s*3.75f},{19.4f,1.7f,1.55f,s*3.75f}},gold,12,false);}b.add(c,10);}
    {Builder b("PROTECTORES HOMBRO");for(float s:{-1.f,1.f}){int bone=s>0?15:21;b.box(bone,{s*4.0f,28.4f,0},{3.5f,1.5f,3.6f},ink);b.box(bone,{s*4.0f,29.2f,0},{3.2f,.4f,3.3f},gold);}b.add(c,10);}
    // Independent equipment slots: backpacks, broom, cape, belt and necklace.
    for(int i=0;i<3;++i){Builder b(i==0?"MOCHILA DE CUERO":i==1?"MOCHILA HERBAL":"MOCHILA PEREGRINO");Vec co=i==0?leather:i==1?jade:ink;
        b.box(4,{0,25.3f,4.1f},{6.3f,7.6f,3.7f},co);b.box(4,{0,28.4f,4.65f},{6.5f,1.9f,3.9f},leather);b.box(4,{0,24.6f,6.1f},{3.9f,3.1f,.65f},co);
        for(float s:{-1.f,1.f}){b.rod(4,{s*2.2f,29.2f,2.9f},{s*2.5f,29.5f,-1.3f},.30f,.30f,leather);b.rod(4,{s*2.5f,29.5f,-1.3f},{s*2.2f,21.8f,-2.45f},.32f,.32f,leather);b.box(4,{s*1.65f,24.6f,6.35f},{.6f,1.1f,.25f},gold);}
        if(i==1)for(float s:{-1.f,1.f})b.rod(4,{s*3.3f,24.f,4.1f},{s*3.3f,27.f,4.1f},.75f,.6f,ivory);
        if(i==2)b.rod(4,{-3.8f,29.6f,4.5f},{3.8f,29.6f,4.5f},1.25f,1.25f,ivory);
        b.add(c,11);}
    for(int i=0;i<3;++i){Builder b(i==0?"ESCOBA DE VIAJE":i==1?"ESCOBA ARCANA":"ESCOBA A LA ESPALDA");int bone=i==2?4:23;Vec a=i==2?Vec{-5.f,16.f,6.8f}:Vec{-3.75f,7.f,.6f},d=i==2?Vec{5.f,36.f,6.8f}:Vec{-3.75f,30.f,.6f};
        b.part.materialPrimary=13;b.rod(bone,a,d,.31f,.23f,wood);size_t woodEnd=b.part.triangles.size();Vec e=blank::mix(a,d,.23f);b.rod(bone,a,e,1.7f,.6f,i==1?jade:gold,12);
        b.rod(bone,blank::mix(a,d,.17f),blank::mix(a,d,.25f),.75f,.60f,leather,12);if(i==1)b.rod(bone,blank::mix(a,d,.91f),d,.42f,.42f,gold);for(size_t j=woodEnd;j<b.part.triangles.size();++j)b.part.triangles[j].materialPreset=9;b.add(c,12);}
    for(int i=0;i<3;++i){Builder b(i==0?"CAPA DE VIAJERO":i==1?"CAPA LUNAR":"MANTO CEREMONIAL");Vec co=i==0?jade:i==1?ink:wine;b.part.materialPrimary=i==1?1:8;float low=i==2?9.f:i==1?15.f:19.f;
        for(int j=0;j<10;++j){float x=-1.f+j*.2f,x2=x+.2f;auto pt=[&](float u,float t){return Vec{u*(3.4f+t*2.1f),29.1f-(29.1f-low)*t,2.8f+t*2.7f+.22f*std::cos(u*5*pi)};};for(int row=0;row<16;++row){float t=row/16.f,d=(row+1)/16.f;b.quad(4,pt(x,t),pt(x2,t),pt(x2,d),pt(x,d),row==15?gold:co);}}
        b.rod(4,{-2.7f,29.2f,-1.9f},{2.7f,29.2f,-1.9f},.22f,.22f,gold);b.part.fittedSlot=13;b.part.garmentColor=co;b.add(c,13);}
    for(int i=0;i<2;++i){Builder b(i==0?"CINTURON DE CUERO":"FAJA CEREMONIAL");b.rings(33,{{19.3f,4.05f,2.54f},{20.4f,4.05f,2.54f}},i==0?leather:wine,16,false);b.box(33,{0,19.85f,-2.68f},{1.5f,1.1f,.4f},gold);b.part.fittedSlot=14;b.part.garmentColor=i==0?leather:wine;b.add(c,14);}
    for(int i=0;i<2;++i){Builder b(i==0?"COLLAR DE JADE":"AMULETO LUNAR");b.part.materialPrimary=10;b.part.materialSecondary=i==0?15:12;
        auto chain=[](float a){float front=std::max(0.f,-std::cos(a));return Vec{1.80f*std::sin(a),30.0f-3.55f*front*(.45f+.55f*front),1.50f*std::cos(a)-1.25f*front*front};};
        for(int j=0;j<64;++j){float a=2*pi*j/64,d=2*pi*(j+1)/64;b.rod(4,chain(a),chain(d),.085f,.085f,gold,6);}
        size_t first=b.part.triangles.size();b.leaf(4,{0,26.45f,-2.75f},{0,25.85f,-2.85f},{0,25.2f,-2.75f},.43f,i==0?jade:silver);
        for(size_t j=first;j<b.part.triangles.size();++j){b.part.triangles[j].rigidDetail=true;b.part.triangles[j].channel=1;b.part.triangles[j].detailAnchor=local(4,{0,26.45f,-2.75f});}
        b.add(c,15);
    }
    // Crimson Shadow: independently selectable leather and metal equipment.
    c.parts[0].push_back(fitted("SOMBRA CARMESI - PETO",0,1,ink));
    c.parts[1].push_back(fitted("SOMBRA CARMESI - PANTALON",1,0,ink));
    c.parts[2].push_back(fitted("SOMBRA CARMESI - BOTAS",2,2,ink));
    c.parts[10].push_back(fitted("SOMBRA CARMESI - HOMBRERAS",10,0,ink));
    c.parts[10].push_back(fitted("SOMBRA CARMESI - BRAZALES",10,1,ink));
    c.parts[14].push_back(fitted("SOMBRA CARMESI - CINTURON",14,0,ink));
    c.parts[3].push_back(fitted("SOMBRA CARMESI - FALDON",3,0,ink));

}
inline void appendExpansion(identity::Catalog& c){
    constexpr Vec blackSteel{.085f,.095f,.115f},blackHide{.105f,.09f,.085f},ash{.37f,.39f,.43f},oat{.70f,.66f,.57f};
    auto add=[&](const char* name,size_t slot,int style,Vec color,int main,int trim){
        auto p=fitted(name,int(slot),style,color);p.materialPrimary=main;p.materialSecondary=trim;
        c.parts[slot].push_back(std::move(p));
    };
    // Two original outfits, available as separate layers.
    add("VIAJERO NOCTURNO - JUBON",0,2,ash,6,4);
    add("VIAJERO NOCTURNO - PANTALON",1,2,blackHide,4,5);
    add("VIAJERO NOCTURNO - BOTAS",2,1,blackHide,4,5);
    add("PEREGRINO DEL ALBA - CAMISA",0,2,oat,9,5);
    add("PEREGRINO DEL ALBA - PANTALON",1,2,ash,7,5);
    add("PEREGRINO DEL ALBA - ZAPATOS",2,0,leather,5,4);
    // Articulated original dark steel set: no baked-in color or character geometry.
    add("VIGILIA OBSIDIANA - PETO",0,1,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - GREBAS",1,0,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - ESCARPES",2,2,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - FALDON",3,0,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - HOMBRERAS",10,0,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - BRAZALES",10,1,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - GUANTELETES",10,2,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - CINTURON",14,0,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - GORJAL",15,0,blackSteel,3,3);
    add("VIGILIA OBSIDIANA - CAPA",13,0,{.14f,.15f,.17f},8,12);
}
inline void appendHeraldry(identity::Catalog& c){
    constexpr Vec steel{.105f,.115f,.14f},cloth{.085f,.075f,.095f},brass{.68f,.53f,.32f};
    auto add=[&](const char* name,size_t slot,int style,Vec color,int main,int trim){
        auto p=fitted(name,int(slot),style,color);p.materialPrimary=main;p.materialSecondary=trim;c.parts[slot].push_back(std::move(p));
    };
    add("CORAZON UMBRIO - PETO",0,1,steel,3,10);
    add("CORAZON UMBRIO - GREBAS",1,0,steel,3,10);
    add("CORAZON UMBRIO - BOTAS",2,2,steel,3,10);
    add("CORAZON UMBRIO - FALDON",3,0,steel,3,10);
    add("CORAZON UMBRIO - HOMBRERAS",10,0,steel,3,10);
    add("CORAZON UMBRIO - BRAZALES",10,1,steel,3,10);
    add("CORAZON UMBRIO - GUANTELETES",10,2,steel,3,10);
    add("CORAZON UMBRIO - CINTURON",14,0,steel,3,10);
    add("CORAZON UMBRIO - GORJAL",15,0,cloth,4,10);
    add("CORAZON UMBRIO - MASCARA",8,1,steel,3,10);
    add("CORAZON UMBRIO - CAPUCHA",8,0,cloth,8,10);
    {
        auto cape=fitted("CORAZON UMBRIO - CAPA",13,0,cloth);cape.materialPrimary=8;cape.materialSecondary=10;c.parts[13].push_back(std::move(cape));
    }
}
inline void appendTailoring(identity::Catalog& c){
    auto add=[&](const char* name,int slot,int style,Vec color,int material,int trim){auto p=fitted(name,slot,style,color);p.materialPrimary=material;p.materialSecondary=trim;c.parts[slot].push_back(std::move(p));};
    add("VIGILIA - JUBON ACOLCHADO",0,2,{.20f,.23f,.26f},7,4);
    add("VIGILIA - PANTALON DE CUERO",1,0,{.11f,.12f,.13f},4,4);
    add("UMBRIO - CAMISA DE SEDA",0,2,{.19f,.095f,.14f},1,3);
    add("UMBRIO - CALZAS DE TELA",1,0,{.15f,.10f,.15f},6,4);
    add("VIGILIA OBSIDIANA - MUSLERAS",1,3,{.085f,.095f,.115f},3,3);
    add("CORAZON UMBRIO - MUSLERAS",1,3,{.105f,.115f,.14f},3,3);
    add("VESPERO - PETO",0,0,gunmetal,3,12);
    add("VESPERO - MUSLERAS",1,3,gunmetal,3,12);
    add("VESPERO - GREBAS",1,0,gunmetal,3,12);
    add("VESPERO - ESCARPES",2,2,gunmetal,3,12);
    add("VESPERO - FALDON",3,0,velvet,1,1);
    add("VESPERO - HOMBRERAS",10,0,gunmetal,3,12);
    add("VESPERO - BRAZALES",10,1,gunmetal,3,12);
    add("VESPERO - GUANTELETES",10,2,gunmetal,3,12);
    add("VESPERO - CINTURON",14,0,gunmetal,3,12);
    add("VESPERO - GORJAL",15,0,gunmetal,3,12);
    add("VESPERO - ESCUDO",10,3,gunmetal,3,12);
    add("VESPERO - MAZA",10,4,gunmetal,3,12);
    add("SACRED FLOWERS - TOCADO NUKER",8,0,plum,1,10);
    add("SACRED FLOWERS - CUELLO",15,0,peony,1,10);
    add("SACRED FLOWERS - CORPINO",0,1,peony,1,10);
    add("SACRED FLOWERS - MANGAS",10,0,peony,1,10);
    add("SACRED FLOWERS - BRAZALES",10,1,{.72f,.42f,.13f},10,10);
    add("SACRED FLOWERS - FAJA",14,0,plum,1,10);
    add("SACRED FLOWERS - FALDON",3,0,peony,1,1);
    add("SACRED FLOWERS - GREBAS",1,0,pearl,1,10);
    add("SACRED FLOWERS - BOTAS",2,1,{.075f,.053f,.085f},4,10);
    add("CORTE - DOBLE ABERTURA",3,20,plum,20,19);
    add("CORTE - ENVOLVENTE",3,21,{.87f,.49f,.21f},16,4);
    add("CORTE - OCHO PANELES",3,22,silver,31,28);
    add("INTERIOR - CAMISETA",0,30,ink,7,7);
    add("INTERIOR - BANDA DEPORTIVA",0,31,velvet,6,7);
    add("INTERIOR - SLIP",1,30,ink,7,7);
    add("INTERIOR - BOXER",1,31,plum,7,6);
    add("INTERIOR - MALLA CORTA",1,32,gunmetal,6,7);
    add("INTERIOR - CLASICA",1,33,plum,1,7);
    add("INTERIOR - BOYSHORT",1,34,ink,1,7);
    add("INTERIOR - BIKINI",1,35,peony,1,7);
    add("INTERIOR - HIPSTER",1,36,velvet,1,7);
    add("INTERIOR - CORTE FRANCES",1,37,plum,1,7);
    add("INTERIOR - BRASILENA",1,38,peony,1,7);
}
inline Vec tint(Vec base,size_t selection){if(!selection||selection>8)return base;Vec col=appearance::clothPalette[selection-1];float light=.45f+.55f*std::max({base.x,base.y,base.z});return blank::mul(col,light);}
}

