#include "ParticleEmitter.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
    using namespace particles;
    Config config;config.value[Spread]=0;
    std::stringstream file;
    Config restored;
    if(!config.save(file)||!restored.load(file)||config.value!=restored.value)return 1;
    std::istringstream bad("EDW_EMITTER_1 8 999 1 1 1 1 1 1 1");
    if(restored.load(bad)||config.value!=restored.value)return 2;
    blank::Affine frame{{0,0,-2},{0,1,0},{1,0,0},{3,0,0}};
    if(!visible(frame,{0,0,0})||visible(frame,{6,0,0}))return 3;
    Emitter e;size_t budget=10;e.tick(config,frame,0,budget);e.tick(config,frame,.1f,budget);
    if(e.live.size()!=2||budget!=8)return 4;
    for(auto& p:e.live)if(p.p.x!=3||p.v.x>=0||p.v.y!=0||p.v.z!=0||p.p.y*p.p.y+.25f*p.p.z*p.p.z>.004901f)return 5;
    config.value[Spread]=85;config.value[Rate]=120;
    for(int k=2;k<=100;++k){
        budget=18;e.tick(config,frame,k*.1f,budget);
        if(e.live.size()>18||budget+e.live.size()!=18)return 6;
        for(auto& p:e.live)if(p.v.x>=0||p.age>=1.2f)return 7;
    }
    config.enabled=false;e.tick(config,frame,11,budget);
    if(!e.live.empty())return 8;
    std::cout<<"Emitter OK\n";
}
