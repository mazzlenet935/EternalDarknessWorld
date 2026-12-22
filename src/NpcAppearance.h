#pragma once
#include "Identity.h"
#include "Appearance.h"
namespace edw::npc {
struct Profile {appearance::Appearance look;identity::Selection identity;std::string name;};
inline Profile generate(uint32_t seed,size_t id,const identity::Catalog* bank=nullptr){
 std::mt19937 rng(seed^uint32_t(0x9e3779b9u*(id+1)));Profile p;appearance::randomize(p.look,rng);
 bool female=(id%2)==0;constexpr size_t m[]={0,2,3,4},f[]={1,5,6,7};p.look.body=female?f[(id/2)%4]:m[(id/2)%4];
 p.look.hair=1+(id*3)%8;p.look.cloth=1+(id/2)%3;p.look.skin=1+(id*5)%7;p.look.eyeColor=id%8;
 p.look.hairColor=(id*5+id/2)%8;p.look.clothColor=(id*3)%8;p.look.eyes=true;
 constexpr const char* femaleNames[]={"AKARI","YUNA","MEI","RIN","SORA","HIKARI"};
 constexpr const char* maleNames[]={"REN","KAITO","HARU","RYU","SHIN","AKIO"};
 p.name=(female?femaleNames:maleNames)[(id/2)%6];
 if(bank){
   auto choose=[&](size_t n){return n?size_t(1+rng()%n):0;};
   // Native eye tint on alternating faces; real facial variants on the rest.
   for(size_t i=0;i<4;++i)if(i>=2||id%3==0)p.identity.face[i]=choose(bank->faces[i].size());
   {
     for(size_t slot=0;slot<3;++slot){std::vector<size_t> options;for(size_t j=0;j<bank->parts[slot].size();++j)if(bank->parts[slot][j].fittedSlot==int(slot))options.push_back(j+1);
       if(!options.empty()){p.identity.part[slot]=options[rng()%options.size()];p.identity.partColor[slot]=1+rng()%8;}}
   }
   if(id%3==0)p.identity.part[8]=choose(bank->parts[8].size());
   if(id%4==0)p.identity.face[4]=choose(bank->faces[4].size());
   for(size_t i:{size_t(5),size_t(8),size_t(9),size_t(10),size_t(14),size_t(15)})if((rng()%5)==0){p.identity.part[i]=choose(bank->parts[i].size());p.identity.partColor[i]=rng()%9;}
   p.identity.voice=choose(bank->voices.size());p.identity.nose=.85f+float(rng()%31)*.01f;
 }
 return p;
}
}
