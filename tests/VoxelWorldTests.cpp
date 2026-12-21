#include "World.h"
#include <iostream>
#include <sstream>
using namespace edw;using namespace edw::voxel;
int main(){
 World world(true);auto& t=*world.terrain;
 if(t.chunks.empty()||t.get({Min,Bottom,Min})!=Bedrock||t.get({Max,Bottom,0})!=Air)return 1;
 std::unordered_set<I,Hash> columns;
 for(auto& [k,c]:t.chunks){if(k.x<-3||k.x>2||k.z<-3||k.z>2)return 2;columns.insert({k.x,0,k.z});}
 if(columns.size()!=36||!t.mobs.empty())return 11;
 for(int x=Min;x<Max;++x)for(int z=Min;z<Max;++z){
   if(t.get({x,4,z})!=Grass||t.get({x,3,z})!=Stone||t.get({x,Bottom,z})!=Bedrock||t.get({x,5,z})!=Air)return 12;
   for(int y=Bottom+1;y<4;++y)if(t.get({x,y,z})!=Stone)return 13;
 }
 if(t.get({0,Bottom-1,0})!=Air)return 14;
 t.set({0,Bottom,0},Air);if(t.get({0,Bottom,0})!=Bedrock)return 15;
 auto b=t.get({0,4,0});auto h=t.ray(.5f,7,.5f,0,-1,0);if(!h.hit||h.cell.y!=4||h.type!=b)return 3;
 if(!t.mine(h,4)||t.integrity(h.cell)>=1||t.integrity(h.cell)<=0)return 4;
 t.set({0,10,0},Stone);t.set({0,11,0},Stone);for(int i=0;i<100;++i)t.tick(.05f);if(t.get({0,10,0})!=Air||t.get({0,11,0})!=Air)return 5;
 Hit p{{0,4,0},{0,5,0},{8,15,8},{8,80,8},b,true};if(!t.place(p,Stone,true,4)||t.integrity({0,5,0})!=64.f/4096)return 6;
 auto k=Terrain::chunk({0,5,0});t.rebuild(k,t.chunks.at(k));if(t.chunks.at(k).mesh.empty())return 7;
 std::stringstream ss;if(!t.save(ss))return 8;Terrain restored;if(!restored.load(ss)||restored.get({0,5,0})!=Stone||restored.integrity({0,5,0})!=t.integrity({0,5,0}))return 9;
 world.player={.5f,5.f,2.5f};for(int i=0;i<60;++i)world.step({1,0,0,false,false},1.f/60);if(world.player.z<=2.5f)return 10;
 std::cout<<"36 flat columns; exact bedrock, stone, grass strata; bounded XYZ chunks, exact micro matter, structural propagation, greedy meshes, saves and player physics passed\n";
}
