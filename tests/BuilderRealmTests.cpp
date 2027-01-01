#include "Blueprints.h"
#include "RenderSettings.h"
#include "World.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
 using namespace craft;
 auto stock=catalog[0].surface;if(!reshape(stock,F::Board)||stock.finish!=A::Sawn||reshape(stock,F::Stake))return 81;
 if(!compatible(S::Metal,S::Metal,Joint::Weld)||compatible(S::Wood,S::Metal,Joint::Weld)||!compatible(S::Wood,S::Wood,Joint::Nail)||!compatible(S::Metal,S::Textile,Joint::Rivet))return 82;
 for(int type=0;type<building::Count;++type)for(auto& part:building::templateParts(type))if(!valid(building::surfaceId(part.shape)))return 83;
 graphics::Settings g;if(!g.within(50,0,0)||g.within(50.01f,0,0)||g.within(0,51,0)||g.lod(15,2)!=4)return 1;
 g.change(1,1);if(g.entities!=50||!graphics::rightAlt(0x12,true)||graphics::rightAlt(0x12,false)||!graphics::leftAlt(0x12,false))return 2;
 g.change(2,1);std::stringstream gs;g.save(gs);graphics::Settings gg;if(!gg.load(gs)||gg.quality!=1)return 3;
 World w(true,true);auto& t=*w.terrain;building::Site site;building::Plan p;p.p={4,5,4};
 if(!site.valid(p,t,{0,5,0},1.8f)||site.valid(p,t,{4,5,4},1.8f))return 4;
 site.plans.push_back(p);site.sync(t);if(!t.dynamicBoxes.empty()||w.collides(4,5,4))return 5;
 items::Inventory inv;for(int i=0;i<3;++i)inv.grant(building::materialIds[i],p.required()[i]);
 if(!site.plans[0].fund(inv,false)||site.plans[0].paid[1]!=1)return 6;
 if(site.plans[0].fundAll(inv,false)!=8)return 6;
 if(!site.plans[0].complete()||site.plans[0].fund(inv,false))return 7;
 site.sync(t);if(t.dynamicBoxes.size()!=1||!w.collides(4,5,4)||w.collides(4,5.17f,4))return 8;
 if(std::abs(t.floorBelow(4,6,4)-5.16f)>.001f)return 9;
 building::Plan wall;wall.type=building::Wall;wall.p={4,5.16f,2.5f};
 if(!site.valid(wall,t,{0,5,0},1.8f)||site.valid(p,t,{0,5,0},1.8f))return 10;
 wall.p.y=8;if(site.valid(wall,t,{0,5,0},1.8f))return 11;
 if(site.target({4,7,0},{0,-.4f,.92f},6)<0)return 12;
 std::stringstream ss;site.save(ss);building::Site loaded;if(!loaded.load(ss)||!loaded.plans[0].complete())return 13;
 inv.grant(items::Base);int legacy=items::InstanceBase+items::Count;
 if(!inv.count(legacy)||items::get(legacy)!=&items::catalog[0])return 14;
 std::stringstream is;inv.grant(building::materialIds[0],4);inv.save(is);items::Inventory ii;if(!ii.load(is)||ii.count(building::materialIds[0])!=4)return 15;
 for(int t0=0;t0<building::Count;++t0){building::Plan q;q.type=t0;std::array<int,3> cnt{};for(auto piece:building::templateParts(t0))++cnt[piece.material];if(cnt!=q.required())return 16;}
 auto install=[&](building::Plan q){if(!site.valid(q,t,{0,5,0},1.8f))return false;q.fundAll(inv,true);site.plans.push_back(q);site.sync(t);return true;};
 wall.p={4,5.16f,2.5f};wall.type=building::DoorFrame;if(!install(wall))return 17;
 wall.type=building::Wall;wall.rotation=1;wall.p={5.5f,5.16f,4};if(!install(wall))return 18;
 wall.p={2.5f,5.16f,4};if(!install(wall))return 19;
 wall.rotation=0;wall.p={4,5.16f,5.5f};if(!install(wall))return 20;
 if(site.valid(wall,t,{0,5,0},1.8f))return 21;
 auto roof=site.snap(building::Roof,0,{4,6,4},{0,1,0},{4,5.16f,4},1.8f,t);
 if(!roof||std::abs(roof->p.x-4)>.01f||std::abs(roof->p.z-4)>.01f||std::abs(roof->p.y-7.86f)>.01f)return 22;
 if(!install(*roof))return 23;
 building::Plan stair;stair.type=building::Stairs;if(stair.boxes().size()!=12||stair.boxes()[0].w>1.25f||std::abs(stair.boxes().back().h-2.7f)>.001f)return 24;
 std::stringstream old("EDW_BLUEPRINTS_1 1 1\n0 0 4 5 4 4 6 2\n");building::Site migrated;if(!migrated.load(old)||!migrated.plans[0].legacy||!migrated.plans[0].complete()||migrated.plans[0].boxes()[0].w!=2)return 25;
 std::stringstream now;site.save(now);building::Site copy;if(!copy.load(now)||copy.plans.size()!=site.plans.size()||copy.plans[0].legacy)return 26;
 std::stringstream prior("EDW_BLUEPRINTS_3 1 2\n0 0 4 5 4 10 9 4 0\n3 0 4 5.35 2.5 21 0 2 0\n");
 building::Site converted;if(!converted.load(prior)||!converted.plans[0].complete()||std::abs(converted.plans[1].p.y-5.16f)>.001f)return 27;
 for(int type:{building::Foundation,building::Floor})for(bool run:{false,true})for(int hz:{20,60,120}){
     World actor(true,true);auto entrance=converted;
     auto& base=entrance.plans[0];base.type=type;base.paid=base.required();
     for(auto& piece:entrance.plans)piece.p.y+=.025f;
     entrance.sync(*actor.terrain);actor.player={4,5,1.55f};actor.grounded=true;
     Input walk{};walk.forward=1;walk.sprint=run;
     for(int k=0;k<2*hz&&actor.player.z<3.2f;++k)actor.step(walk,1.f/hz);
     if(actor.player.z<3.2f||std::abs(actor.player.y-5.185f)>.03f)return 28;
 }
 std::cout<<"Render settings, ALT distinction, plan support, funding, collision, persistence and legacy IDs passed\n";
}
