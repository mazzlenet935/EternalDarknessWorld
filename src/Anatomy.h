#pragma once
#include "LowPolyMesh.h"
#include "SkinJoints.h"
namespace edw::anatomy {
using lowpoly::Mesh;
using lowpoly::Triangle;
// Neutral inspection pose only. Leave authored clips and game locomotion untouched.
inline void relax(blank::Pose& pose,bool female=false){
    for(int side:{1,-1}){
        int arm=side==1?15:21,leg=side==1?36:39;
        pose[arm].rotation.z-=side*(female?1.85f:.3f);
        pose[arm+1].rotation.x-=5.f;
        pose[arm+2].rotation.y-=side*(female?51.f:43.f);
        pose[leg].rotation.z-=side*4.3f;
        pose[leg+1].rotation.z-=side*(female?3.9f:5.7f);
        pose[leg].rotation.x-=6.f;
        pose[leg+1].rotation.x+=13.f;
        pose[leg+2].rotation.x-=7.f;
        pose[leg+2].rotation.z+=side*(female?8.2f:10.f);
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
        // Continuous profile across the hip, knee and ankle joint rings.
        float thigh=band(y,13.15f,3.55f)*ease(x/.52f);
        float calf=band(y,7.65f,3.55f),knee=band(y,10.f,1.7f);
        float ankle=band(y,3.85f,2.45f),center=female?1.95f:1.9f;
        p.x+=side*((x-center)*((female?.17f:.16f)*thigh+.225f*calf+.06f*knee+.33f*ankle)
                    +.04f*calf-(female?.10f:.03f)*ankle);
        p.z+=.20f*calf*back-.16f*thigh*front-.14f*knee*front+.04f*knee*back;
        p.z+=.05f*calf-.055f*knee+.30f*ankle+.09f*ankle*z;
        if(y<2.1f){
            // Extend the metatarsals without stretching individual toes.
            float sole=ease((2.1f-y)/1.35f);
            p.z-=1.48f*ease(-z/1.95f)*(.53f+.47f*sole);
            p.x+=side*(x-center)*.16f*ease(-z/1.95f);
            // Round the back wall of the heel into the Achilles and sole.
            float rear=ease((z-.12f)/.83f),lateral=(x-center)/.78f;
            float pad=band(y,.61f,.88f);
            p.z+=rear*(.10f+.34f*pad-.27f*lateral*lateral)*ease((2.1f-y)/.94f);
            p.z+=band(z,.55f,.38f)*band(y,1.23f,.74f)*(.56f-.24f*lateral*lateral);
            p.x+=side*(x-center)*rear*(.16f*pad+.06f);
            p.y+=rear*.078f*ease((.28f-y)/.27f);
        }
    }
    if((b>=15&&b<=17)||(b>=21&&b<=23)){
        float deltoid=band(y,27.55f,2.15f),arm=band(y,25.2f,2.25f);
        float forearm=band(y,21.25f,2.1f),hand=band(y,16.1f,1.7f);
        float bulk=female?.83f:1.12f;
        float radius=bulk*(.18f*deltoid+.09f*arm+.11f*forearm+.07f*hand);
        p.x+=side*((x-(female?3.85f:4.05f))*radius+.14f*deltoid+.115f*forearm);
        p.z+=z*radius+.12f*band(y,23,1.3f)-.12f*front*arm;
        p.y+=.26f*band(y,28.65f,1.55f);
        // A slight inward curl keeps the fingers distinct in the front silhouette.
        if(b==17||b==23){
            float grip=ease((17.65f-y)/2.8f);
            p.x-=side*grip*(.26f+.12f*z);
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
        float side=bone==17?1.f:-1.f,cx=female?.10f:.30f,width=female?.79f:.94f;
        auto sdf=[&](Vec p){
            auto ell=[&](Vec c,Vec r){Vec q=blank::sub(p,c);q={q.x/r.x,q.y/r.y,q.z/r.z};return (std::sqrt(lowpoly::dot(q,q))-1.f)*std::min({r.x,r.y,r.z});};
            auto capsule=[&](Vec a,Vec b,float rx,float rz){
                Vec q={p.x/rx,p.y/rx,p.z/rz};a={a.x/rx,a.y/rx,a.z/rz};b={b.x/rx,b.y/rx,b.z/rz};
                Vec d=blank::sub(b,a);q=blank::sub(q,a);q=blank::sub(q,blank::mul(d,std::clamp(lowpoly::dot(q,d)/std::max(.0001f,lowpoly::dot(d,d)),0.f,1.f)));
                return (std::sqrt(lowpoly::dot(q,q))-1.f)*std::min(rx,rz);
            };
            auto merge=[](float a,float b,float k){float h=std::max(k-std::abs(a-b),0.f)/k;return std::min(a,b)-h*h*k*.25f;};
            if(female){
                // Four distinct tapered digits, two knuckles and a separate
                // opposable thumb. Gaps lie on sampling planes.
                float d=ell({cx,-1.19f,0},{.44f,.90f,.96f});
                d=merge(d,ell({cx,-.42f,0},{.49f,.74f,.65f}),.25f);
                constexpr float tips[]={3.05f,3.26f,3.12f,2.82f};
                for(int j=0;j<4;++j){
                    float z=(j-1.5f)*.48f,r=j==3?.146f:.168f;
                    Vec root{cx,-1.37f,z*.89f},mid{cx-.03f,-2.14f,z};
                    Vec joint{cx-.12f,-2.14f-(tips[j]-2.14f)*.53f,z};
                    Vec end{cx-.36f,-tips[j]+.14f,z};
                    float f=capsule(root,mid,.198f,r+.014f);
                    f=merge(f,capsule(mid,joint,.18f,r),.036f);
                    f=merge(f,capsule(joint,end,.152f,r*.9f),.032f);
                    d=merge(d,f,.076f);
                }
                float thumb=capsule({cx-.04f,-1.03f,-.58f},{cx-.33f,-1.42f,-1.19f},.245f,.216f);
                thumb=merge(thumb,capsule({cx-.33f,-1.42f,-1.19f},{cx-.60f,-1.98f,-1.23f},.181f,.17f),.054f);
                return merge(d,thumb,.14f);
            }
            float d=ell({cx,-1.17f,0},{female?.47f:.56f,1.02f,width});
            d=merge(d,ell({cx,-.43f,0},{female?.49f:.59f,.76f,width*.77f}),.29f);
            constexpr float lengths[]={2.91f,3.13f,3.05f,2.83f};
            for(int i=0;i<4;++i){float z=(i-1.5f)*width*.445f,rz=width*.20f;
                float f=capsule({cx,-1.76f,z},{cx-.095f,-lengths[i]+.20f,z},.235f,rz);
                d=merge(d,f,.105f);
            }
            float thumb=capsule({cx-.04f,-.97f,-width*.61f},{cx-.14f,-1.48f,-width*1.19f},.235f,width*.28f);
            thumb=merge(thumb,ell({cx-.19f,-1.73f,-width*1.23f},{.20f,.29f,width*.235f}),.12f);
            return merge(d,thumb,.24f);
        };
        const float step=female?.12f:.16f;const int nx=female?19:15,ny=female?25:18,nz=female?28:26;
        // Align samples with digit gaps and avoid ambiguous diagonal crossings.
        auto grid=[&](int x,int y,int z){return Vec{-(female?1.04f:1.08f)+x*step,-.565f+(y-ny)*step,(z-nz/2)*step+(female?0.f:.04f)};};
        std::vector<float> values((nx+1)*(ny+1)*(nz+1));
        auto index=[&](int x,int y,int z){return (x*(ny+1)+y)*(nz+1)+z;};
        for(int x=0;x<=nx;++x)for(int y=0;y<=ny;++y)for(int z=0;z<=nz;++z)values[index(x,y,z)]=sdf(grid(x,y,z));
        Mesh hand;
        auto emit=[&](Vec a,Vec b,Vec c){
            Vec n=lowpoly::cross(blank::sub(b,a),blank::sub(c,a));if(lowpoly::dot(n,n)<1.e-16f)return;
            if(side<0)std::swap(b,c);
            lowpoly::Triangle t{};t.bone=bone;
            auto conv=[&](Vec v){v.x*=side;return blank::mul(v,1.f/16);};
            t.points={conv(a),conv(b),conv(c)};hand.push_back(t);
        };
        // Surface nets. Each crossing contributes to four neighboring cells.
        // The final row has only horizontal crossings, so its wrist stays planar.
        struct Cell {Vec sum{};int count=0;};
        std::vector<Cell> cells(values.size());
        std::vector<std::array<int,4>> faces;
        auto edge=[&](int x,int y,int z,int dx,int dy,int dz,int u,int v){
            int i=index(x,y,z),j=index(x+dx,y+dy,z+dz);
            float a=values[i],b=values[j];
            if((a<0)==(b<0))return;
            Vec hit=blank::mix(grid(x,y,z),grid(x+dx,y+dy,z+dz),a/(a-b));
            std::array<int,4> face{i,i-u,i-u-v,i-v};
            if(a>=0)std::swap(face[1],face[3]);
            for(int k:face){
                auto& c=cells[k];c.sum=blank::add(c.sum,hit);++c.count;
            }
            faces.push_back(face);
        };
        int sx=index(1,0,0),sy=index(0,1,0);
        for(int x=1;x<nx;++x)for(int y=1;y<=ny;++y)for(int z=1;z<nz;++z){
            edge(x,y,z,1,0,0,sy,1);
            if(y<ny)edge(x,y,z,0,1,0,1,sx);
            edge(x,y,z,0,0,1,sx,sy);
        }
        for(auto& c:cells)if(c.count)c.sum=blank::mul(c.sum,1.f/c.count);
        for(auto f:faces){
            Vec a=cells[f[0]].sum,b=cells[f[1]].sum,c=cells[f[2]].sum,d=cells[f[3]].sum;
            emit(a,b,c);emit(a,c,d);
        }
        // Use only the wrist boundary. The source collar has a projecting
        // thumb root that would duplicate the one in the generated palm.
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
        auto top=rim(collar,wrist-.20f),bottom=rim(hand,wrist-.565f);
        if(!hand.empty()&&top.size()>=8&&bottom.size()>=8){
            std::reverse(top.begin(),top.end());
            size_t first=hand.size();joints::join(hand,top,bottom,bone);
            for(size_t k=first;k<hand.size();++k)hand[k].joints={};
            mesh.erase(std::remove_if(mesh.begin(),mesh.end(),[&](const auto& t){return t.bone==bone;}),mesh.end());
            mesh.insert(mesh.end(),hand.begin(),hand.end());
        }
    }
}
// Front and side silhouettes in rig units (about 10 atlas pixels per unit).
// Apply the same continuous offsets to fitted pieces and skin, once at import.
namespace atlas {
inline Vec profile(Vec p,int bone){
    float y=p.y,x=std::abs(p.x),s=p.x<0?-1.f:1.f;
    if(bone==10){
        // Fuller jaw with a short, nearly flat chin. Retain the face plane.
        float jaw=ease((33.7f-y)/2.45f);
        p.x*=1+.18f*jaw;
        p.y+=.20f*jaw*ease((2.1f-x)/1.8f);
        p.z+=.27f*ease(p.z/1.4f);
    }else if(bone==4||bone==33||bone==7||bone==15||bone==21){
        float shoulder=ease((x-1.1f)/2.1f)*band(y,28.55f,2.55f);
        p.y+=.68f*shoulder;
        p.x-=s*.17f*band(y,26.6f,3.25f)*ease(x/2.8f);
        if(bone==4||bone==33){
            p.x*=1+.134f*band(y,19.f,3.38f)-.042f*band(y,23.f,2.6f);
            p.z+=.21f*band(y,18.7f,3.1f)+.09f*band(y,23.7f,3.1f);
        }
    }else if(bone==36||bone==39||bone==37||bone==40){
        float thigh=band(y,14.f,4.f)*ease((15.6f-y)/1.25f);
        float calf=band(y,8.35f,3.25f);
        p.x+=s*((x-2)*(.15f*thigh+.15f*calf)+.06f*calf);
        p.z+=.12f*thigh*p.z+.16f*calf*ease(p.z);
    }
    if(bone==33||bone==36||bone==39){
        float hip=band(y,16.35f,3.05f);
        p.x+=s*.21f*hip*ease((x-2.f)/2.f);
        p.z+=hip*(.14f*p.z+.09f);
    }
    return p;
}
}
inline void prepare(Mesh& mesh,bool female,bool skin){
    // Age variants already carry per-corner rig assignments from the importer.
    if(female&&skin&&!mesh.empty()&&mesh.front().joints[0])return;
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
            auto q=rest(b,sculpt(b,p,female));
            t.points[i]=local(t.bone,female?atlas::profile(q,b):q);
        }
    }
    // Relax the deltoid and pelvis transitions at import. Work in bind coordinates
    // so duplicate corners and the neighboring torso always move together.
    if(skin){
        struct Neighbors {Vec total{};float weight=0;};
        auto region=[&](int b){return b==4||b==15||b==21||(female&&(b==33||b==36||b==39));};
        for(int pass=0;pass<3;++pass){
            std::map<Key,Neighbors> nearRing;
            for(auto& t:mesh)if(region(t.bone)){
                for(int i=0;i<3;++i){
                    Vec p=rest(t.bone,t.points[i]);
                    if(t.bone>=33){if(p.y<13.f||p.y>19.f)continue;}
                    else if(std::abs(p.x)<2.2f||p.y<25.f||p.y>29.7f)continue;
                    auto& ring=nearRing[key(t.bone,t.points[i])];
                    for(int j=1;j<=2;++j){
                        Vec q=rest(t.bone,t.points[(i+j)%3]);
                        float w=1.f/std::max(.08f,std::sqrt(joints::distance2(p,q)));
                        ring.total=blank::add(ring.total,blank::mul(q,w));ring.weight+=w;
                    }
                }
            }
            for(auto& t:mesh)if(region(t.bone))for(auto& v:t.points){
                auto it=nearRing.find(key(t.bone,v));if(it==nearRing.end())continue;
                auto& ring=it->second;Vec p=rest(t.bone,v);
                float w=.47f*ease((std::abs(p.x)-2.2f)/.78f)*ease((p.y-25.f)/1.2f);
                Vec target=blank::mul(ring.total,1/ring.weight);
                if(t.bone>=33){
                    // Keep each hip ring on its original joint plane.
                    target.y=p.y;
                    w=.56f*band(p.y,15.9f,2.9f);
                    target.x=p.x+(target.x-p.x)*ease(std::abs(p.x)/1.3f);
                }
                v=local(t.bone,blank::mix(p,target,w));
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
