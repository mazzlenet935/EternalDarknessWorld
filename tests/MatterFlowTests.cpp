#include "HandActions.h"
#include "Camp.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
using namespace edw;using namespace edw::voxel;
static void check(bool v,const char* s){if(!v){std::cerr<<s<<'\n';std::exit(1);}}
int main(){
 Terrain t;t.generate();check(!t.creative,"survival default");
 auto h=t.ray(.5f,7,.5f,0,-1,0);t.stock[Grass]=0;check(t.mine(h,32),"full mine");check(t.stock[Grass]==3891,"95 percent harvest");check(!t.transfers.empty()&&!t.transfers.back().outgoing,"absorb pixels");
 auto h2=t.ray(1.5f,7,.5f,0,-1,0);check(!t.place(h2,Grass,false,16),"not enough for block");t.mine(h2,32);auto h3=t.ray(2.5f,7,.5f,0,-1,0);check(t.place(h3,Grass,false,16)&&t.stock[Grass]==2*3891-4096&&t.transfers.back().outgoing,"paid placement particles");
 for(int i=0;i<101;++i)t.tick(.1f);auto m=t.matter.at({0,4,0});check(m[idx(0,0,0)]&&!m[idx(0,15,0)],"bottom up fill");for(int i=0;i<20;++i)t.tick(.1f);check(t.integrity({0,4,0})==1,"fully rebuilt");
 t.health=1;t.hunger=0;check(t.survivalTick(2,.5f,5,.5f),"starvation fatal");t.health=20;t.hunger=20;
 Terrain w;w.generate();w.set({0,8,0},Water);w.set({0,7,0},Water);w.fluid[{0,7,0}]=4;
 for(int i=0;i<100;++i)w.tick(.1f);int volume=0;for(auto [p,n]:w.fluid)if(w.get(p)==Water)volume+=n;check(volume==12,"finite volume conserved");
 w.set({20,5,20},Acid);w.fluid[{20,5,20}]=4;check(w.fluidAt(20.5f,5.25f,20.5f)==Acid&&w.fluidAt(20.5f,5.75f,20.5f)==Air,"fluid depth");check(w.ray(20.5f,7,20.5f,0,-1,0).micro.y==7,"fluid ray level");w.survivalTick(1,20.5f,5,20.5f);check(w.health<20,"acid damage");float injured=w.health;w.survivalTick(.5f,30.5f,5,30.5f);check(w.health<injured,"lingering acid hazard");
 auto k=Terrain::chunk({20,5,20});w.rebuild(k,w.chunks.at(k));bool height=false;for(auto q:w.chunks.at(k).mesh)if(q.type==Acid&&q.axis==1&&q.side&&q.p[1]==5.5f)height=true;check(height,"liquid surface height");
 std::stringstream ss;w.save(ss);Terrain r;check(r.load(ss)&&r.get({20,5,20})==Acid&&r.fluidLevel({20,5,20})==4&&r.stock[Acid]==voxel::Units,"acid persistence");
 adventure::Bag b;b.assign(2,Acid);check(b.held(r)==Acid&&adventure::name(Acid)==std::string("ACIDO"),"distinct registered inventory fluid");
 std::cout<<"Survival, exact 95% yield, animated transfers, layered repair, finite fluid, acid hazards, geometry and save passed\n";
}
