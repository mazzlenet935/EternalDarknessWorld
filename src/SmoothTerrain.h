#pragma once
#include <algorithm>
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
struct Brush {Point center;float radius;};
struct Triangle{std::array<Point,3> p;std::array<Point,3> normals{{{0,1,0},{0,1,0},{0,1,0}}};};
struct Ray{Point p;bool hit=false;};
class Terrain {
public:
    static constexpr float level=5.f, bottom=-100.f, step=.25f, tileSize=4.f;
    static constexpr int tiles=12; // [-48,48), independent of old blocks
    static constexpr size_t maxBrushes=128;
    using Key=std::pair<int,int>;
    struct Tile {std::vector<size_t> edits;std::vector<Triangle> mesh;bool dirty=true;};
    std::vector<Brush> brushes;
    std::map<Key,Tile> changed;
    static int tile(float p){return int(std::floor(p/tileSize));}
    void clear(){brushes.clear();changed.clear();}
    static bool inBounds(Point p){return p.x>=-48&&p.x<48&&p.z>=-48&&p.z<48;}
    float density(Point p)const{
        float d=p.y-level;
        auto it=changed.find({tile(p.x),tile(p.z)});
        if(it==changed.end())return d;
        for(auto i:it->second.edits){
            auto& b=brushes[i];float v=b.radius-length(p-b.center);
            // Smooth subtraction from a signed solid: negative means matter.
            constexpr float k=.18f;float h=std::max(0.f,k-std::abs(d-v))/k;
            d=std::max(d,v)+h*h*k*.25f;
        }
        return d;
    }
    bool solid(Point p)const{return density(p)<-.001f;}
    Point normal(Point p)const{constexpr float e=.035f;return unit({density(p+Point{e,0,0})-density(p-Point{e,0,0}),density(p+Point{0,e,0})-density(p-Point{0,e,0}),density(p+Point{0,0,e})-density(p-Point{0,0,e})});}
    bool carve(Point p,float r){
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(r)||!inBounds(p)||p.y<bottom+3||p.y>level+1||r<.5f||r>3.f||brushes.size()>=maxBrushes)return false;
        size_t index=brushes.size();brushes.push_back({p,r});
        for(int x=std::max(-tiles,tile(p.x-r-.4f));x<=std::min(tiles-1,tile(p.x+r+.4f));++x)
            for(int z=std::max(-tiles,tile(p.z-r-.4f));z<=std::min(tiles-1,tile(p.z+r+.4f));++z){
                auto& t=changed[{x,z}];t.edits.push_back(index);t.dirty=true;
            }
        return true;
    }
    float floorBelow(float x,float y,float z)const{
        if(!inBounds({x,y,z}))return bottom;
        if(!changed.contains({tile(x),tile(z)}))return level;
        y=std::min(y,level+.2f);
        if(solid({x,y,z})){
            // A grounded character can be a few centimetres inside the
            // collision tolerance; find the nearby top rather than sink.
            for(float t=.05f;t<=.30f;t+=.05f)if(!solid({x,y+t,z})){y+=t;break;}
            if(solid({x,y,z}))return y;
        }
        for(float a=y;a>bottom;a-=.15f){float b=a-.15f;if(solid({x,b,z})){
            for(int i=0;i<10;++i){float m=(a+b)*.5f;if(solid({x,m,z}))b=m;else a=m;}return (a+b)*.5f;
        }}
        return bottom;
    }
    Ray ray(Point a,Point direction,float range)const{
        direction=unit(direction);float previous=0;
        for(float t=0;t<=range+.001f;t+=.075f){
            Point p=a+direction*t;
            if(inBounds(p)&&solid(p)){float lo=previous,hi=t;for(int i=0;i<10;++i){float m=(lo+hi)*.5f;if(solid(a+direction*m))hi=m;else lo=m;}return {a+direction*((lo+hi)*.5f),true};}
            previous=t;
        }
        return {};
    }
    bool capsule(float x,float y,float z,float r,float h)const{
        if(x-r<-48||x+r>=48||z-r<-48||z+r>=48||y<bottom)return true;
        bool edited=false;for(int i=tile(x-r);i<=tile(x+r);++i)for(int j=tile(z-r);j<=tile(z+r);++j)edited|=changed.contains({i,j});
        if(!edited)return y+.015f<level;
        for(float dy=.015f;dy<h;dy+=.18f)
            for(float dx:{-r,0.f,r})for(float dz:{-r,0.f,r})if(dx*dx+dz*dz<=r*r+.0001f&&solid({x+dx,y+dy,z+dz}))return true;
        return solid({x,y+h-.015f,z});
    }
    static std::array<Triangle,2> flat(int x,int z){
        float a=x*tileSize,b=z*tileSize;
        return {Triangle{{Point{a,level,b},Point{a,level,b+tileSize},Point{a+tileSize,level,b+tileSize}}},
                Triangle{{Point{a,level,b},Point{a+tileSize,level,b+tileSize},Point{a+tileSize,level,b}}}};
    }
    const std::vector<Triangle>& mesh(int x,int z){
        auto& t=changed.at({x,z});if(!t.dirty)return t.mesh;t.dirty=false;t.mesh.clear();
        float low=level-.5f;for(auto i:t.edits)low=std::min(low,brushes[i].center.y-brushes[i].radius-.5f);
        int base=int(std::floor(low/step)),top=int(std::ceil((level+.5f)/step));
        constexpr int N=int(tileSize/step);
        auto add=[&](Point a,Point b,Point c){if(length(cross(b-a,c-a))<1.e-7f)return;if(dot(cross(b-a,c-a),normal((a+b+c)*(1.f/3)))<0)std::swap(b,c);t.mesh.push_back({{a,b,c},{normal(a),normal(b),normal(c)}});};
        constexpr int tetra[6][4]={{0,1,3,7},{0,3,2,7},{0,2,6,7},{0,6,4,7},{0,4,5,7},{0,5,1,7}};
        // Shared world grid, same tetrahedral diagonal on neighboring tiles;
        // no visible voxel faces, no cracks between tiles.
        for(int iy=base;iy<top;++iy)for(int iz=0;iz<N;++iz)for(int ix=0;ix<N;++ix){
            Point p[8];float d[8];int mask=0;
            for(int n=0;n<8;++n){p[n]={(x*N+ix+(n&1))*step,(iy+((n>>1)&1))*step,(z*N+iz+((n>>2)&1))*step};d[n]=density(p[n]);if(d[n]<0)mask|=1<<n;}
            if(mask==0||mask==255)continue;
            auto edge=[&](int a,int b){return p[a]+(p[b]-p[a])*std::clamp(d[a]/(d[a]-d[b]),0.f,1.f);};
            for(auto& f:tetra){int inside[4],outside[4],ni=0,no=0;for(int i:f){if(d[i]<0)inside[ni++]=i;else outside[no++]=i;}if(!ni||!no)continue;
                if(ni==1)add(edge(inside[0],outside[0]),edge(inside[0],outside[1]),edge(inside[0],outside[2]));
                else if(no==1)add(edge(outside[0],inside[0]),edge(outside[0],inside[1]),edge(outside[0],inside[2]));
                else{auto a=edge(inside[0],outside[0]),b=edge(inside[0],outside[1]),c=edge(inside[1],outside[1]),d=edge(inside[1],outside[0]);add(a,b,c);add(a,c,d);}
            }
        }
        return t.mesh;
    }
    bool save(std::ostream& o)const{o<<brushes.size()<<'\n';for(auto b:brushes)o<<std::setprecision(9)<<b.center.x<<' '<<b.center.y<<' '<<b.center.z<<' '<<b.radius<<'\n';return bool(o);}
    bool load(std::istream& in){size_t n;if(!(in>>n)||n>maxBrushes)return false;Terrain result;for(size_t i=0;i<n;++i){Point p;float r;if(!(in>>p.x>>p.y>>p.z>>r)||!result.carve(p,r))return false;}*this=std::move(result);return true;}
};
}
