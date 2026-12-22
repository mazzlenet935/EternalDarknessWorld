#include "Camp.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
using namespace edw;
static void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
 World w(true);auto& t=*w.terrain;architecture::Editor e;camp::Camp c;
 adventure::Bag b;check(b.hot.size()==9&&b.left(t)==0,"empty hands");b.assign(0,adventure::Sword);b.assign(1,adventure::Magic);check(b.left(t)==adventure::Sword&&b.right(t)==adventure::Magic,"hands independent");b.select(2);check(b.right(t)==voxel::Grass&&b.left(t)==adventure::Sword,"shortcut right override");b.select(1);check(b.right(t)==adventure::Magic,"restore equipped right");std::stringstream bag;b.save(bag);adventure::Bag loaded;check(loaded.load(bag)&&loaded.hot==b.hot,"bag persistence");
 check(c.deploy(t,e,{0,5,0},{20,5,20}),"deploy");
 auto h=t.ray(2.5f,7,2.5f,0,-1,0);check(t.mine(h,30),"mine camp");check(t.get({2,4,2})==voxel::Air,"excavated");t.tick(11);check(t.get({2,4,2})==voxel::Air,"no repair");
 h=t.ray(20.5f,7,20.5f,0,-1,0);check(t.mine(h,30),"mine outside");t.tick(11);check(t.get({20,4,20})==voxel::Grass,"outside repairs");
 auto q=camp::volume({3,5,3},{5,5,3},1);t.creative=false;t.stock[voxel::Stone]=3*voxel::Units;
 check(camp::brush(t,e,q,voxel::Stone,false,false,{20,5,20}),"drag wall block");check(t.stock[voxel::Stone]==0&&t.get({5,5,3})==voxel::Stone,"cost");check(!camp::brush(t,e,camp::volume({16,5,0},{16,5,0},1),voxel::Stone,false,false,{20,5,20}),"radius");
 auto p=c.clampFlight({40,20,0});check(std::sqrt((p.x-.5f)*(p.x-.5f)+(p.y-5)*(p.y-5)+(p.z-.5f)*(p.z-.5f))<18.001f,"flight bound");
 check(c.withdraw(t,e,{20,5,20}),"pack");check(t.get({2,4,2})==voxel::Grass&&t.get({5,5,3})==voxel::Air,"restore original");
 std::stringstream ss;c.save(ss);camp::Camp d;check(d.load(ss,t,e)&&!d.active,"packed reload");
 check(d.deploy(t,e,{9,5,0},{20,5,20}),"relocate");check(t.get({11,4,2})==voxel::Air&&t.get({14,5,3})==voxel::Stone&&t.stock[voxel::Stone]==0,"relative changes no second material cost");
 std::stringstream active;d.save(active);camp::Camp again;check(again.load(active,t,e)&&again.active&&t.campContains({11,4,2}),"active persistence");
 check(again.withdraw(t,e,{20,5,20}),"withdraw after load");check(t.get({11,4,2})==voxel::Grass,"terrain restored");
 std::cout<<"Nine slots, hands, camp repair exclusion, material cost, radius, pack/redeploy and persistence passed\n";
}
