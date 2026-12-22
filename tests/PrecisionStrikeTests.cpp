#include "HandActions.h"
#include <cstdlib>
#include <iostream>
using namespace edw;
using namespace edw::voxel;
using namespace edw::adventure;
static void check(bool v,const char* s){if(!v){std::cerr<<s<<'\n';std::exit(1);}}
int main(){
 Terrain t;t.generate();t.set({0,5,0},Stone);t.set({1,5,0},Stone);
 auto h=t.ray(.95f,7,.5f,0,-1,0,7,false);auto other=t.ray(1.5f,7,.5f,0,-1,0,7,false);
 MiningStroke stroke;stroke.begin(h);
 check(t.precisionMine(h,{8,false}),"cube impact");check(t.integrity(other.cell)==1,"cube cannot spill across cell");
 auto aim=stroke.resolve(t,other,.95f,7,.5f,0,1.57f,7);
 check(!aim.hit||aim.cell==h.cell,"hold never chooses next cell");
 check(t.mine(h,32),"finish first block");stroke.after(t);
 check(stroke.exhausted&&!stroke.resolve(t,other,1.5f,7,.5f,0,1.57f,7).hit,"must release to continue");
 t.set(h.cell,Stone);check(!stroke.resolve(t,h,.95f,7,.5f,0,1.57f,7).hit,"regeneration does not reopen stroke");
 stroke.begin(other);check(stroke.resolve(t,other,1.5f,7,.5f,0,1.57f,7).cell==other.cell,"deliberate new click");
 t.set({4,6,4},Water);t.set({4,5,4},Glass);
 check(t.ray(4.5f,8,4.5f,0,-1,0).type==Water,"placement ray includes liquid");
 auto through=t.ray(4.5f,8,4.5f,0,-1,0,7,false);check(through.type==Glass&&t.precisionMine(through,{4,true})&&t.fluidLevel({4,6,4})==8,"mining passes liquid without draining it");
 check(meleeDamage(Grass)==.5f&&meleeDamage(Pick)==1&&meleeDamage(Sword)==5&&canFightWith(Grass)&&canFightWith(Berries),"combat item damage");
 t.set({9,7,9},Acid);t.set({9,6,9},Stone);t.set({10,7,9},Stone);
 t.stepFluid({9,7,9});check(t.integrity({9,6,9})<1&&t.integrity({10,7,9})==1,"acid prefers downward contact");
 auto& mask=t.matter.at({9,6,9});int holes=0;for(int x=0;x<16;++x)for(int z=0;z<16;++z){holes+=!mask[idx(x,15,z)];check(mask[idx(x,14,z)],"acid starts on exposed top");}
 check(holes>0&&holes<256&&!t.acidDrops.empty(),"irregular visible drops");check(t.fluidLevel({9,7,9})==8,"source remains above contact");
 t.set({15,8,15},Acid);t.stepFluid({15,8,15});check(t.fluidLevel({15,8,15})==7&&t.fluidLevel({15,7,15})==1,"acid falls incrementally");
 std::cout<<"Precision strokes, isolated brush, combat items, liquid pass-through and directional acid passed\n";
}
