#include "ColorWheel.h"
#include "Appearance.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
    auto tint=[](float x){return colorwheel::packed(colorwheel::sample(x,0));};
    if(tint(0)!=0||tint(.5f)!=0xff0000||tint(1)!=0xffffff||tint(-.5f)!=0x00ffff)return 9;
    if(colorwheel::pick(.5f,0,0,.25f,1,.5f)!=0||
       colorwheel::pick(.75f,0,0,.25f,1,.5f)!=0xff0000||
       colorwheel::pick(0,.25f,0,.25f,1,.5f)!=-1)return 10;
    appearance::Appearance a,b;std::stringstream ss; a.body=1;a.hair=8;a.skin=5;a.morph[appearance::Height]=1.1f;
    if(!appearance::write(ss,a)||!appearance::read(ss,b)||b.body!=1||b.hair!=8||b.skin!=5||std::abs(b.morph[0]-1.1f)>.001f)return 1;
    for(size_t id:{lowpoly::age16,lowpoly::age25,lowpoly::age35}){
        auto second=a;second.body=id;std::stringstream saved;
        if(!appearance::write(saved,second)||!appearance::read(saved,b)||b.body!=id)return 11;
    }
    std::stringstream oldGlb("EDW_APPEARANCE_1 10 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1 1 1");
    if(!appearance::read(oldGlb,b)||b.body!=lowpoly::age25)return 12;
    std::stringstream malformed("EDW_APPEARANCE_1 99 0 0 0 0 0 0 0");if(appearance::read(malformed,b))return 2;
    auto p=blank::sampleClip(0,0);appearance::Appearance neutral;auto m=appearance::transforms(p,neutral);
    // A rotation without translation must leave the fitted joint fixed
    // in parent space at both ends of the customization range.
    for(size_t body=0;body<lowpoly::bodyCount;++body)for(bool high:{false,true}){
        auto look=neutral;look.body=body;
        for(size_t i=0;i<appearance::MorphCount;++i)
            look.morph[i]=high?appearance::high[i]:appearance::low[i];
        blank::Pose pose{};
        for(int id:{15,16,17,21,22,23,36,37,38,39,40,41})pose[id].rotation={65,-22,37};
        auto fitted=appearance::transforms(pose,look);
        for(int id:{15,16,17,21,22,23,36,37,38,39,40,41}){
            auto joint=appearance::jointCenter(id,look);
            auto d=blank::sub(blank::point(fitted[id],joint),blank::point(fitted[blank::bones[id].parent],joint));
            if(lowpoly::dot(d,d)>1.e-8f)return 3;
        }
    }
    auto taller=appearance::transforms(p,a);auto head=appearance::point(taller,10,{0,.40f,0},a);
    auto before=appearance::point(m,10,{0,.40f,0},neutral);if(head.y<before.y*1.08f)return 4;
    std::mt19937 rng(42);for(int i=0;i<100;++i){appearance::randomize(a,rng);if(!appearance::valid(a))return 5;}
    for(int i=0;i<10;++i){
        std::stringstream legacy;legacy<<"EDW_APPEARANCE_1 "<<i<<" 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1 1 1";
        if(!appearance::read(legacy,b)||b.body!=(i==1||(i>=5&&i<=7)))return 6;
    }
    for(float angle:{-120.f,-70.f,0.f,70.f,120.f}){
        blank::Pose pose{};for(int i:{36,37,40,16,22,4})pose[i].rotation.x=angle;
        auto matrices=appearance::transforms(pose,neutral);
        auto seam=[&](int upper,int lower,Vec rest){
            auto map=[&](int i){return appearance::surfacePoint(matrices,i,blank::mul(blank::sub(rest,blank::bones[i].pivot),1.f/16),neutral);};
            auto d=blank::sub(map(upper),map(lower));return lowpoly::dot(d,d)<1.e-8f;
        };
        if(!seam(36,37,{1.8f,10,1})||!seam(39,40,{-1.8f,10,-1})||
           !seam(33,36,{1.8f,15.6f,1})||!seam(4,33,{2,20,1})||!seam(15,16,{4,23,1}))return 7;
    }
    std::cout<<"Appearance persistence, morphs and randomization passed\n";
}
