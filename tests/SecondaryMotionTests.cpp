#include "SecondaryMotion.h"
#include "ViewportTools.h"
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
    float peak=0,bounce=0,hip=0;
    Vec atTurn{};
    for(int i=0;i<=fps*6;++i){
        float t=float(i)/fps;
        frame.torso.z=std::min(t,1.f)*5;
        frame.yaw=std::min(t,1.f)*2.8f;
        frame.torso.y=t<1?5*t*(1-t):0;
        frame.pelvis=frame.torso;frame.stride=t<1?.25f*std::sin(14*t):0;
        rig.update(frame,t);
        Vec rear{.1f,-.18f,.115f};
        auto shift=dist(rig.glutes(rear,33,4),gluteVolume(rear,33,4));
        hip=std::max(hip,shift);
        check(shift<.05f,"hip displacement");
        check(rig.glutes(front,33,5).z==front.z,"front affected by glute motion");
        if(i==fps*6)check(shift<.0001f,"hip did not settle");
        check(dist(root,rig.hair(root))==0,"detached root");
        auto end=rig.hair(tip);
        check(dist(end,tip)<1.f,"unbounded hair");
        peak=std::max(peak,dist(end,tip));
        bounce=std::max(bounce,dist(Rig{}.chest(front,0,true),rig.chest(front,0,true)));
        check(dist(front,rig.chest(front,0,false))==0,"unexpected male deformation");
        check(rig.chest({0,0,.1f},2,true).z==.1f,"back deformation");
        if(i==fps)atTurn=end;
    }
    check(hip>.002f,"missing hip dynamics");
    check(peak>.05f&&bounce>.001f&&bounce<.04f,"missing or excessive response");
    check(dist(tip,rig.hair(tip))<.003f&&std::abs(rig.flex)<.001f,"did not settle");
    std::cout<<fps<<" fps, peak hair "<<peak<<", torso "<<bounce<<'\n';
    return atTurn;
}
int main(){
    Rig neutral;
    auto natural=neutral.chest(front,6,true);
    check(natural.y<front.y-.025f&&natural.y<neutral.chest(front,6,true,3).y,"resting gravity");
    check(neutral.chest(front,6,true,6).y<natural.y,"lower profile");
    check(neutral.chest(front,1,true).y>natural.y,"size dependent settling");

    std::vector<Vec> scene={{0,0,1},{1,0,1},{0,1,1},{0,0,2},{1,0,2},{0,1,2}};
    std::vector<gizmo::Range> spans={{3,6,7,{}}};
    check(gizmo::pick(scene,spans,{.1f,.1f,0},{0,0,1})==gizmo::none,"picked through skin");
    check(gizmo::pick(scene,spans,{.1f,.1f,3},{0,0,-1})==7,"wrong layer");
    creator::Layer initial{true,0,1};
    gizmo::Handle axis{0,0,100,0,1,.001f};
    auto moved=gizmo::transform(initial,gizmo::Move,axis,30,50,false);
    check(std::abs(moved.y-.03f)<.0001f&&moved.x==0&&moved.scale==1,"move axis");
    check(gizmo::transform(initial,gizmo::Rotate,axis,40,0,false).ry==50,"rotation");
    check(gizmo::transform(initial,gizmo::Scale,axis,500,0,false).scale==5,"scale bounds");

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
