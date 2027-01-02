#pragma once
#include "OriginalParts.h"
#include "ZoraRig.h"
#include <fstream>
#include <sstream>
namespace edw::tailor {
constexpr int W=96,H=80,N=W*H,limit=96;
enum Shape { Shirt, Skirt, Cap, Legs, Feet, Hands, Shapes };
constexpr const char* labels[]={"CAMISA","FALDA","CABEZA","PIERNAS","PIES","GUANTES"};
constexpr int fabrics[]={7,1,9,8,21};
constexpr const char* names[]={"ALGODON","SEDA","LINO","LANA","TERCIOPELO"};
constexpr Vec dyes[]={{.90f,.82f,.65f},{.68f,.07f,.16f},{.13f,.48f,.43f},{.16f,.27f,.57f},{.56f,.2f,.57f},{.11f,.12f,.17f},{.95f,.62f,.16f},{.88f,.40f,.5f}};
struct Anatomy {
    bool head=false,torso=false,hips=false,legs=false,feet=false,hands=false;
    bool accepts(int shape)const{return shape==Hands?hands:shape==Legs?legs:shape==Feet?feet:shape==Cap?head:shape==Shirt?torso:shape==Skirt&&hips;}
};
inline Anatomy anatomyOf(const lowpoly::Mesh& body){
    Anatomy a;
    for(auto& t:body){a.head|=t.bone==10;a.torso|=t.bone==4;a.hips|=t.bone==33;a.legs|=t.bone==36||t.bone==39;a.hands|=t.bone==17||t.bone==23;a.feet|=t.bone==38||t.bone==41;}
    return a;
}
enum Outline {Straight,Round,Oval,Rectangle,Freehand};
using Mask=std::array<unsigned char,N>;
struct Trace{
    Mask area{},edge{};
    std::vector<int> path;
    void clear(){path.clear();area.fill(0);edge.fill(0);}
    bool pending()const{return !path.empty();}
    void update(int cell,int form){
        if(cell<0||cell>=N||(!path.empty()&&path.back()==cell))return;
        if(form!=Freehand&&path.size()>1)path.resize(1);
        path.push_back(cell);
        int a=path.front(),ax=a%W,ay=a/W,bx=cell%W,by=cell/W;
        area.fill(0);edge.fill(0);
        if(form==Freehand){
            // Scanline fill of the closed contour, plus a continuous pen stroke.
            for(int y=0;y<H;++y){
                std::vector<float> intersections;
                int prev=cell;
                for(int next:path){
                    int x0=prev%W,y0=prev/W,x1=next%W,y1=next/W;
                    if((y0>y)!=(y1>y))intersections.push_back(x0+float(y-y0)*(x1-x0)/(y1-y0));
                    prev=next;
                }
                std::sort(intersections.begin(),intersections.end());
                for(size_t i=1;i<intersections.size();i+=2)
                    for(int x=int(std::ceil(intersections[i-1]));x<=intersections[i];++x)area[y*W+x]=1;
            }
            int prev=a;
            for(int next:path){
                int x=prev%W,y=prev/W,dx=next%W-x,dy=next/W-y;
                int steps=std::max({1,std::abs(dx),std::abs(dy)});
                for(int j=0;j<=steps;++j)area[(y+dy*j/steps)*W+x+dx*j/steps]=1;
                prev=next;
            }
        }else{
            float cx=(ax+bx)*.5f,cy=(ay+by)*.5f;
            float rx=(std::abs(bx-ax)+1)*.5f,ry=(std::abs(by-ay)+1)*.5f;
            if(form==Round)rx=ry=std::min(rx,ry);
            for(int i=0;i<N;++i){
                int x=i%W,y=i/W;
                float u=(x-cx)/rx,v=(y-cy)/ry;
                if(form==Straight){
                    if(a==cell)area[i]=i==a;
                    else area[i]=(bx-ax)*(y-ay)-(by-ay)*(x-ax)>=0;
                }else if(form==Rectangle)area[i]=std::abs(u)<1&&std::abs(v)<1;
                else area[i]=u*u+v*v<=1;
            }
        }
        for(int i=0;i<N;++i)if(area[i]){
            edge[i]=i<W||i>=N-W||i%W==0||i%W==W-1||!area[i-W]||!area[i+W]||!area[i-1]||!area[i+1];
        }
    }
};
struct Piece{
    int shape=Shirt;
    int easeCm=1;
    float allowance()const{return .12f+float(easeCm)/(100*blank::modelScale);}
    std::array<unsigned char,N> cells{};
    int area()const{return N-int(std::count(cells.begin(),cells.end(),0));}
    bool operator==(const Piece&)const=default;
};
struct Inventory{
    std::vector<Piece> stock;
    int current=0;
    std::array<int,Shapes> worn{-1,-1,-1,-1,-1,-1};
    // Dedicated pick IDs stay stable when ordinary creator layers are removed.
    static constexpr size_t pickBase=10000;
    bool installed(size_t id)const{
        if(id<pickBase||id>=pickBase+Shapes)return false;
        int i=worn[id-pickBase];
        return i>=0&&size_t(i)<stock.size()&&size_t(stock[i].shape)==id-pickBase;
    }
    std::vector<size_t> installedIds()const{
        std::vector<size_t> ids;
        for(size_t id=pickBase;id<pickBase+Shapes;++id)if(installed(id))ids.push_back(id);
        return ids;
    }
    bool detach(size_t id){
        if(!installed(id))return false;
        worn[id-pickBase]=-1;return true;
    }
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
    bool cut(const Mask& selection){
        if(stock.size()>=limit)return false;
        Piece scrap;auto& p=active();scrap.shape=p.shape;scrap.easeCm=p.easeCm;
        for(int i=0;i<N;++i)if(selection[i])scrap.cells[i]=p.cells[i];
        if(!scrap.area()||scrap.area()==p.area())return false;
        for(int i=0;i<N;++i)if(scrap.cells[i])p.cells[i]=0;
        stock.push_back(scrap);return true;
    }
    bool cut(int a,int b){
        if(a<0||a>=N||b<0||b>=N)return false;
        Trace trace;trace.update(a,Rectangle);trace.update(b,Rectangle);return cut(trace.area);
    }
    bool decorate(const Mask& selection,int dye,int thread=0){
        auto& p=active();bool changed=false;
        for(int i=0;i<N;++i)if(selection[i]&&p.cells[i]){
            auto next=static_cast<unsigned char>(1+((p.cells[i]-1)%40)/8*8+dye+thread*40);
            changed|=p.cells[i]!=next;p.cells[i]=next;
        }
        return changed;
    }
    bool move(int dx,int dy){
        auto& p=active();Piece next;next.shape=p.shape;next.easeCm=p.easeCm;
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
        out<<"EDW_TAILOR_4 "<<stock.size()<<' '<<current;
        for(int id:worn)out<<' '<<id;
        for(auto& p:stock){out<<'\n'<<p.shape<<' '<<p.easeCm;for(int n:p.cells)out<<' '<<n;}
    }
    bool read(std::istream& in){
        Inventory tmp;std::string tag;int count;
        if(!(in>>tag>>count>>tmp.current)||(tag!="EDW_TAILOR_1"&&tag!="EDW_TAILOR_2"&&tag!="EDW_TAILOR_3"&&tag!="EDW_TAILOR_4")||count<1||count>limit||tmp.current<0||tmp.current>=count)return false;
        for(int j=0;j<(tag=="EDW_TAILOR_4"?Shapes:tag=="EDW_TAILOR_3"?5:3);++j){
            auto& id=tmp.worn[j];if(!(in>>id)||id< -1||id>=count)return false;
        }
        tmp.stock.resize(count);
        for(auto& p:tmp.stock){
            if(!(in>>p.shape)||p.shape<0||p.shape>=Shapes)return false;
            if(tag=="EDW_TAILOR_4"&&(!(in>>p.easeCm)||p.easeCm<0||p.easeCm>6))return false;
            int factor=tag=="EDW_TAILOR_1"?4:1;
            for(int y=0;y<H;y+=factor)for(int x=0;x<W;x+=factor){
                int code;if(!(in>>code)||code<0||code>(factor==4?40:120))return false;
                for(int j=0;j<factor;++j)for(int k=0;k<factor;++k)
                    p.cells[(y+j)*W+x+k]=static_cast<unsigned char>(code);
            }
            if(!p.area())return false;
        }
        for(int i=0;i<Shapes;++i)if(tmp.worn[i]>=0&&tmp.stock[tmp.worn[i]].shape!=i)return false;
        *this=std::move(tmp);return true;
    }
};
// A cell is a region of the pattern, independent of world units or rig scale.
// Slice triangles once per body. The rear seam wraps from the last column to 0.
struct Point{Vec p,n;float u,v;int joint;};
// Ease is extra clearance at human scale. Keep a small base offset even
// for a tight fit. Do not push the sole through the ground or expand each
// finger independently as the glove gets looser.
inline Vec fitting(const Point& u,const Piece& piece){
    float gap=piece.allowance()-.12f;
    Vec n=u.n;
    if(piece.shape==Feet){
        float rise=anatomy::ease((u.p.y-.04f)/.55f);
        return {n.x*(.12f+.47f*gap),n.y*(.045f+rise*(.08f+gap*.54f)),n.z*(.12f+.42f*gap)};
    }
    if(piece.shape==Hands){
        float side=u.p.x>0?1.f:-1.f;
        return blank::add(blank::mul(n,.11f),blank::mul({u.p.x-side*3.95f,.18f*(u.p.y-17.8f),u.p.z},gap*.34f));
    }
    if(piece.shape==Shirt||piece.shape==Legs){
        // Taper ease at the neck, cuffs and ankles.
        float ends=piece.shape==Shirt?anatomy::ease((30-u.p.y)/3)*anatomy::ease((u.p.y-17.8f)/2):
            anatomy::ease((20-u.p.y)/2)*anatomy::ease((u.p.y-2)/2);
        gap*=.25f+.75f*ends;
    }
    return blank::mul(n,.12f+gap);
}
struct Face{Point a,b,c;int cell;int bone=33;};
using Surface=std::vector<Face>;
inline Point mix(Point a,Point b,float t){
    return {blank::mix(a.p,b.p,t),blank::mix(a.n,b.n,t),a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,t<=.5f?a.joint:b.joint};
}
inline void tile(Surface& dest,std::array<Point,3> pts,int bone){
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
        for(int i=2;i<n;++i)dest.push_back({poly[0],poly[i-1],poly[i],y*W+x%W,bone});
    }
}
// Dress the imported male and female bodies directly. Fit the arm axis to
// each shoulder/wrist pair and cancel the authored eight-degree rest tilt.
struct DressForm{
    appearance::Appearance look{};
    lowpoly::Matrices matrices{};
    DressForm(size_t body,int pose){
        look.body=body;
        const auto& rig=appearance::shapes[body];
        blank::Pose bind{};
        float lean=std::atan2(rig.wrist.x-rig.shoulder.x,rig.shoulder.y-rig.wrist.y)*57.2957795f;
        float angle=pose==2?0.f:(pose==0?90.f:45.f)-lean;
        // Clavicle lift moves the wrist more than the blended shoulder.
        // Correct the final arm axis after skinning, once per static pose.
        for(int pass=0;pass<3;++pass){
            for(int b:{15,21})bind[b].rotation.z=(b==15?-angle:angle)-blank::bones[b].rotation.z;
            matrices=zora::fittedPose(bind,look);
            if(pose==2)break;
            Vec axis=blank::sub(point(rig.wrist,17),point(rig.shoulder,15));
            float error=(pose==0?90.f:45.f)-std::atan2(axis.x,-axis.y)*57.2957795f;
            if(std::abs(error)<.001f)break;
            angle+=error;
        }
    }
    Vec point(Vec p,int joint)const{
        auto q=appearance::surfacePoint(matrices,joint,anatomy::local(joint,p),look);
        return {-q.x/blank::modelScale,q.y/blank::modelScale-.2f,-q.z/blank::modelScale};
    }
    // Map measured pivots to the shader's guide coordinates in bind space.
    Vec guide(Vec p,int joint)const{
        const auto& rig=appearance::shapes[look.body];
        bool arm=(joint>=15&&joint<=17)||(joint>=21&&joint<=23);
        auto align=[](float v,float pivot,float mark,float radius){
            return v+(mark-pivot)*anatomy::ease(1-std::abs(v-pivot)/radius);
        };
        if(arm){
            p.y=align(p.y,rig.wrist.y,18,2);
            p.y=align(p.y,rig.elbow.y,23,2);
            p.x+=std::copysign(1.f,p.x)*(4.6f-rig.shoulder.x);
        }else if(p.y<15){
            p.y=align(p.y,rig.knee.y,10,3);
            p.y=align(p.y,rig.ankle.y,2.5f,1.5f);
        }
        if(p.y>27)p.y=align(p.y,rig.shoulder.y,29,1.8f);
        return p;
    }
};
inline bool usesBone(int s,int b){
    if(s==Shirt)return b==4||b==15||b==16||b==21||b==22;
    if(s==Legs)return b==4||b==33||b==36||b==37||b==39||b==40;
    if(s==Hands)return b==17||b==23;
    if(s==Feet)return b==38||b==41;
    return s==Cap&&b==10;
}
// A single rounded forefoot per sock. Derive its width and length from
// the foot bounds and taper towards the ankle, never around individual toes.
inline lowpoly::Mesh sockShell(const lowpoly::Mesh& body){
    lowpoly::Mesh out;
    for(int bone:{38,41}){
        Vec lo{100,100,100},hi{-100,-100,-100};
        for(auto& t:body)if(t.bone==bone)for(auto v:t.points){
            Vec p=anatomy::rest(bone,v);
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        if(hi.y<=lo.y)continue;
        constexpr int count=32;
        struct Ring{float height,width,front,back;};
        constexpr Ring rings[]={{0,.91f,-.015f,.96f},{.07f,1,-.045f,1},{.24f,1,-.04f,1},
            {.36f,1,.012f,1},{.47f,.97f,.145f,1},{.65f,.89f,.43f,.98f},{.84f,.8f,.54f,.94f},{1,.76f,.596f,.923f}};
        float cx=(lo.x+hi.x)*.5f,rx=(hi.x-lo.x)*.5f+.09f,len=hi.z-lo.z;
        auto point=[&](int row,int i){
            auto r=rings[row];float a=(i%count)*2*original::pi/count;
            auto curve=[](float k){return std::copysign(std::pow(std::abs(k),.56f),k);};
            float z=(curve(std::sin(a))+1)*.5f;
            return Vec{cx+rx*r.width*curve(std::cos(a)),lo.y+r.height*(hi.y-lo.y),
                lo.z+len*(r.front+(r.back-r.front)*z)};
        };
        auto emit=[&](Vec a,Vec b,Vec c){
            lowpoly::Triangle t{};t.bone=bone;
            int j=0;for(Vec p:{a,b,c})t.points[j++]=anatomy::local(bone,p);
            out.push_back(t);
        };
        for(int i=0;i<count;++i){
            emit({cx,lo.y,lo.z+len*.5f},point(0,i),point(0,i+1));
            for(int row=1;row<8;++row){
                auto a=point(row-1,i),b=point(row,i),c=point(row,i+1),d=point(row-1,i+1);
                emit(a,b,c);emit(a,c,d);
            }
        }
        std::map<std::array<float,3>,Vec> sums;
        for(auto& t:out)if(t.bone==bone){
            auto n=lowpoly::unit(lowpoly::cross(blank::sub(t.points[1],t.points[0]),blank::sub(t.points[2],t.points[0])));
            for(auto p:t.points){auto& sum=sums[{p.x,p.y,p.z}];sum=blank::add(sum,n);}
        }
        for(auto& t:out)if(t.bone==bone)for(int i=0;i<3;++i){
            auto p=t.points[i];t.normals[i]=lowpoly::unit(sums[{p.x,p.y,p.z}]);
        }
    }
    return out;
}
// Split the actual mesh at the seam BEFORE flattening. Each island has
// independent coordinates, shared by picking, pattern guides and dressing.
inline Surface panels(const lowpoly::Mesh& mesh,int shape){
    Surface result;
    float crown=-100,chin=100;
    for(auto& t:mesh)if(t.bone==10)for(auto v:t.points){
        float y=anatomy::rest(10,v).y;crown=std::max(crown,y);chin=std::min(chin,y);
    }
    auto socks=shape==Feet?sockShell(mesh):lowpoly::Mesh{};
    const auto& source=shape==Feet?socks:mesh;
    for(auto& t:source){
        int b=t.bone;if(!usesBone(shape,b))continue;
        bool sleeve=shape==Shirt&&b!=4;
        float side=(b==21||b==22||b==23||b==41)?-1.f:1.f;
        for(int back=0;back<2;++back){
            Point q[8],out[8];int n=0;
            for(int i=0;i<3;++i){
                auto p=anatomy::rest(b,t.points[i]);
                q[i]={p,t.normals[i],0,0,lowpoly::vertexBone(b,t.joints[i])};
            }
            auto clip=[&](auto distance){
                int m=0;
                for(int i=0;i<n;++i){
                    auto a=q[i],c=q[(i+1)%n];float da=distance(a.p),dc=distance(c.p);
                    if(da>=0)out[m++]=a;
                    if((da<0&&dc>0)||(da>0&&dc<0))out[m++]=mix(a,c,da/(da-dc));
                }
                n=m;std::copy_n(out,m,q);
            };
            n=3;
            if(shape==Shirt&&!sleeve)clip([](Vec p){return p.y-lowpoly::waistY;});
            if(shape==Legs)clip([](Vec p){return lowpoly::waistY-p.y;});
            if(shape==Cap)clip([&](Vec p){return p.y-(chin+.67f*(crown-chin));});
            clip([&](Vec p){return (back?1.f:-1.f)*(shape==Feet?p.x*side-1.8f:shape==Hands?p.x*side-3.9f:p.z);});
            for(int i=0;i<n;++i){
                auto& k=q[i];auto p=k.p;
                float u=back?72.f:24.f,dir=back?-1.f:1.f;
                if(sleeve){
                    k.u=u+side*12+dir*(p.x-side*4)*5;
                    k.v=58+(29.5f-p.y)*1.66f;
                }else if(shape==Hands){
                    k.u=u+dir*(p.z+.3f)*11;
                    k.v=(side<0?43:3)+(18-p.y)*10;
                }else if(shape==Feet){
                    k.u=u+dir*(p.z+1.55f)*6.8f;
                    k.v=(side<0?43:3)+(2.5f-p.y)*12;
                }else if(shape==Cap){
                    k.u=u+dir*p.x*7;
                    k.v=40+(p.z*(back?1.f:-1.f)-1.55f)*17;
                }else{
                    k.u=u+dir*p.x*4.8f;
                    k.v=shape==Shirt?4+(30-p.y)*5:4+(lowpoly::waistY-p.y)*3.4f;
                }
                k.u=std::clamp(k.u,.05f,W-.05f);k.v=std::clamp(k.v,.05f,H-.05f);
            }
            for(int i=2;i<n;++i)result.push_back({q[0],q[i-1],q[i],0,b});
        }
    }
    return result;
}
// Intersect the flattened triangles with evenly spaced scanlines. Merging
// intervals avoids internal diagonals and also preserves gaps between limbs.
struct Guide{float x,y,u,v;bool rim;};
inline std::vector<Guide> patternGuides(const lowpoly::Mesh& mesh,int shape){
    auto islands=panels(mesh,shape);
    std::vector<Guide> lines;
    for(int axis=0;axis<2;++axis){
        int extent=axis?W:H;
        std::vector<std::pair<float,float>> last;
        for(int row=0;row<=extent*4;++row){
            float y=row*.25f;
            std::vector<std::pair<float,float>> spans;
            if(shape==Skirt)spans.emplace_back(0.f,float(axis?H:W));
            for(auto& f:islands){
                Point a=f.c;float x[2];int count=0;
                for(auto b:{f.a,f.b,f.c}){
                    float ay=axis?a.u:a.v,by=axis?b.u:b.v;
                    if((ay>y)!=(by>y)&&count<2){
                        float ax=axis?a.v:a.u,bx=axis?b.v:b.u;
                        x[count++]=ax+(bx-ax)*(y-ay)/(by-ay);
                    }
                    a=b;
                }
                if(count==2)spans.emplace_back(std::min(x[0],x[1]),std::max(x[0],x[1]));
            }
            std::sort(spans.begin(),spans.end());
            std::vector<std::pair<float,float>> merged;
            for(auto s:spans){
                if(merged.empty()||s.first>merged.back().second+.08f)merged.push_back(s);
                else merged.back().second=std::max(merged.back().second,s.second);
            }
            auto line=[&](float x,float z,float u,float v,bool rim){
                lines.push_back(axis?Guide{z,x,v,u,rim}:Guide{x,z,u,v,rim});
            };
            for(auto [a,b]:merged){
                if(row%32==0)line(a,y,b,y,false);
                for(float x:{a,b}){
                    float nearest=x+1;
                    for(auto p:last)for(float k:{p.first,p.second})if(std::abs(k-x)<std::abs(nearest-x))nearest=k;
                    if(std::abs(nearest-x)<.37f)line(nearest,y-.25f,x,y,true);
                }
            }
            last.swap(merged);
        }
    }
    return lines;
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
    for(auto& f:panels(mesh,shape))tile(result,{f.a,f.b,f.c},f.bone);
    return result;
}
inline const Surface& surface(const lowpoly::Mesh& body,int shape){
    static std::map<const lowpoly::Mesh*,std::array<Surface,Shapes>> cache;
    auto& out=cache[&body][shape];if(out.empty())out=wrap(body,shape);return out;
}
}
