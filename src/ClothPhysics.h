#pragma once
#include "OriginalParts.h"
#include "GarmentConstruction.h"
namespace edw::cloth {
inline float length(Vec q){return std::sqrt(materials::dot(q,q));}
inline Vec unit(Vec q){float n=length(q);return n>1.e-6f?blank::mul(q,1.f/n):Vec{};}
struct Capsule{Vec a,b;float radius;bool contains(Vec p)const{
    auto axis=blank::sub(b,a),d=blank::sub(p,a);
    d=blank::sub(d,blank::mul(axis,std::clamp(materials::dot(d,axis)/std::max(1.e-8f,materials::dot(axis,axis)),0.f,1.f)));
    return materials::dot(d,d)<radius*radius;
}};
struct Hit{Vec p;bool hit=false;};
// Swept contact, including moving rigid assets. A cloth particle cannot
// teleport through a thin voxel merely because the next frame is clear.
template<class Solid> Hit sweep(Vec a,Vec b,const Solid& solid){
    if(solid(a)){
        if(!solid(b))return {b,true};
        constexpr Vec axes[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(float r:{.025f,.05f,.10f,.18f})for(auto axis:axes){auto q=blank::add(b,blank::mul(axis,r));if(!solid(q))return {q,true};}
        return {a,true};
    }
    int steps=std::clamp(int(std::ceil(length(blank::sub(b,a))/.035f)),1,12);
    Vec prev=a;
    for(int i=1;i<=steps;++i){auto q=blank::mix(a,b,float(i)/steps);if(solid(q)){
        for(int j=0;j<5;++j){auto mid=blank::mix(prev,q,.5f);if(solid(mid))q=mid;else prev=mid;}
        return {prev,true};
    }prev=q;}
    return {b,false};
}
struct Patch{
    struct Node{Vec bind{},target{},pos{},previous{};float rigid=0,mass=1,hold=0;int material=0;bool pin=false;};
    struct Link{int a,b;float rest=0,strength=1;construction::JointKind joint=construction::JointKind::Stitch;};
    std::vector<Node> nodes;std::vector<Link> links;
    const void* meshKey=nullptr;size_t revision=~size_t(0);int primary=-1,secondary=-1,cols=0,rows=0;
    float top=0,bottom=0,topWidth=1,bottomWidth=1,time=-1;
    bool loop=false,ready=false;
    void clear(){*this=Patch{};}
    bool valid()const{return !nodes.empty();}
    Vec uv(Vec p)const{
        float t=std::clamp((top-p.y)/std::max(.01f,top-bottom),0.f,1.f);
        float s=loop?(std::atan2(p.x,p.z)/original::pi*.5f+.5f):(.5f+.5f*p.x/std::max(.1f,topWidth+(bottomWidth-topWidth)*t));
        if(loop)s-=std::floor(s);else s=std::clamp(s,0.f,1.f);
        return {s,t,0};
    }
    int id(int x,int y)const{return y*cols+(loop?(x+cols)%cols:std::clamp(x,0,cols-1));}
    bool build(const identity::Part& part,const std::vector<identity::Triangle>& mesh,size_t rev,bool skirt,int pm=0,int sm=0){
        if(meshKey==&mesh&&revision==rev&&primary==pm&&secondary==sm&&loop==skirt)return valid();
        clear();meshKey=&mesh;revision=rev;primary=pm;secondary=sm;loop=skirt;cols=skirt?12:9;rows=skirt?8:11;
        struct Sample{Vec p;float rigid,mass;int material;};
        std::vector<Sample> sample;
        top=-1000;bottom=1000;
        for(auto& t:mesh)if(!t.rigidDetail){
            auto f=original::fabric(part,t,pm,sm);const auto& mat=materials::get(f==original::Plain?0:int(f)-1000);
            for(auto v:t.points){auto p=anatomy::rest(t.bone,v);if(!loop&&p.z<.45f)continue;
                sample.push_back({p,mat.shape==materials::Cloth?1-mat.flexibility:1.f,mat.mass,f==original::Plain?0:int(f)-1000});
                top=std::max(top,p.y);bottom=std::min(bottom,p.y);
            }
        }
        if(sample.size()<12||top-bottom<1.f)return false;
        if(!loop){topWidth=bottomWidth=.5f;
            for(auto q:sample){if(q.p.y>top-(top-bottom)*.22f)topWidth=std::max(topWidth,std::abs(q.p.x));if(q.p.y<bottom+(top-bottom)*.22f)bottomWidth=std::max(bottomWidth,std::abs(q.p.x));}
        }
        nodes.resize(cols*rows);
        std::vector<float> best(nodes.size(),1.e9f),reinforced(nodes.size(),0.f);
        for(auto q:sample){auto u=uv(q.p);float cx=u.x*(loop?cols:cols-1),cy=u.y*(rows-1);
            for(int y=std::max(0,int(cy)-1);y<=std::min(rows-1,int(cy)+2);++y)for(int xx=int(cx)-1;xx<=int(cx)+2;++xx){
                int x=loop?(xx+cols)%cols:std::clamp(xx,0,cols-1),n=id(x,y);float dx=std::abs(cx-x);if(loop)dx=std::min(dx,float(cols)-dx);
                float d=dx*dx+(cy-y)*(cy-y);
                if(d<best[n]){best[n]=d;nodes[n].bind=q.p;nodes[n].rigid=q.rigid;nodes[n].mass=q.mass;nodes[n].material=q.material;}
                if(d<.42f)reinforced[n]=std::max(reinforced[n],q.rigid);
            }
        }
        for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){int n=id(x,y);if(best[n]>1.e8f){clear();return false;}
            auto& q=nodes[n];q.pin=y==0||(loop&&y==1);q.rigid=std::max(q.rigid,reinforced[n]);
            auto join=[&](int x2,int y2,float strength){if(y2>=rows||(!loop&&x2>=cols))return;int b=id(x2,y2);if(n!=b)links.push_back({n,b,0,strength});};
            join(x+1,y,1);join(x,y+1,1);join(x+1,y+1,.80f);if(x>0||loop)join(x-1,y+1,.80f);
            join(x,y+2,.25f);join(x+2,y,.25f);
        }
        for(auto& e:links)if(nodes[e.a].rigid>.85f&&nodes[e.b].rigid>.85f)e.joint=construction::JointKind::Rivet;
        return true;
    }
    // Low-resolution spring / distance solver. The high-resolution surface
    // receives a bilinear displacement; neighboring metal and textile share
    // the same points and cannot drift apart as separate visual layers.
    template<class Target,class Contact,class Solid>
    void step(float now,const Target& target,const Contact& contact,const Solid& solid){
        if(!valid())return;
        for(auto& n:nodes){
            auto next=target(n.bind);
            // The waist follows the pelvis immediately during jumps, while
            // only a small relative inertia remains in the attached panels.
            if(ready){auto shift=blank::sub(next,n.target);float follow=loop?.94f:std::clamp(1.f-uv(n.bind).y*.78f,.22f,1.f);shift.y*=follow;shift.x*=loop?.70f:follow;shift.z*=loop?.70f:follow;n.pos=blank::add(n.pos,shift);n.previous=blank::add(n.previous,shift);}
            n.target=next;
        }
        float dt=now-time;
        bool reset=!ready||dt<0||dt>.20f||length(blank::sub(nodes[0].pos,nodes[0].target))>.75f;
        if(reset){for(auto& n:nodes){n.pos=n.previous=n.target;n.hold=0;}for(auto& e:links)e.rest=length(blank::sub(nodes[e.a].pos,nodes[e.b].pos));ready=true;time=now;return;}
        if(dt<1.f/120.f)return;
        time=now;int steps=std::clamp(int(std::ceil(dt*60)),1,3);float h=std::min(dt,.05f)/steps;
        for(int sub=0;sub<steps;++sub){
            for(auto& n:nodes){
                if(n.pin){n.pos=n.previous=n.target;continue;}
                auto old=n.pos;auto vel=blank::mul(blank::sub(n.pos,n.previous),(loop?.72f:.89f)-.10f*n.rigid);
                float pull=((loop?42.f:18.f)+25.f*n.rigid)*h*h;
                auto next=blank::add(blank::add(old,vel),blank::mul(blank::sub(n.target,old),pull));
                next.y-=(loop?.7f:2.8f)*h*h/std::max(.5f,n.mass);
                if(n.hold>0&&length(blank::sub(n.target,old))<.28f){next=blank::mix(old,next,.18f);n.hold=std::max(0.f,n.hold-h);}else n.hold=0;
                n.previous=old;n.pos=contact(n.bind,next);
                auto hit=sweep(old,n.pos,solid);n.pos=hit.p;if(hit.hit){if(n.hold<=0)n.hold=.12f;n.previous=blank::mix(n.previous,n.pos,.80f);}
            }
            for(int pass=0;pass<4;++pass){
                for(auto& e:links){
                    auto& a=nodes[e.a];auto& b=nodes[e.b];auto d=blank::sub(b.pos,a.pos);float len=length(d);
                    if(len<1.e-6f||e.rest<.001f)continue;
                    float stiff=std::max(a.rigid,b.rigid);
                    float gain=(.54f+.44f*stiff)*e.strength*(1.f-construction::joint(e.joint).compliance*.35f);
                    if(len<e.rest)gain*=.65f+.35f*stiff;
                    float wa=a.pin?0.f:1.f/std::max(.4f,a.mass),wb=b.pin?0.f:1.f/std::max(.4f,b.mass);
                    if(wa+wb<=0)continue;
                    auto off=blank::mul(d,(len-e.rest)/len*gain/(wa+wb));
                    a.pos=blank::add(a.pos,blank::mul(off,wa));b.pos=blank::sub(b.pos,blank::mul(off,wb));
                }
                for(auto& n:nodes)if(!n.pin){
                    auto q=contact(n.bind,n.pos);
                    // The finite tether releases a snag rather than dragging
                    // the entire avatar or stretching the mesh indefinitely.
                    auto delta=blank::sub(q,n.target);float d=length(delta);
                    float maxLag=loop?.055f:(.035f+.20f*uv(n.bind).y);
                    if(d>maxLag){q=blank::add(n.target,blank::mul(delta,maxLag/d));n.hold=0;}
                    auto hit=sweep(n.previous,q,solid);n.pos=contact(n.bind,hit.p);if(hit.hit&&n.hold<=0)n.hold=.12f;
                }
            }
        }
    }
    Vec displacement(Vec bind)const{
        if(!ready||!valid())return {};
        auto u=uv(bind);float x=u.x*(loop?cols:cols-1),y=u.y*(rows-1);
        int x0=int(x),y0=std::min(rows-1,int(y)),y1=std::min(rows-1,y0+1);
        auto delta=[&](int i,int j){auto& n=nodes[id(i,j)];return blank::sub(n.pos,n.target);};
        auto d=blank::mix(blank::mix(delta(x0,y0),delta(x0+1,y0),x-x0),blank::mix(delta(x0,y1),delta(x0+1,y1),x-x0),y-y0);
        return blank::mul(d,std::clamp((u.y-(loop?.14f:0.f))*8.f,0.f,1.f));
    }
};
}
