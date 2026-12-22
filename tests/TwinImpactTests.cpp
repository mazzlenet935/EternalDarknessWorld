#include "HandActions.h"
#include "CombatMotion.h"
#include "Camp.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
using namespace edw;
using namespace edw::adventure;
static void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 HandGesture a,b;a.down(voxel::Grass);a.up();check(a.tick(.008f)==HandEvent::Mine,"quick block mines");
 a.down(voxel::Grass);check(a.tick(.2f)==HandEvent::Mine&&a.tick(.06f)==HandEvent::None&&a.tick(.12f)==HandEvent::Mine,"hold block mines");a.up();check(a.tick(.01f)==HandEvent::None,"hold release no placement");
 b.down(Berries);check(b.tick(.9f)==HandEvent::None&&b.tick(.11f)==HandEvent::Consume&&b.tick(1.f)==HandEvent::None,"food hold once");
 int coat=gearId(8,2,3);b.cancel();b.down(coat);check(b.tick(.6f)==HandEvent::None&&b.tick(.11f)==HandEvent::Equip,"gear requires hold");
 World w(true);auto& t=*w.terrain;Bag bag;bag.collect(coat);bag.assign(0,coat);check(bag.left(t)==coat&&bag.units(t,coat)==1,"collected actual gear");
 std::stringstream inv;bag.save(inv);Bag restored;check(restored.load(inv)&&restored.left(t)==coat,"gear inventory persistence");
 camp::Camp camp;architecture::Editor e;check(camp.placeFire(t,e,{0,5,0},{20,5,20}),"fire place");check(!available(t,Campfire)&&camp.firePlaced,"fire item consumed");
 auto center=camp.center;check(camp.breakFire(t)&&camp.active&&available(t,Campfire),"fire recover without pack");
 check(camp.placeFire(t,e,{4,5,0},{20,5,20})&&camp.center==center&&camp.fire.x==4,"fire moves independently");
 t.set({2,5,2},voxel::Stone);check(camp.breakFire(t),"recover second");
 check(camp.placeFire(t,e,{19,5,0},{30,5,20})&&camp.center.x==19&&t.get({2,5,2})==voxel::Air&&t.get({21,5,2})==voxel::Stone,"outside relocates base");
 std::stringstream c;camp.save(c);camp::Camp loaded;check(loaded.load(c,t,e)&&loaded.fire==camp.fire&&loaded.center==camp.center,"independent fire save");
 World q(true);auto& terrain=*q.terrain;terrain.set({0,5,0},voxel::Stone);terrain.set({1,5,0},voxel::Stone);
 check(terrain.blast(.99f,5.5f,.5f,4)&&terrain.integrity({0,5,0})<1&&terrain.integrity({1,5,0})<1,"blast crosses boundary");
 float small=terrain.integrity({0,5,0})+terrain.integrity({1,5,0});terrain.blast(.99f,5.5f,.5f,16);check(terrain.integrity({0,5,0})+terrain.integrity({1,5,0})<small,"charged blast larger");
 fluid::MagicBolt bolt;bolt.fire(q,0,1.2f,1);for(int i=0;i<120&&bolt.active;++i)bolt.step(terrain,1.f/120);check(bolt.terrainImpact&&bolt.crater==16,"magic terrain collision");
 populate(t);int host=0,neutral=0;for(size_t i=0;i<t.mobs.size();++i)if(armed(t,i)){if(t.mobs[i].kind==3)++host;else ++neutral;}check(host>=5&&neutral<=1,"armed population");
 std::cout<<"Hand timing, gear persistence, portable fire, craters and armed NPCs passed\n";
}
