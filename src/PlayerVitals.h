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
    bool exhausted=false;
    bool spendMana(float n){if(mana+.001f<n)return false;mana=std::max(0.f,mana-n);manaDelay=1.1f;return true;}
    bool spendEnergy(float n){if(energy+.001f<n)return false;energy=std::max(0.f,energy-n);energyDelay=.85f;if(energy<.01f)exhausted=true;return true;}
    bool canSprint()const{return !exhausted&&energy>0.01f;}
    void tick(float dt){
        manaDelay=std::max(0.f,manaDelay-dt);energyDelay=std::max(0.f,energyDelay-dt);
        if(manaDelay<=0)mana=std::min(Max,mana+11.f*dt);
        if(energyDelay<=0)energy=std::min(Max,energy+19.f*dt);
        if(energy>=15.f)exhausted=false;
    }
    bool save(std::ostream& o)const{o<<"EDW_VITALS_1 "<<mana<<' '<<energy<<'\n';return bool(o);}
    bool load(std::istream& i){std::string tag;float m,e;if(!(i>>tag>>m>>e)||tag!="EDW_VITALS_1"||!std::isfinite(m)||!std::isfinite(e))return false;mana=std::clamp(m,0.f,Max);energy=std::clamp(e,0.f,Max);exhausted=energy<.01f;return true;}
};
}
