#include "Blueprints.h"
#include "RenderSettings.h"
#include "World.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
 graphics::Settings g;if(!g.within(50,0,0)||g.within(50.01f,0,0)||g.within(0,51,0)||g.lod(15,2)!=4)return 1;
 g.change(1,1);if(g.entities!=50||!graphics::rightAlt(0x12,true)||graphics::rightAlt(0x12,false)||!graphics::leftAlt(0x12,false))return 2;
 g.change(2,1);std::stringstream gs;g.save(gs);graphics::Settings gg;if(!gg.load(gs)||gg.quality!=1)return 3;
 World w(true,true);auto& t=*w.terrain;building::Site site;building::Plan p;p.p={4,5,4};
 if(!site.valid(p,t,{0,5,0},1.8f)||site.valid(p,t,{4,5,4},1.8f))return 4;
 site.plans.push_back(p);site.sync(t);if(!t.dynamicBoxes.empty()||w.collides(4,5,4))return 5;
 items::Inventory inv;for(int i=0;i<3;++i)inv.grant(building::materialIds[i],p.required()[i]);
 for(int i=0;i<12;++i)if(!site.plans[0].fund(inv,false))return 6;
 if(!site.plans[0].complete()||site.plans[0].fund(inv,false))return 7;
 site.sync(t);if(t.dynamicBoxes.size()!=1||!w.collides(4,5,4)||w.collides(4,5.36f,4))return 8;
 if(std::abs(t.floorBelow(4,6,4)-5.35f)>.001f)return 9;
 building::Plan wall;wall.type=building::Wall;wall.p={4,5.35f,4};
 if(!site.valid(wall,t,{0,5,0},1.8f)||site.valid(p,t,{0,5,0},1.8f))return 10;
 wall.p.y=8;if(site.valid(wall,t,{0,5,0},1.8f))return 11;
 if(site.target({4,7,0},{0,-.4f,.92f},6)<0)return 12;
 std::stringstream ss;site.save(ss);building::Site loaded;if(!loaded.load(ss)||!loaded.plans[0].complete())return 13;
 inv.grant(items::Base);int legacy=items::InstanceBase+items::Count;
 if(!inv.count(legacy)||items::get(legacy)!=&items::catalog[0])return 14;
 std::stringstream is;inv.grant(building::materialIds[0],4);inv.save(is);items::Inventory ii;if(!ii.load(is)||ii.count(building::materialIds[0])!=4)return 15;
 std::cout<<"Render settings, ALT distinction, plan support, funding, collision, persistence and legacy IDs passed\n";
}
