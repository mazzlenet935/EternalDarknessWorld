#include "SecondaryMotion.h"
#include <cstdlib>
#include <iostream>
using namespace edw;
using namespace edw::secondary;
void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
float dist(Vec a,Vec b){Vec d=blank::sub(a,b);return std::sqrt(lowpoly::dot(d,d));}
constexpr Vec root{0,.36f,.10f},tip{0,-.64f,.17f},front{.09f,.065f,-.123f};
Vec run(int fps){
    Rig rig;
    Frame frame{{},0,0,0,1,0,false};
    float peak=0,bounce=0;
    Vec atTurn{};
    for(int i=0;i<=fps*6;++i){
        float t=float(i)/fps;
        frame.torso.z=std::min(t,1.f)*5;
        frame.yaw=std::min(t,1.f)*2.8f;
        frame.torso.y=t<1?5*t*(1-t):0;
        rig.update(frame,t);
        check(dist(root,rig.hair(root))==0,"detached root");
        auto end=rig.hair(tip);
        check(dist(end,tip)<1.f,"unbounded hair");
        peak=std::max(peak,dist(end,tip));
        bounce=std::max(bounce,dist(front,rig.chest(front,0,true)));
        check(dist(front,rig.chest(front,0,false))==0,"unexpected male deformation");
        check(rig.chest({0,0,.1f},2,true).z==.1f,"back deformation");
        if(i==fps)atTurn=end;
    }
    check(peak>.05f&&bounce>.001f&&bounce<.04f,"missing or excessive response");
    check(dist(tip,rig.hair(tip))<.003f&&std::abs(rig.flex)<.001f,"did not settle");
    std::cout<<fps<<" fps, peak hair "<<peak<<", torso "<<bounce<<'\n';
    return atTurn;
}
int main(){
    auto a=run(30),b=run(60),c=run(144);
    check(dist(a,b)<.025f&&dist(b,c)<.025f,"frame-rate dependence");
    Rig rig;Frame f{{},3.14f,0,0,1,0,false};
    rig.update(f,0);f.yaw=-3.14f;rig.update(f,.016f);
    check(std::abs(rig.twist)<.1f,"yaw wrap");
    f.torso.y=100;rig.update(f,.03f);
    check(rig.flex==0&&dist(tip,rig.hair(tip))==0,"teleport impulse");
    f.torso.y+=.1f;rig.update(f,.05f);check(rig.flex!=0,"no vertical motion");
    f.preview=true;rig.update(f,.06f);check(rig.flex==0,"preview inherited world velocity");
    for(int body=0;body<=1;++body){
        appearance::Appearance look;look.body=body;
        blank::Pose pose{};
        auto m=appearance::transforms(pose,look);
        auto frame=capture(m,look,{0,0,0},0,0,0,false);
        check(std::isfinite(frame.torso.y)&&frame.body==size_t(body),"pose sampling");
    }
}
