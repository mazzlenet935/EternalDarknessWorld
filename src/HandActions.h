#pragma once
#include "Adventure.h"
namespace edw::adventure {
enum class Use{Attack,Block,Tool,Food,Gear,Fire};
inline Use useFor(int id){if(block(id))return Use::Block;if(toolFor(id))return Use::Tool;if(id==Berries)return Use::Food;if(gear(id))return Use::Gear;if(id==Campfire)return Use::Fire;return Use::Attack;}
enum class HandEvent{None,Place,Mine,Consume,Equip};
struct HandGesture{
 bool held=false,pressed=false,released=false,done=false;float age=0,cooldown=0;int item=Empty;
 void cancel(){held=pressed=released=done=false;age=cooldown=0;}
 void down(int id){if(held)return;cancel();item=id;held=pressed=true;}
 void up(){if(held){held=false;released=true;}}
 HandEvent tick(float dt){
    if(held)age+=dt;cooldown=std::max(0.f,cooldown-dt);auto type=useFor(item);HandEvent e=HandEvent::None;
    if((type==Use::Block||type==Use::Fire)&&released&&!done&&age<.25f)e=HandEvent::Place;
    if((type==Use::Tool&&released&&!done)||( (type==Use::Block||type==Use::Tool||type==Use::Fire)&&held&&age>=(type==Use::Tool?0.f:.25f)&&cooldown<=0)){done=true;cooldown=.16f;e=HandEvent::Mine;}
    if(held&&!done&&age>=(type==Use::Food?1.f:.7f)&&(type==Use::Food||type==Use::Gear)){done=true;e=type==Use::Food?HandEvent::Consume:HandEvent::Equip;}
    released=false;return e;
 }
};
}
