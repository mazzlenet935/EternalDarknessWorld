#pragma once
#include "CombatCore.h"
#include <string_view>
#include <limits>
namespace edw::status {
enum Id { Stun,Root,Silence,Disarm,Slow,Confusion,Bleed,Poison,Burn,Weaken,Vulnerable,ChiSeal,Exhaust,Mark,Dominated,Shield,Regen,Lifesteal,Blind,Count };
enum class Policy { Refresh,Extend,StackIntensity,StackBoth,Stronger,Ignore };
enum class Group { Debuff,Buff,All };
struct Definition {const char* key;const char* label;float duration,potency;Group group;Policy policy;int maxStacks;};
inline constexpr Definition definitions[Count]={
 {"stun","ATURDIDO",1.1f,1,Group::Debuff,Policy::Ignore,1},
 {"root","INMOVILIZADO",2.5f,1,Group::Debuff,Policy::Ignore,1},
 {"silence","SILENCIADO",3,1,Group::Debuff,Policy::Refresh,1},
 {"disarm","DESARMADO",3,1,Group::Debuff,Policy::Refresh,1},
 {"slow","RALENTIZADO",4,.4f,Group::Debuff,Policy::Stronger,1},
 {"confusion","CONFUSION",3,1,Group::Debuff,Policy::Refresh,1},
 {"bleed","SANGRADO",5,.65f,Group::Debuff,Policy::StackBoth,3},
 {"poisoned","ENVENENADO",6,.5f,Group::Debuff,Policy::StackBoth,3},
 {"burn","QUEMADURA",4,.8f,Group::Debuff,Policy::Extend,1},
 {"weaken","DEBILITADO",5,.25f,Group::Debuff,Policy::Refresh,1},
 {"vulnerable","VULNERABLE",5,.20f,Group::Debuff,Policy::Refresh,1},
 {"chi_seal","CHI SELLADO",4,1,Group::Debuff,Policy::Refresh,1},
 {"exhaust","AGOTADO",5,.5f,Group::Debuff,Policy::Refresh,1},
 {"mark","MARCADO",6,.15f,Group::Debuff,Policy::Refresh,1},
 {"dominated","DOMINADO",4,1,Group::Debuff,Policy::Ignore,1},
 {"shield","ESCUDO",8,6,Group::Buff,Policy::Stronger,1},
 {"regen","REGENERACION",6,.6f,Group::Buff,Policy::Refresh,1},
 {"lifesteal","ROBO DE VIDA",7,.15f,Group::Buff,Policy::Refresh,1},
 {"blind","CEGADO",3,.30f,Group::Debuff,Policy::Refresh,1}
};
inline constexpr int Player=-2, Environment=-1;
inline bool valid(int id){return id>=0&&id<Count;}
inline int parse(std::string_view key){for(int i=0;i<Count;++i)if(key==definitions[i].key)return i;if(key=="poison")return Poison;return -1;}
inline bool periodic(Id id){return id==Bleed||id==Poison||id==Burn||id==Regen;}
inline combat::School school(Id id){return id==Bleed?combat::School::Physical:id==Burn?combat::School::Fire:combat::School::Earth;}
struct Effect {float remaining=0,potency=0,next=1;int stacks=0,source=Environment;};
struct Step {float damage=0,healing=0;int lethalSource=Environment;Id last=Bleed;std::array<float,Count> applied{};std::array<int,Count> sources{};};
struct State {
 std::array<Effect,Count> effects{};float controlLock=0;
 bool has(Id id)const{return effects[id].remaining>0;}
 void remove(Id id){if((id==Stun||id==Root)&&has(id))controlLock=std::max(controlLock,2.f);effects[id]={};}
 void clear(Group group=Group::All){for(int i=0;i<Count;++i)if(group==Group::All||definitions[i].group==group)remove(Id(i));if(group==Group::All)controlLock=0;}
 float value(Id id)const{return has(id)?effects[id].potency:0;}
 bool canAct()const{return !has(Stun);}
 bool canMove()const{return canAct()&&!has(Root);}
 bool canSkill()const{return canAct()&&!has(Silence)&&!has(ChiSeal);}
 bool canAttack()const{return canAct()&&!has(Disarm);}
 float movement()const{return canMove()?(1-std::clamp(value(Slow),0.f,.8f))*(has(Confusion)?-1.f:1.f):0.f;}
 float outgoing()const{return 1-std::clamp(value(Weaken),0.f,.8f);}
 float incoming(int source)const{return 1+std::clamp(value(Vulnerable)+(has(Mark)&&effects[Mark].source==source?value(Mark):0),0.f,.8f);}
 float chiRegen()const{return has(ChiSeal)?0.f:1.f;}
 float staminaRegen()const{return 1-std::clamp(value(Exhaust),0.f,.9f);}
 float lifeSteal()const{return std::clamp(value(Lifesteal),0.f,.5f);}
 rpg::Stats stats(rpg::Stats s)const{s.accuracy-=100*std::clamp(value(Blind),0.f,.8f);s.chiAttack-=100*std::clamp(value(Blind),0.f,.8f)/.12f;return s;}
 bool apply(Id id,float duration,float potency,int source=Environment,Policy policy=Policy::Refresh,int maxStacks=1){
  if(!valid(id)||!std::isfinite(duration)||!std::isfinite(potency)||duration<=0||potency<=0||source<Player||source>10000)return false;
  if((id==Stun||id==Root)&&(controlLock>0||has(Stun)||has(Root)))return false;
  duration=std::clamp(duration,.1f,60.f);potency=std::clamp(potency,.01f,100.f);maxStacks=std::clamp(maxStacks,1,10);
  auto& e=effects[id];if(!has(id)){e={duration,potency,1,1,source};return true;}
  if(policy==Policy::Ignore||(policy==Policy::Stronger&&potency<=e.potency))return false;
  if(policy==Policy::StackBoth||policy==Policy::StackIntensity){
   // A new source replaces rather than stealing another actor's accumulated stacks.
   if(e.source!=source){e={duration,potency,1,1,source};return true;}
   if(e.stacks<maxStacks){e.potency=std::min(100.f,e.potency+potency);++e.stacks;}
   if(policy==Policy::StackBoth)e.remaining=std::min(60.f,e.remaining+duration);
  }else if(policy==Policy::Extend){e.remaining=std::min(60.f,e.remaining+duration);if(potency>=e.potency){e.potency=potency;e.source=source;}}
  else{e.remaining=duration;e.potency=potency;e.source=source;}
  return true;
 }
 bool apply(Id id,int source=Environment,float duration=0){if(!valid(id))return false;auto d=definitions[id];return apply(id,duration>0?duration:d.duration,d.potency,source,d.policy,d.maxStacks);}
 float absorb(float damage){auto& e=effects[Shield];if(has(Shield)){float n=std::min(e.potency,damage);damage-=n;e.potency-=n;if(e.potency<=.001f)remove(Shield);}return damage;}
 Step tick(float dt,float& hp,const rpg::Stats& target,bool immune=false){
  Step s;if(!std::isfinite(dt)||dt<=0)return s;dt=std::min(dt,60.f);controlLock=std::max(0.f,controlLock-dt);
  for(int i=0;i<Count;++i){Id id=Id(i);auto& e=effects[i];if(!has(id))continue;float active=std::min(dt,e.remaining);e.remaining-=active;
   if(periodic(id)){e.next-=active;while(e.next<=.0001f&&hp>0){e.next+=1;float old=hp;
    if(id==Regen){hp=std::min(target.healthMax,hp+e.potency);s.healing+=hp-old;}
    else if(!immune){float damage=combat::mitigate(e.potency,school(id),target,0)*incoming(e.source);hp=std::max(0.f,hp-absorb(damage));s.damage+=old-hp;s.applied[i]+=old-hp;s.sources[i]=e.source;if(hp<=0){s.lethalSource=e.source;s.last=id;}}
   }}
   if(e.remaining<=.0001f){if(id==Stun||id==Root)controlLock=std::max(controlLock,2.f);e={};}
  }
  return s;
 }
 bool save(std::ostream& o)const{o<<"EDW_STATUS_1 "<<std::setprecision(9)<<controlLock<<'\n';for(auto e:effects)o<<e.remaining<<' '<<e.potency<<' '<<e.next<<' '<<e.stacks<<' '<<e.source<<'\n';return bool(o);}
 bool load(std::istream& i){State n;std::string tag;if(!(i>>tag>>n.controlLock)||tag!="EDW_STATUS_1"||!std::isfinite(n.controlLock)||n.controlLock<0||n.controlLock>2)return false;for(auto& e:n.effects){if(!(i>>e.remaining>>e.potency>>e.next>>e.stacks>>e.source)||!std::isfinite(e.remaining)||!std::isfinite(e.potency)||!std::isfinite(e.next)||e.remaining<0||e.remaining>60||e.potency<0||e.potency>100||e.next<0||e.next>1.001f||e.stacks<0||e.stacks>10||e.source<Player||e.source>10000||(e.remaining>0&&(e.stacks==0||e.potency<=0)))return false;}*this=n;return true;}
};
struct Proc {Id id;float chance;float duration=0;};
struct ProcList {std::array<Proc,6> entries{};int count=0;void add(Id id,float chance,float seconds=0){if(count<int(entries.size()))entries[count++]={id,chance,seconds};}};
inline float resistance(Id id,const rpg::Stats& s){if(id==Bleed||id==Stun||id==Disarm||id==Exhaust)return s.physicalResist;if(id==Silence||id==ChiSeal||id==Mark||id==Weaken||id==Confusion||id==Dominated)return s.chiResist;return s.elementResist;}
inline int onHit(State& target,const ProcList& p,const combat::Result& hit,float actual,int source,const rpg::Stats& stats,combat::Random& rng){
 if(hit.missed||hit.parried||actual<=0)return -1;int last=-1;
 for(int i=0;i<p.count;++i){auto proc=p.entries[i];float chance=std::clamp(proc.chance,0.f,1.f)*(1-combat::percent(resistance(proc.id,stats),80))*(hit.blocked?.35f:1.f);
  if(rng.next()<chance&&target.apply(proc.id,source,proc.duration))last=proc.id;
 }return last;
}
}
