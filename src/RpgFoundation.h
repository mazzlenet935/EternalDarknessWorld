#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <istream>
#include <ostream>
#include <string>
#include <iomanip>

namespace edw::rpg {
inline constexpr int MaxLevel=300,Stages=12;
inline constexpr float XpPerLevel=10.f;
inline constexpr std::array<const char*,25> Ranks={"Losing Self","Gathering Chi","Opening Chi","Revolving Chi","Raising Light","Five Dragons","Sun and Moon","Golden Blossoms","Elemental Crown","Floral Crown","Crimson Snake","Golden Lotus","Humble Master","Little Master","Hermit","Projected Soul","Dissolved Body","Immortal","Heaven's Gate","Heavenly Immortal","Immortal Spirit","Reincarnated Soul","Transcendent Soul","Celestial Sovereign","Nine Dragons Ascendant"};
enum Attribute { Strength, Essence, Wisdom, Constitution, Dexterity, Count };
struct Stats {
 float damage,attack,accuracy,attackSpeed,range,criticalDamage,criticalRate,defense,physicalResist,dodge,dodgeRate,block,blockRate,parry,penetration;
 float chiDamage,chiAttack,chiCriticalDamage,chiCriticalRate,chiDefense,chiResist,chiDodge,chiDodgeRate,elementResist;
 float healthMax,lifeRegen,chiMax,chiRegen,staminaMax,staminaRegen,lifeSteal,movePercent,knockbackResist,bowDamage,bowCriticalDamage,bowCriticalRate,criticalResist,castReduction;
};
struct Progression {
 std::array<int,Count> attributes{1,1,1,1,1};
 int level=1,points=0,mastery=0;
 float progress=0,accountedXp=0;
 int stage()const{return (level-1)%Stages+1;}
 std::string cheng()const{return std::string(Ranks[(level-1)/Stages])+" "+std::to_string(stage());}
 bool gateReady()const{return level<MaxLevel&&stage()==Stages&&progress>=XpPerLevel;}
 float fraction()const{return level==MaxLevel?1.f:std::clamp(progress/XpPerLevel,0.f,1.f);}
 void earn(float xp){
  if(!std::isfinite(xp)||xp<=0||level>=MaxLevel||gateReady())return;
  progress+=std::min(xp,MaxLevel*XpPerLevel);
  while(progress>=XpPerLevel&&level<MaxLevel){
   if(stage()==Stages){progress=XpPerLevel;return;}
   progress-=XpPerLevel;++level;points+=4;++mastery;
  }
  if(level==MaxLevel)progress=XpPerLevel;
 }
 void sync(float total){if(!std::isfinite(total)||total<0)return;if(total>accountedXp)earn(total-accountedXp);accountedXp=total;}
 bool ascend(){if(!gateReady())return false;++level;points+=6;mastery+=3;progress=0;return true;}
 bool allocate(int index,int delta){
  if(index<0||index>=Count)return false;
  if(delta==1&&points>0){--points;++attributes[index];return true;}
  if(delta==-1&&attributes[index]>1){--attributes[index];++points;return true;}
  return false;
 }
 Stats stats()const{
  float S=float(attributes[Strength]-1),E=float(attributes[Essence]-1),W=float(attributes[Wisdom]-1),C=float(attributes[Constitution]-1),D=float(attributes[Dexterity]-1);
  // Original P01 coefficients, adapted to the existing EDW 20 HP and regeneration baseline.
  return {1+S*.12f+D*.03f,10+D*.35f+S*.08f+W*.03f,85+D*.08f+W*.02f,2+D*.006f,3,
   2+S*.04f+D*.01f,2+D*.025f+W*.005f,C*.25f+S*.03f,C*.01f+S*.002f,D*.12f+W*.02f,D*.015f+W*.003f,
   C*.10f+S*.02f,C*.012f,D*.008f+S*.003f,S*.003f+D*.002f,
   E*.10f+W*.22f,W*.30f+E*.08f,1+W*.03f+E*.02f,W*.01f+D*.002f,W*.16f+E*.10f+C*.02f,W*.01f+E*.005f,W*.12f+D*.04f,W*.008f+D*.004f,
   C*.003f+W*.003f,20+C*.25f+S*.05f,.10f+C*.01f+S*.002f,
   std::floor((100+E*5)*(1+(level-1)*.02f)+.0001f),11+E*.15f,100+C*2+D*.5f,19+C*.05f+D*.03f,
   S*.0015f+E*.001f,100+D*.03f,C*.01f,D*.10f+S*.03f,D*.01f+S*.01f,D*.02f,C*.006f+W*.004f,W*.02f+E*.01f};
 }
 bool save(std::ostream& o)const{
  o<<"EDW_RPG_1 "<<level<<' '<<points<<' '<<mastery<<' '<<std::setprecision(9)<<progress<<' '<<accountedXp;
  for(int a:attributes)o<<' '<<a;
  o<<'\n';return bool(o);
 }
 bool load(std::istream& i){
  Progression p;std::string tag;
  if(!(i>>tag>>p.level>>p.points>>p.mastery>>p.progress>>p.accountedXp)||tag!="EDW_RPG_1"||p.level<1||p.level>MaxLevel||p.points<0||p.points>1500||p.mastery<0||p.mastery>400||!std::isfinite(p.progress)||p.progress<0||p.progress>XpPerLevel||!std::isfinite(p.accountedXp)||p.accountedXp<0)return false;
  int spent=0;for(auto& a:p.attributes){if(!(i>>a)||a<1||a>1501)return false;spent+=a-1;}
  const int ascensions=(p.level-1)/Stages;
  if(spent+p.points!=(p.level-1-ascensions)*4+ascensions*6||p.mastery!=(p.level-1-ascensions)+ascensions*3)return false;
  if(p.progress==XpPerLevel&&p.stage()!=Stages&&p.level!=MaxLevel)return false;
  *this=p;return true;
 }
};
}
