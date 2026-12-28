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
        pose[arm].rotation.z-=side*(female?1.55f:.3f);
        pose[arm+1].rotation.x-=5.f;
        pose[arm+2].rotation.y-=side*(female?51.f:43.f);
        pose[leg].rotation.z-=side*4.3f;
        pose[leg+1].rotation.z-=side*5.7f;
        pose[leg].rotation.x-=6.f;
        pose[leg+1].rotation.x+=13.f;
        pose[leg+2].rotation.x-=7.f;
        pose[leg+2].rotation.z+=side*10.f;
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
        auto grid=[&](int x,int y,int z){return Vec{-1.02f+x*step,-.565f+(y-ny)*step,(z-nz/2)*step+(female?0.f:.04f)};};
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
// Female atlas, in bind-space units. Preserve the skeleton and the loops
// used by facial attachments and clothing; rebuild the surface between them.
namespace atlas {
struct Section {float y,halfWidth,front,back;};
inline Section section(float y){
    static constexpr Section cuts[]={
        {15.6f,4.19f,2.04f,2.58f},{16.5f,4.23f,2.12f,2.55f},
        {17.75f,4.04f,2.16f,2.39f},{19,3.46f,2.02f,2.02f},
        {20,2.91f,1.92f,1.68f},{21.1f,2.40f,1.76f,1.50f},
        {22.6f,2.32f,1.58f,1.53f},{23.7f,2.55f,1.72f,1.72f},
        {24.6f,2.75f,2.02f,1.88f},{25.35f,2.93f,2.58f,1.96f},
        {26.1f,2.91f,2.65f,1.90f},{27,2.84f,2.33f,1.82f},
        {28,3.10f,1.89f,1.67f},{29,3.18f,1.58f,1.45f},
        {30,1.15f,1.16f,1.12f}};
    for(size_t i=1;i<std::size(cuts);++i)if(y<=cuts[i].y){
        auto a=cuts[i-1],b=cuts[i];float f=std::clamp((y-a.y)/(b.y-a.y),0.f,1.f);
        return {y,a.halfWidth+(b.halfWidth-a.halfWidth)*f,a.front+(b.front-a.front)*f,a.back+(b.back-a.back)*f};
    }
    return cuts[std::size(cuts)-1];
}
inline Vec profile(Vec p,int bone){
    float y=p.y,x=std::abs(p.x),s=p.x<0?-1.f:1.f;
    if(bone==10){
        // Fuller jaw with a short, nearly flat chin. Retain the face plane.
        float jaw=ease((33.7f-y)/2.45f);
        p.x*=1+.18f*jaw;
        p.y+=.20f*jaw*ease((2.1f-x)/1.8f);
        p.z+=.27f*ease(p.z/1.4f);
    }else if(bone==4||bone==33||bone==7){
        float w=ease((y-15.6f)/.94f)*ease((30-y)/1.7f);
        // Keep both sides of the arm socket welded.
        w*=1-ease((x-2.15f)/.69f)*ease((y-25.3f)/.75f);
        if(w>0){
            auto r=section(y);
            float d=p.z<0?r.front:r.back;
            float radius=std::hypot(x/r.halfWidth,p.z/d);
            float paired=band(x,1.38f,1.57f);
            float relief=p.z<0?band(y,25.8f,1.8f):band(y,16.9f,2.1f);
            if(radius>.64f){
                float k=1+.84f*w*std::clamp(1/radius-1,-.26f,.28f);
                p.x*=k;
                p.z*=k*(1+w*relief*(.105f*paired-.095f*band(x,0,1.12f)));
            }
        }
    }else if(bone==36||bone==39||bone==37||bone==40){
        float thigh=band(y,14.05f,2.45f)*ease((15.6f-y)/.8f);
        float knee=band(y,10.32f,1.18f),calf=band(y,7.85f,2.54f);
        p.x+=s*((x-2)*(.088f*thigh-.01f*knee+.04f*calf)+.065f*calf);
        p.z+=.09f*calf*ease(p.z)-.14f*knee*ease(-p.z)+.15f*thigh*p.z;
    }else if(bone==15||bone==16||bone==21||bone==22){
        float w=ease((25.95f-y)/1.1f)*ease((y-17.8f)/1.1f);
        p.x-=s*w*(x-3.85f)*.15f;
        p.z*=1-.17f*w;
    }
    if((bone==4||bone==15||bone==21)&&y>25){
        p.y+=.59f*band(y,28.8f,2.85f)*ease((x-1.5f)/1.9f)*ease((30-y)/.65f);
    }
    return p;
}
// Slice long torso and leg triangles on the pattern landmarks. Intersections
// use identical endpoint order on both sides of each edge.
inline void rebuild(Mesh& mesh){
    Mesh result;result.reserve(mesh.size()+3500);
    for(auto t:mesh){
        int bone=t.bone;
        if((bone!=4&&bone!=33&&bone!=36&&bone!=37&&bone!=39&&bone!=40)||t.joints[0]){
            result.push_back(t);continue;
        }
        std::array<Vec,8> poly{},below{},above{};
        int n=3;
        for(int i=0;i<3;++i)poly[i]=rest(bone,t.points[i]);
        auto emit=[&](const auto& points,int count){
            for(int i=2;i<count;++i){
                t.points={local(bone,points[0]),local(bone,points[i-1]),local(bone,points[i])};
                result.push_back(t);
            }
        };
        for(float h:{3.1f,4.85f,6.95f,8.45f,9.6f,10.5f,11.9f,12.75f,14.15f,15.25f,16.5f,17.75f,19.f,21.1f,22.6f,23.7f,24.6f,25.35f}){
            float lo=100,hi=-100;
            for(int j=0;j<n;++j){lo=std::min(lo,poly[j].y);hi=std::max(hi,poly[j].y);}
            if(h<=lo+.0001f||h>=hi-.0001f)continue;
            int l=0,u=0;
            for(int j=0;j<n;++j){
                auto a=poly[j],b=poly[(j+1)%n];
                if(a.y<=h)below[l++]=a;
                if(a.y>=h)above[u++]=a;
                if((a.y<h&&b.y>h)||(a.y>h&&b.y<h)){
                    if(a.y>b.y)std::swap(a,b);
                    auto q=blank::mix(a,b,(h-a.y)/(b.y-a.y));q.y=h;
                    below[l++]=above[u++]=q;
                }
            }
            emit(below,l);poly=above;n=u;
        }
        emit(poly,n);
    }
    mesh.swap(result);
}
}
inline void prepare(Mesh& mesh,bool female,bool skin){
    if(skin){joints::connect(mesh,female);stitch(mesh,33,4,20);stitch(mesh,7,4,30);continuousHands(mesh,female);}
    if(female&&skin)atlas::rebuild(mesh);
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
