#include "Appearance.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
    appearance::Appearance a,b;std::stringstream ss; a.body=1;a.hair=8;a.skin=5;a.morph[appearance::Height]=1.1f;
    if(!appearance::write(ss,a)||!appearance::read(ss,b)||b.body!=1||b.hair!=8||b.skin!=5||std::abs(b.morph[0]-1.1f)>.001f)return 1;
    std::stringstream malformed("EDW_APPEARANCE_1 99 0 0 0 0 0 0 0");if(appearance::read(malformed,b))return 2;
    auto p=blank::sampleClip(0,0);appearance::Appearance neutral;auto m=appearance::transforms(p,neutral);auto orig=blank::transforms(p);
    for(size_t bone=0;bone<blank::boneCount;++bone){
        auto x=lowpoly::point(orig,int(bone),{.03f,.08f,.02f});auto y=appearance::point(m,int(bone),{.03f,.08f,.02f},neutral);
        if(std::hypot(x.x-y.x,x.y-y.y,x.z-y.z)>.001f)return 3;
    }
    auto taller=appearance::transforms(p,a);auto head=appearance::point(taller,10,{0,.40f,0},a);
    auto before=appearance::point(m,10,{0,.40f,0},neutral);if(head.y<before.y*1.08f)return 4;
    std::mt19937 rng(42);for(int i=0;i<100;++i){appearance::randomize(a,rng);if(!appearance::valid(a))return 5;}
    std::cout<<"Appearance persistence, morphs and randomization passed\n";
}
