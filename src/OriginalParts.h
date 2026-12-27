#pragma once
#include "Identity.h"
// Original EDW low-poly collection. Coordinates are authored in the Base Blank
// bind-space units; no geometry from third-party wardrobe assets is used.
namespace edw::original {
using identity::Part;
using identity::Triangle;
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
// Derive close-fitting garments from the user's base-body mesh and its rig.
// New vertex offset/color masks are original, not copied clothing geometry.
inline std::vector<Triangle> fit(const Part& p,const lowpoly::Mesh& body){
    std::vector<Triangle> out;
    if(p.fittedSlot<0)return out;
    auto is=[&](int b,std::initializer_list<int> l){return std::find(l.begin(),l.end(),b)!=l.end();};
    for(auto& t:body){
        int b=t.bone;float y=(t.points[0].y+t.points[1].y+t.points[2].y)/3*16+blank::bones[b].pivot.y;bool include=false;
        if(p.fittedSlot==0)include=b==4||((p.style!=1)&&is(b,{15,21}))||((p.style==2)&&is(b,{16,22}));
        if(p.fittedSlot==1)include=is(b,{33,36,39})||(p.style!=1&&is(b,{37,40})&&y>2.6f);
        if(p.fittedSlot==2)include=is(b,{38,41})||(p.style>0&&is(b,{37,40})&&y<(p.style==1?4.8f:7.4f));
        if(!include)continue;
        Triangle q{b,{},p.garmentColor,t.joints};
        float z=(t.points[0].z+t.points[1].z+t.points[2].z)/3*16+blank::bones[b].pivot.z;
        if(p.fittedSlot==0&&b==4&&(std::abs(y-20.5f)<.7f||std::abs(y-29.f)<.6f||((p.style==2)&&z<0&&std::abs(t.points[0].x*16)<.20f)))q.color=gold;
        if(p.fittedSlot==1&&b==33&&y>19.3f)q.color=leather;
        if(p.fittedSlot==2&&y<1.0f)q.color=ink;
        for(size_t i=0;i<3;++i){auto v=t.points[i];auto normal=t.normals[i];if(!t.joints[i]&&lowpoly::dot(normal,Vec{v.x,0,v.z})<0)normal=blank::mul(normal,-1.f);
            q.points[i]=blank::add(v,blank::mul(normal,p.style==2?.024f:.014f));}
        out.push_back(q);
    }
    // Raised collar, overlapping lapels and embroidered metal clasps.
    if(p.fittedSlot==0&&p.style==2){
        Builder b("LUNAR RELIEF");
        for(float side:{-1.f,1.f}){
            Vec a{side*1.4f,29.8f,-1.8f},m{side*2.1f,26.7f,-3.1f},d{0,21.3f,-2.9f};
            b.rod(4,a,m,.24f,.32f,gold,6);b.rod(4,m,d,.32f,.19f,gold,6);
        }
        for(int j=0;j<3;++j){float y=25.f-j*1.25f;b.leaf(4,{0,y+.5f,-3.25f},{0,y,-3.45f},{0,y-.5f,-3.25f},.38f,gold);}
        out.insert(out.end(),b.part.triangles.begin(),b.part.triangles.end());
    }
    return out;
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
    {Builder b("SOMBRA CARMESI - PETO");
        b.rings(4,{{20.4f,3.35f,2.55f},{22.1f,3.45f,2.65f},{25.4f,4.05f,3.15f},{28.2f,4.15f,2.65f},{29.4f,3.15f,2.15f}},ink,20,false);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<3;++j){float y=22.4f+j*1.6f;
                b.leaf(4,{side*.15f,y-.7f,-2.95f},{side*1.7f,y,-3.25f},{side*3.1f,y+.8f,-2.05f},.72f,leather);}
            b.rod(4,{side*2.5f,29.f,-1.8f},{side*1.3f,21.f,-2.85f},.22f,.25f,wine,8);
        }
        for(int j=0;j<4;++j){float y=22.4f+j*1.35f;b.box(4,{0,y,-3.35f},{.75f,.35f,.26f},silver);}
        b.add(c,0);}
    c.parts[1].push_back(fitted("SOMBRA CARMESI - PANTALON",1,0,ink));
    c.parts[2].push_back(fitted("SOMBRA CARMESI - BOTAS",2,2,ink));
    {Builder b("SOMBRA CARMESI - HOMBRERAS");
        for(float side:{-1.f,1.f}){int bone=side>0?15:21;
            for(int j=0;j<3;++j){float y=29.5f-j*.85f,x=side*(4.3f+j*.35f);
                b.rings(bone,{{y+.65f,1.55f,1.65f,x},{y,2.05f,2.05f,x},{y-.48f,1.85f,1.85f,x}},j==0?wine:ink,12,false);
                b.rings(bone,{{y-.35f,1.91f,1.91f,x},{y-.5f,1.87f,1.87f,x}},silver,12,false);}
        }b.add(c,10);}
    {Builder b("SOMBRA CARMESI - BRAZALES");
        for(float side:{-1.f,1.f}){int bone=side>0?16:22;float x=side*3.75f;
            b.rings(bone,{{18.f,1.2f,1.25f,x},{20.2f,1.65f,1.65f,x},{22.4f,1.5f,1.5f,x}},wine,12,false);
            for(float y:{18.3f,21.9f})b.rings(bone,{{y,1.67f,1.67f,x},{y+.32f,1.67f,1.67f,x}},ink,12,false);
            b.leaf(bone,{x,18.4f,-1.65f},{x,20.4f,-1.85f},{x,22.1f,-1.55f},.65f,silver);
        }b.add(c,10);}
    {Builder b("SOMBRA CARMESI - CINTURON");
        b.rings(33,{{19.2f,4.1f,2.65f},{20.4f,4.1f,2.65f}},wine,20,false);
        b.box(33,{0,19.8f,-2.9f},{1.5f,1.1f,.48f},silver);
        for(float side:{-1.f,1.f}){b.box(33,{side*3.3f,18.3f,-.8f},{1.65f,2.8f,1.8f},leather);b.box(33,{side*3.3f,19.3f,-1.1f},{1.8f,.8f,1.8f},wine);}
        b.add(c,14);}
    {Builder b("SOMBRA CARMESI - FALDON");
        for(float side:{-1.f,1.f})for(int j=0;j<3;++j){float x=side*(1.6f+j*.8f);
            b.leaf(33,{x,19.5f,-2.7f},{x*1.2f,15.5f,-3.1f},{x*1.3f,11.f+j,-2.8f},.68f,j==0?wine:ink);}
        b.add(c,3);}

}
inline Vec tint(Vec base,size_t selection){if(!selection||selection>8)return base;Vec col=appearance::clothPalette[selection-1];float light=.45f+.55f*std::max({base.x,base.y,base.z});return blank::mul(col,light);}
}
