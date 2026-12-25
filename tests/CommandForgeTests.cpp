#include "CommandTools.h"
#include <iostream>
using namespace edw;
int main(){
 using namespace commands;using namespace voxel;
 auto a=suggest("/PaRt");if(a.size()!=1||a[0]!="/particle")return 1;
 std::string line="/part";if(!complete(line,0,false)||line!="/particle ")return 2;
 if(suggest(line).size()!=particles().size()||!block("Stone")||*block("Stone")!=Stone||block("bedrock"))return 3;
 line="/effect me bl";a=suggest(line);if(a.size()!=2||a[0]!="bleed"||a[1]!="blind")return 4;
 if(!complete(line,1,true)||line!="/effect me blind ")return 5;
 line="/set stone";if(complete(line,0,true))return 6;
 Terrain t;t.generate();t.creative=true;Editor e;
 if(!e.select(1,{1,5,1})||!e.select(2,{2,6,2}))return 7;
 std::vector<I> cells;if(!e.region(cells)||cells.size()!=8)return 8;
 auto allow=[](I,Block){return true;};
 t.set({1,5,1},Stone);t.matter[{1,5,1}].set(17);t.set({2,5,1},Water);t.fluid[{2,5,1}]=3;
 t.architectural.insert({2,6,2});
 if(e.apply(t,cells,Brick,{},allow)!=7||t.get({2,6,2})!=Air)return 9;
 if(e.replay(t,false,allow)!=7||t.get({1,5,1})!=Stone||t.matter.at({1,5,1}).count()!=1||t.fluidLevel({2,5,1})!=3)return 10;
 if(e.replay(t,true,allow)!=7||t.get({1,5,1})!=Brick)return 11;
 if(e.apply(t,{{0,Bottom,0}},Stone,{},allow)!=0)return 12;
 cells.clear();if(!Editor::sphere(cells,{0,10,0},2,false)||cells.size()!=33)return 13;
 cells.clear();if(!Editor::sphere(cells,{0,10,0},2,true)||cells.size()!=26)return 14;
 e.select(1,{-48,-99,-48});e.select(2,{47,400,47});cells.clear();if(e.region(cells)||!cells.empty())return 15;
 std::array<bool,19> seen{};for(int n:atlasCells){if(n<0||n>=19||seen[n])return 16;seen[n]=true;}
 std::cout<<"Command suggestions, case-insensitivity, context, selection limits, protected cells, microvoxel/fluid undo/redo, spheres and atlas mapping passed\n";
}
