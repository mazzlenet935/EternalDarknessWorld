#include "HandActions.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
 using namespace edw::items;
 if(std::size(catalog)!=CatalogCount||Count!=50||CatalogCount!=58)return 1;
 for(int i=Count;i<Bow-Base;++i)if(!get(Base+i)||get(Base+i)->kind!=Kind::Material)return 22;
 for(int i=0;i<Count;++i){auto r=uv(Base+i);if(r.x0<0||r.y0<0||r.x1>1||r.y1>1||r.x0>=r.x1||r.y0>=r.y1)return 2;}
 if(get(Bow)->kind!=Kind::Weapon||get(Arrow)->kind!=Kind::Ammo)return 23;
 if(adventure::category(Bow)!=adventure::Weapons||adventure::category(Arrow)!=adventure::Projectiles)return 24;
 World w(true);auto& t=*w.terrain;adventure::Bag b;b.rpgItems.init();
 if(b.rpgItems.yen!=100||b.rpgItems.count(210)!=3)return 3;
 b.rpgItems.init();if(b.rpgItems.yen!=100)return 4;
 if(!b.rpgItems.grant(218,2))return 5;
 std::vector<int> rings;for(auto [id,n]:b.rpgItems.stock)if(index(id)==18){rings.push_back(id);if(n!=1||!valid(id)||id<InstanceBase)return 6;}
 if(rings.size()!=3)return 7;
 if(b.rpgItems.equip(1,rings[0])||!b.rpgItems.equip(0,rings[0])||!b.rpgItems.equip(0,rings[1])||b.rpgItems.equipped(rings[0]))return 8;
 auto base=rpg::Progression{}.stats(),s=b.rpgItems.stats(base);if(s.criticalRate!=base.criticalRate+4||s.chiMax!=base.chiMax+8)return 9;
 b.syncStorage(t);if(b.storageIndex(rings[1])!=-1||b.storageIndex(rings[0])<0)return 10;
 PlayerVitals v;float hp=5;if(!b.rpgItems.consume(210,hp,20,v)||hp!=13||b.rpgItems.count(210)!=2)return 11;
 hp=20;if(b.rpgItems.consume(210,hp,20,v)||b.rpgItems.count(210)!=2)return 12;
 v.mana=20;if(!b.rpgItems.consume(207,hp,20,v)||v.mana!=50)return 13;
 if(!b.rpgItems.grant(Bow)||!b.rpgItems.grant(Arrow,16)||!b.rpgItems.take(Arrow)||b.rpgItems.count(Arrow)!=15)return 25;
 b.equipShortcut(2,210);std::stringstream ss;b.save(ss);adventure::Bag copy;if(!copy.load(ss)||copy.hot!=b.hot||copy.rpgItems.worn!=b.rpgItems.worn||copy.rpgItems.stock!=b.rpgItems.stock||copy.rpgItems.yen!=100)return 14;
 adventure::HandGesture g;g.down(210);if(g.tick(.5f)!=adventure::HandEvent::None||g.tick(.5f)!=adventure::HandEvent::Consume||g.tick(1)!=adventure::HandEvent::None)return 15;
 std::stringstream legacy;legacy<<"EDW_BAG_4 2 0 0 1 3 18 21 22 23 24\n0\n1";for(int i=0;i<90;++i)legacy<<" 0";adventure::Bag old;if(!old.load(legacy)||old.rpgItems.starter)return 16;
 std::vector<adventure::Drop> drops{{Yen,10,w.player,2,0},{218,1,w.player,2,0}};adventure::updateDrops(t,drops,w.player,0,&copy);if(!drops.empty()||copy.rpgItems.yen!=110||copy.rpgItems.stock.size()!=b.rpgItems.stock.size()+1)return 17;
 std::cout<<"50 icon regions, rare unique IDs, compatible equipment, actual stat effects, potion hold/consumption, yen pickup and legacy migration passed\n";
}
