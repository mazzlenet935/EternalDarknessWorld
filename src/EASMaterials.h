#pragma once
#include "EASEditor.h"
namespace edw::eas {
// Native EDW bodies store mesh attributes, not image UVs. Pack six
// orthographic views for inspection without changing the source vertices.
struct MaterialView {
    std::string name;
    const lowpoly::Mesh* mesh=nullptr;
    Vec tint{1,1,1};
    const identity::Part* part=nullptr;
    const identity::Layer* image=nullptr;
    int group=-1;
};
struct Atlas {
    static constexpr int W=150,H=150;
    struct Pixel {Vec color{},normal{};float depth=-1e10f;bool edge=false;};
    std::vector<Pixel> pixels;
    MaterialView last{};
    void build(const MaterialView& v){
        if(!pixels.empty()&&v.mesh==last.mesh&&v.part==last.part&&v.image==last.image&&v.group==last.group&&
           v.tint.x==last.tint.x&&v.tint.y==last.tint.y&&v.tint.z==last.tint.z)return;
        last=v;pixels.assign(W*H,Pixel{});
        if(v.image){
            auto& im=*v.image;
            if(!im.cols||!im.rows)return;
            for(int y=0;y<H;++y)for(int x=0;x<W;++x){
                auto n=4ull*((y*im.rows/H)*im.cols+x*im.cols/W);
                if(n+3>=im.rgba.size())continue;
                auto& dst=pixels[y*W+x];dst.depth=im.rgba[n+3]/255.f;
                dst.color={im.rgba[n]/255.f,im.rgba[n+1]/255.f,im.rgba[n+2]/255.f};
            }
            return;
        }
        Vec lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
        auto faces=[&](auto emit){
            if(v.mesh)for(auto& t:*v.mesh){
                if(v.group>=0&&partOf(t.bone)!=v.group)continue;
                std::array<Vec,3> colors{};
                for(int i=0;i<3;++i){
                    auto rgb=t.tint[i];
                    colors[i]=rgb[0]||rgb[1]||rgb[2]?Vec{v.tint.x*rgb[0]/255.f,v.tint.y*rgb[1]/255.f,v.tint.z*rgb[2]/255.f}:blank::mul(v.tint,t.shade);
                }
                emit(t.bone,t.points,t.normals,colors);
            }
            if(v.part)for(auto& t:v.part->triangles){
                Vec n=lowpoly::unit(lowpoly::cross(blank::sub(t.points[1],t.points[0]),blank::sub(t.points[2],t.points[0])));
                emit(t.bone,t.points,std::array<Vec,3>{n,n,n},std::array<Vec,3>{t.color,t.color,t.color});
            }
        };
        auto bind=[](int b,Vec p){return blank::add(blank::bones[b].pivot,blank::mul(p,16));};
        faces([&](int b,const auto& points,const auto&,const auto&){
            if(b<0||b>=base)return;
            for(auto local:points){
                auto p=bind(b,local);
                lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            }
        });
        auto center=blank::mix(lo,hi,.5f);
        auto span=blank::sub(hi,lo);
        faces([&](int b,const auto& points,const auto& normals,const auto& colors){
            if(b<0||b>=base)return;
            for(int face=0;face<6;++face){
                int axis=face/2;
                float sign=face%2?-1.f:1.f;
                auto project=[&](Vec p){
                    if(axis==0)return Vec{sign*p.x,-p.y,sign*p.z};
                    if(axis==1)return Vec{-sign*p.z,-p.y,sign*p.x};
                    return Vec{p.x,sign*p.z,sign*p.y};
                };
                auto size=project(span);
                float scale=std::min(46.f/std::max(.001f,std::abs(size.x)),71.f/std::max(.001f,std::abs(size.y)));
                Vec q[3];
                for(int i=0;i<3;++i){
                    auto t=project(blank::sub(bind(b,points[i]),center));
                    q[i]={25.f+50*(face%3)+t.x*scale,37.5f+75*(face/3)+t.y*scale,t.z};
                }
                auto u=blank::sub(q[1],q[0]),w=blank::sub(q[2],q[0]);
                float det=u.x*w.y-u.y*w.x;
                if(std::abs(det)<1e-6f)continue;
                int x0=int(std::min({q[0].x,q[1].x,q[2].x})),x1=int(std::max({q[0].x,q[1].x,q[2].x}));
                int y0=int(std::min({q[0].y,q[1].y,q[2].y})),y1=int(std::max({q[0].y,q[1].y,q[2].y}));
                for(int y=std::max(0,y0);y<=std::min(H-1,y1);++y)for(int x=std::max(0,x0);x<=std::min(W-1,x1);++x){
                    float dx=x+.5f-q[0].x,dy=y+.5f-q[0].y;
                    float a=(dx*w.y-dy*w.x)/det,c=(dy*u.x-dx*u.y)/det,d=1-a-c;
                    if(std::min({a,c,d})<0)continue;
                    float z=q[0].z+a*u.z+c*w.z;
                    auto& pixel=pixels[y*W+x];if(z<=pixel.depth)continue;
                    Vec n=project(lowpoly::unit(blank::add(blank::mul(normals[0],d),blank::add(blank::mul(normals[1],a),blank::mul(normals[2],c)))));
                    auto color=blank::add(blank::mul(colors[0],d),blank::add(blank::mul(colors[1],a),blank::mul(colors[2],c)));
                    pixel={color,{.5f+.5f*n.x,.5f-.5f*n.y,.5f+.5f*n.z},z,std::min({a,c,d})<.075f};
                }
            }
        });
    }
};
}
