#include "CorrectiveRig.h"
#include "Identity.h"
#include "ZoraRig.h"
#include <iostream>
using namespace edw;

// Track stretch relative to the customized rest mesh. Skip very short
// edges where the source asset's quantization dominates the measurement.
int main(int argc,char** argv){
    if(argc!=2)return 1;
    const std::filesystem::path assets(argv[1]);
    identity::Catalog bank(assets/"identity");
    for(size_t id=0;id<lowpoly::bodyCount;++id){
        auto body=lowpoly::load(assets/"lowpoly"/(std::string(lowpoly::bodyFiles[id])+".bin"));
        // Anatomical drivers follow the final local pose, independently
        // on each side, without responding to whole-body rotations.
        appearance::Appearance a;a.body=id;
        blank::Pose pose{};
        pose[15].rotation.z=-95;pose[16].rotation.x=-116;
        corrective::Rig rig;
        rig.solve(zora::fittedPose(pose,a),a,5);
        if(rig.sides[0].flex<.8f||rig.sides[0].lift<.6f||rig.sides[1].flex>.001f||rig.sides[1].lift>.001f)return 5;
        auto& s=rig.rest;
        Vec arm=anatomy::local(15,{s.elbow.x,s.elbow.y+.47f*(s.shoulder.y-s.elbow.y),s.elbow.z-.55f});
        Vec back=anatomy::local(4,{s.shoulder.x*.51f,s.shoulder.y-1.24f,1.35f});
        if(rig.apply(15,arm).z>=arm.z-.004f||rig.apply(4,back).y<=back.y+.006f)return 6;
        auto before=rig.apply(4,back);
        pose[0].rotation={62,35,-18};
        rig.solve(zora::fittedPose(pose,a),a,5);
        auto delta=blank::sub(before,rig.apply(4,back));
        if(lowpoly::dot(delta,delta)>1.e-9f)return 7;
        // Unilateral elevation must carry the wrist without dragging the
        // opposite shoulder. A mid-shaft vertex stays on the humerus.
        {
            blank::Pose raised{};
            raised[15].rotation.z=-148;
            raised[16].rotation.x=-100;
            raised[37].rotation.x=116;
            raised[38].rotation.x=47;
            auto raw=appearance::transforms(raised,a);
            auto fitted=zora::fittedPose(raised,a);
            if(fitted[15].t.y-raw[15].t.y<.6f||std::abs(fitted[21].t.y-raw[21].t.y)>.0001f)return 12;
            auto offset=blank::sub(fitted[15].t,raw[15].t);
            auto error=blank::sub(blank::sub(fitted[17].t,raw[17].t),offset);
            if(lowpoly::dot(error,error)>1.e-8f)return 13;
            auto locked=[&](int b,Vec q){
                auto v=anatomy::local(b,q);
                auto e=blank::sub(appearance::surfacePoint(fitted,b,v,a),appearance::point(fitted,b,v,a));
                return lowpoly::dot(e,e)<1.e-9f;
            };
            if(!locked(15,blank::mix(s.shoulder,s.elbow,.58f)))return 14;
            if(!locked(37,{s.ankle.x,s.ankle.y+1.3f,s.ankle.z}))return 15;
            if(!locked(38,{s.ankle.x,s.ankle.y-.5f,s.ankle.z-2.f}))return 16;
            if(!locked(36,{s.knee.x,s.knee.y+2.5f,s.knee.z+1.2f}))return 17;
        }

        for(auto name:{"Studio2 boat","base_blank boat","Studio2 sit","Studio2 ride","Studio2 ride_pig",
                       "Default Boy sneak","Default Boy sneaking","Studio2 sneak","default_girl sneak","Default Girl sneaking"}){
            auto clip=std::find_if(bank.motions.begin(),bank.motions.end(),[&](const auto& c){return c.name==name;});
            if(clip==bank.motions.end())return 8;
            float minZ=1000,maxZ=-1000;
            for(int frame=0;frame<32;++frame){
                auto p=clip->sample(frame*clip->length/32);
                auto m=zora::fittedPose(p,a);
                auto joint=[&](int i){return blank::point(m[i],appearance::jointCenter(i,a));};
                if(joint(37).x-joint(40).x<1.8f||joint(38).x-joint(41).x<1.8f)return 9;
                if(clip->name.find("sneak")!=std::string::npos){
                    if(m[38].y.y<.98f||m[41].y.y<.98f)return 10;
                    minZ=std::min(minZ,joint(38).z);maxZ=std::max(maxZ,joint(38).z);
                }
            }
            if(clip->name.find("sneak")!=std::string::npos){
                bool moving=clip->name!="Default Boy sneak";
                if(moving?(maxZ-minZ<5.f):(maxZ-minZ>.01f))return 11;
            }
        }
        for(auto name:{"Default Girl sneaking","Default Boy jump","Default Girl swim","Joint sweep"}){
            auto clip=std::find_if(bank.motions.begin(),bank.motions.end(),[&](const auto& c){return c.name==name;});
            bool sweep=std::string_view(name)=="Joint sweep";
            if(!sweep&&(clip==bank.motions.end()||clip->length<=0))return 2;
            float peak[3]={};
            for(int shape:{-1,0,1}){
                appearance::Appearance look;
                look.body=id;
                look.morph[appearance::Height]+=shape*.14f;
                look.morph[appearance::Build]-=shape*.10f;
                look.morph[appearance::Shoulders]+=shape*.17f;
                look.morph[appearance::Hips]+=shape*.15f;
                for(int frame=0;frame<8;++frame){
                    blank::Pose sample{};
                    if(sweep){
                        // Overhead reach in two planes with deep knee flexion.
                        sample[15].rotation.z=-24.f*frame;
                        sample[21].rotation.x=-24.f*frame;
                        sample[16].rotation.x=-90;
                        sample[36].rotation.x=-100;
                        sample[37].rotation.x=18.f*frame;
                        sample[38].rotation.x=45;
                    }else sample=clip->sample(frame*clip->length/8);
                    auto m=zora::fittedPose(sample,look);
                    corrective::Rig helpers;helpers.solve(m,look,5);
                    for(const auto& t:body){
                        Vec q[3],rest[3],posed[3];
                        for(int i=0;i<3;++i){
                            int b=t.joints[i];
                            q[i]=anatomy::rest(t.bone,t.points[i]);
                            rest[i]=appearance::deform(q[i],look);
                            posed[i]=appearance::surfacePoint(m,b,helpers.apply(b,anatomy::local(b,q[i])),look);
                        }
                        for(int i=0;i<3;++i){
                            int j=(i+1)%3;
                            float y=q[i].y,x=std::abs(q[i].x);
                            int region=y>25&&y<31&&x>2?0:y>14&&y<24&&x<3.3?1:y>7&&y<14?2:-1;
                            if(region<0)continue;
                            auto u=blank::sub(rest[i],rest[j]),w=blank::sub(posed[i],posed[j]);
                            float l=lowpoly::dot(u,u);
                            if(l<.01f)continue;
                            float ratio=std::sqrt(lowpoly::dot(w,w)/l)/blank::modelScale;
                            if(!std::isfinite(ratio))return 3;
                            peak[region]=std::max(peak[region],ratio);
                        }
                    }
                }
            }
            std::cout<<id<<" "<<name<<" shoulder "<<peak[0]<<" hip "<<peak[1]<<" knee "<<peak[2]<<std::endl;
            if(peak[0]<=0||peak[1]<=0||peak[2]<=0||peak[0]>3.6f||peak[1]>2.9f||peak[2]>1.85f)return 4;
        }
    }
}
