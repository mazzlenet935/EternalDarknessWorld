#pragma once
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>
#include <string>
namespace edw {
struct PlayerVitals{
    static constexpr float Max=100.f;
    float mana=Max,energy=Max,manaDelay{},energyDelay{};
    float chiMax=Max,staminaMax=Max,chiRegen=11.f,staminaRegen=19.f;
    void configure(float cm,float sm,float cr,float sr){chiMax=cm;staminaMax=sm;chiRegen=cr;staminaRegen=sr;mana=std::min(mana,chiMax);energy=std::min(energy,staminaMax);}
    void refill(){mana=chiMax;energy=staminaMax;manaDelay=energyDelay=0;exhausted=false;}
    bool exhausted=false;
    bool orbVisible()const{return mana>0&&mana>=.05f*chiMax;}
    static float orbCost(float charge){return 10.f+14.f*charge;}
    bool spendMana(float n){if(mana+.001f<n)return false;mana=std::max(0.f,mana-n);manaDelay=1.1f;return true;}
    bool spendEnergy(float n){if(energy+.001f<n)return false;energy=std::max(0.f,energy-n);energyDelay=.85f;if(energy<.01f)exhausted=true;return true;}
    bool canSprint()const{return !exhausted&&energy>0.01f;}
    void tick(float dt){
        manaDelay=std::max(0.f,manaDelay-dt);energyDelay=std::max(0.f,energyDelay-dt);
        if(manaDelay<=0)mana=std::min(chiMax,mana+chiRegen*dt);
        if(energyDelay<=0)energy=std::min(staminaMax,energy+staminaRegen*dt);
        if(energy>=15.f)exhausted=false;
    }
    bool save(std::ostream& o)const{o<<"EDW_VITALS_1 "<<mana<<' '<<energy<<'\n';return bool(o);}
    bool load(std::istream& i){std::string tag;float m,e;if(!(i>>tag>>m>>e)||tag!="EDW_VITALS_1"||!std::isfinite(m)||!std::isfinite(e))return false;mana=std::clamp(m,0.f,100000.f);energy=std::clamp(e,0.f,100000.f);exhausted=energy<.01f;return true;}
};
}

