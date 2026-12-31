#pragma once
#include <algorithm>
#include "WorldRules.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>
#include <istream>
#include <ostream>
#include <iomanip>
#include <utility>
namespace edw::surfaceworld {
struct Point {float x=0,y=0,z=0;};
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Point operator*(Point a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Point cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(Point p){return std::sqrt(dot(p,p));}
inline Point unit(Point p){float n=length(p);return n>1.e-6f?p*(1/n):Point{0,1,0};}
struct Brush {Point center;float radius;bool flatten=false;};
struct Triangle{std::array<Point,3> p;std::array<Point,3> normals{{{0,1,0},{0,1,0},{0,1,0}}};std::array<float,3> depth{};};
struct Ray{Point p;bool hit=false;};
class Terrain {
public:
    static constexpr float level=5.f, bottom=-2200.f, step=.25f, tileSize=4.f;
    static constexpr float radius=76.f*54.f*.5f;
    static constexpr int tiles=int(radius/tileSize);
    // A level landing area preserves the original map. Blend it into the dome.
    worlds::Rules rules{};
    bool inside(float x,float z,float margin=0)const{
        if(rules.planar())return std::max(std::abs(x),std::abs(z))<(rules.debug()?512.f:radius)-margin;
        return x*x+z*z<(radius-margin)*(radius-margin);
    }
    float elevation(float x,float z)const{
        if(rules.planar())return level;
        if(rules.type==worlds::Type::Procedural){
            float r=std::hypot(x,z),fade=std::clamp((r-6.f)/28.f,0.f,1.f);
            float a=(rules.seed&65535)*.0000958738f,b=(rules.seed>>16)*.0000958738f;
            float hills=12*std::sin(x*.017f+a)*std::cos(z*.013f+b)+
                4*std::sin(x*.046f+z*.022f+b)+1.15f*std::cos(x*.099f-z*.083f+a);
            return level+fade*fade*(3-2*fade)*(std::sqrt(std::max(0.f,radius*radius-r*r))-radius+hills*std::clamp((radius-r)/120.f,0.f,1.f));
        }
        if(rules.type==worlds::Type::Story&&x*x+z*z<70*70){
            auto mound=[&](float u,float v,float width){
                float d=std::max(0.f,1-((x-u)*(x-u)+(z-v)*(z-v))/(width*width));
                return d*d;
            };
            return level+9*mound(-25,18,17)+6*mound(26,22,18)-3*mound(0,-28,14);
        }
        float rr=x*x+z*z;
        if(rr<=70*70)return level;
        float r=std::sqrt(rr);
        float a=std::clamp((r-70.f)/105.f,0.f,1.f);
        float fade=std::clamp((radius-r)/220.f,0.f,1.f);
        float relief=13.f*std::sin(.012f*x+.007f*z)*std::cos(.015f*z)
                    +4.5f*std::sin(.037f*x-.023f*z)+1.2f*std::cos(.092f*z+.046f*x);
        return level+a*a*(3-2*a)*(std::sqrt(std::max(0.f,radius*radius-rr))-radius+fade*relief);
    }
    // Memoize tile corners for the density grid, ray tests and character collision.
    float corner(int x,int z)const{
        struct Cache{int x=0,z=0;uint32_t seed=0;int type=-1;float value=0;};
        static thread_local Cache entries[512]{};
        auto& c=entries[(unsigned(x)*73u+unsigned(z)*157u)&511];
        if(c.type!=int(rules.type)||c.seed!=rules.seed||c.x!=x||c.z!=z)
            c={x,z,rules.seed,int(rules.type),elevation(x*tileSize,z*tileSize)};
        return c.value;
    }
    float height(float x,float z)const{
        if(rules.planar()||(rules.type==worlds::Type::Legacy&&x*x+z*z<64*64))return level;
        int i=tile(x),j=tile(z);float a=i*tileSize,b=j*tileSize,u=(x-a)/tileSize,v=(z-b)/tileSize;
        float lo=corner(i,j),hi=corner(i+1,j+1);
        return lo*(1-std::max(u,v))+hi*std::min(u,v)+
            (u>v?(u-v)*corner(i+1,j):(v-u)*corner(i,j+1));
    }
    static constexpr size_t maxBrushes=1024;
    using Key=std::pair<int,int>;
    struct Tile {std::vector<size_t> edits;std::vector<Triangle> mesh;bool dirty=true;};
    std::vector<Brush> brushes;
    std::map<Key,Tile> changed;
    static int tile(float p){return int(std::floor(p/tileSize));}
    void clear(){brushes.clear();changed.clear();}
    static bool inBounds(Point p){return p.x*p.x+p.z*p.z<radius*radius;}
    float density(Point p)const{
        float d=p.y-height(p.x,p.z);
        auto it=changed.find({tile(p.x),tile(p.z)});
        if(it==changed.end())return d;
        for(auto i:it->second.edits){
            auto& b=brushes[i];
            if(b.flatten){
                Point delta=p-b.center;
                float fade=std::clamp((1.f-length(delta)/b.radius)*3.f,0.f,1.f);
                d+=(delta.y-d)*fade*fade*(3.f-2.f*fade);
                continue;
            }
            float v=std::abs(b.radius)-length(p-b.center);
            if(b.radius<0)d=-d;
            // Smooth subtraction from a signed solid: negative means matter.
            constexpr float k=.18f;float h=std::max(0.f,k-std::abs(d-v))/k;
            d=std::max(d,v)+h*h*k*.25f;
            if(b.radius<0)d=-d;
        }
        return d;
    }
    bool solid(Point p)const{return density(p)<-.001f;}
    Point normal(Point p)const{constexpr float e=.035f;return unit({density(p+Point{e,0,0})-density(p-Point{e,0,0}),density(p+Point{0,e,0})-density(p-Point{0,e,0}),density(p+Point{0,0,e})-density(p-Point{0,0,e})});}
    // Preserve four-float journals. A separate range identifies a leveling stroke.
    static constexpr float levelBrush=10.f;
    static bool validBrush(float r){return (std::abs(r)>=.5f&&std::abs(r)<=3.f)||(r>=levelBrush+.5f&&r<=levelBrush+3.f);}
    bool carve(Point p,float r){
        if(!validBrush(r))return false;
        bool flatten=r>levelBrush;if(flatten)r-=levelBrush;
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(r)||rules.debug()||!inside(p.x,p.z)||p.y<bottom+3||p.y>320||std::abs(r)<.5f||std::abs(r)>3.f||brushes.size()>=maxBrushes)return false;
        size_t index=brushes.size();brushes.push_back({p,r,flatten});r=std::abs(r);
        for(int x=std::max(-tiles,tile(p.x-r-.4f));x<=std::min(tiles-1,tile(p.x+r+.4f));++x)
            for(int z=std::max(-tiles,tile(p.z-r-.4f));z<=std::min(tiles-1,tile(p.z+r+.4f));++z){
                auto& t=changed[{x,z}];t.edits.push_back(index);t.dirty=true;
            }
        return true;
    }
    float floorBelow(float x,float y,float z)const{
        if(!inside(x,z))return bottom;
        float top=height(x,z),low=top;
        auto it=changed.find({tile(x),tile(z)});
        if(it==changed.end())return top;
        for(auto i:it->second.edits){auto b=brushes[i];top=std::max(top,b.center.y+std::abs(b.radius));low=std::min(low,b.center.y-std::abs(b.radius));}
        y=std::min(y,top+.3f);
        if(solid({x,y,z})){
            // A grounded character can be a few centimetres inside the
            // collision tolerance; find the nearby top rather than sink.
            for(float t=.05f;t<=.30f;t+=.05f)if(!solid({x,y+t,z})){y+=t;break;}
            if(solid({x,y,z}))return y;
        }
        for(float a=y;a>std::max(bottom,low-.5f);a-=.15f){float b=a-.15f;if(solid({x,b,z})){
            for(int i=0;i<10;++i){float m=(a+b)*.5f;if(solid({x,m,z}))b=m;else a=m;}return (a+b)*.5f;
        }}
        return bottom;
    }
    Ray ray(Point a,Point direction,float range)const{
        direction=unit(direction);float previous=0;
        for(float t=0;t<=range+.001f;t+=.075f){
            Point p=a+direction*t;
            if(inside(p.x,p.z)&&solid(p)){float lo=previous,hi=t;for(int i=0;i<10;++i){float m=(lo+hi)*.5f;if(solid(a+direction*m))hi=m;else lo=m;}return {a+direction*((lo+hi)*.5f),true};}
            previous=t;
        }
        return {};
    }
    bool capsule(float x,float y,float z,float r,float h)const{
        if(!inside(x,z,r)||y<bottom)return true;
        bool edited=false;for(int i=tile(x-r);i<=tile(x+r);++i)for(int j=tile(z-r);j<=tile(z+r);++j)edited|=changed.contains({i,j});
        if(!edited)return y+.015f<height(x,z);
        r=std::min(r,(h-.02f)*.5f);
        float lo=y+.015f+r,hi=y+h-.005f-r;
        // Probe overlapping spheres along the capsule. Refine near a slope or a brush seam.
        int count=std::max(1,int(std::ceil((hi-lo)/.15f)));
        for(int n=0;n<=count;++n){
            Point center{x,lo+(hi-lo)*n/count,z};
            float dist=density(center);
            if(dist>r+.16f)continue;
            if(dist<r-.001f)return true;
            if(solid(center-normal(center)*r))return true;
        }
        return false;
    }
    static std::array<Triangle,2> flat(int x,int z){
        float a=x*tileSize,b=z*tileSize;
        return {Triangle{{Point{a,level,b},Point{a,level,b+tileSize},Point{a+tileSize,level,b+tileSize}}},
                Triangle{{Point{a,level,b},Point{a+tileSize,level,b+tileSize},Point{a+tileSize,level,b}}}};
    }
    const std::vector<Triangle>& mesh(int x,int z){
        auto& t=changed.at({x,z});if(!t.dirty)return t.mesh;t.dirty=false;t.mesh.clear();
        float low=400,high=bottom;
        for(int u:{x,x+1})for(int v:{z,z+1}){
            float y=elevation(u*tileSize,v*tileSize);low=std::min(low,y);high=std::max(high,y);
        }
        for(auto i:t.edits){auto b=brushes[i];low=std::min(low,b.center.y-std::abs(b.radius));high=std::max(high,b.center.y+std::abs(b.radius));}
        int base=int(std::floor((low-.5f)/step)),top=int(std::ceil((high+.5f)/step));
        constexpr int N=int(tileSize/step);
        auto add=[&](Point a,Point b,Point c){if(length(cross(b-a,c-a))<1.e-7f)return;auto u=normal(a),v=normal(b),w=normal(c);
            if(dot(cross(b-a,c-a),u+v+w)<0){std::swap(b,c);std::swap(v,w);}
            t.mesh.push_back({{a,b,c},{u,v,w},{height(a.x,a.z)-a.y,height(b.x,b.z)-b.y,height(c.x,c.z)-c.y}});};
        constexpr int tetra[6][4]={{0,1,3,7},{0,3,2,7},{0,2,6,7},{0,6,4,7},{0,4,5,7},{0,5,1,7}};
        // Shared world grid, same tetrahedral diagonal on neighboring tiles;
        // no visible voxel faces, no cracks between tiles.
        // Reuse adjacent corners. Each sample belongs to up to eight cells.
        constexpr int stride=N+1;
        std::array<float,stride*stride> prev{},next{};
        auto slice=[&](int iy,auto& values){
            for(int iz=0;iz<=N;++iz)for(int ix=0;ix<=N;++ix)
                values[iz*stride+ix]=density({(x*N+ix)*step,iy*step,(z*N+iz)*step});
        };
        slice(base,prev);
        for(int iy=base;iy<top;++iy){
          slice(iy+1,next);
          for(int iz=0;iz<N;++iz)for(int ix=0;ix<N;++ix){
            Point p[8];float d[8];int mask=0;
            for(int n=0;n<8;++n){
                int u=ix+(n&1),w=iz+(n>>2);
                p[n]={(x*N+u)*step,(iy+((n>>1)&1))*step,(z*N+w)*step};
                d[n]=((n&2)?next:prev)[w*stride+u];
                if(d[n]<0)mask|=1<<n;
            }
            if(mask==0||mask==255)continue;
            auto edge=[&](int a,int b){if(d[a]>d[b])std::swap(a,b);return p[a]+(p[b]-p[a])*std::clamp(d[a]/(d[a]-d[b]),0.f,1.f);};
            for(auto& f:tetra){int inside[4],outside[4],ni=0,no=0;for(int i:f){if(d[i]<0)inside[ni++]=i;else outside[no++]=i;}if(!ni||!no)continue;
                if(ni==1)add(edge(inside[0],outside[0]),edge(inside[0],outside[1]),edge(inside[0],outside[2]));
                else if(no==1)add(edge(outside[0],inside[0]),edge(outside[0],inside[1]),edge(outside[0],inside[2]));
                else{auto a=edge(inside[0],outside[0]),b=edge(inside[0],outside[1]),c=edge(inside[1],outside[1]),d=edge(inside[1],outside[0]);add(a,b,c);add(a,c,d);}
            }
          }
          prev.swap(next);
        }
        return t.mesh;
    }
    bool save(std::ostream& o)const{o<<brushes.size()<<'\n';for(auto b:brushes)o<<std::setprecision(9)<<b.center.x<<' '<<b.center.y<<' '<<b.center.z<<' '<<(b.flatten?levelBrush+b.radius:b.radius)<<'\n';return bool(o);}
    bool load(std::istream& in){size_t n;if(!(in>>n)||n>maxBrushes)return false;Terrain result;result.rules=rules;for(size_t i=0;i<n;++i){Point p;float r;if(!(in>>p.x>>p.y>>p.z>>r)||!result.carve(p,r))return false;}*this=std::move(result);return true;}
};
}

