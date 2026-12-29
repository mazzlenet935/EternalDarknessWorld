#pragma once
#include "EASEditor.h"
namespace edw::eas {
// Build a planar atlas from the actual triangles for sources without native UVs.
struct MaterialView {
    std::string name;
    const lowpoly::Mesh* mesh=nullptr;
    Vec tint{1,1,1};
    const identity::Part* part=nullptr;
    const identity::Layer* image=nullptr;
    int group=-1;
};
inline const lowpoly::Mesh* wireMesh=nullptr;
inline const identity::Part* wirePart=nullptr;
inline int wireGroup=-1;
struct Atlas {
    struct Tile {std::array<Vec,3> uv,color,normal;};
    std::vector<Tile> tiles;
    size_t islands=0;
    static bool intersects(const std::array<Vec,3>& a,const std::array<Vec,3>& b){
        auto separated=[](const auto& p,const auto& q){
            for(int i=0;i<3;++i){
                auto edge=blank::sub(p[(i+1)%3],p[i]);
                Vec axis{-edge.y,edge.x,0};
                auto side=[&](Vec v){return lowpoly::dot(blank::sub(v,p[i]),axis);};
                // UV Y is inverted, interiors lie to the right.
                if(side(q[0])>=-1e-7f&&side(q[1])>=-1e-7f&&side(q[2])>=-1e-7f)return true;
            }
            return false;
        };
        return !separated(a,b)&&!separated(b,a);
    }
    static constexpr int W=150,H=150;
    struct Pixel {Vec color{},normal{};float depth=-1e10f;bool edge=false;};
    std::vector<Pixel> pixels;
    MaterialView last{};
    void build(const MaterialView& v){
        if(!pixels.empty()&&v.mesh==last.mesh&&v.part==last.part&&v.image==last.image&&v.group==last.group&&
           v.tint.x==last.tint.x&&v.tint.y==last.tint.y&&v.tint.z==last.tint.z)return;
        last=v;tiles.clear();islands=0;pixels.assign(W*H,Pixel{});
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
        struct Face {
            std::array<Vec,3> p,n,c;
            Vec normal;
            float area;
            std::array<int,3> adjacent{-1,-1,-1};
        };
        std::vector<Face> source;
        using Edge=std::array<int,6>;
        std::map<Edge,std::pair<int,int>> edges;
        faces([&](int b,const auto& points,const auto& normals,const auto& colors){
            if(b<0||b>=base)return;
            Face f{points,normals,colors,{},0};
            for(auto& p:f.p)p=bind(b,p);
            auto n=lowpoly::cross(blank::sub(f.p[1],f.p[0]),blank::sub(f.p[2],f.p[0]));
            f.area=std::sqrt(lowpoly::dot(n,n));
            if(!(f.area>1e-9f))return;
            f.normal=blank::mul(n,1.f/f.area);
            int id=int(source.size());
            auto key=[](Vec p){return std::array<int,3>{int(std::round(p.x*10000)),int(std::round(p.y*10000)),int(std::round(p.z*10000))};};
            for(int i=0;i<3;++i){
                auto a=key(f.p[i]),b2=key(f.p[(i+1)%3]);
                if(a>b2)std::swap(a,b2);
                Edge edge{a[0],a[1],a[2],b2[0],b2[1],b2[2]};
                auto [it,fresh]=edges.emplace(edge,std::pair{id,i});
                if(!fresh){
                    auto [other,slot]=it->second;
                    if(other!=id){source[other].adjacent[slot]=id;f.adjacent[i]=other;}
                    edges.erase(it);
                }
            }
            source.push_back(f);
        });
        struct Chart {
            size_t begin,end;
            float x0=1.e10f,y0=1.e10f,x1=-1.e10f,y1=-1.e10f;
            float x=0,y=0;
        };
        std::vector<Chart> charts;
        std::vector<int> order;
        for(int i=0;i<int(source.size());++i)order.push_back(i);
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){return source[a].area>source[b].area;});
        std::vector<bool> used(source.size());
        // Grow adjacent, consistently oriented charts. Reject any triangle
        // whose projected interior overlaps one already in this island.
        for(int seed:order){
            if(used[seed])continue;
            Vec z=source[seed].normal;
            Vec x=lowpoly::unit(lowpoly::cross(std::abs(z.y)<.95f?Vec{0,1,0}:Vec{1,0,0},z));
            Vec y=lowpoly::cross(z,x);
            Chart chart{tiles.size(),tiles.size()};
            std::vector<int> queue{seed};
            for(size_t q=0;q<queue.size()&&tiles.size()-chart.begin<1024;++q){
                int id=queue[q];auto& f=source[id];
                if(used[id]||lowpoly::dot(f.normal,z)<.42f)continue;
                Tile tile{};tile.color=f.c;
                for(int i=0;i<3;++i){
                    Vec p=f.p[i],n=f.n[i];
                    tile.uv[i]={lowpoly::dot(p,x),-lowpoly::dot(p,y),0};
                    float facing=lowpoly::dot(n,z)<0?-1.f:1.f;
                    tile.normal[i]={.5f+.5f*facing*lowpoly::dot(n,x),.5f+.5f*facing*lowpoly::dot(n,y),.5f+.5f*facing*lowpoly::dot(n,z)};
                }
                bool overlap=false;
                for(size_t j=chart.begin;j<tiles.size();++j){
                    if(intersects(tile.uv,tiles[j].uv)){overlap=true;break;}
                }
                if(overlap)continue;
                used[id]=true;tiles.push_back(tile);
                for(auto p:tile.uv){
                    chart.x0=std::min(chart.x0,p.x);chart.x1=std::max(chart.x1,p.x);
                    chart.y0=std::min(chart.y0,p.y);chart.y1=std::max(chart.y1,p.y);
                }
                for(int other:f.adjacent)if(other>=0&&!used[other])queue.push_back(other);
            }
            chart.end=tiles.size();
            if(chart.begin!=chart.end)charts.push_back(chart);
        }
        if(charts.empty())return;
        std::stable_sort(charts.begin(),charts.end(),[](auto& a,auto& b){return a.y1-a.y0>b.y1-b.y0;});
        float area=0,maxW=0;
        for(auto& c:charts){area+=(c.x1-c.x0)*(c.y1-c.y0);maxW=std::max(maxW,c.x1-c.x0);}
        float pad=.003f*std::sqrt(area),best=1.e20f;
        auto pack=[&](float width,bool commit){
            float x=0,y=0,h=0,w=0;
            for(auto& c:charts){
                float dx=c.x1-c.x0+pad,dy=c.y1-c.y0+pad;
                if(x>0&&x+dx>width){x=0;y+=h;h=0;}
                if(commit){c.x=x+pad*.5f;c.y=y+pad*.5f;}
                x+=dx;h=std::max(h,dy);w=std::max(w,x);
            }
            return std::max(w,y+h);
        };
        float fit=maxW+pad;
        for(int i=0;i<32;++i){
            float width=std::max(maxW+pad,std::sqrt(area)*(.85f+i*.035f));
            float size=pack(width,false);
            if(size<best){best=size;fit=width;}
        }
        pack(fit,true);
        for(auto& c:charts)for(size_t j=c.begin;j<c.end;++j)for(auto& p:tiles[j].uv){
            p.x=(p.x-c.x0+c.x)/best;p.y=(p.y-c.y0+c.y)/best;
        }
        islands=charts.size();
    }
};
}
