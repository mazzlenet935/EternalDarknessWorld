#pragma once
#include "Identity.h"
#include <map>
#include <iomanip>
namespace edw::eas {
constexpr int bones=int(blank::boneCount);
struct Rig {
    std::array<int,bones> parent{};
    std::array<bool,bones> deleted{},hidden{};
    Rig(){for(int i=0;i<bones;++i)parent[i]=blank::bones[i].parent;}
    bool attach(int b,int p){
        if(b<=0||b>=bones||p< -1||p>=bones||deleted[b]||(p>=0&&deleted[p]))return false;
        for(int i=p;i>=0;i=parent[i])if(i==b)return false;
        parent[b]=p;return true;
    }
    void erase(int b){
        if(b<=0||b>=bones)return;
        for(auto& p:parent)if(p==b)p=parent[b];
        deleted[b]=true;
    }
    static blank::Affine inverse(const blank::Affine& a){
        Vec u=lowpoly::cross(a.y,a.z),v=lowpoly::cross(a.z,a.x),w=lowpoly::cross(a.x,a.y);
        float det=lowpoly::dot(u,a.x);
        if(std::abs(det)<1.e-7f)return {};
        blank::Affine r{{u.x/det,v.x/det,w.x/det},{u.y/det,v.y/det,w.y/det},{u.z/det,v.z/det,w.z/det},{}};
        r.t=blank::mul(blank::vector(r,a.t),-1);return r;
    }
    void apply(lowpoly::Matrices& m)const{
        bool edited=false;
        for(int b=0;b<bones;++b)if(deleted[b]||parent[b]!=blank::bones[b].parent){edited=true;break;}
        if(!edited)return;
        auto source=m;
        std::array<bool,bones> done{};
        auto solve=[&](auto&& self,int b)->void{
            if(done[b])return;
            int p=parent[b],old=blank::bones[b].parent;
            if(p>=0)self(self,p);
            if(deleted[b])m[b]=p<0?blank::Affine{}:m[p];
            else if(old>=0){
                auto local=blank::compose(inverse(source[old]),source[b]);
                m[b]=p<0?local:blank::compose(m[p],local);
            }
            done[b]=true;
        };
        for(int i=0;i<bones;++i)solve(solve,i);
    }
};
inline Vec& component(blank::BonePose& p,int c){return c==0?p.rotation:c==1?p.position:p.scale;}
struct Draft {
    identity::Motion motion;
    Rig rig;
    std::array<bool,bones*3> changed{};
    bool dirty=false;
    int track(int b,int c)const{
        for(int i=0;i<int(motion.tracks.size());++i){
            auto& t=motion.tracks[i];if(int(t.bone)==b&&int(t.channel)==c)return i;
        }
        return -1;
    }
    blank::Pose sample(float time)const{
        auto pose=motion.sample(time);
        // Retargeting may override authored channels. Explicit edits win.
        for(int i=0;i<bones*3;++i)if(changed[i]){
            int b=i/3,c=i%3,k=track(b,c);
            auto& out=component(pose[b],c);
            if(k<0){out=c==2?Vec{1,1,1}:Vec{};continue;}
            auto& keys=motion.tracks[k].keys;
            auto it=std::lower_bound(keys.begin(),keys.end(),time,[](auto& a,float t){return a.time<t;});
            if(it==keys.end())out=keys.back().value;
            else if(it==keys.begin())out=it->value;
            else{auto& prev=*(it-1);out=blank::mix(prev.value,it->value,(time-prev.time)/std::max(.000001f,it->time-prev.time));}
        }
        for(int b=0;b<bones;++b)if(rig.deleted[b])pose[b]={};
        return pose;
    }
    void touch(int b,int c){dirty=changed[b*3+c]=true;}
    void remove(int b,int c,int index){
        int k=track(b,c);if(k<0)return;
        auto& keys=motion.tracks[k].keys;
        if(index<0||index>=int(keys.size()))return;
        keys.erase(keys.begin()+index);if(keys.empty())motion.tracks.erase(motion.tracks.begin()+k);
        touch(b,c);
    }
    int put(int b,int c,float time,Vec value){
        int k=track(b,c);
        if(k<0){k=int(motion.tracks.size());motion.tracks.push_back({unsigned(b),unsigned(c),{}});}
        auto& keys=motion.tracks[k].keys;
        time=std::clamp(time,0.f,motion.length);
        auto it=std::lower_bound(keys.begin(),keys.end(),time,[](auto& a,float t){return a.time<t;});
        if(it!=keys.begin()&&std::abs((it-1)->time-time)<.00001f)--it;
        if(it!=keys.end()&&std::abs(it->time-time)<.00001f)it->value=value;
        else it=keys.insert(it,{time,value});
        touch(b,c);return int(it-keys.begin());
    }
    int retime(int b,int c,int index,float t){
        int k=track(b,c);if(k<0||index<0||index>=int(motion.tracks[k].keys.size()))return -1;
        auto value=motion.tracks[k].keys[index].value;
        remove(b,c,index);return put(b,c,t,value);
    }
    void write(std::ostream& f)const{
        f<<"EDW_EAS_1 "<<std::quoted(motion.name)<<' '<<std::setprecision(9)<<motion.length<<'\n';
        for(int b=0;b<bones;++b)f<<rig.parent[b]<<' '<<rig.deleted[b]<<' '<<rig.hidden[b]<<'\n';
        for(int i=0;i<bones*3;++i)if(changed[i]){
            int k=track(i/3,i%3);
            f<<i<<' '<<(k<0?0:motion.tracks[k].keys.size())<<'\n';
            if(k>=0)for(auto& key:motion.tracks[k].keys)f<<key.time<<' '<<key.value.x<<' '<<key.value.y<<' '<<key.value.z<<'\n';
        }
        f<<"-1\n";
    }
    bool read(std::istream& f){
        std::string tag,name;float length;
        if(!(f>>tag>>std::quoted(name)>>length)||tag!="EDW_EAS_1"||name!=motion.name||length!=motion.length)return false;
        for(int b=0;b<bones;++b)if(!(f>>rig.parent[b]>>rig.deleted[b]>>rig.hidden[b]))return false;
        if(rig.parent[0]!=-1||rig.deleted[0])return false;
        for(int b=0;b<bones;++b){
            int p=b;
            for(int j=0;p!=-1;++j){
                if(p<0||p>=bones||j>=bones)return false;
                p=rig.parent[p];
            }
        }
        int i,n,total=0;
        while(f>>i){
            if(i==-1){dirty=false;return true;}
            if(i<0||i>=bones*3||changed[i]||!(f>>n)||n<0||n>20000||(total+=n)>500000)return false;
            int b=i/3,c=i%3,k=track(b,c);
            // Imported clips can use keys beyond playback end for interpolation.
            float limit=length;
            if(k>=0){
                auto& keys=motion.tracks[k].keys;
                if(!keys.empty())limit=std::max(limit,keys.back().time);
                motion.tracks.erase(motion.tracks.begin()+k);
            }
            if(n)motion.tracks.push_back({unsigned(b),unsigned(c),{}});
            changed[i]=true;
            float prev=-1;
            while(n--){
                float t;Vec v;
                if(!(f>>t>>v.x>>v.y>>v.z)||!(t>=0&&t<=limit&&t>prev)||!(std::abs(v.x)<=10000&&std::abs(v.y)<=10000&&std::abs(v.z)<=10000))return false;
                motion.tracks.back().keys.push_back({t,v});prev=t;
            }
        }
        return false;
    }
};
inline std::map<int,Draft> drafts;
inline Draft* draft=nullptr;
inline float pulse(float time){return .5f+.5f*std::sin(time*4.5f);}
struct Editor {
    int left=0,right=2,tool=0,folder=-1,libraryPage=0,uv=0,part=-1;
    int channel=-1,key=-1,sound=-1,dragBone=-1,dragAsset=-1,axis=-1;
    float zoom=1,offset=0,anchor=0,keyTarget=0;
    bool moving=false;
    Vec initial{};
    std::array<Vec,bones> screen{};
    std::array<Vec,3> handles{};
    void clear(){channel=key=sound=part=-1;}
    void release(){moving=false;dragBone=dragAsset=axis=-1;}
    float at(float fraction)const{return std::clamp(offset+fraction/zoom,0.f,1.f);}
    float position(float fraction)const{return (fraction-offset)*zoom;}
    void magnify(float factor,float pivot){
        float t=at(pivot);zoom=std::clamp(zoom*factor,1.f,64.f);
        offset=std::clamp(t-pivot/zoom,0.f,1.f-1.f/zoom);
    }
};
inline Editor edit;
inline int partOf(int b){
    if(b>=15&&b<=20)return b<17?15:17;
    if(b>=21&&b<=25)return b<23?21:23;
    if(b>=36&&b<=41)return b;
    if(b>=7&&b<=13)return 10;
    return 4;
}
inline constexpr int parts[]={10,4,15,17,21,23,36,37,38,39,40,41};
inline constexpr const char* partNames[]={"CABEZA","TORSO","BRAZO IZQ","MANO IZQ","BRAZO DER","MANO DER","MUSLO IZQ","PANTORRILLA IZQ","PIE IZQ","MUSLO DER","PANTORRILLA DER","PIE DER"};
}
