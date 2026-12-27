#pragma once
#include "LowPolyMesh.h"
#include "SkinJoints.h"
namespace edw::anatomy {
using lowpoly::Mesh;
using lowpoly::Triangle;
// Neutral inspection pose only. Leave authored clips and game locomotion untouched.
inline void relax(blank::Pose& pose){
    for(int side:{1,-1}){
        int arm=side==1?15:21,leg=side==1?36:39;
        pose[arm].rotation.z-=side*3.5f;
        pose[arm+1].rotation.x-=5.f;
        pose[arm+2].rotation.y-=side*21.f;
        pose[leg].rotation.z-=side*2.8f;
        pose[leg+2].rotation.z+=side*2.8f;
        pose[leg+2].rotation.y+=side*5.f;
    }
}
inline float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
inline float band(float y,float mid,float width){return ease(1-std::abs(y-mid)/width);}
inline Vec rest(int bone,Vec p){return blank::add(blank::bones[bone].pivot,blank::mul(p,16));}
inline Vec local(int bone,Vec p){return blank::mul(blank::sub(p,blank::bones[bone].pivot),1.f/16);}
// Coordinates in the original rig's units. Adjacent bones use a shared profile.
inline Vec sculpt(int b,Vec input,bool female){
    if(b==10)return input;
    Vec p=rest(b,input);
    float side=p.x<0?-1.f:1.f,x=std::abs(p.x),y=p.y,z=p.z;
    float front=ease(-z/1.45f),back=ease(z/1.45f);
    if(b==4||b==7||b==33||b==34||b==35||b==36||b==39){
        float rib=band(y,26.4f,4.5f),waist=band(y,21.5f,3.7f);
        float hip=band(y,16.75f,3.65f);
        p.x*=1+(female?.035f:.083f)*rib-(female?.065f:.025f)*waist
             +(female?.085f:.028f)*hip+.035f*band(y,29,1.45f);
        // Ease the pelvic crest into the natural waist and upper thigh.
        p.x+=side*(female?1.f:.6f)*ease(x/2.4f)*(.17f*band(y,19.95f,1.45f)-.25f*band(y,18.2f,1.28f));
        p.z+=z*(.075f*rib+.04f*hip)-.12f*band(y,21,3.9f);
        // Rib cage, paired pectorals, soft abdominal and scapular planes.
        p.z-=front*((female?.36f:.19f)*band(x,1.46f,1.65f)*band(y,26.15f,2.35f)
             +.13f*band(y,20.3f,2.8f)*band(x,0,2.6f));
        p.z+=back*(.145f*band(x,1.85f,1.65f)*band(y,27,2.8f)-.105f*band(x,0,.62f)*band(y,24.5f,5.5f));
        p.z+=back*band(y,17.15f,2.8f)*((female?.39f:.3f)*band(x,1.65f,2.1f)-.09f*band(x,0,.7f));
        p.x*=1-(female?.09f:.018f)*band(y,30.55f,1.32f);
    }
    if(b==33||b==34||b==35||(b>=36&&b<=41)){
        float thigh=band(y,14,2.65f)*ease(x/.32f),calf=band(y,7.1f,2.95f),knee=band(y,10,1.36f);
        float center=female?1.95f:1.9f;
        p.x+=side*((x-center)*((female?.14f:.16f)*thigh+.21f*calf+.055f*knee)+.065f*calf);
        p.z+=.23f*calf*back-.19f*thigh*front-.15f*knee*front+.075f*knee*back;
        p.z+=.08f*calf-.055f*knee;
        if(y<2.1f)p.z-=.26f*ease((2.1f-y)/1.5f)*front;
    }
    if((b>=15&&b<=17)||(b>=21&&b<=23)){
        float deltoid=band(y,27.55f,2.15f),arm=band(y,25.2f,2.25f);
        float forearm=band(y,21.25f,2.1f),hand=band(y,16.1f,1.7f);
        float bulk=female?.83f:1.12f;
        float radius=bulk*(.18f*deltoid+.09f*arm+.11f*forearm+.21f*hand);
        p.x+=side*((x-(female?3.85f:4.05f))*radius+.14f*deltoid+.115f*forearm);
        p.z+=z*radius+.12f*band(y,23,1.3f)-.12f*front*arm;
        p.y+=.26f*band(y,28.65f,1.55f);
        // A slight inward curl keeps the fingers distinct in the front silhouette.
        if(b==17||b==23){
            float grip=ease((17.65f-y)/2.8f);
            p.x-=side*grip*(.33f+.27f*z);
            p.z+=.16f*grip;
        }
    }
    return local(b,p);
}
// Split coarse boundary edges at the exact vertices of the adjacent ring.
// Without these splits, bending a straight edge leaves a gap at each T-junction.
inline void stitch(Mesh& mesh,int coarse,int fine,float y){
    std::vector<Vec> ring;
    for(auto& t:mesh)if(t.bone==fine)for(auto v:t.points){
        auto q=rest(fine,v);if(std::abs(q.y-y)<.0001f)ring.push_back(q);
    }
    for(size_t i=0;i<mesh.size();++i){
        if(mesh[i].bone!=coarse)continue;
        auto t=mesh[i];
        for(int j=0;j<3;++j){
            int k=(j+1)%3;
            auto a=rest(coarse,t.points[j]),b=rest(coarse,t.points[k]);
            if(std::abs(a.y-y)>.0001f||std::abs(b.y-y)>.0001f)continue;
            Vec e=blank::sub(b,a);float len=lowpoly::dot(e,e);
            if(len<1.e-8f)continue;
            float best=1.f;Vec split{};
            for(auto q:ring){
                auto d=blank::sub(q,a);float f=lowpoly::dot(d,e)/len;
                if(f<.001f||f>.999f||f>=best)continue;
                auto error=blank::sub(d,blank::mul(e,f));
                if(lowpoly::dot(error,error)<.000009f){best=f;split=local(coarse,q);}
            }
            if(best<1){
                mesh[i].points[k]=split;t.points[j]=split;mesh.push_back(t);break;
            }
        }
    }
}
// Build one continuous hand surface. Smooth unions at the finger roots and
// thumb web replace the six intersecting closed pieces in the source mesh.
// A small fixed grid is used only at model import; no per-frame remeshing.
inline void continuousHands(Mesh& mesh,bool female){
    for(int bone:{17,23}){
        float side=bone==17?1.f:-1.f,cx=female?.10f:.30f,width=female?.81f:1.04f;
        auto sdf=[&](Vec p){
            auto ell=[&](Vec c,Vec r){Vec q=blank::sub(p,c);q={q.x/r.x,q.y/r.y,q.z/r.z};return (std::sqrt(lowpoly::dot(q,q))-1.f)*std::min({r.x,r.y,r.z});};
            auto capsule=[&](Vec a,Vec b,float rx,float rz){
                Vec q={p.x/rx,p.y/rx,p.z/rz};a={a.x/rx,a.y/rx,a.z/rz};b={b.x/rx,b.y/rx,b.z/rz};
                Vec d=blank::sub(b,a);q=blank::sub(q,a);q=blank::sub(q,blank::mul(d,std::clamp(lowpoly::dot(q,d)/std::max(.0001f,lowpoly::dot(d,d)),0.f,1.f)));
                return (std::sqrt(lowpoly::dot(q,q))-1.f)*std::min(rx,rz);
            };
            auto merge=[](float a,float b,float k){float h=std::max(k-std::abs(a-b),0.f)/k;return std::min(a,b)-h*h*k*.25f;};
            float d=ell({cx,-1.13f,0},{female?.53f:.66f,1.04f,width});
            d=merge(d,ell({cx,-.32f,0},{female?.58f:.72f,.46f,width*.80f}),.22f);
            constexpr float lengths[]={2.91f,3.13f,3.05f,2.83f};
            for(int i=0;i<4;++i){float z=(i-1.5f)*width*.445f,rz=width*.20f;
                float f=capsule({cx,-1.76f,z},{cx-.095f,-lengths[i]+.20f,z},.235f,rz);
                d=merge(d,f,.105f);
            }
            float thumb=capsule({cx+.10f,-.76f,-width*.65f},{cx+.105f,-1.38f,-width*1.26f},.31f,width*.32f);
            thumb=merge(thumb,ell({cx+.08f,-1.62f,-width*1.30f},{.245f,.32f,width*.26f}),.12f);
            return merge(d,thumb,.20f);
        };
        constexpr float step=.16f;constexpr int nx=15,ny=16,nz=26;
        auto grid=[&](int x,int y,int z){return Vec{-1.02f+x*step,-3.445f+y*step,-2.04f+z*step};};
        std::vector<float> values((nx+1)*(ny+1)*(nz+1));
        auto index=[&](int x,int y,int z){return (x*(ny+1)+y)*(nz+1)+z;};
        for(int x=0;x<=nx;++x)for(int y=0;y<=ny;++y)for(int z=0;z<=nz;++z)values[index(x,y,z)]=sdf(grid(x,y,z));
        Mesh hand;
        auto emit=[&](Vec a,Vec b,Vec c){
            Vec n=lowpoly::cross(blank::sub(b,a),blank::sub(c,a));if(lowpoly::dot(n,n)<1.e-16f)return;
            Vec center=blank::mul(blank::add(a,blank::add(b,c)),1.f/3.f);
            if(sdf(blank::add(center,blank::mul(lowpoly::unit(n),.01f)))<sdf(blank::sub(center,blank::mul(lowpoly::unit(n),.01f))))std::swap(b,c);
            if(side<0)std::swap(b,c);
            lowpoly::Triangle t{};t.bone=bone;
            auto conv=[&](Vec v){v.x*=side;return blank::mul(v,1.f/16);};
            t.points={conv(a),conv(b),conv(c)};hand.push_back(t);
        };
        constexpr int tetra[][4]={{0,1,3,7},{0,3,2,7},{0,2,6,7},{0,6,4,7},{0,4,5,7},{0,5,1,7}};
        for(int x=0;x<nx;++x)for(int y=0;y<ny;++y)for(int z=0;z<nz;++z){
            Vec v[8];float f[8];
            for(int i=0;i<8;++i){int xx=x+(i&1),yy=y+((i>>1)&1),zz=z+((i>>2)&1);v[i]=grid(xx,yy,zz);f[i]=values[index(xx,yy,zz)];}
            for(auto& t:tetra){int in[4],out[4],ni=0,no=0;for(int i:t){if(f[i]<0)in[ni++]=i;else out[no++]=i;}if(!ni||!no)continue;
                auto edge=[&](int a,int b){if(a>b)std::swap(a,b);return blank::mix(v[a],v[b],f[a]/(f[a]-f[b]));};
                if(ni==1)emit(edge(in[0],out[0]),edge(in[0],out[1]),edge(in[0],out[2]));
                else if(no==1)emit(edge(out[0],in[0]),edge(out[0],in[1]),edge(out[0],in[2]));
                else {Vec a=edge(in[0],out[0]),b=edge(in[1],out[0]),c=edge(in[1],out[1]),d=edge(in[0],out[1]);emit(a,b,c);emit(a,c,d);}
            }
        }
        // Retain the authored wrist collar at exactly the shared joint ring.
        // The implicit palm ends below it; bridge both open contours so the
        // new hand is continuous with the forearm during animation.
        Mesh collar;
        const float wrist=blank::bones[bone].pivot.y;
        for(const auto& t:mesh)if(t.bone==bone&&std::all_of(t.points.begin(),t.points.end(),[](Vec v){return v.y*16.f>=-.7501f;}))collar.push_back(t);
        auto rim=[&](const Mesh& source,float y){
            using K=joints::Key;
            struct RimEdge{int count=0;K from{},to{};};
            std::map<std::pair<K,K>,RimEdge> edges;
            std::map<K,Vec> points;
            for(const auto& t:source)for(int i=0;i<3;++i){
                Vec a=rest(bone,t.points[i]),b=rest(bone,t.points[(i+1)%3]);
                if(std::abs(a.y-y)>.0001f||std::abs(b.y-y)>.0001f)continue;
                auto u=joints::key(a),v=joints::key(b);if(u==v)continue;
                points[u]=a;points[v]=b;
                auto pair=std::minmax(u,v);auto& e=edges[{pair.first,pair.second}];++e.count;e.from=u;e.to=v;
            }
            std::map<K,std::vector<K>> next;
            for(auto& [k,e]:edges)if(e.count==1){next[k.first].push_back(k.second);next[k.second].push_back(k.first);}
            joints::Loop loop;if(next.empty())return loop;
            for(auto& [k,v]:next)if(v.size()!=2)return joints::Loop{};
            auto start=next.begin()->first,prev=start,cur=next[start][0];
            auto pair=std::minmax(start,cur);bool reverse=edges[{pair.first,pair.second}].from==start;
            loop.push_back({bone,points[start]});
            while(cur!=start&&loop.size()<=next.size()){
                loop.push_back({bone,points[cur]});auto& n=next[cur];auto nextKey=n[0]==prev?n[1]:n[0];prev=cur;cur=nextKey;
            }
            if(loop.size()!=next.size()||cur!=start)return joints::Loop{};
            if(reverse)std::reverse(loop.begin(),loop.end());return loop;
        };
        auto top=rim(collar,wrist-.75f),bottom=rim(hand,wrist-3.445f+ny*step);
        if(!hand.empty()&&top.size()>=8&&bottom.size()>=8){
            size_t first=hand.size();joints::join(hand,top,bottom,bone);
            for(size_t k=first;k<hand.size();++k)hand[k].joints={};
            hand.insert(hand.end(),collar.begin(),collar.end());
            mesh.erase(std::remove_if(mesh.begin(),mesh.end(),[&](const auto& t){return t.bone==bone;}),mesh.end());
            mesh.insert(mesh.end(),hand.begin(),hand.end());
        }
    }
}
inline void prepare(Mesh& mesh,bool female,bool skin){
    if(skin){joints::connect(mesh,female);stitch(mesh,33,4,20);stitch(mesh,7,4,30);continuousHands(mesh,female);}
    using Key=std::array<int,3>;
    auto key=[](int b,Vec v){
        auto q=rest(b,v);return Key{int(std::round(q.x*1000)),int(std::round(q.y*1000)),int(std::round(q.z*1000))};
    };
    std::map<Key,Vec> sums;
    for(auto& t:mesh){
        for(int i=0;i<3;++i){
            int b=t.joints[i]?t.joints[i]:t.bone;
            auto p=local(b,rest(t.bone,t.points[i]));
            t.points[i]=local(t.bone,rest(b,sculpt(b,p,female)));
        }
    }
    // Relax the deltoid transition once at import. Work in bind coordinates
    // so duplicate corners and the neighboring torso always move together.
    if(skin){
        struct Neighbors {Vec total{};float weight=0;};
        for(int pass=0;pass<3;++pass){
            std::map<Key,Neighbors> nearRing;
            for(auto& t:mesh)if(t.bone==4||t.bone==15||t.bone==21){
                for(int i=0;i<3;++i){
                    Vec p=rest(t.bone,t.points[i]);
                    if(std::abs(p.x)<2.2f||p.y<25.f||p.y>29.7f)continue;
                    auto& ring=nearRing[key(t.bone,t.points[i])];
                    for(int j=1;j<=2;++j){
                        Vec q=rest(t.bone,t.points[(i+j)%3]);
                        float w=1.f/std::max(.08f,std::sqrt(joints::distance2(p,q)));
                        ring.total=blank::add(ring.total,blank::mul(q,w));ring.weight+=w;
                    }
                }
            }
            for(auto& t:mesh)if(t.bone==4||t.bone==15||t.bone==21)for(auto& v:t.points){
                auto it=nearRing.find(key(t.bone,v));if(it==nearRing.end())continue;
                auto& ring=it->second;Vec p=rest(t.bone,v);
                float w=.47f*ease((std::abs(p.x)-2.2f)/.78f)*ease((p.y-25.f)/1.2f);
                v=local(t.bone,blank::mix(p,blank::mul(ring.total,1/ring.weight),w));
            }
        }
    }
    for(auto& t:mesh){
        auto n=lowpoly::cross(blank::sub(t.points[1],t.points[0]),blank::sub(t.points[2],t.points[0]));
        for(auto p:t.points){auto& s=sums[key(t.bone,p)];s=blank::add(s,n);}
    }
    for(auto& t:mesh)for(int i=0;i<3;++i)t.normals[i]=lowpoly::unit(sums[key(t.bone,t.points[i])]);
}
}
