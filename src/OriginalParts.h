#pragma once
#include "Identity.h"
// Original EDW low-poly collection. Coordinates are authored in the Base Blank
// bind-space units; no geometry from third-party wardrobe assets is used.
namespace edw::original {
using identity::Part;
using identity::Triangle;
enum Fabric{Plain=0,Silk=1001,Suede=1002,Metal=1003,BlackLeather=1004,BrownLeather=1005,Polyester=1006,Cotton=1007,Wool=1008,Linen=1009};
inline constexpr const char* fabricNames[]={"ORIGINAL","SEDA","GAMUZA","METAL","CUERO NEGRO","CUERO CAFE","POLIESTER","ALGODON","LANA","LINO"};
inline constexpr int fabricCount=int(std::size(fabricNames));
inline Fabric fabricPreset(int n){return n>0&&n<fabricCount?Fabric(1000+n):Plain;}
inline bool obsidian(const Part& p){return p.name.starts_with("VIGILIA OBSIDIANA - ");}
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
struct CutVertex{Vec p,n,offset;};
using Polygon=std::vector<CutVertex>;
inline Polygon clip(Polygon in,float a,float b,float c){
    Polygon out;
    if(in.empty())return out;
    auto distance=[&](const CutVertex& v){return a*v.p.x+b*v.p.y+c;};
    for(size_t i=0;i<in.size();++i){
        auto u=in[i],v=in[(i+1)%in.size()];float du=distance(u),dv=distance(v);
        if(du>=0)out.push_back(u);
        if((du>=0)!=(dv>=0)){float t=du/(du-dv);out.push_back({blank::mix(u.p,v.p,t),blank::mix(u.n,v.n,t),blank::mix(u.offset,v.offset,t)});}
    }
    return out;
}
inline void relief(Builder& b,int bone,const Polygon& poly,Vec color,float lift,unsigned char channel=1){
    if(poly.size()<3)return;
    auto top=[&](CutVertex u){Vec d=blank::mul(lowpoly::unit(u.n),lift);u.p=blank::add(u.p,d);u.offset=blank::add(u.offset,d);return u;};
    auto base=[&](CutVertex u){Vec d=blank::mul(lowpoly::unit(u.n),-.035f);u.p=blank::add(u.p,d);u.offset=blank::add(u.offset,d);return u;};
    auto emit=[&](CutVertex a,CutVertex c,CutVertex d,Vec col){
        size_t first=b.part.triangles.size();b.tri(bone,a.p,c.p,d.p,col);
        if(b.part.triangles.size()!=first){auto& t=b.part.triangles.back();t.channel=channel;t.shellOffset={blank::mul(a.offset,1.f/16),blank::mul(c.offset,1.f/16),blank::mul(d.offset,1.f/16)};}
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
        connect(prev,cuff,p.garmentColor,0);connect(cuff,end,obsidian(p)?Vec{.32f,.35f,.39f}:leather,1);connect(end,inner,p.garmentColor,0);
    }
}
// Consistent coverage is shared by the shell generator and the skin renderer.
inline bool covers(const Part& p,const lowpoly::Triangle& t){
    int b=t.bone;float y=(t.points[0].y+t.points[1].y+t.points[2].y)/3*16+blank::bones[b].pivot.y;
    auto is=[&](std::initializer_list<int> l){return std::find(l.begin(),l.end(),b)!=l.end();};
    if(p.fittedSlot==0)return b==4||((p.style!=1)&&is({15,21}))||((p.style==2)&&is({16,22}));
    if(p.fittedSlot==1)return is({33,36,39})||(p.style!=1&&is({37,40})&&y>2.3f);
    if(p.fittedSlot==2)return is({38,41})||(is({37,40})&&std::all_of(t.points.begin(),t.points.end(),[&](Vec q){return anatomy::rest(b,q).y<=bootTop(p)-.18f;}));
    if(p.fittedSlot==10){
        if(p.style==2)return is({17,23})||(is({16,22})&&y<18.65f);
        return p.style==0?is({15,21})&&y>25.9f:is({16,22})&&y>18.2f&&y<23.0f;
    }
    if(p.fittedSlot==3&&obsidian(p))return b==33||(is({36,39})&&y>14.1f);
    if(p.fittedSlot==15&&obsidian(p))return b==7&&y<31.2f;
    if(p.fittedSlot==14)return is({4,33})&&y>19.25f&&y<20.6f;
    return false;
}
inline float fabricFreedom(const Part& p,size_t slot,Vec rest){
    if(p.mpm||p.replacesLegs)return 0;
    if(slot==13&&obsidian(p))return anatomy::ease((28.f-rest.y)/10.f);
    if(identity::armor(p))return 0;
    if(p.fittedSlot==0&&p.style==2)return .72f*anatomy::ease((std::abs(rest.x)-2.7f)/1.25f)*anatomy::band(rest.y,20.7f,3.3f);
    if(p.fittedSlot==1&&p.style==2)return .68f*anatomy::band(rest.y,12.f,7.8f)*anatomy::ease((std::abs(rest.x)-.24f)/.8f);
    if(slot==3)return anatomy::ease((19.f-rest.y)/7.f);
    if(slot==13)return anatomy::ease((28.f-rest.y)/8.f);
    return 0;
}
inline float clearance(const Part& p,Vec rest,bool under){
    if(identity::armor(p)){
        float offset=under?.036f:.020f;
        if(obsidian(p)&&p.fittedSlot==10&&p.style==0)
            offset+=.034f*anatomy::band(rest.y,28.2f,1.65f)*anatomy::ease((std::abs(rest.x)-3.6f)/1.2f);
        return offset;
    }
    float base=p.fittedSlot==0&&p.style==2?.013f:.011f;
    return base+.015f*fabricFreedom(p,size_t(p.fittedSlot),rest);
}
// The fitted shell and its relief share bind positions and follow all body morphs.
inline std::vector<Triangle> fit(const Part& p,const lowpoly::Mesh& body,bool under=false){
    std::vector<Triangle> out;
    if(p.fittedSlot<0)return out;
    bool armored=identity::armor(p), forged=obsidian(p), lunar=p.fittedSlot==0&&p.style==2&&!p.materialPrimary;
    Builder raised("RAISED DETAILS");
    if(p.fittedSlot==2){footwear(raised,p,body,under);return raised.part.triangles;}
    using Key=joints::Key;
    struct Shared{Vec normal{};int joint=-1;};
    std::map<Key,Shared> vertices;
    for(auto& t:body)if(covers(p,t))for(int i=0;i<3;++i){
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
        if(!covers(p,t))continue;
        int b=t.bone;float y=(t.points[0].y+t.points[1].y+t.points[2].y)/3*16+blank::bones[b].pivot.y;
        Triangle q{b,{},p.garmentColor,t.joints};Polygon surface;std::array<Key,3> keys{};
        for(size_t i=0;i<3;++i){
            auto v=t.points[i],rest=anatomy::rest(b,v);keys[i]=key(rest);auto& shared=vertices.at(keys[i]);
            auto normal=lowpoly::unit(shared.normal);
            q.joints[i]=static_cast<unsigned char>(shared.joint);
            q.shellOffset[i]=blank::mul(normal,clearance(p,rest,under));
            q.points[i]=blank::add(v,q.shellOffset[i]);
            surface.push_back({anatomy::rest(b,q.points[i]),normal,blank::mul(q.shellOffset[i],16.f)});
        }
        for(int i=0;i<3;++i){int j=(i+1)%3;
            auto k=std::minmax(keys[i],keys[j]);std::pair<Key,Key> pair{k.first,k.second};
            if(keys[i]!=keys[j]&&!edges.erase(pair))edges.emplace(pair,Edge{b,surface[i].p,surface[j].p,surface[i].offset,surface[j].offset,q.joints[i],q.joints[j]});
        }
        if(!lunar&&!armored&&p.fittedSlot==0&&b==4&&(std::abs(y-20.5f)<.7f||std::abs(y-29.f)<.6f)){q.color=gold;q.channel=1;}
        if(p.fittedSlot==1&&!forged&&b==33&&y>19.3f){q.color=leather;q.channel=1;}
        if(!forged&&(p.fittedSlot==10||p.fittedSlot==14)){
            if(p.fittedSlot==14||std::abs(y-(p.style==0?27.4f:20.5f))>.7f){q.color=wine;q.channel=1;}
        }
        out.push_back(q);
        if(forged){
            // Segment the fitted steel into staggered, raised overlapping lames.
            // The dark face and narrow polished edging are separate recolorable surfaces.
            constexpr Vec edge{.36f,.39f,.43f};
            auto addRidge=[&](Polygon poly,float lift){relief(raised,b,poly,edge,lift,1);};
            if(p.fittedSlot==0&&b==4){
                auto front=band(surface,20.7f,29.0f);
                if(surface[0].p.z+surface[1].p.z+surface[2].p.z<0){
                    for(float side:{-1.f,1.f}){
                        for(int j=0;j<4;++j){
                            auto row=band(front,21.1f+j*1.7f,22.6f+j*1.7f);
                            relief(raised,b,stripe(row,side*.85f,-side*(20.8f+j*1.7f)*.85f,.68f),p.garmentColor,.21f,0);
                            addRidge(stripe(front,side*.75f,-side*(22.05f+j*1.65f)*.75f,.12f),.28f);
                        }
                    }
                    addRidge(diamond(front,0,26.9f,.42f,1.4f),.35f);
                }
                addRidge(band(surface,20.2f,20.65f),.22f);
                addRidge(band(surface,28.65f,29.1f),.20f);
            }else if(p.fittedSlot==10){
                if(p.style==0){
                    for(float y:{26.0f,27.25f,28.5f}){relief(raised,b,band(surface,y,y+.95f),p.garmentColor,.25f,0);addRidge(band(surface,y,y+.16f),.34f);}
                }else if(p.style==1){
                    for(float y:{18.5f,19.8f,21.1f,22.3f}){relief(raised,b,band(surface,y,y+.70f),p.garmentColor,.18f,0);addRidge(band(surface,y,y+.13f),.25f);}
                }else{
                    addRidge(band(surface,17.6f,18.0f),.14f);
                    addRidge(band(surface,16.6f,16.9f),.12f);
                }
            }else if(p.fittedSlot==1||p.fittedSlot==3){
                float lower=p.fittedSlot==3?15.f:4.f,upper=p.fittedSlot==3?19.3f:17.f;
                for(float y=lower;y<upper;y+=1.45f){
                    relief(raised,b,band(surface,y,y+1.1f),p.garmentColor,.16f,0);
                    addRidge(band(surface,y,y+.15f),.24f);
                }
            }else if(p.fittedSlot==14||p.fittedSlot==15){
                addRidge(band(surface,p.fittedSlot==14?19.5f:30.45f,p.fittedSlot==14?19.95f:30.75f),.19f);
            }
        }
        if(lunar&&b==4){
            relief(raised,b,band(surface,20.05f,21.05f),gold,.13f);
            relief(raised,b,band(surface,28.85f,29.55f),gold,.12f);
            if(surface[0].p.z+surface[1].p.z+surface[2].p.z<-.4f){
                // The two lapels run flush with the chest, including its changed curvature.
                auto front=band(surface,21.15f,29.f);
                for(float side:{-1.f,1.f})relief(raised,b,stripe(front,side*.235f,-side*4.9f,.27f),gold,.19f);
                for(int j=0;j<4;++j)relief(raised,b,diamond(surface,0,24.f+1.12f*j,.43f,.43f),gold,.22f);
            }
        }
        if(lunar&&(b==16||b==22))relief(raised,b,band(surface,18.05f,18.75f),gold,.13f);
        if(armored&&!forged&&p.fittedSlot==0&&b==4){
            if(surface[0].p.z+surface[1].p.z+surface[2].p.z<-.35f){
                for(float side:{-1.f,1.f})for(int j=0;j<3;++j)
                    relief(raised,b,diamond(surface,side*1.6f,22.1f+j*1.8f,1.22f,.73f),leather,.25f);
                for(float side:{-1.f,1.f})relief(raised,b,stripe(band(surface,21.f,29.f),side*.17f,-side*2.8f,.17f),wine,.21f);
                for(int j=0;j<4;++j)relief(raised,b,diamond(surface,0,22.3f+j*1.48f,.32f,.24f),silver,.29f);
            }
        }
    }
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
    if(int choice=t.channel?p.materialSecondary:p.materialPrimary;choice>0&&choice<fabricCount)return fabricPreset(choice);
    if(p.fittedSlot==0&&p.style==2&&!identity::armor(p))return t.channel?Metal:Silk;
    if(p.fittedSlot==1&&p.style==2&&!identity::armor(p))return t.channel?Suede:Silk;
    if(identity::armor(p))return t.color.z>.4f?Metal:BlackLeather;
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
        b.rings(33,{{20.1f,3.9f,2.4f},{18.f,4.0f,2.6f},{bottom,4.8f+i*.55f,3.4f+i*.25f}},co,16,false);
        b.rings(33,{{19.6f,4.0f,2.5f},{20.5f,3.9f,2.4f}},gold,16,false);b.add(c,3);}
    // Ears, all attached to the head.
    for(int i=0;i<3;++i){Builder b(i==0?"OREJAS GATO":i==1?"OREJAS ZORRO":"OREJAS CONEJO");float h=i==0?4.f:i==1?5.3f:8.f;Vec co=i==0?ink:i==1?fur:ivory;
        for(float s:{-1.f,1.f}){Vec a{s*.9f,36.3f,.2f},d{s*(i==2?2.6f:4.4f),37.2f+h,.6f},m{s*2.5f,37.7f+h*.29f,.15f};
            b.leaf(10,a,m,d,i==2?1.1f:1.65f,co);b.leaf(10,blank::add(a,{0,.4f,-.20f}),blank::add(m,{0,.1f,-.24f}),blank::add(d,{0,-1.f,-.2f}),i==2?.55f:.85f,pink);}
        b.add(c,5);}
    // Tails are sculpted tapered polyhedral segments on pelvis.
    for(int i=0;i<3;++i){Builder b(i==0?"COLA FELINA":i==1?"COLA ZORRO":"COLA DRAGON");Vec co=i==0?ink:i==1?fur:jade;Vec a{0,17.4f,1.9f},d{0,17.f,5.2f},e{1,18.5f,8.5f},f{2.5f,21.f,10.f};float rr=i==0?.55f:i==1?1.45f:1.1f;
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
        b.part.triangles.erase(std::remove_if(b.part.triangles.begin(),b.part.triangles.end(),[](const Triangle& t){return (t.points[0].z+t.points[1].z+t.points[2].z)/3<-.085f&&(t.points[0].y+t.points[1].y+t.points[2].y)/3<.40f;}),b.part.triangles.end());b.add(c,8);}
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
        b.rod(bone,a,d,.31f,.23f,wood);Vec e=blank::mix(a,d,.23f);b.rod(bone,a,e,1.7f,.6f,i==1?jade:gold,12);
        b.rod(bone,blank::mix(a,d,.17f),blank::mix(a,d,.25f),.75f,.60f,leather,12);if(i==1)b.rod(bone,blank::mix(a,d,.91f),d,.42f,.42f,gold);b.add(c,12);}
    for(int i=0;i<3;++i){Builder b(i==0?"CAPA DE VIAJERO":i==1?"CAPA LUNAR":"MANTO CEREMONIAL");Vec co=i==0?jade:i==1?ink:wine;float low=i==2?9.f:i==1?15.f:19.f;
        for(int j=0;j<10;++j){float x=-1.f+j*.2f,x2=x+.2f;auto pt=[&](float u,float t){return Vec{u*(3.4f+t*2.1f),29.1f-(29.1f-low)*t,2.8f+t*2.7f+.22f*std::cos(u*5*pi)};};b.quad(4,pt(x,0),pt(x2,0),pt(x2,.96f),pt(x,.96f),co);b.quad(4,pt(x,.96f),pt(x2,.96f),pt(x2,1),pt(x,1),gold);}
        b.rod(4,{-2.7f,29.2f,-1.9f},{2.7f,29.2f,-1.9f},.22f,.22f,gold);b.add(c,13);}
    for(int i=0;i<2;++i){Builder b(i==0?"CINTURON DE CUERO":"FAJA CEREMONIAL");b.rings(33,{{19.3f,4.05f,2.54f},{20.4f,4.05f,2.54f}},i==0?leather:wine,16,false);b.box(33,{0,19.85f,-2.68f},{1.5f,1.1f,.4f},gold);b.add(c,14);}
    for(int i=0;i<2;++i){Builder b(i==0?"COLLAR DE JADE":"AMULETO LUNAR");b.rod(4,{-1.7f,30.1f,-1.15f},{0,26.5f,-2.65f},.17f,.12f,gold);b.rod(4,{1.7f,30.1f,-1.15f},{0,26.5f,-2.65f},.17f,.12f,gold);b.leaf(4,{0,26.5f,-2.9f},{0,25.7f,-3.f},{0,24.9f,-2.9f},.65f,i==0?jade:silver);b.add(c,15);}
    // Crimson Shadow: independently selectable leather and metal equipment.
    c.parts[0].push_back(fitted("SOMBRA CARMESI - PETO",0,1,ink));
    c.parts[1].push_back(fitted("SOMBRA CARMESI - PANTALON",1,0,ink));
    c.parts[2].push_back(fitted("SOMBRA CARMESI - BOTAS",2,2,ink));
    c.parts[10].push_back(fitted("SOMBRA CARMESI - HOMBRERAS",10,0,ink));
    c.parts[10].push_back(fitted("SOMBRA CARMESI - BRAZALES",10,1,ink));
    c.parts[14].push_back(fitted("SOMBRA CARMESI - CINTURON",14,0,ink));
    {Builder b("SOMBRA CARMESI - FALDON");
        for(float side:{-1.f,1.f})for(int j=0;j<3;++j){float x=side*(1.6f+j*.8f);
            b.leaf(33,{x,19.5f,-2.7f},{x*1.08f,15.5f,-2.8f},{x*1.13f,11.f+j,-2.65f},.68f,j==0?wine:ink);}
        b.add(c,3);}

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
    // Pleated fabric cape fixed at the upper back; free hem is simulated.
    Builder b("VIGILIA OBSIDIANA - CAPA");
    b.part.materialPrimary=8;b.part.materialSecondary=3;
    auto point=[](float u,float t){return Vec{u*(3.2f+1.7f*t),29.25f-23.5f*t,2.6f+2.5f*t+.27f*std::cos(u*7*pi)*t};};
    for(int j=0;j<14;++j)for(int k=0;k<16;++k){
        float u=-1.f+j/7.f,v=-1.f+(j+1)/7.f,t=k/16.f,d=(k+1)/16.f;
        auto co=blank::mul(ash,(j%2)?.71f:.60f);b.quad(4,point(u,t),point(v,t),point(v,d),point(u,d),co);
    }
    size_t first=b.part.triangles.size();
    for(float sign:{-1.f,1.f})b.rod(4,{sign*2.5f,29.3f,2.8f},{sign*2.5f,29.55f,-1.4f},.20f,.15f,silver);
    for(size_t i=first;i<b.part.triangles.size();++i)b.part.triangles[i].channel=1;
    b.add(c,13);
}
inline Vec tint(Vec base,size_t selection){if(!selection||selection>8)return base;Vec col=appearance::clothPalette[selection-1];float light=.45f+.55f*std::max({base.x,base.y,base.z});return blank::mul(col,light);}
}

