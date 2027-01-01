#pragma once
#include "CreatorUI.h"

namespace edw::surface {
// Each emitted triangle has barycentric coordinates on one actual skin triangle.
// The renderer interpolates the exact posed skin vertices, so morphs, joint
// blending, secondary motion and rig overrides cannot detach the artwork.
struct Patch {
    size_t skin{};
    std::array<Vec,3> weights{};
    Vec color{};
    float outward=1;
    bool frontal=false;
    int half=0;
};
struct Layout {
    int bone=10;
    float x=0,z=0,rx=.15f,rz=.15f,radius=.15f;
    float low=0,high=.4f,centerY=.225f,centerU=0;
    float twist=0,scale=1,blink=1,gap=0;
    int side=0;
    bool mirror=false;
};
inline bool contains(int anchor,int bone){
    if(anchor==10)return bone==10;
    if(anchor==4)return bone==4||bone==33||bone==7;
    return bone>=anchor&&bone<=anchor+2;
}
inline float facialHeight(size_t slot,size_t body=1){
    // Head-local units. The socket centers are at Y=33.81 and lips at 32.52.
    if(body==lowpoly::age16)return slot<2?.146875f:slot==2?.203125f:.05625f;
    if(body==lowpoly::age35)return slot<2?.184375f:slot==2?.23125f:.106875f;
    if(body==0)return slot<2?.1875f:slot==2?.236f:.10f;
    return slot<2?.175625f:slot==2?.226f:.095f;
}
inline Layout layout(const lowpoly::Mesh& mesh,const creator::Layer& l,float gap=0,float blink=1,size_t body=1){
    Layout out;
    out.bone=l.anchor?creator::anchors[l.anchor]:(l.slot<4||l.slot==6?10:4);
    if(l.mirror)out.bone=identity::oppositeBone(out.bone);
    Vec lo{100,100,100},hi{-100,-100,-100};
    float low=100.f,high=-100.f;
    for(const auto& t:mesh)if(contains(out.bone,t.bone))for(auto v:t.points){
        v=lowpoly::rebase(v,t.bone,out.bone);
        low=std::min(low,v.y);high=std::max(high,v.y);
        if(t.bone==out.bone){
            lo={std::min(lo.x,v.x),std::min(lo.y,v.y),std::min(lo.z,v.z)};
            hi={std::max(hi.x,v.x),std::max(hi.y,v.y),std::max(hi.z,v.z)};
        }
    }
    if(low>high||lo.x>hi.x)return out;
    out.x=(lo.x+hi.x)*.5f;out.z=(lo.z+hi.z)*.5f;
    out.rx=std::max(.025f,(hi.x-lo.x)*.5f);out.rz=std::max(.025f,(hi.z-lo.z)*.5f);
    out.radius=std::sqrt(out.rx*out.rz);
    out.low=low;out.high=high;
    float y=out.bone==10?(l.slot<4?facialHeight(l.slot,body):l.slot==6?lo.y+(hi.y-lo.y)*.74f:(lo.y+hi.y)*.5f):
        out.bone==4?(l.slot<4?.08f:0.f):(lo.y+hi.y)*.5f;
    constexpr float rad=.0174532925199433f;
    // X slides the design along the contour. Z and Y rotation allow reaching
    // the back of a limb without ever lifting the design off the skin.
    out.centerU=std::remainder(l.x+l.z+l.ry*rad*out.radius,6.283185307f*out.radius);
    out.centerY=std::clamp(y+l.y+l.rx*rad*out.radius,low+.005f,high-.005f);
    out.twist=l.angle*rad;out.scale=std::max(.05f,l.scale);out.blink=std::clamp(blink,.12f,1.f);
    out.gap=gap;out.side=l.side;out.mirror=l.mirror;
    return out;
}
inline float arc(Vec p,const Layout& l){
    float x=(p.x-l.x)/l.rx,z=(l.z-p.z)/l.rz;
    return (l.mirror?-1.f:1.f)*std::atan2(x,z)*l.radius;
}
struct Node{float x,y;Vec weights;};
struct Polygon {
    std::array<Node,16> points{};
    size_t count=0;
    void clip(int axis,float edge,bool lower){
        if(!count)return;
        Polygon next;
        auto value=[&](Node p){return (axis?p.y:p.x)-edge;};
        auto in=[&](float v){return lower?v>=-1.e-6f:v<=1.e-6f;};
        Node a=points[count-1];float da=value(a);
        for(size_t i=0;i<count;++i){
            Node b=points[i];float db=value(b);
            if(in(da)!=in(db)){
                float t=std::clamp(da/(da-db),0.f,1.f);
                next.points[next.count++]={a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),blank::mix(a.weights,b.weights,t)};
            }
            if(in(db))next.points[next.count++]=b;
            a=b;da=db;
        }
        *this=next;
    }
};
inline bool maskAt(const identity::Face* mask,float x,float y){
    if(!mask)return true;
    for(const auto& m:mask->layers){
        if(m.w<=0||m.h<=0||!m.rows||!m.cols)continue;
        float u=(x-m.x)/m.w,v=(y-m.y)/m.h;
        if(u<0||u>=1||v<0||v>=1)continue;
        size_t i=(size_t(v*m.rows)*m.cols+size_t(u*m.cols))*4;
        if(i+3<m.rgba.size()&&m.rgba[i+3]>=110&&m.rgba[i]>135)return true;
    }
    return false;
}
// The iris is drawn in the same head coordinates as its sclera. The
// aperture stays stationary while the gaze moves or the lid closes.
inline Layout irisLayout(const Layout& white,const creator::Layer& eye,const identity::Face& mask,const identity::Face& iris){
    Layout stamp=white;
    const auto& t=eye.irisPose;
    stamp.scale*=t[6];stamp.twist+=t[5]*.017453293f;
    float x=0,y=0,total=0;
    for(auto& m:mask.layers)for(unsigned j=0;j<m.rows;++j)for(unsigned i=0;i<m.cols;++i){
        size_t k=4*(j*m.cols+i);float px=m.x+(i+.5f)*m.w/m.cols;
        if(k+3>=m.rgba.size()||m.rgba[k+3]<110||m.rgba[k]<=135||(eye.side&&px*eye.side<0))continue;
        x+=std::abs(px);y+=m.y+(j+.5f)*m.h/m.rows;++total;
    }
    if(total>0){
        float target=x/total*.036f,source=.0558f,sy=0;
        for(auto& m:iris.layers){
            float cx=m.x+m.w*.5f;
            if(!eye.side||eye.side*cx>0){source=std::abs(cx)*.036f;sy=-(m.y+m.h*.5f)*.036f;break;}
        }
        float pivot=eye.side?.0558f:0;
        float dx=(target-pivot)*white.scale-(source-pivot)*stamp.scale;
        float dy=(-y/total*.036f*white.scale-sy*stamp.scale)*white.blink;
        if(eye.side){
            stamp.centerU+=eye.side*dx*std::cos(white.twist)-dy*std::sin(white.twist);
            stamp.centerY+=eye.side*dx*std::sin(white.twist)+dy*std::cos(white.twist);
        }else{stamp.gap+=dx;stamp.centerY+=dy;}
    }
    stamp.centerU+=std::clamp(t[0]+t[2]+t[4]*.017453293f*stamp.radius,-.038f*white.scale,.038f*white.scale);
    stamp.centerY+=std::clamp(t[1]+t[3]*.017453293f*stamp.radius,-.020f*white.scale,.020f*white.scale);
    stamp.blink=1;
    return stamp;
}
inline std::vector<Patch> project(const lowpoly::Mesh& mesh,const identity::Face& face,size_t slot,
                                  const Layout& l,const identity::Face* mask=nullptr,const Layout* white=nullptr,int eyePart=0){
    constexpr size_t maxTriangles=80000;
    const float period=6.283185307f*l.radius;
    const float factor=slot<4?.036f:.055f;
    const float c=std::cos(l.twist),s=std::sin(l.twist);
    std::vector<Patch> result;
    for(size_t ti=0;ti<mesh.size();++ti){
        const auto& t=mesh[ti];if(!contains(l.bone,t.bone))continue;
        std::array<Vec,3> p{};
        std::array<float,3> u{};
        for(size_t j=0;j<3;++j){p[j]=lowpoly::rebase(t.points[j],t.bone,l.bone);u[j]=arc(p[j],l);}
        // One frontal projection across eyelids, eyeballs and lips. A cylindrical
        // projection gives overlapping pieces different UVs at the same XY.
        bool front=l.bone==10&&slot<4&&std::abs(l.centerU)<l.radius*.75f;
        if(front){
            if(std::min({p[0].z,p[1].z,p[2].z})>=l.z)continue;
            for(int j=0;j<3;++j)u[j]=(l.mirror?-1.f:1.f)*(p[j].x-l.x)/(slot<3?1.15f:1.f);
        }
        // Unwrap each triangle locally, then select the copy nearest the stamp.
        for(int j=1;j<3;++j)u[j]=u[0]+std::remainder(u[j]-u[0],period);
        float average=(u[0]+u[1]+u[2])/3.f;
        float shift=std::round((l.centerU-average)/period)*period;
        for(float& q:u)q+=shift-l.centerU;
        float determinant=(u[1]-u[0])*(p[2].y-p[0].y)-(u[2]-u[0])*(p[1].y-p[0].y);
        if(std::abs(determinant)<1.e-9f)continue;
        float orientation=(determinant>0?-1.f:1.f)*(l.mirror?-1.f:1.f);
        // Clip directly in source pixel coordinates. This creates triangles
        // that end on the actual mesh edges instead of bridging curved skin.
        for(int sign:{-1,1}){
            if(l.side&&l.side!=sign)continue;
            float pivot=l.side*.0558f;
            Polygon base;base.count=3;
            float x0=1.e8f,y0=1.e8f,x1=-1.e8f,y1=-1.e8f;
            for(size_t j=0;j<3;++j){
                float x=u[j]-pivot-sign*l.gap,y=p[j].y-l.centerY;
                float sx=((x*c+y*s)/l.scale+pivot)/factor;
                float sy=-(y*c-x*s)/(l.scale*l.blink*factor);
                Vec w{};if(j==0)w.x=1;if(j==1)w.y=1;if(j==2)w.z=1;
                base.points[j]={sx,sy,w};
                x0=std::min(x0,sx);x1=std::max(x1,sx);y0=std::min(y0,sy);y1=std::max(y1,sy);
            }
            for(const auto& image:face.layers){
                if(image.w<=0||image.h<=0||!image.cols||!image.rows)continue;
                if(x0>image.x+image.w||x1<image.x||y0>image.y+image.h||y1<image.y)continue;
                float pw=image.w/image.cols,ph=image.h/image.rows;
                auto cell=[](float v,float a,float step,uint32_t count){return std::clamp(int(std::floor((v-a)/step)),0,int(count)-1);};
                int ax=cell(x0,image.x,pw,image.cols),bx=cell(x1,image.x,pw,image.cols);
                int ay=cell(y0,image.y,ph,image.rows),by=cell(y1,image.y,ph,image.rows);
                for(int iy=ay;iy<=by;++iy)for(int ix=ax;ix<=bx;++ix){
                    size_t k=(size_t(iy)*image.cols+ix)*4;
                    if(k+3>=image.rgba.size()||image.rgba[k+3]<110)continue;
                    if(eyePart&&((image.rgba[k]>135)!=(eyePart==1)))continue;
                    float left=image.x+ix*pw,top=image.y+iy*ph;
                    float mx=left+.5f*pw,my=top+.5f*ph;
                    if((mx<0?-1:1)!=sign)continue;
                    if(!white&&!maskAt(mask,mx,my))continue;
                    Polygon poly=base;
                    poly.clip(0,left,true);poly.clip(0,left+pw,false);
                    poly.clip(1,top,true);poly.clip(1,top+ph,false);
                    if(poly.count<3)continue;
                    Vec color{image.rgba[k]/255.f,image.rgba[k+1]/255.f,image.rgba[k+2]/255.f};
                    auto emit=[&](const Polygon& part){
                        for(size_t j=1;j+1<part.count&&result.size()<maxTriangles;++j){
                            auto a=part.points[0].weights,b=part.points[j].weights,d=part.points[j+1].weights;
                            Vec cross=lowpoly::cross(blank::sub(b,a),blank::sub(d,a));
                            if(lowpoly::dot(cross,cross)<1.e-14f)continue;
                            result.push_back({ti,{a,b,d},color,orientation,front,sign});
                        }
                    };
                    if(!white||!mask)emit(poly);
                    else{
                        // Clip the actual polygon, not just the center of the iris texel.
                        float ca=std::cos(white->twist),sa=std::sin(white->twist);
                        float minY=1e8f,maxY=-1e8f;
                        for(size_t n=0;n<poly.count;++n){
                            auto& q=poly.points[n];
                            float du=(q.x*factor-pivot)*l.scale,dv=-q.y*factor*l.scale*l.blink;
                            float dx=l.centerU-white->centerU+(l.gap-white->gap)*sign+du*c-dv*s;
                            float dy=l.centerY-white->centerY+du*s+dv*c;
                            q.x=((dx*ca+dy*sa)/white->scale+pivot)/factor;
                            q.y=(dx*sa-dy*ca)/(factor*white->scale*white->blink);
                            minY=std::min(minY,q.y);maxY=std::max(maxY,q.y);
                        }
                        for(auto& m:mask->layers){
                            if(!m.cols||!m.rows||m.w<=0||m.h<=0)continue;
                            float w=m.w/m.cols,h=m.h/m.rows;
                            for(int row=cell(minY,m.y,h,m.rows);row<=cell(maxY,m.y,h,m.rows);++row){
                                float topY=m.y+row*h;
                                for(unsigned col=0;col<m.cols;){
                                    auto open=[&](unsigned x){
                                        size_t idx=4*(row*m.cols+x);
                                        return (m.x+(x+.5f)*w)*sign>0&&idx+3<m.rgba.size()&&m.rgba[idx+3]>=110&&m.rgba[idx]>135;
                                    };
                                    if(!open(col)){++col;continue;}
                                    unsigned start=col++;
                                    while(col<m.cols&&open(col))++col;
                                    Polygon part=poly;
                                    part.clip(0,m.x+start*w,true);part.clip(0,m.x+col*w,false);
                                    part.clip(1,topY,true);part.clip(1,topY+h,false);
                                    emit(part);
                                }
                            }
                        }
                    }
                    if(result.size()>=maxTriangles)return result;
                }
            }
        }
    }
    return result;
}
inline Vec interpolate(const std::array<Vec,3>& p,Vec w){
    return blank::add(blank::mul(p[0],w.x),blank::add(blank::mul(p[1],w.y),blank::mul(p[2],w.z)));
}
inline std::array<Vec,3> posed(const Patch& patch,const std::array<Vec,3>& p,float offset){
    Vec n=blank::mul(lowpoly::unit(lowpoly::cross(blank::sub(p[1],p[0]),blank::sub(p[2],p[0]))),offset*patch.outward);
    std::array<Vec,3> q;
    for(size_t j=0;j<3;++j)q[j]=blank::add(interpolate(p,patch.weights[j]),n);
    return q;
}
}
