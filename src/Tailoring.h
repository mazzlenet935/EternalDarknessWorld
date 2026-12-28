#pragma once
#include "OriginalParts.h"
#include <fstream>
#include <sstream>
namespace edw::tailor {
constexpr int W=24,H=20,N=W*H,limit=96;
enum Shape { Shirt, Skirt, Cap, Shapes };
constexpr const char* labels[]={"CAMISA","FALDA","GORRO"};
constexpr int fabrics[]={7,1,9,8,21};
constexpr const char* names[]={"ALGODON","SEDA","LINO","LANA","TERCIOPELO"};
constexpr Vec dyes[]={{.90f,.82f,.65f},{.68f,.07f,.16f},{.13f,.48f,.43f},{.16f,.27f,.57f},{.56f,.2f,.57f},{.11f,.12f,.17f},{.95f,.62f,.16f},{.88f,.40f,.5f}};
struct Anatomy {
    bool head=false,torso=false,hips=false;
    bool accepts(int shape)const{return shape==Cap?head:shape==Shirt?torso:shape==Skirt&&hips;}
};
inline Anatomy anatomyOf(const lowpoly::Mesh& body){
    Anatomy a;
    for(auto& t:body){a.head|=t.bone==10;a.torso|=t.bone==4;a.hips|=t.bone==33;}
    return a;
}
struct Piece{
    int shape=Shirt;
    std::array<unsigned char,N> cells{};
    int area()const{return N-int(std::count(cells.begin(),cells.end(),0));}
    bool operator==(const Piece&)const=default;
};
struct Inventory{
    std::vector<Piece> stock;
    int current=0;
    std::array<int,Shapes> worn{-1,-1,-1};
    Piece& active(){return stock.at(current);}
    bool add(int fabric,int color){
        if(stock.size()>=limit)return false;
        Piece p;p.cells.fill(1+fabric*8+color);
        current=int(stock.size());stock.push_back(p);return true;
    }
    void start(){*this={};for(int i=0;i<5;++i)add(i,i+1);current=0;}
    void remove(int id){
        stock.erase(stock.begin()+id);
        for(auto& i:worn)if(i==id)i=-1;else if(i>id)--i;
        if(current>id)--current;
        current=std::min(current,int(stock.size())-1);
    }
    bool cut(int a,int b){
        if(stock.size()>=limit||a<0||a>=N||b<0||b>=N)return false;
        Piece scrap;auto& p=active();scrap.shape=p.shape;
        for(int y=std::min(a/W,b/W);y<=std::max(a/W,b/W);++y)
            for(int x=std::min(a%W,b%W);x<=std::max(a%W,b%W);++x)scrap.cells[y*W+x]=p.cells[y*W+x];
        if(!scrap.area()||scrap.area()==p.area())return false;
        for(int i=0;i<N;++i)if(scrap.cells[i])p.cells[i]=0;
        stock.push_back(scrap);return true;
    }
    bool move(int dx,int dy){
        auto& p=active();Piece next;next.shape=p.shape;
        for(int i=0;i<N;++i)if(p.cells[i]){
            int x=i%W+dx,y=i/W+dy;if(x<0||x>=W||y<0||y>=H)return false;
            next.cells[y*W+x]=p.cells[i];
        }
        p=next;return true;
    }
    bool sew(int id){
        if(id==current||id<0||id>=int(stock.size()))return false;
        auto& p=active();auto& q=stock[id];
        bool adjacent=false;
        for(int i=0;i<N;++i)if(q.cells[i]){
            if(p.cells[i])return false;
            adjacent|=(i%W&&p.cells[i-1])||(i%W<W-1&&p.cells[i+1])||(i>=W&&p.cells[i-W])||(i<N-W&&p.cells[i+W]);
        }
        if(!adjacent)return false;
        for(int i=0;i<N;++i)if(q.cells[i])p.cells[i]=q.cells[i];
        remove(id);return true;
    }
    void reshape(int shape){for(int& i:worn)if(i==current)i=-1;active().shape=shape;}
    bool equip(Anatomy body){
        int s=active().shape;
        if(worn[s]==current){worn[s]=-1;return true;}
        if(!body.accepts(s))return false;
        worn[s]=current;return true;
    }
    void write(std::ostream& out)const{
        out<<"EDW_TAILOR_1 "<<stock.size()<<' '<<current;
        for(int id:worn)out<<' '<<id;
        for(auto& p:stock){out<<'\n'<<p.shape;for(int n:p.cells)out<<' '<<n;}
    }
    bool read(std::istream& in){
        Inventory tmp;std::string tag;int count;
        if(!(in>>tag>>count>>tmp.current)||tag!="EDW_TAILOR_1"||count<1||count>limit||tmp.current<0||tmp.current>=count)return false;
        for(auto& id:tmp.worn)if(!(in>>id)||id< -1||id>=count)return false;
        tmp.stock.resize(count);
        for(auto& p:tmp.stock){
            if(!(in>>p.shape)||p.shape<0||p.shape>=Shapes)return false;
            for(auto& c:p.cells){int x;if(!(in>>x)||x<0||x>40)return false;c=static_cast<unsigned char>(x);}
            if(!p.area())return false;
        }
        for(int i=0;i<Shapes;++i)if(tmp.worn[i]>=0&&tmp.stock[tmp.worn[i]].shape!=i)return false;
        *this=std::move(tmp);return true;
    }
};
// A cell is a region of the pattern, independent of world units or rig scale.
// Slice triangles once per body. The rear seam wraps from column 23 to 0.
struct Point{Vec p,n;float u,v;int joint;};
struct Face{Point a,b,c;int cell;};
using Surface=std::vector<Face>;
inline Point mix(Point a,Point b,float t){
    return {blank::mix(a.p,b.p,t),blank::mix(a.n,b.n,t),a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,t<=.5f?a.joint:b.joint};
}
inline void tile(Surface& dest,std::array<Point,3> pts){
    float lo=W,hi=0,top=H,bottom=0;
    for(auto& p:pts){lo=std::min(lo,p.u);hi=std::max(hi,p.u);}
    if(hi-lo>W*.5f)for(auto& p:pts)if(p.u<W*.5f)p.u+=W;
    lo=2*W;hi=0;
    for(auto& p:pts){lo=std::min(lo,p.u);hi=std::max(hi,p.u);top=std::min(top,p.v);bottom=std::max(bottom,p.v);}
    for(int y=std::max(0,int(std::floor(top)));y<=std::min(H-1,int(std::floor(bottom)));++y)
    for(int x=int(lo);x<=int(hi);++x){
        Point poly[10]{pts[0],pts[1],pts[2]},tmp[10];int n=3;
        auto clip=[&](auto dist){
            int m=0;
            for(int i=0;i<n;++i){
                auto a=poly[i],b=poly[(i+1)%n];float da=dist(a),db=dist(b);
                if(da>=0)tmp[m++]=a;
                if((da>0&&db<0)||(db>0&&da<0))tmp[m++]=mix(a,b,da/(da-db));
            }
            n=m;std::copy_n(tmp,n,poly);
        };
        clip([&](Point a){return a.u-x;});clip([&](Point a){return x+1-a.u;});
        clip([&](Point a){return a.v-y;});clip([&](Point a){return y+1-a.v;});
        for(int i=2;i<n;++i)dest.push_back({poly[0],poly[i-1],poly[i],y*W+x%W});
    }
}
inline Surface wrap(const lowpoly::Mesh& mesh,int shape){
    Surface result;if(!anatomyOf(mesh).accepts(shape))return result;
    if(shape==Skirt){
        auto s=original::skirtShape(mesh,false);
        auto at=[&](int i,int j){
            float t=float(j)/H,a=(i%W)*2*original::pi/W;
            return Point{s.point(a,t,.12f),{std::sin(a),0,std::cos(a)},float(i),float(j),33};
        };
        for(int i=0;i<W;++i)for(int j=0;j<H;++j){
            auto a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
            result.push_back({a,b,c,j*W+i});result.push_back({a,c,d,j*W+i});
        }
        return result;
    }
    int bone=shape==Cap?10:4;
    float low=100,high=-100,minZ=100,maxZ=-100;
    for(auto& t:mesh)if(t.bone==bone)for(auto v:t.points){
        auto p=anatomy::rest(bone,v);low=std::min(low,p.y);high=std::max(high,p.y);
        minZ=std::min(minZ,p.z);maxZ=std::max(maxZ,p.z);
    }
    if(shape==Cap)low+=(high-low)*.67f;
    for(auto& t:mesh)if(t.bone==bone){
        std::array<Point,3> q;
        for(int i=0;i<3;++i){
            auto p=anatomy::rest(bone,t.points[i]);float z=p.z-(minZ+maxZ)*.5f;
            float u=(.5f+std::atan2(p.x,-z)/(2*original::pi))*W;
            float v=(high-p.y)*H/std::max(.001f,high-low);
            q[i]={p,t.normals[i],u,v,lowpoly::vertexBone(bone,t.joints[i])};
        }
        tile(result,q);
    }
    return result;
}
inline const Surface& surface(const lowpoly::Mesh& body,int shape){
    static std::map<const lowpoly::Mesh*,std::array<Surface,Shapes>> cache;
    auto& out=cache[&body][shape];if(out.empty())out=wrap(body,shape);return out;
}
}
