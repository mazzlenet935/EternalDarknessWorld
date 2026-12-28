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
        for(auto name:{"Default Girl sneaking","Default Boy jump","Default Girl swim"}){
            auto clip=std::find_if(bank.motions.begin(),bank.motions.end(),[&](const auto& c){return c.name==name;});
            if(clip==bank.motions.end()||clip->length<=0)return 2;
            float peak[3]={};
            for(int shape:{-1,0,1}){
                appearance::Appearance look;
                look.body=id;
                look.morph[appearance::Height]+=shape*.14f;
                look.morph[appearance::Build]-=shape*.10f;
                look.morph[appearance::Shoulders]+=shape*.17f;
                look.morph[appearance::Hips]+=shape*.15f;
                for(int frame=0;frame<8;++frame){
                    auto m=zora::fittedPose(clip->sample(frame*clip->length/8),look);
                    for(const auto& t:body){
                        Vec q[3],rest[3],posed[3];
                        for(int i=0;i<3;++i){
                            int b=t.joints[i];
                            q[i]=anatomy::rest(t.bone,t.points[i]);
                            rest[i]=appearance::deform(q[i],look);
                            posed[i]=appearance::surfacePoint(m,b,anatomy::local(b,q[i]),look);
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
