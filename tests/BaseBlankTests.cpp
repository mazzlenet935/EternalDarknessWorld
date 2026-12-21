#include "BaseBlank.h"
#include <iostream>
#include <cstdlib>
#include <cstring>
using namespace edw::blank;
void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
    static_assert(boneCount==42&&cubeCount==16);
    auto idle=sampleClip(0,0);auto body=mesh(idle);
    float low=10,high=-10;for(auto& c:body)for(auto p:c){low=std::min(low,p.y);high=std::max(high,p.y);}
    check(std::abs(low)<.001f&&std::abs(high-1.8f)<.001f,"rest height and ground alignment");
    auto m=transforms(idle);
    // Children inherit arm rest rotation, rather than translating independently.
    auto left=point(m[17],bones[17].pivot);
    auto right=point(m[23],bones[23].pivot);
    check(left.x>bones[17].pivot.x&&right.x<bones[23].pivot.x,"relaxed arm spread");
    for(int id=0;id<4;++id) for(int frame=0;frame<=60;++frame){
        auto pose=sampleClip(id,frame/60.f);
        for(auto& c:mesh(pose))for(auto v:c)check(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z),"finite animated vertex");
    }
    auto walking=mesh(sampleClip(1,.25f));float movement=0;
    for(size_t i=0;i<cubeCount;++i)for(int j=0;j<8;++j)movement+=std::abs(walking[i][j].z-body[i][j].z);
    check(movement>.25f,"original walking clip animates geometry");
    edw::World w;for(int i=0;i<120;++i)w.step({1,0,0,false,false},1.f/120);
    check(w.motionBlend>.9f,"animation reacts to movement");
    for(int i=0;i<120;++i)w.step({},1.f/120);
    check(w.motionBlend<.01f,"smooth idle transition");
    std::cout<<"Base Blank geometry, hierarchy and clips passed\n";
}
