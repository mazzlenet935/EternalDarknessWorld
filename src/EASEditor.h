#pragma once
#include "Identity.h"
#include <map>
#include <iomanip>
namespace edw::eas {
constexpr int base=int(blank::boneCount),bones=base+64;
struct Rig {
    std::array<int,bones> parent{};
    std::array<bool,bones> deleted{},hidden{};
    std::array<Vec,bones> rest{};
    std::array<bool,bones> bound{};
    int count=base;
    std::array<std::string,bones> aliases{};
    Rig(){parent.fill(-1);for(int i=0;i<base;++i)parent[i]=blank::bones[i].parent;}
    std::string name(int b)const{return aliases[b].empty()&&b<base?blank::bones[b].name:aliases[b];}
    int create(int p){
        if(count>=bones||p<0||p>=count||deleted[p])return -1;
        int b=count++;parent[b]=p;aliases[b]="HUESO "+std::to_string(b-base+1);
        return b;
    }
    bool attach(int b,int p){
        if(b<=0||b>=count||p< -1||p>=count||deleted[b]||(p>=0&&deleted[p]))return false;
        for(int i=p;i>=0;i=parent[i])if(i==b)return false;
        parent[b]=p;return true;
    }
    void erase(int b){
        if(b<=0||b>=count)return;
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
};
inline Vec& component(blank::BonePose& p,int c){return c==0?p.rotation:c==1?p.position:p.scale;}
struct Plane {
    Vec center{0,1,-.6f},right{-1,0,0},up{0,1,0};
    float size=1.6f;
    std::array<Vec,4> corners(float ratio)const{
        auto u=blank::mul(right,.5f*size*std::min(1.f,ratio));
        auto v=blank::mul(up,.5f*size*std::min(1.f,1.f/ratio));
        auto top=blank::add(center,v),bottom=blank::sub(center,v);
        return {blank::sub(top,u),blank::add(top,u),blank::add(bottom,u),blank::sub(bottom,u)};
    }
};
struct Draft {
    std::array<uint64_t,2> hiddenAreas{};
    bool areaHidden(int id)const{return id>=20000&&id<20073&&(hiddenAreas[(id-20000)/64]&(uint64_t(1)<<((id-20000)%64)));}
    Plane plane;
    identity::Motion motion;
    Rig rig;
    std::string background;
    std::vector<identity::Track> extra;
    auto& tracks(int b){return b<base?motion.tracks:extra;}
    const auto& tracks(int b)const{return b<base?motion.tracks:extra;}
    std::array<bool,bones*3> changed{};
    bool dirty=false;
    int track(int b,int c)const{
        for(int i=0;i<int(tracks(b).size());++i){
            auto& t=tracks(b)[i];if(int(t.bone)==b&&int(t.channel)==c)return i;
        }
        return -1;
    }
    blank::BonePose value(int b,float time,blank::BonePose result={})const{
        if(rig.deleted[b])return {};
        for(int c=0;c<3;++c)if(changed[b*3+c]){
            int k=track(b,c);
            auto& out=component(result,c);
            if(k<0){out=c==2?Vec{1,1,1}:Vec{};continue;}
            auto& keys=tracks(b)[k].keys;
            auto it=std::lower_bound(keys.begin(),keys.end(),time,[](auto& a,float t){return a.time<t;});
            if(it==keys.end())out=keys.back().value;
            else if(it==keys.begin())out=it->value;
            else{auto& prev=*(it-1);out=blank::mix(prev.value,it->value,(time-prev.time)/std::max(.000001f,it->time-prev.time));}
        }
        return result;
    }
    blank::Pose sample(float time)const{
        auto pose=motion.sample(time);
        for(int b=0;b<base;++b)pose[b]=value(b,time,pose[b]);
        return pose;
    }
    blank::BonePose joint(int b,float time)const{return b<base?sample(time)[b]:value(b,time);}
    // Additional joints live in the editor and never index the fixed game pose.
    template<class Pivot>
    void apply(lowpoly::Matrices& m,float time,Pivot pivot,std::array<Vec,bones>& points)const{
        std::array<blank::Affine,bones> world{};
        std::array<Vec,bones> rest{};
        std::array<bool,bones> done{};
        auto solve=[&](auto&& self,int b)->void{
            if(done[b])return;
            int p=rig.parent[b];
            if(p>=0)self(self,p);
            auto parent=p<0?blank::Affine{}:world[p];
            rest[b]=b<base?pivot(b):rig.bound[b]?rig.rest[b]:blank::add(p<0?Vec{}:rest[p],Vec{2,-2,0});
            if(rig.deleted[b])world[b]=parent;
            else if(b<base){
                int old=blank::bones[b].parent;
                if(old<0)world[b]=m[b];
                else world[b]=blank::compose(parent,blank::compose(Rig::inverse(m[old]),m[b]));
            }else{
                auto q=value(b,time);auto r=q.rotation;
                blank::Affine local{blank::rotate({q.scale.x,0,0},r),blank::rotate({0,q.scale.y,0},r),blank::rotate({0,0,q.scale.z},r),{}};
                local.t=blank::sub(blank::add(rest[b],q.position),blank::vector(local,rest[b]));
                world[b]=blank::compose(parent,local);
                points[b]=blank::point(world[b],rest[b]);
            }
            done[b]=true;
        };
        bool edited=rig.count>base;
        for(int i=0;i<base;++i)if(rig.deleted[i]||rig.parent[i]!=blank::bones[i].parent)edited=true;
        if(!edited)return;
        for(int i=0;i<rig.count;++i)solve(solve,i);
        std::copy_n(world.begin(),base,m.begin());
    }
    void touch(int b,int c){dirty=changed[b*3+c]=true;}
    void remove(int b,int c,int index){
        int k=track(b,c);if(k<0)return;
        auto& keys=tracks(b)[k].keys;
        if(index<0||index>=int(keys.size()))return;
        keys.erase(keys.begin()+index);if(keys.empty())tracks(b).erase(tracks(b).begin()+k);
        touch(b,c);
    }
    int put(int b,int c,float time,Vec value){
        int k=track(b,c);
        if(k<0){k=int(tracks(b).size());tracks(b).push_back({unsigned(b),unsigned(c),{}});}
        auto& keys=tracks(b)[k].keys;
        time=std::clamp(time,0.f,motion.length);
        auto it=std::lower_bound(keys.begin(),keys.end(),time,[](auto& a,float t){return a.time<t;});
        if(it!=keys.begin()&&std::abs((it-1)->time-time)<.00001f)--it;
        if(it!=keys.end()&&std::abs(it->time-time)<.00001f)it->value=value;
        else it=keys.insert(it,{time,value});
        touch(b,c);return int(it-keys.begin());
    }
    int retime(int b,int c,int index,float t){
        int k=track(b,c);if(k<0||index<0||index>=int(tracks(b)[k].keys.size()))return -1;
        auto value=tracks(b)[k].keys[index].value;
        remove(b,c,index);return put(b,c,t,value);
    }
    void write(std::ostream& f)const{
        f<<"EDW_EAS_5 "<<std::quoted(motion.name)<<' '<<std::setprecision(9)<<motion.length<<' '<<int(motion.kind)<<'\n';
        f<<std::quoted(background)<<'\n';
        for(Vec v:{plane.center,plane.right,plane.up})f<<v.x<<' '<<v.y<<' '<<v.z<<' ';
        f<<plane.size<<'\n';
        f<<rig.count<<'\n';
        for(int b=0;b<rig.count;++b)f<<std::quoted(rig.aliases[b])<<' '<<rig.parent[b]<<' '<<rig.deleted[b]<<' '<<rig.hidden[b]<<'\n';
        for(int i=0;i<bones*3;++i)if(changed[i]){
            int b=i/3,k=track(b,i%3);
            f<<i<<' '<<(k<0?0:tracks(b)[k].keys.size())<<'\n';
            if(k>=0)for(auto& key:tracks(b)[k].keys)f<<key.time<<' '<<key.value.x<<' '<<key.value.y<<' '<<key.value.z<<'\n';
        }
        f<<"-1\n";
    }
    bool read(std::istream& f){
        std::string tag,name;float length;
        if(!(f>>tag>>std::quoted(name)>>length)||(tag!="EDW_EAS_5"&&tag!="EDW_EAS_4"&&tag!="EDW_EAS_3"&&tag!="EDW_EAS_2"&&tag!="EDW_EAS_1")||name!=motion.name||length!=motion.length)return false;
        if(tag=="EDW_EAS_5"){
            int k;if(!(f>>k)||k<0||k>=int(identity::MotionKind::Count))return false;
            motion.kind=identity::MotionKind(k);tag="EDW_EAS_4";
        }
        bool modern=tag!="EDW_EAS_1";
        if((tag=="EDW_EAS_4"||tag=="EDW_EAS_3")&&(!(f>>std::quoted(background))||background.size()>32768))return false;
        if(tag=="EDW_EAS_4"){
            for(auto v:{&plane.center,&plane.right,&plane.up})
                if(!(f>>v->x>>v->y>>v->z)||!(lowpoly::dot(*v,*v)<1e9f))return false;
            if(!(f>>plane.size)||!(plane.size>=.05f&&plane.size<=32))return false;
        }
        if(modern&&(!(f>>rig.count)||rig.count<base||rig.count>bones))return false;
        for(int b=0;b<rig.count;++b){
            if(modern&&(!(f>>std::quoted(rig.aliases[b]))||rig.aliases[b].size()>160))return false;
            if(!(f>>rig.parent[b]>>rig.deleted[b]>>rig.hidden[b]))return false;
        }
        if(rig.parent[0]!=-1||rig.deleted[0])return false;
        for(int b=0;b<rig.count;++b){
            int p=b;
            for(int j=0;p!=-1;++j){
                if(p<0||p>=rig.count||j>=rig.count)return false;
                p=rig.parent[p];
            }
        }
        int i,n,total=0;
        while(f>>i){
            if(i==-1){dirty=false;return true;}
            if(i<0||i>=rig.count*3||changed[i]||!(f>>n)||n<0||n>20000||(total+=n)>500000)return false;
            int b=i/3,c=i%3,k=track(b,c);
            // Imported clips can use keys beyond playback end for interpolation.
            float limit=length;
            if(k>=0){
                auto& keys=tracks(b)[k].keys;
                if(!keys.empty())limit=std::max(limit,keys.back().time);
                tracks(b).erase(tracks(b).begin()+k);
            }
            if(n)tracks(b).push_back({unsigned(b),unsigned(c),{}});
            changed[i]=true;
            float prev=-1;
            while(n--){
                float t;Vec v;
                if(!(f>>t>>v.x>>v.y>>v.z)||!(t>=0&&t<=limit&&t>prev)||!(std::abs(v.x)<=10000&&std::abs(v.y)<=10000&&std::abs(v.z)<=10000))return false;
                tracks(b).back().keys.push_back({t,v});prev=t;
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
    bool dragSound=false,moving=false,axisChanged=false,wire=false;
    int mesh=0,hoverPart=-1,hoverBone=-1;
    Vec initial{};
    std::array<Vec,bones> screen{};
    std::array<Vec,3> handles{};
    void clear(){dragSound=false;channel=key=sound=part=-1;}
    void release(){dragSound=moving=axisChanged=false;dragBone=dragAsset=axis=-1;}
    float at(float fraction)const{return std::clamp(offset+fraction/zoom,0.f,1.f);}
    float position(float fraction)const{return (fraction-offset)*zoom;}
    void magnify(float factor,float pivot){
        float t=at(pivot);zoom=std::clamp(zoom*factor,1.f,64.f);
        offset=std::clamp(t-pivot/zoom,0.f,1.f-1.f/zoom);
    }
};
inline Editor edit;
inline float rayFace(Vec origin,Vec dir,Vec a,Vec b,Vec c){
    auto u=blank::sub(b,a),w=blank::sub(c,a),p=lowpoly::cross(dir,w);
    float det=lowpoly::dot(u,p);
    if(std::abs(det)<1e-10f)return -1;
    auto offset=blank::sub(origin,a);
    float s=lowpoly::dot(offset,p)/det;
    if(s<0||s>1)return -1;
    auto q=lowpoly::cross(offset,u);
    float t=lowpoly::dot(dir,q)/det;
    return t>=0&&s+t<=1?lowpoly::dot(w,q)/det:-1;
}
inline int partOf(int b){
    if(lowpoly::panelIndex(b)>=0)return b;
    if(b>=18&&b<=20)return 17;
    if(b>=24&&b<=25)return 23;
    if(b>=8&&b<=13)return 10;
    return 4;
}
// Animation tracks only accept the legacy rig keys, never anatomical masks.
inline constexpr auto parts=[]{
    std::array<int,20> result{};
    for(size_t i=0;i<result.size();++i)result[i]=lowpoly::panelBones[i];
    return result;
}();
inline constexpr auto& partNames=lowpoly::panelNames;
}
