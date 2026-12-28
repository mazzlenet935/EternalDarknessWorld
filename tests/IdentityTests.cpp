#include "Identity.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
 if(argc!=2)return 1;identity::Catalog c(argv[1]);
 if(c.faces[0].size()!=12||c.faces[3].size()!=54||c.faces[4].size()!=107||c.parts[0].empty()||c.motions.empty()||c.voices.size()!=9)return 2;
 if(!c.extendedStart||c.motions[c.extendedStart-1].name!="Running Slide"||c.localStart!=c.extendedStart+512)return 6;
 for(size_t i=c.extendedStart;i<c.motions.size();++i){
    auto& motion=c.motions[i];
    for(int frame=0;frame<12;++frame){
        auto pose=motion.sample(motion.length*frame/12.f);
        for(size_t body=0;body<lowpoly::bodyCount;++body){
            appearance::Appearance app;app.body=body;
            auto m=appearance::transforms(pose,app);
            for(auto& a:m)if(!std::isfinite(a.t.x+a.t.y+a.t.z))return 7;
            for(int bone:{15,16,21,22,36,37,39,40}){
                auto pivot=appearance::jointCenter(bone,app);
                auto diff=blank::sub(blank::point(m[bone],pivot),blank::point(m[blank::bones[bone].parent],pivot));
                if(lowpoly::dot(diff,diff)>.0001f)return 8;
            }
        }
    }
 }
 std::cout<<c.motions.size()<<" motions including "<<c.motions.size()-c.extendedStart<<" extended clips validated\n";
 identity::Selection s,t;s.face[3]=54;s.voice=9;s.motion=c.motions.size();s.nose=1.2f;
 std::stringstream f;identity::write(f,s);if(!identity::read(f,t,c)||s!=t)return 3;
 for(auto& m:c.motions){auto p=m.sample(.5f);for(auto& b:p)if(!std::isfinite(b.rotation.x))return 4;}
 for(auto& v:c.voices)for(auto& wav:v.sounds)if(wav.size()<44||std::string(wav.begin(),wav.begin()+4)!="RIFF")return 5;
 std::cout<<"Native identity banks, persistence, motion and audio validated\n";
}
