#pragma once
#include "World.h"
#include "CombatCore.h"
#include "ItemArchitecture.h"
#include <functional>
namespace edw::adventure {
enum Item:int {Empty=0,Pick=18,Axe,Shovel,Sword,Magic,Berries,Campfire,ItemCount=26};
enum Category:int {All,Blocks,Food,Weapons,Tools,Equipment,Materials,Objects,Drinks,Skills,Construction,Projectiles};
inline constexpr int GearBase=1000;
inline int gearId(int slot,int variant,int color){return GearBase+slot*8192+variant*10+color;}
inline bool gear(int id){if(id<GearBase||id>=GearBase+17*8192)return false;int v=(id-GearBase)%8192;return v/10>0&&v/10<=512&&v%10<=8;}
inline int gearSlot(int id){return (id-GearBase)/8192;}
inline int gearVariant(int id){return (id-GearBase)%8192/10;}
inline int gearColor(int id){return (id-GearBase)%10;}
inline bool validItem(int id){return (id>=0&&id<ItemCount&&id!=voxel::Bedrock)||gear(id)||items::valid(id);}
inline constexpr const char* categories[]={"TODOS","ESTRUCTURAS","COMESTIBLES","ARMAS","HERRAMIENTAS","EQUIPO","MATERIALES","OBJETOS","BEBIDAS","HABILIDADES","CONSTRUCCION","PROYECTILES"};
inline bool block(int id){return id>0&&voxel::validBlock(id)&&id!=voxel::Bedrock;}
struct Classification {
 Category group;
 const char* subtype;
 std::string label()const{return std::string(categories[group])+" / "+subtype;}
 bool transferable()const{return group!=Skills&&group!=All;}
};
inline Classification fixtureClass(int kind){return {Blocks,kind?"MANIQUIES":"SASTRERIA"};}
inline Classification classify(int id){
 if(items::fixture(id))return fixtureClass(id-items::Table);

 if(gear(id))return {Equipment,gearSlot(id)<4||gearSlot(id)==16?"ROPA":"ACCESORIOS"};
 if(block(id))return {Materials,"TERRENO"};
 if(auto d=items::get(id)){
    using K=items::Kind;
    switch(d->kind){
      case K::Weapon:return {Weapons,"ARCOS"};
      case K::Ammo:return {Projectiles,"FLECHAS"};
      case K::Material:return {Materials,id>=items::Base+50&&id<items::Base+items::CatalogCount?"CONSTRUCCION":"RECURSOS"};
      case K::Health:return items::index(id)==11?Classification{Objects,"CURACION"}:Classification{Drinks,"VIDA"};
      case K::Chi:return {Drinks,"CHI"};
      case K::Stamina:return {Drinks,"RESISTENCIA"};
      case K::Rune:return {Equipment,"RUNAS"};
      case K::Talisman:return {Equipment,"TALISMANES"};
      case K::Ring:return {Equipment,"ANILLOS"};
      case K::Manual:return {Objects,"MANUALES"};
      case K::Quest:return {Objects,"MISION"};
      case K::Currency:return {Objects,"MONEDA"};
      case K::Artifact:return {Objects,"ARTEFACTOS"};
    }
 }
 switch(id){
    case Pick:return {Tools,"MINERIA"};
    case Axe:return {Tools,"TALA"};
    case Shovel:return {Tools,"EXCAVACION"};
    case Sword:return {Weapons,"ESPADAS"};
    case Magic:return {Skills,"MAGIA"};
    case Berries:return {Food,"FRUTAS"};
    case Campfire:return {Blocks,"CAMPAMENTO"};
    default:return {All,"VACIO"};
 }
}
inline int category(int id){return classify(id).group;}
inline const char* name(int id){if(auto d=items::get(id))return d->name;if(gear(id)){static const char* slots[]={"CAMISA","PANTALON","ZAPATOS","FALDA","PELO","OREJAS","COLA","ALAS","SOMBRERO","ADORNO CABEZA","ADORNO CUERPO","MOCHILA","ESCOBA","CAPA","CINTURON","COLLAR","CONJUNTO"};return slots[gearSlot(id)];}if(voxel::validBlock(id))return id?voxel::names[id]:"MANO VACIA";switch(id){case Pick:return "PICO";case Axe:return "HACHA";case Shovel:return "PALA";case Sword:return "ESPADA";case Magic:return "ORBE ESPIRITUAL";case Berries:return "BAYAS";case Campfire:return "HOGUERA C.A.M.P.";default:return "VACIO";}}
inline double count(const voxel::Terrain& t,int id){return block(id)?double(t.stock[id])/voxel::Units:id==Berries?t.food:id>=Pick&&id<=Magic?1:id==Campfire?(t.campfireAvailable?1:0):0;}
inline bool available(const voxel::Terrain& t,int id){if(id<=0||id>=ItemCount||t.smooth&&(block(id)||id==Campfire))return false;return category(id)!=All&&!gear(id)&&(id==Campfire?t.campfireAvailable:(t.creative||count(t,id)>0));}
inline int heldItem(const voxel::Terrain& t,int item){return available(t,item)?item:Empty;}
inline bool canMineWith(int id){return id==Empty||block(id)||(id>=Pick&&id<=Shovel);}
inline bool canPlaceWith(const voxel::Terrain& t,int id){return !t.smooth&&block(id)&&available(t,id);}
inline bool canFightWith(int id){return id==Empty||block(id)||gear(id)||(id>=Pick&&id<=Campfire);}
inline int toolFor(int id){return id>=Pick&&id<=Shovel?id-Pick+1:0;}
struct Load {
 float kg=0,litres=0;
 bool fits()const{return kg<=24.001f&&litres<=36.001f;}
 Load operator+(Load b)const{return {kg+b.kg,litres+b.litres};}
 Load times(float n)const{return {kg*n,litres*n};}
};
inline Load physical(int id){
 // Terrain stock and bulk building supplies are accounted in the construction reserve.
 if(!id||id==Magic||id==items::Yen||block(id)||(id>=items::Base+50&&id<=items::Base+52))return {};
 if(gear(id))return gearSlot(id)==2?Load{1.2f,4}:Load{.65f,2.5f};
 if(id==Pick)return {2.8f,4};
 if(id==Axe||id==Shovel)return {2.1f,4};
 if(id==items::Bow)return {1.1f,3.f};
 if(id==items::Arrow)return {.04f,.09f};
 if(id==Sword)return {1.35f,2.8f};
 if(id==Berries)return {.05f,.08f};
 if(id==Campfire)return {4,9};
 switch(category(id)){
    case Drinks:return {.4f,.5f};
    case Materials:return {.32f,.35f};
    case Equipment:return {.12f,.15f};
    default:return {.25f,.45f};
 }
}
struct Bag {
 static constexpr int Slots=9;
 std::array<int,Slots> hot{Empty,Empty,voxel::Grass,voxel::Stone,Pick,Sword,Magic,Berries,Campfire};
 static constexpr int BagSize=18,MaxBags=5;
 std::array<int,BagSize*MaxBags> storage{};int backpacks=1;
 int selected=2,tab=All,pending=0,page=0;float shown=0;std::unordered_map<int,int> equipment;items::Inventory rpgItems;
 int missingTools=0;
 static bool tool(int id){return id>=Pick&&id<=Sword;}
 bool missing(int id)const{return tool(id)&&(missingTools&(1<<(id-Pick)));}
 int units(const voxel::Terrain& t,int id)const{if(missing(id))return 0;if(items::get(id))return rpgItems.count(id);if(!gear(id))return int(count(t,id));auto it=equipment.find(id);return it==equipment.end()?0:it->second;}
 int usable(const voxel::Terrain& t,int id)const{if(missing(id))return Empty;return items::get(id)?(rpgItems.count(id)>0&&!rpgItems.equipped(id)?id:Empty):gear(id)?(units(t,id)>0?id:Empty):heldItem(t,id);}
 bool canDrawBow()const{return rpgItems.count(items::Bow)>0&&rpgItems.count(items::Arrow)>0;}
 bool spendArrow(){
    if(!canDrawBow()||!rpgItems.take(items::Arrow))return false;
    if(!rpgItems.count(items::Arrow)){
        for(int& slot:hot)if(slot==items::Arrow)slot=Empty;
        for(int& slot:storage)if(slot==items::Arrow)slot=Empty;
    }
    return true;
 }
 void collect(int id,int n=1){if(gear(id)&&n>0)equipment[id]=std::min(999,equipment[id]+n);}
 int item()const{return hot[selected];}
 int held(const voxel::Terrain& t)const{return usable(t,item());}
 int left(const voxel::Terrain& t)const{return usable(t,hot[0]);}
 int right(const voxel::Terrain& t)const{return selected>=2?held(t):usable(t,hot[1]);}
 // Pickup only assigns a shortcut. The bag remains the sole owner of the stack.
 void shortcutForPickup(const voxel::Terrain& t,int id){
    if(!id||!usable(t,id)||!validItem(id))return;
    int freeSlot=-1,existing=-1;
    for(int i=0;i<Slots;++i){
        if(hot[i]==id){existing=i;break;}
        if(freeSlot<0&&!usable(t,hot[i]))freeSlot=i;
    }
    if(freeSlot<0)return;
    if(existing>=0){
        // Bring a stored shortcut into a free hand, but keep active hands and stacks stable.
        if(freeSlot>=2||existing<2||existing==selected)return;
        hot[existing]=Empty;
    }
    hot[freeSlot]=id;
    if(freeSlot<2&&selected>=2&&!held(t))selected=freeSlot;
 }
 bool nextTool(){for(int i=1;i<=Slots;++i){int j=(selected+i)%Slots;if(toolFor(hot[j])){select(j);return true;}}return false;}
 void clearSelected(){hot[selected]=Empty;pending=0;shown=3;}
 void select(int i){selected=(i%Slots+Slots)%Slots;shown=3;}
 void assign(int i,int id){if(i<0||i>=Slots||!validItem(id))return;hot[i]=id;select(i);pending=0;}
 void equipShortcut(int i,int id){if(i<0||i>=Slots||!validItem(id))return;if((id>=Pick&&id<=Magic)||id==Campfire||id>=items::InstanceBase){for(int j=0;j<Slots;++j)if(j!=i&&hot[j]==id)hot[j]=Empty;}assign(i,id);}
 std::vector<int> items(const voxel::Terrain& t)const{std::vector<int> v;for(int i=1;i<ItemCount;++i)if(usable(t,i)&&(tab==All||category(i)==tab))v.push_back(i);if(tab==All||tab==Equipment){std::vector<int> g;for(auto [id,n]:equipment)if(n>0)g.push_back(id);std::sort(g.begin(),g.end());v.insert(v.end(),g.begin(),g.end());}
 auto start=v.size();for(auto [id,n]:rpgItems.stock)if(n>0&&(tab==All||tab==category(id)))v.push_back(id);
 std::sort(v.begin()+start,v.end());return v;}
 Load loadAt(int page,int skip=-1)const{
    Load sum;
    if(page<0||page>=backpacks)return sum;
    for(int j=page*BagSize;j<(page+1)*BagSize;++j)if(j!=skip&&storage[j]){
        int id=storage[j];
        int count=id==Berries?foodCount:items::get(id)?rpgItems.count(id):gear(id)?(equipment.contains(id)?equipment.at(id):0):1;
        sum=sum+physical(id).times(float(count));
    }
    return sum;
 }
 int foodCount=0;
 bool room(int id,int n)const{
    if(id==items::Yen)return true;
    int i=storageIndex(id);
    Load extra=physical(id).times(float(n));
    if(i>=0)return (loadAt(i/BagSize)+extra).fits();
    for(int j=0;j<backpacks*BagSize;++j)if(!storage[j]&&(loadAt(j/BagSize)+extra).fits())return true;
    return backpacks<MaxBags&&extra.fits();
 }
 bool addBackpack(){if(backpacks>=MaxBags)return false;++backpacks;return true;}
 bool validStorage(int i)const{return i>=0&&i<backpacks*BagSize;}
 bool swapStorage(int a,int b){if(!validStorage(a)||!validStorage(b))return false;std::swap(storage[a],storage[b]);
    if(a/BagSize!=b/BagSize&&(!loadAt(a/BagSize).fits()||!loadAt(b/BagSize).fits())){
        std::swap(storage[a],storage[b]);return false;
    }
    return true;}
 int storageIndex(int id)const{for(int i=0;i<backpacks*BagSize;++i)if(storage[i]==id)return i;return -1;}
 void syncStorage(const voxel::Terrain& t){
    foodCount=t.food;
    auto owned=[&](int id){if(missing(id))return false;return items::get(id)?rpgItems.count(id)>0&&!rpgItems.equipped(id):gear(id)?units(t,id)>0:available(t,id);};
    std::unordered_set<int> present;for(auto& id:storage){if(!id||!owned(id)||!present.insert(id).second)id=Empty;}
    auto add=[&](int id){if(!owned(id)||present.contains(id))return;auto end=storage.begin()+backpacks*BagSize;auto it=storage.begin();
        auto extra=physical(id).times(float(units(t,id)));
        while(it!=end&&(*it||!(loadAt(int(it-storage.begin())/BagSize)+extra).fits()))++it;
        if(it==end){
           // Preserve oversized legacy stacks without deleting inventory.
           if(!extra.fits()||!addBackpack()){it=std::find(storage.begin(),end,Empty);if(it==end)return;}
        }*it=id;present.insert(id);};
    for(int id=1;id<ItemCount;++id)add(id);std::vector<int> ordered;for(auto [id,n]:equipment)if(n>0)ordered.push_back(id);std::sort(ordered.begin(),ordered.end());for(int id:ordered)add(id);ordered.clear();for(auto [id,n]:rpgItems.stock)if(n>0&&!rpgItems.equipped(id))ordered.push_back(id);std::sort(ordered.begin(),ordered.end());for(int id:ordered)add(id);
 }
 bool grantRpg(const voxel::Terrain& t,int id,int n=1){
    auto d=items::get(id);if(!d||n<=0)return false;if(d->kind==items::Kind::Currency)return rpgItems.grant(id,n);
    syncStorage(t);int free=0;for(int x:storage)if(!x)++free;
    int needed=items::unique(d->kind)?n:rpgItems.count(id)?0:1;
    if(needed>free||(!items::unique(d->kind)&&!room(id,n)))return false;
    if(items::unique(d->kind)){
        auto trial=*this;
        if(!trial.rpgItems.grant(id,n))return false;
        trial.syncStorage(t);
        for(auto [key,q]:trial.rpgItems.stock)if(!rpgItems.count(key)){
            int idx=trial.storageIndex(key);if(idx<0||!trial.loadAt(idx/BagSize).fits())return false;
        }
        *this=std::move(trial);return true;
    }
    if(!rpgItems.grant(id,n))return false;syncStorage(t);return true;
 }
 bool replaceClothing(int next,int previous){if(!gear(next)||next==previous)return false;auto i=equipment.find(next);if(i==equipment.end()||i->second<=0)return false;if(--i->second==0)equipment.erase(i);if(gear(previous))collect(previous);return true;}
 bool save(std::ostream& o)const{o<<"EDW_BAG_6 "<<selected<<' '<<missingTools;for(int id:hot)o<<' '<<id;o<<'\n'<<equipment.size()<<'\n';for(auto [id,n]:equipment)if(n>0)o<<id<<' '<<n<<'\n';o<<backpacks;for(int id:storage)o<<' '<<id;o<<'\n';return rpgItems.save(o);}
 bool load(std::istream& i){std::string tag;int s;std::array<int,Slots> a{};if(!(i>>tag>>s))return false;
   int absent=0;
   if(tag=="EDW_BAG_6"){if(!(i>>absent)||absent<0||absent>15)return false;tag="EDW_BAG_5";}
   if(tag=="EDW_BAG_1"){if(s<0||s>=8)return false;std::array<int,8> old{};for(int& n:old)if(!(i>>n)||n<0||n>=Campfire||n==voxel::Bedrock)return false;
     // Old shortcuts were not equipped hands. Keep the selected item and six others.
     int skip=s==7?6:7;int j=2;int translated=2;for(int k=0;k<8;++k)if(k!=skip){if(k==s)translated=j;a[j++]=old[k];}s=translated;
   }else if(tag=="EDW_BAG_2"||tag=="EDW_BAG_3"||tag=="EDW_BAG_4"||tag=="EDW_BAG_5"){if(s<0||s>=Slots)return false;for(int& n:a)if(!(i>>n)||!validItem(n))return false;}else return false;
   std::unordered_map<int,int> g;if(tag=="EDW_BAG_3"||tag=="EDW_BAG_4"||tag=="EDW_BAG_5"){size_t count;if(!(i>>count)||count>10000)return false;for(size_t j=0;j<count;++j){int id,n;if(!(i>>id>>n)||!gear(id)||n<=0||n>999)return false;g[id]=n;}}std::array<int,BagSize*MaxBags> cells{};int bags=1;if(tag=="EDW_BAG_4"||tag=="EDW_BAG_5"){if(!(i>>bags)||bags<1||bags>MaxBags)return false;for(auto& id:cells)if(!(i>>id)||!validItem(id))return false;}items::Inventory itemData;if(tag=="EDW_BAG_5"&&!itemData.load(i))return false;for(int& id:a)if(items::get(id)&&(!itemData.count(id)||itemData.equipped(id)))id=0;for(int& id:cells)if(items::get(id)&&(!itemData.count(id)||itemData.equipped(id)))id=0;rpgItems=std::move(itemData);equipment=std::move(g);hot=a;missingTools=absent;selected=s;storage=cells;backpacks=bags;return true;}

};
inline const char* mobName(size_t i,bool hostile){static const char* n[]={"AKARI","REN","YUNA","KAITO","MEI","HARU"};return hostile?"SOMBRA ERRANTE":n[i%6];}
inline bool armed(const voxel::Terrain& t,size_t i){return i<t.mobs.size()&&(t.mobs[i].kind==3?(i%7!=0):(i%6==2));}
inline void populate(voxel::Terrain& t){
 if(!t.mobs.empty())return;
 for(int i=0;i<12;++i){float a=i*6.2831853f/12,r=i<6?12.f:23.f;float x=std::cos(a)*r,z=std::sin(a)*r;float y=t.floorBelow(x,voxel::Top,z);t.mobs.push_back({x,y,z,a,20,uint8_t(i<6?0:3)});}
}
inline status::ProcList meleeProcs(int item,float charge){status::ProcList p;
 if(item==Sword)p.add(status::Bleed,charge>.65f?.70f:.22f);
 else if(item==Empty&&charge>.65f)p.add(status::Stun,.55f);
 else if(toolFor(item)&&charge>.65f)p.add(status::Slow,.50f);
 return p;}
inline status::ProcList magicProcs(const items::Inventory& inv,float charge){status::ProcList p;p.add(status::Mark,charge>.65f?.75f:.30f);
 // Equipped runes add one of each effect, not one roll per duplicated rune.
 bool seal=false,slow=false,blind=false,vulnerable=false;for(int id:inv.worn){switch(items::index(id)){case 1:seal=true;break;case 39:slow=true;break;case 38:blind=true;break;case 49:vulnerable=true;break;default:break;}}
 if(seal)p.add(status::ChiSeal,.35f);if(slow)p.add(status::Slow,.45f);if(blind)p.add(status::Blind,.30f);if(vulnerable)p.add(status::Vulnerable,.40f);return p;}
inline bool saveActors(std::ostream& o,const voxel::Terrain& t,const status::State& player){
 o<<"EDW_ACTORS_1 "<<t.mobs.size()<<'\n';if(!player.save(o))return false;
 for(auto& m:t.mobs){o<<m.x<<' '<<m.y<<' '<<m.z<<' '<<m.phase<<' '<<m.hp<<' '<<int(m.kind)<<' '<<m.yaw<<' '<<m.attack<<' '<<m.respawn<<' '<<m.angry<<'\n';if(!m.profile.save(o)||!m.statuses.save(o))return false;}return bool(o);
}
inline bool loadActors(std::istream& i,voxel::Terrain& t,status::State& player){
 std::string tag;size_t count;status::State p;if(!(i>>tag>>count)||tag!="EDW_ACTORS_1"||count>256||!p.load(i))return false;
 std::vector<voxel::Mob> mobs;for(size_t k=0;k<count;++k){voxel::Mob m{};int kind;if(!(i>>m.x>>m.y>>m.z>>m.phase>>m.hp>>kind>>m.yaw>>m.attack>>m.respawn>>m.angry)||!std::isfinite(m.x)||!std::isfinite(m.y)||!std::isfinite(m.z)||!std::isfinite(m.phase)||!std::isfinite(m.hp)||!std::isfinite(m.yaw)||!std::isfinite(m.attack)||!std::isfinite(m.respawn)||!t.surfaceField.inside(m.x,m.z)||m.y<surfaceworld::Terrain::bottom||m.y>voxel::Top||m.hp<0||m.hp>10000||m.attack<0||m.respawn<0||m.respawn>21||(kind!=0&&kind!=3)||!m.profile.load(i)||!m.statuses.load(i))return false;m.kind=uint8_t(kind);m.hp=std::min(m.hp,m.profile.stats().healthMax);mobs.push_back(m);}
 t.mobs=std::move(mobs);player=p;return true;
}
inline bool clearAt(const voxel::Terrain& t,float x,float y,float z){
 for(float a:{-.25f,.25f})for(float b:{-.25f,.25f})for(float h:{.08f,.7f,1.4f})if(t.solidAt(x+a,y+h,z+b))return false;
 return true;
}
inline void updateMobs(voxel::Terrain& t,Vec player,float dt,bool immune=false,float defense=0,float damageMultiplier=1.f,const std::function<void(size_t,float)>& onHit={},const std::function<void(size_t)>& onDotDefeat={},const std::function<void(const status::Step&)>& onDotDamage={},const std::function<Vec(size_t)>& choosePlayer={}){
 for(size_t i=0;i<t.mobs.size();++i){auto& m=t.mobs[i];
   if(m.hp<=0){m.respawn+=dt;if(m.respawn>=20){float a=i*6.2831853f/(t.smooth?6:12),r=m.kind==0?12.f:23.f;m.x=std::cos(a)*r;m.z=std::sin(a)*r;
       if(t.surfaceField.rules.type==worlds::Type::Story&&i<6){auto site=worlds::storySite(i);m.x=site.first;m.z=site.second;}
       m.y=t.floorBelow(m.x,voxel::Top,m.z);m.hp=m.profile.stats().healthMax;m.angry=false;m.statuses.clear();m.respawn=0;}continue;}
   auto tick=m.statuses.tick(dt,m.hp,m.profile.stats());if(tick.damage>0&&onDotDamage)onDotDamage(tick);if(m.hp<=0){m.statuses.clear();if(tick.lethalSource==status::Player&&onDotDefeat)onDotDefeat(i);continue;}
   auto fluid=t.fluidAt(m.x,m.y+.08f,m.z);if(fluid==voxel::Acid||fluid==voxel::Lava){m.hp=std::max(0.f,m.hp-dt*(fluid==voxel::Acid?6.f:8.f)*(1.f-combat::percent(m.profile.stats().elementResist,80)));if(m.hp<=0){m.statuses.clear();continue;}if(fluid==voxel::Lava)m.statuses.apply(status::Burn,4,.8f,status::Environment,status::Policy::Refresh);else m.statuses.apply(status::Poison,6,.5f,status::Environment,status::Policy::Refresh);}else if(fluid==voxel::Water)m.statuses.remove(status::Burn);m.attack=std::max(0.f,m.attack-dt);m.phase+=dt;
   if(choosePlayer)player=choosePlayer(i);
   float dx=player.x-m.x,dz=player.z-m.z,dist=std::hypot(dx,dz);bool chase=!t.creative&&!m.statuses.has(status::Dominated)&&(m.kind==3||m.angry)&&dist<14&&std::abs(player.y-m.y)<4;
   float angle=chase?std::atan2(dx,dz):m.phase*.30f+float(i)*1.1f;float speed=(chase?2.25f:.65f)*std::abs(m.statuses.movement());if(m.statuses.has(status::Confusion))angle+=3.14159265f;
   if(t.surfaceField.rules.type==worlds::Type::Story&&i<6&&!chase){
       // The guide stays at the entrance. The sentries follow fixed patrols.
       if(i==0)speed=0;
       else{
           auto home=worlds::storySite(i);
           float goalX=home.first+(i<3?2.f:4.f)*std::sin(m.phase*.45f);
           float goalZ=home.second+1.6f*std::cos(m.phase*.45f);
           angle=std::atan2(goalX-m.x,goalZ-m.z);
           if(std::hypot(goalX-m.x,goalZ-m.z)<.12f)speed=0;
       }
   }
   if(chase&&dist<1.55f){speed=0;if(m.statuses.canAttack()&&m.attack<=0&&std::abs(player.y-m.y)<1.5f){if(!t.creative&&!immune&&t.health>0){float base=(armed(t,i)&&m.statuses.canAttack()?3.5f:2.f)+m.profile.stats().damage-1.f;if(onHit)onHit(i,base);else{auto target=rpg::Progression{}.stats();target.defense=defense;auto hit=combat::resolve(base,combat::School::Physical,m.profile.stats(),target,{0,1,1,1},false,false,nullptr,100,1,damageMultiplier);t.health=std::max(0.f,t.health-hit.damage);}}m.attack=1.1f;}}
   if(t.smooth){float floor=t.floorBelow(m.x,m.y+.15f,m.z);if(floor<m.y)m.y=std::max(floor,m.y-5.f*dt);}
   float oldX=m.x,oldZ=m.z; m.yaw=angle;
   for(float turn:{0.f,.9f,-.9f,1.8f,-1.8f}){float nx=m.x+std::sin(angle+turn)*dt*speed,nz=m.z+std::cos(angle+turn)*dt*speed;
      if(t.smooth?!t.surfaceField.inside(nx,nz,1):(nx<voxel::Min+1||nx>voxel::Max-1||nz<voxel::Min+1||nz>voxel::Max-1))continue;float y=t.floorBelow(nx,m.y+.6f,nz);
      if(std::abs(y-m.y)<=1.01f&&clearAt(t,nx,y,nz)){m.x=nx;m.y=y;m.z=nz;break;}}
   float distMoved=std::hypot(m.x-oldX,m.z-oldZ);m.gait+=distMoved/(chase?1.05f:.7f);m.motion+=(std::clamp(distMoved/(dt*std::max(.01f,speed)),0.f,1.f)*(speed>0)-m.motion)*std::min(1.f,dt*9);m.run+=(float(chase)-m.run)*std::min(1.f,dt*6);
 }
}
struct Drop{int id;int64_t units;Vec p;float age=0,vy=0;float vx=0,vz=0;bool lifted=false,thrown=false;Vec previous{};float launchCharge=0;};
inline bool dropSelected(voxel::Terrain& t,std::vector<Drop>& drops,int id,Vec p,float yaw,Bag* bag=nullptr){
 if(!classify(id).transferable()||id==items::Yen)return false;
 int64_t n=1;int loose=id;
 p.y+=.65f;
 for(int i=0;i<10;++i){
    p.x+=std::sin(yaw)*.19f;p.z+=std::cos(yaw)*.19f;
    if((!t.smooth&&(p.x<voxel::Min+.2f||p.x>voxel::Max-.2f||p.z<voxel::Min+.2f||p.z>voxel::Max-.2f))||t.solidAt(p.x,p.y,p.z))return false;
 }
 if(block(id)){n=t.creative?voxel::Units:std::min<int64_t>(voxel::Units,t.stock[id]);if(n<=0)return false;if(!t.creative)t.stock[id]-=n;}
 else if(id==Berries){if(!t.creative&&t.food<=0)return false;if(!t.creative)--t.food;}
 else if(!bag||!bag->usable(t,id))return false;
 else if(gear(id)){if(--bag->equipment[id]==0)bag->equipment.erase(id);}
 else if(Bag::tool(id))bag->missingTools|=1<<(id-Pick);
 else if(items::get(id)){if(!bag->rpgItems.take(id))return false;loose=items::Base+items::index(id);}
 else if(id==Campfire)t.campfireAvailable=false;
 else return false;
 drops.push_back({loose,n,p,0,1.5f});
 if(bag){if(!bag->usable(t,id))for(int& slot:bag->hot)if(slot==id)slot=Empty;bag->syncStorage(t);}
 return true;
}
inline void updateDrops(voxel::Terrain& t,std::vector<Drop>& drops,Vec player,float dt,Bag* bag=nullptr){
 for(auto& d:drops){
    if(d.lifted)continue;
    d.previous=d.p;d.age+=dt;
    int steps=std::max(1,int(std::ceil(dt*120)));
    for(int k=0;k<steps;++k){
    float h=dt/steps;
    d.vy-=9.81f*h;float y=d.p.y+d.vy*h;
    float x=d.p.x+d.vx*h,z=d.p.z+d.vz*h;
    if(t.solidAt(x,d.p.y,z)||(!t.smooth&&(std::abs(x)>47.8f||std::abs(z)>47.8f)))d.vx=d.vz=0;
    else{d.p.x=x;d.p.z=z;}
    if(t.solidAt(d.p.x,y-.1f,d.p.z)){d.vy=0;d.vx*=.89f;d.vz*=.89f;}else d.p.y=y;}
    if(d.p.y<(t.smooth?surfaceworld::Terrain::bottom:float(voxel::Bottom)))d.age=301;
 }
 for(auto it=drops.begin();it!=drops.end();){auto& d=*it;if(d.lifted){++it;continue;}if(!classify(d.id).transferable()){it=drops.erase(it);continue;}
    if(d.age>1.f&&std::hypot(d.p.x-player.x,d.p.z-player.z)<1.35f&&std::abs(d.p.y-player.y)<1.8f){
       if(bag&&(gear(d.id)||d.id==Berries||Bag::tool(d.id)||d.id==Campfire)){
          bag->syncStorage(t);
          if(!bag->room(d.id,int(d.units))){++it;continue;}
       }
       int firstSerial=bag?bag->rpgItems.serial:0;
       if(Bag::tool(d.id)){
          if(!bag||!bag->missing(d.id)){++it;continue;}
          bag->missingTools&=~(1<<(d.id-Pick));bag->syncStorage(t);
       }else if(d.id==Campfire){
          if(t.campfireAvailable){++it;continue;}t.campfireAvailable=true;
       }else if(block(d.id))t.stock[d.id]+=d.units;else if(d.id==Berries)t.food+=int(d.units);else if(gear(d.id)&&bag)bag->collect(d.id,int(d.units));else if(gear(d.id)){++it;continue;}else if(items::get(d.id)){if(!bag||!bag->grantRpg(t,d.id,int(d.units))){++it;continue;}}
       if(bag&&d.id!=items::Yen){
          if(bag->rpgItems.serial!=firstSerial){
             // Unique loot receives new instance IDs when granted.
             for(int serial=firstSerial;serial<bag->rpgItems.serial;++serial)
                bag->shortcutForPickup(t,items::InstanceBase+serial*items::Count+items::index(d.id));
          }else bag->shortcutForPickup(t,d.id);
       }
       it=drops.erase(it);
    }
    else if(d.age>300)it=drops.erase(it);else ++it;
 }
}
inline bool overlaps(const voxel::Terrain::Placement& p,Vec pos,float radius=.32f,float height=1.7f){
 float x=p.cell.x+p.start.x/16.f,y=p.cell.y+p.start.y/16.f,z=p.cell.z+p.start.z/16.f,s=p.size/16.f;
 return x+s>pos.x-radius&&x<pos.x+radius&&z+s>pos.z-radius&&z<pos.z+radius&&y+s>pos.y+.035f&&y<pos.y+height;
}
}
