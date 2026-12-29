#pragma once
#include "CharacterRig.h"
#include <string_view>

namespace edw::eal {
using JointLayer=std::array<blank::BonePose,eas::bones>;
using Frames=std::array<blank::Affine,eas::bones>;
struct RigEditor {
    bool posing=false,mirror=false,keepChildren=true;
    JointLayer rest{},pose{};
    JointLayer& current(){return posing?pose:rest;}
    static int opposite(int id){
        // Use stable source names even if the user renamed a joint.
        for(auto& j:character::skeleton)if(j.id==id){
            std::string_view n=j.name;
            if(!n.starts_with("Left")&&!n.starts_with("Right"))break;
            auto other=n.starts_with("Left")?"Right"+std::string(n.substr(4)):"Left"+std::string(n.substr(5));
            for(auto& k:character::skeleton)if(k.name==other)return k.id;
        }
        return -1;
    }
    static blank::Affine frame(const blank::BonePose& p,Vec center={}){
        return {blank::rotate({p.scale.x,0,0},p.rotation),blank::rotate({0,p.scale.y,0},p.rotation),
                blank::rotate({0,0,p.scale.z},p.rotation),blank::add(center,p.position)};
    }
    void change(const eas::Rig& rig,const std::array<Vec,eas::bones>& origin,int b,int channel,Vec value){
        auto apply=[&](int id,Vec v){
            auto& entry=current()[id];
            auto before=frame(entry,origin[id]);
            eas::component(entry,channel)=v;
            if(posing||keepChildren)return;
            auto delta=blank::compose(frame(entry,origin[id]),eas::Rig::inverse(before));
            for(int i=0;i<rig.count;++i){
                if(rig.deleted[i])continue;
                for(int p=rig.parent[i];p>=0;p=rig.parent[p])if(p==id){
                    auto& offset=rest[i].position;
                    offset=blank::sub(blank::point(delta,blank::add(origin[i],offset)),origin[i]);
                    break;
                }
            }
        };
        apply(b,value);
        int peer=mirror?opposite(b):-1;
        if(peer<0||peer>=rig.count||rig.deleted[peer])return;
        if(channel==1)value.x=-value.x;
        if(channel==0){value.y=-value.y;value.z=-value.z;}
        apply(peer,value);
    }
    // All bind frames are in the same Star-pose model coordinates. The inverse
    // cancels the edited rest frame before skinning. No vertex weights change.
    void evaluate(const eas::Rig& rig,const std::array<Vec,eas::bones>& origin,
                  lowpoly::Matrices& skin,Frames& joints)const{
        Frames delta{};
        std::array<bool,eas::bones> done{};
        auto visit=[&](auto&& self,int i)->void{
            if(done[i])return;
            done[i]=true;
            int p=rig.parent[i];
            if(p>=0)self(self,p);
            auto bind=frame(rest[i],origin[i]);
            joints[i]=bind;
            if(!posing)return;
            auto parent=p<0?blank::Affine{}:delta[p];
            auto& q=pose[i];
            if(rig.deleted[i]||(lowpoly::dot(q.position,q.position)==0&&lowpoly::dot(q.rotation,q.rotation)==0&&
                q.scale.x==1&&q.scale.y==1&&q.scale.z==1)){
                delta[i]=parent;joints[i]=blank::compose(parent,bind);
            }else{
                joints[i]=blank::compose(parent,blank::compose(bind,frame(q)));
                delta[i]=blank::compose(joints[i],eas::Rig::inverse(bind));
            }
            if(i<eas::base)skin[i]=blank::compose(delta[i],skin[i]);
        };
        for(int i=0;i<rig.count;++i)visit(visit,i);
    }
    bool write(std::ostream& f,const eas::Rig& rig,size_t body)const{
        f<<"EDW_BIND_1 "<<body<<' '<<rig.count<<'\n'<<std::setprecision(9);
        for(int b=0;b<rig.count;++b){
            f<<std::quoted(rig.aliases[b])<<' '<<rig.parent[b]<<' '<<rig.deleted[b]<<' '<<rig.hidden[b];
            for(auto v:{rest[b].position,rest[b].rotation,rest[b].scale})f<<' '<<v.x<<' '<<v.y<<' '<<v.z;
            f<<'\n';
        }
        return bool(f);
    }
    bool read(std::istream& f,eas::Rig& rig,const appearance::Appearance& look){
        std::string tag;int count;size_t body;
        if(!(f>>tag>>body>>count)||tag!="EDW_BIND_1"||body!=look.body||count>eas::bones)return false;
        eas::Draft loaded{};character::install(loaded,look,false);
        auto& r=loaded.rig;if(count<r.count)return false;
        r.count=count;JointLayer offsets{};
        for(int i=0;i<count;++i){
            if(!(f>>std::quoted(r.aliases[i])>>r.parent[i]>>r.deleted[i]>>r.hidden[i])||r.aliases[i].size()>160||
               r.parent[i]<-1||r.parent[i]>=count)return false;
            auto& q=offsets[i];
            for(auto v:{&q.position,&q.rotation,&q.scale})
                if(!(f>>v->x>>v->y>>v->z)||!(lowpoly::dot(*v,*v)<1e8f))return false;
            for(float k:{q.scale.x,q.scale.y,q.scale.z})if(k<.05f||k>5.f)return false;
        }
        if(r.deleted[0]||r.parent[0]!=-1)return false;
        for(int i=0;i<count;++i){
            int n=0;
            for(int p=i;p>=0;p=r.parent[p])if(++n>count)return false;
        }
        rig=std::move(r);rest=offsets;pose={};posing=false;return true;
    }
};
inline RigEditor rigEditor;
inline std::array<Vec,eas::bones> origins{};
inline Frames frames{};
}
