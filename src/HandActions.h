#pragma once
#include "Adventure.h"
namespace edw::adventure {
enum class Use{Attack,Block,Tool,Food,Gear,Fire,Artifact};
inline Use useFor(int id){if(block(id))return Use::Block;if(toolFor(id))return Use::Tool;if(id==Berries||items::consumable(id))return Use::Food;if(items::get(id))return Use::Artifact;if(gear(id))return Use::Gear;if(id==Campfire)return Use::Fire;return Use::Attack;}
inline float meleeDamage(int id){return id==Sword?5.f:toolFor(id)||id==Empty?1.f:.5f;}
struct MiningStroke{
 voxel::Hit first{};bool exhausted=true;
 void begin(voxel::Hit h){first=h;exhausted=!h.hit||h.type==voxel::Bedrock||voxel::liquid(h.type);}
 void stop(){exhausted=true;}
 voxel::Hit resolve(const voxel::Terrain& t,voxel::Hit direct,float x,float y,float z,float yaw,float pitch,float range){
    if(exhausted||t.get(first.cell)!=first.type){stop();return {};}
    if(direct.hit&&direct.cell==first.cell)return direct;
    auto a=t.ruptureAssist(first.cell,x,y,z,yaw,pitch,range);if(!a)return {};
    float cp=std::cos(a->pitch);auto h=t.ray(x,y,z,std::sin(a->yaw)*cp,-std::sin(a->pitch),std::cos(a->yaw)*cp,range,false);
    return h.hit&&h.cell==first.cell?h:voxel::Hit{};
 }
 void after(const voxel::Terrain& t){if(t.get(first.cell)!=first.type)stop();}
};
enum class HandEvent{None,Place,Mine,Consume,Equip};
struct HandGesture{
 bool held=false,pressed=false,released=false,done=false;float age=0,cooldown=0;int item=Empty;
 void cancel(){held=pressed=released=done=false;age=cooldown=0;}
 void down(int id){if(held)return;cancel();item=id;held=pressed=true;}
 void up(){if(held){held=false;released=true;}}
 HandEvent tick(float dt){
    if(held)age+=dt;cooldown=std::max(0.f,cooldown-dt);auto type=useFor(item);HandEvent e=HandEvent::None;
    if((type==Use::Block||type==Use::Tool||type==Use::Fire)&&((released&&!done)||(held&&cooldown<=0))){done=true;cooldown=.16f;e=HandEvent::Mine;}
    if(held&&!done&&age>=(type==Use::Food?1.f:.7f)&&(type==Use::Food||type==Use::Gear)){done=true;e=type==Use::Food?HandEvent::Consume:HandEvent::Equip;}
    released=false;return e;
 }
};
}
