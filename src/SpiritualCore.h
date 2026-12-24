#pragma once
#include "RpgFoundation.h"
#include "PlayerVitals.h"
namespace edw::rpg {
struct SpiritualCore {
 static constexpr float RageMax=100.f,RageDuration=10.f,RagePower=50.f,RageResist=25.f,RitualDuration=8.f;
 float rage=0,rageTime=0,healthDelay=0,cultivationTime=0;
 bool meditating=false;
 bool raging()const{return rageTime>0;}
 float outgoing()const{return raging()?1+RagePower/100:1.f;}
 float incoming()const{return raging()?1-RageResist/100:1.f;}
 void cancelCultivation(){meditating=false;cultivationTime=0;}
 void reset(){*this={};}
 bool toggleMeditation(bool eligible){if(meditating){cancelCultivation();return false;}if(!eligible)return false;meditating=true;cultivationTime=0;return true;}
 void gain(float amount,float maxHealth,float factor){
  if(raging()||!std::isfinite(amount)||amount<=0||maxHealth<=0)return;
  rage=std::min(RageMax,rage+amount/(maxHealth*1.5f)*RageMax*factor);
  if(rage>=RageMax){rage=RageMax;rageTime=RageDuration;cancelCultivation();}
 }
 void dealt(float amount,float maxHealth){gain(amount,maxHealth,.02f);}
 void hurt(float amount,float maxHealth,bool combat){if(amount<=0)return;healthDelay=5.f;cancelCultivation();if(combat)gain(amount,maxHealth,.5f);}
 void tick(float dt,bool survival){
  if(!survival){reset();return;}
  dt=std::clamp(dt,0.f,.1f);healthDelay=std::max(0.f,healthDelay-dt);
  if(raging()){rageTime=std::max(0.f,rageTime-dt);rage=RageMax*rageTime/RageDuration;}
 }
 // Ordinary meditation restores reserves; a rank gate requires a continuous ritual and 25% of maximum Chi.
 bool cultivate(float dt,bool eligible,Progression& p,PlayerVitals& v){
  if(!meditating)return false;
  if(!eligible||raging()){cancelCultivation();return false;}
  dt=std::clamp(dt,0.f,.1f);
  if(v.manaDelay<=0)v.mana=std::min(v.chiMax,v.mana+v.chiRegen*3*dt);
  if(v.energyDelay<=0)v.energy=std::min(v.staminaMax,v.energy+v.staminaRegen*dt);
  if(!p.gateReady()){cultivationTime=0;return false;}
  if(v.mana<v.chiMax*.5f){cultivationTime=0;return false;}
  cultivationTime=std::min(RitualDuration,cultivationTime+dt);
  if(cultivationTime+0.0001f<RitualDuration)return false;
  if(!v.spendMana(v.chiMax*.25f)||!p.ascend()){cancelCultivation();return false;}
  cancelCultivation();return true;
 }
 float heal(float hp,float maximum,float regen,float dt,bool nourished)const{
  if(healthDelay>0||!nourished||hp<=0)return hp;
  return std::min(maximum,hp+regen*(meditating?2.f:1.f)*std::clamp(dt,0.f,.1f));
 }
 bool save(std::ostream& o)const{o<<"EDW_SPIRIT_1 "<<std::setprecision(9)<<rage<<' '<<rageTime<<' '<<healthDelay<<'\n';return bool(o);}
 bool load(std::istream& i){SpiritualCore n;std::string tag;
  if(!(i>>tag>>n.rage>>n.rageTime>>n.healthDelay)||tag!="EDW_SPIRIT_1"||!std::isfinite(n.rage)||!std::isfinite(n.rageTime)||!std::isfinite(n.healthDelay)||n.rage<0||n.rage>RageMax||n.rageTime<0||n.rageTime>RageDuration||n.healthDelay<0||n.healthDelay>5.f)return false;
  if(n.raging())n.rage=RageMax*n.rageTime/RageDuration;else if(n.rage>=RageMax)return false;*this=n;return true;
 }
};
}
