#include "Adventure.h"
#include "Camp.h"
#include <iostream>
#include <cstdlib>
using namespace edw;using namespace voxel;
static void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 Terrain t;t.generate();I source{1,7,1},below{1,6,1};t.set(source,Acid);t.set(below,Stone);
 check(t.corrosion(source)==5*Units,"five block acid capacity");
 t.stepFluid(source);check(t.corrosion(source)<5*Units&&t.integrity(below)<1,"acid consumes budget only on material");
 int before=t.corrosion(source);t.moveFluid(source,{2,7,1},Acid,2);check(t.corrosion(source)+t.corrosion({2,7,1})==before,"acid split conserves total charge");
 t.acidPower[source]=1;float old=t.integrity(below);t.stepFluid(source);check(t.corrosion(source)==0&&std::abs(t.integrity(below)-old+1.f/Units)<.00001f,"last pixel spends last budget");
 old=t.integrity(below);t.stepFluid(source);check(t.integrity(below)==old,"spent acid does not corrode");
 I lp{9,8,9},lb{9,7,9};t.set(lp,Lava);t.set(lb,Stone);t.stepFluid(lp);check(t.integrity(lb)<1&&t.corrosion(lp)<5*Units,"lava thermal corrosion");
 I wp{15,6,15},wb{15,5,15};t.set(wp,Water);t.set(wb,Dirt);auto n=t.integrity(wb);t.corrodeFace(wp,wb,{0,-1,0},8);check(t.integrity(wb)>=n-1.f/Units&&t.integrity(wb)<n,"water wears one soft pixel");
 t.set(wb,Stone);check(!t.corrodeFace(wp,wb,{0,-1,0},8),"water does not eat stone");
 std::stringstream data;t.save(data);Terrain loaded;check(loaded.load(data)&&loaded.corrosion(source)==0&&loaded.corrosion(lp)==t.corrosion(lp),"persist spent charge");
 I c{20,5,20};t.set(c,Stone);t.creative=true;Hit h{c,{}, {0,0,0},{},Stone,true};check(t.precisionMine(h,{1,true})&&t.get(c)==Air&&!t.repairs.contains(c),"creative instant and no regeneration");
 adventure::Bag bag;bag.syncStorage(t);check(bag.storageIndex(adventure::Sword)>=0,"inventory seeds storage");
 while(bag.addBackpack()){}check(bag.backpacks==5&&!bag.addBackpack(),"five backpacks maximum");
 int first=bag.storageIndex(adventure::Sword);check(bag.swapStorage(first,89)&&bag.storage[89]==adventure::Sword,"cross bag slot swap");
 int shirt=adventure::gearId(0,1,0),oldShirt=adventure::gearId(0,2,1);bag.collect(shirt);check(bag.replaceClothing(shirt,oldShirt)&&!bag.equipment.contains(shirt)&&bag.equipment[oldShirt]==1,"clothing exchange");
 std::stringstream inv;check(bag.save(inv),"save bag");adventure::Bag read;check(read.load(inv)&&read.backpacks==5&&read.storage[89]==adventure::Sword&&read.equipment[oldShirt]==1,"persistent backpacks");
 std::cout<<"Finite fluid corrosion, water erosion, creative breaking, five RPG bags, outfit exchange and persistence passed\n";
}
