#pragma once
#include "Identity.h"
namespace edw::npc {
enum class MotionState{Idle,Walk,Run,Attack};
inline const identity::Motion* clip(const identity::Catalog& bank,bool female,MotionState state){
 const char* suffix=state==MotionState::Idle?"idle":state==MotionState::Walk?"walk":state==MotionState::Run?"run":"attack";
 std::string preferred=std::string(female?"Default Girl ":"Default Boy ")+suffix;
 for(auto& m:bank.motions)if(m.name==preferred&&m.allowed(state==MotionState::Attack))return &m;
 // There is no separate male attack clip in this bank; the skeleton is shared.
 if(state==MotionState::Attack)for(auto& m:bank.motions)if(m.name=="Default Girl attack")return &m;
 return nullptr;
}
inline MotionState choose(float movement,float running,float attack){
 if(attack>1.1f-.375f)return MotionState::Attack;
 if(movement<.12f)return MotionState::Idle;
 return running>.5f?MotionState::Run:MotionState::Walk;
}
struct Animator{
 MotionState state=MotionState::Idle;bool initialized=false;
 float seconds=0,lastPhase=0,transition=1;
 blank::Pose previous{},current{};
 const blank::Pose& update(const identity::Catalog* bank,bool female,MotionState next,float phase,float offset){
   float dt=initialized?std::clamp(phase-lastPhase,0.f,.2f):0;
   if(!initialized||next!=state){
      previous=current;transition=initialized?0.f:1.f;state=next;
      seconds=next==MotionState::Attack?0.f:offset;
      initialized=true;
   }else seconds+=dt;
   lastPhase=phase;transition=std::min(1.f,transition+dt/.13f);
   const identity::Motion* m=bank?clip(*bank,female,state):nullptr;blank::Pose target{};
   if(m){float t=state==MotionState::Attack?std::min(seconds,std::max(0.f,m->length-.0001f)):seconds;target=m->sample(t);}
   else{int fallback=state==MotionState::Run?2:state==MotionState::Walk?1:0;target=blank::sampleClip(fallback,std::fmod(seconds,blank::clips[fallback].length)/blank::clips[fallback].length);}
   current=blank::blend(previous,target,transition);return current;
 }
};
inline float nameplateHeight(float top){return top+.34f;}
}
