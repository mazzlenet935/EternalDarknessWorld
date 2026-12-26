#pragma once
#include "LowPolyMesh.h"
namespace edw::joints {
// Carve a socket in the original capped mesh. Directed edges of removed
// triangles give the exact winding and positions needed by the new surface.
struct Corner {int bone; Vec p;};
using Loop=std::vector<Corner>;
using Key=std::array<int,3>;
inline Key key(Vec p){
    return {int(std::round(p.x*10000)),int(std::round(p.y*10000)),int(std::round(p.z*10000))};
}
inline Vec absolute(int b,Vec p){return blank::add(blank::bones[b].pivot,blank::mul(p,16));}
template<class Mask> Loop socket(lowpoly::Mesh& mesh,int b,Mask remove){
    std::map<std::pair<Key,Key>,Vec> edges;
    mesh.erase(std::remove_if(mesh.begin(),mesh.end(),[&](const lowpoly::Triangle& t){
        if(t.bone!=b)return false;
        auto p=t.points;
        for(auto& v:p)v=absolute(b,v);
        if(!remove(p))return false;
        for(int i=0;i<3;++i){
            auto u=key(p[i]),v=key(p[(i+1)%3]);
            if(u!=v&&!edges.erase({v,u}))edges[{u,v}]=p[i];
        }
        return true;
    }),mesh.end());
    Loop ring;
    if(edges.empty())return ring;
    auto start=edges.begin()->first.first,k=start;
    do{
        auto it=edges.lower_bound({k,Key{-1000000,-1000000,-1000000}});
        if(it==edges.end()||it->first.first!=k)return {};
        ring.push_back({b,it->second});k=it->first.second;edges.erase(it);
    }while(k!=start);
    return edges.empty()?ring:Loop{};
}
inline float distance2(Vec a,Vec b){Vec d=blank::sub(a,b);return lowpoly::dot(d,d);}
// Minimum total cross-edge length between two rings with unequal vertex counts.
inline void join(lowpoly::Mesh& mesh,Loop a,Loop b,int owner){
    std::reverse(b.begin(),b.end());
    size_t n=a.size(),m=b.size(),u=0,v=0;
    for(size_t i=0;i<n;++i)for(size_t j=0;j<m;++j)
        if(distance2(a[i].p,b[j].p)<distance2(a[u].p,b[v].p)){u=i;v=j;}
    std::rotate(a.begin(),a.begin()+u,a.end());std::rotate(b.begin(),b.begin()+v,b.end());
    std::vector<float> cost((n+1)*(m+1));
    std::vector<bool> advance(cost.size());
    for(size_t i=0;i<=n;++i)for(size_t j=0;j<=m;++j){
        size_t k=i*(m+1)+j;if(!k)continue;
        advance[k]=!j||(i&&cost[k-m-1]<cost[k-1]);
        cost[k]=cost[advance[k]?k-m-1:k-1]+distance2(a[i%n].p,b[j%m].p);
    }
    while(n||m){
        Corner endA=a[n%a.size()],endB=b[m%b.size()];
        bool left=advance[n*(b.size()+1)+m];
        Corner prev=left?a[--n]:b[--m];
        Corner tri[]={prev,endA,endB};
        lowpoly::Triangle t{};t.bone=owner;
        for(int j=0;j<3;++j){
            t.joints[j]=static_cast<unsigned char>(tri[j].bone);
            t.points[j]=blank::mul(blank::sub(tri[j].p,blank::bones[owner].pivot),1.f/16);
        }
        mesh.push_back(t);
    }
}
// A source T junction can leave two short edges opposite one long edge.
// Include that extra corner before generating triangles or applying morphs.
inline void alignBoundary(Loop& ring,const lowpoly::Mesh& mesh){
    std::map<std::pair<Key,Key>,Vec> edges;
    for(auto& t:mesh)if(t.bone==4)for(int i=0;i<3;++i){
        auto p=absolute(4,t.points[i]),q=absolute(4,t.points[(i+1)%3]);
        if(!edges.erase({key(q),key(p)}))edges[{key(p),key(q)}]=p;
    }
    Loop result;
    for(size_t i=0;i<ring.size();++i){
        auto p=ring[i].p,q=ring[(i+1)%ring.size()].p;
        result.push_back(ring[i]);
        if(edges.count({key(q),key(p)}))continue;
        for(auto& [edge,r]:edges){
            if(edge.second!=key(p)||!edges.count({key(q),edge.first}))continue;
            auto d=blank::sub(q,p);
            float u=lowpoly::dot(blank::sub(r,p),d)/std::max(1.e-10f,lowpoly::dot(d,d));
            if(u>0&&u<1&&distance2(r,blank::mix(p,q,u))<1.e-7f){
                result.push_back({4,r});break;
            }
        }
    }
    ring.swap(result);
}
inline void connect(lowpoly::Mesh& mesh,bool female){
    auto work=mesh;
    auto neck=socket(work,7,[](auto p){return p[0].y+p[1].y+p[2].y>91.81f;});
    auto head=socket(work,10,[](auto p){
        Vec sum=blank::add(p[0],blank::add(p[1],p[2]));
        return sum.y<95.25f&&sum.z> -3.9f;
    });
    if(neck.size()!=16||head.size()!=10)return;
    join(work,neck,head,7);
    for(int side:{1,-1}){
        int foot=side>0?38:41;
        auto ankle=socket(work,foot,[](auto p){
            for(auto v:p)if(std::abs(v.y-.8f)<.0001f)return true;
            return false;
        });
        auto instep=socket(work,foot,[](auto p){
            return p[0].y+p[1].y+p[2].y>3.45f &&
                   std::max({p[0].y,p[1].y,p[2].y})<1.7f;
        });
        if(ankle.size()!=16||instep.size()!=12)return;
        join(work,ankle,instep,foot);
        int arm=side>0?15:21;
        auto torso=socket(work,4,[&](auto p){
            for(auto v:p)if(side*v.x>(female?3.06f:3.1f)&&v.y>26.4f)return true;
            return false;
        });
        if(female)alignBoundary(torso,work);
        auto sleeve=socket(work,arm,[](auto p){return p[0].y+p[1].y+p[2].y>77.11f;});
        if(torso.size()<12||sleeve.size()!=10)return;
        // Oblique deltoid ring, low on the axillary side, high over the shoulder.
        Loop shoulder,cap;
        for(int i=0;i<16;++i){
            float t=i*.3926990817f,c=std::cos(t),s=std::sin(t);
            float width=female?1.13f:1.34f;
            cap.push_back({arm,{side*((female?3.20f:3.58f)+.45f*c),27.55f+1.22f*c,width*s}});
            shoulder.push_back({arm,{side*((female?3.76f:4.04f)+.98f*c),26.92f+.92f*c,width*s}});
        }
        auto winding=[](const Loop& loop){
            float sum=0;for(size_t i=0;i<loop.size();++i){
                auto p=loop[i].p,q=loop[(i+1)%loop.size()].p;sum+=p.y*q.z-p.z*q.y;
            }return sum;
        };
        if(winding(torso)*winding(shoulder)>0)std::reverse(shoulder.begin(),shoulder.end());
        if(winding(torso)*winding(cap)>0)std::reverse(cap.begin(),cap.end());
        join(work,torso,cap,4);
        std::reverse(cap.begin(),cap.end());
        join(work,cap,shoulder,arm);
        std::reverse(shoulder.begin(),shoulder.end());
        join(work,shoulder,sleeve,arm);
    }
    mesh.swap(work);
}
}
