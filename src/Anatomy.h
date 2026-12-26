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
inline void prepare(Mesh& mesh,bool female,bool skin){
    if(skin){joints::connect(mesh,female);stitch(mesh,33,4,20);stitch(mesh,7,4,30);}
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
