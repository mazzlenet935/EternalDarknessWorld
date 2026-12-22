#include "World.h"
#include <iostream>
#include <cstdlib>
void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
    edw::World w;
    for(int i=0;i<60;i++)w.step({1,0,0,false,false},1.f/60);
    check(w.player.z>3.05f&&w.player.z<3.25f,"movement");
    float y=w.player.y;w.step({0,0,0,false,true},1.f/60);
    check(w.player.y>y&&!w.grounded,"jump");
    for(int i=0;i<120;i++)w.step({},1.f/60);
    check(w.grounded&&std::abs(w.player.y-edw::ground(w.player.x,w.player.z))<.01f,"landing");
    w.resetJump();w.player={4.2f,0,4};for(int i=0;i<90;i++)w.step({1,0,0,true,false},1.f/60);
    check(w.player.z<5.1f,"pillar collision");
    w.resetJump();w.player={0,0,0};for(int i=0;i<60;i++)w.step({1,1,0,false,false},1.f/60);
    check(std::hypot(w.player.x,w.player.z)<3.5f,"diagonal normalization");
    std::cout<<"Genesis simulation tests passed\n";
}
