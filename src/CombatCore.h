#pragma once
#include "RpgFoundation.h"
#include <cstdint>

namespace edw::combat {
enum class School { Physical, Chi, Fire, Water, Air, Earth, Lightning, Cosmos };
struct Rolls {float hit, critical, parry, block;};
struct Random {
 uint32_t state=0x92481c7du;
 float next(){state^=state<<13;state^=state>>17;state^=state<<5;return float(state>>8)/16777216.f;}
 Rolls rolls(){return {next(),next(),next(),next()};}
};
struct Guard {
 static constexpr float Max=100, Recovery=8, BreakTime=3;
 float value=Max, broken=0;
 bool ready() const {return broken<=0&&value>0;}
 void tick(float dt,bool held){bool wasBroken=broken>0;broken=std::max(0.f,broken-dt);if(wasBroken&&broken<=0)value=25.f;else if(broken<=0&&!held)value=std::min(Max,value+Recovery*dt);}
 bool absorb(float cost){value=std::max(0.f,value-cost);if(value<=0){broken=BreakTime;return true;}return false;}
};
inline bool frontal(float yaw,float dx,float dz){
 float len=std::hypot(dx,dz);
 return len<.001f||(std::sin(yaw)*dx+std::cos(yaw)*dz)/len>=.5735764f;
}
struct Result {float damage=0,guardCost=0,staminaCost=0;bool missed=false,critical=false,blocked=false,parried=false,guardBroken=false;};
inline float percent(float n,float max=100){return std::clamp(n,0.f,max)*.01f;}
inline float mitigate(float damage,School school,const rpg::Stats& d,float penetration){
 bool physical=school==School::Physical,chi=school==School::Chi;
 float defense=physical?d.defense:d.chiDefense;
 float resist=physical?d.physicalResist:chi?d.chiResist:d.elementResist;
 return damage*100.f/(100.f+std::max(0.f,defense)*(1.f-percent(penetration,90)))*(1.f-percent(resist,80));
}
inline Result resolve(float base,School school,const rpg::Stats& a,const rpg::Stats& d,Rolls roll,
                      bool front=false,bool guarding=false,Guard* guard=nullptr,float stamina=100.f,float outgoing=1.f,float incoming=1.f){
 Result r;if(base<=0||!std::isfinite(base))return r;
 bool physical=school==School::Physical;
 float accuracy=physical?a.accuracy:85.f+a.chiAttack*.12f;
 float attack=physical?a.attack:a.chiAttack;
 float dodge=physical?d.dodge:d.chiDodge, dodgeRate=physical?d.dodgeRate:d.chiDodgeRate;
 float hit=std::clamp(accuracy+(attack-(physical?10.f:0.f))*.12f-dodge*.2f-dodgeRate,5.f,99.f);
 if(roll.hit>=percent(hit)){r.missed=true;return r;}
 float crit=physical?a.criticalRate:a.chiCriticalRate;
 r.critical=roll.critical<percent(crit-d.criticalResist,95);
 float damage=base*std::max(0.f,outgoing);
 if(r.critical)damage*=std::max(1.f,physical?a.criticalDamage:a.chiCriticalDamage);
 damage=mitigate(damage,school,d,a.penetration);
 damage*=std::max(0.f,incoming);
 if(front&&physical){
   bool active=guarding&&guard&&guard->ready()&&stamina>=3;
   if(active||roll.block<percent(d.blockRate,75)){
      r.blocked=true;
      r.parried=roll.parry<percent(d.parry+(active?35.f:0.f),75);
      float reduction=r.parried? .85f : std::clamp((active?.50f:.25f)+d.block*.005f,0.f,.80f);
      if(active){r.guardCost=std::max(6.f,damage*(r.parried?2.f:5.f));r.staminaCost=std::min(stamina,std::max(3.f,damage*1.5f));r.guardBroken=guard->absorb(r.guardCost);}
      damage*=1.f-reduction;
   }
 }
 r.damage=std::max(0.f,damage);return r;
}
}
