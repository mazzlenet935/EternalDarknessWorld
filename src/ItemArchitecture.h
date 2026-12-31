#pragma once
#include "RpgFoundation.h"
#include "PlayerVitals.h"
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace edw::items {
enum class Rarity {Common,Uncommon,Rare,Epic,Legendary,Mythic};
enum class Kind {Material,Health,Chi,Stamina,Ring,Rune,Talisman,Artifact,Manual,Quest,Currency,Weapon,Ammo};
struct Definition {const char* name;Kind kind;Rarity rarity;int power;};
inline constexpr Definition catalog[]={
 {"ORBE DE SAKURA",Kind::Rune,Rarity::Rare,3},{"ORBE DEL VACIO",Kind::Rune,Rarity::Epic,5},{"CRISTAL VIOLETA",Kind::Material,Rarity::Rare,0},{"ORBE ASTRAL",Kind::Rune,Rarity::Epic,4},{"PERGAMINO ESPIRITUAL",Kind::Manual,Rarity::Uncommon,0},
 {"ELIXIR DEL DRAGON",Kind::Stamina,Rarity::Rare,60},{"POCION DE FERVOR",Kind::Stamina,Rarity::Uncommon,35},{"POCION CHI",Kind::Chi,Rarity::Common,30},{"POCION SAKURA",Kind::Health,Rarity::Uncommon,10},{"YENES",Kind::Currency,Rarity::Common,0},
 {"POCION DE VIDA",Kind::Health,Rarity::Common,8},{"BOTIQUIN",Kind::Health,Rarity::Uncommon,15},{"ELIXIR DEL LOTO",Kind::Health,Rarity::Rare,20},{"MANUAL DE FUERZA",Kind::Manual,Rarity::Uncommon,0},{"MANUAL DE CULTIVO",Kind::Manual,Rarity::Uncommon,0},{"MANUAL DEL DRAGON",Kind::Manual,Rarity::Rare,0},
 {"BRUJULA ASTRAL",Kind::Artifact,Rarity::Rare,0},{"TALISMAN DRAGON",Kind::Talisman,Rarity::Epic,5},{"ANILLO CELESTE",Kind::Ring,Rarity::Rare,4},{"LLAVE DORADA",Kind::Quest,Rarity::Rare,0},
 {"SALVOCONDUCTO",Kind::Quest,Rarity::Uncommon,0},{"GEMA DEL CREPUSCULO",Kind::Material,Rarity::Epic,0},{"RELIQUIA DRAGON",Kind::Talisman,Rarity::Legendary,7},{"BRUJULA DEL VIAJERO",Kind::Artifact,Rarity::Uncommon,0},{"MEDALLON ERRANTE",Kind::Talisman,Rarity::Rare,3},
 {"VORTICE COSMICO",Kind::Rune,Rarity::Legendary,7},{"INCENSARIO CHI",Kind::Artifact,Rarity::Rare,0},{"CARTA SELLADA",Kind::Quest,Rarity::Common,0},{"PASE DE KYOTO",Kind::Quest,Rarity::Uncommon,0},{"TALISMAN PROTECTOR",Kind::Talisman,Rarity::Uncommon,2},
 {"PLUMA OSCURA",Kind::Material,Rarity::Uncommon,0},{"PLUMA FENIX",Kind::Material,Rarity::Epic,0},{"EMBLEMA TIGRE",Kind::Talisman,Rarity::Rare,4},{"ESCAMA AZUL",Kind::Material,Rarity::Rare,0},{"HUEVO MISTERIOSO",Kind::Artifact,Rarity::Epic,0},
 {"LOTO CARMESI",Kind::Material,Rarity::Rare,0},{"PIEDRA VOLCANICA",Kind::Material,Rarity::Uncommon,0},{"RUBI CARMESI",Kind::Material,Rarity::Rare,0},{"PERLA LUNAR",Kind::Rune,Rarity::Epic,5},{"PIEDRA DE VIENTO",Kind::Rune,Rarity::Uncommon,2},
 {"CAMPANA SAGRADA",Kind::Artifact,Rarity::Rare,0},{"ESPEJO LUNAR",Kind::Artifact,Rarity::Epic,0},{"MASCARA KITSUNE",Kind::Talisman,Rarity::Epic,5},{"MASCARA ONI",Kind::Talisman,Rarity::Epic,5},{"RELOJ DEL TIEMPO",Kind::Artifact,Rarity::Legendary,0},
 {"COFRE MISTERIOSO",Kind::Artifact,Rarity::Rare,0},{"MAPA DEL VALLE",Kind::Quest,Rarity::Uncommon,0},{"NUDO SAKURA",Kind::Talisman,Rarity::Rare,3},{"SELLO LUNAR",Kind::Rune,Rarity::Legendary,7},{"CORAZON DEL COSMOS",Kind::Rune,Rarity::Mythic,10},
 {"TRONCO",Kind::Material,Rarity::Common,0},{"PIEDRA",Kind::Material,Rarity::Common,0},{"FIBRA",Kind::Material,Rarity::Common,0},
 {"ARCO",Kind::Weapon,Rarity::Common,0},{"FLECHA",Kind::Ammo,Rarity::Common,0},
 {"MESA DE SASTRERIA",Kind::Material,Rarity::Common,0},{"MANIQUI HOMBRE",Kind::Material,Rarity::Common,0},{"MANIQUI MUJER",Kind::Material,Rarity::Common,0}
};
inline constexpr int Base=200,Count=50,CatalogCount=58,Table=Base+55,Bow=Base+53,Arrow=Base+54,InstanceBase=200000,MaxSerial=10000000,MaxStack=999,Yen=Base+9;
inline constexpr int SlotCount=17; // ring, 8 runes, 8 talismans
inline bool fixture(int id){return id>=Table&&id<Table+3;}
inline int index(int id){if(id>=Base&&id<Base+CatalogCount)return id-Base;if(id>=InstanceBase){int n=id-InstanceBase;if(n/Count>=1&&n/Count<=MaxSerial)return n%Count;}return -1;}
inline const Definition* get(int id){int n=index(id);return n<0?nullptr:&catalog[n];}
inline bool unique(Kind k){return k==Kind::Ring||k==Kind::Rune||k==Kind::Talisman||k==Kind::Artifact;}
inline bool valid(int id){auto d=get(id);return d&&d->kind!=Kind::Currency&&unique(d->kind)==(id>=InstanceBase);}
inline bool consumable(int id){auto d=get(id);return d&&(d->kind==Kind::Health||d->kind==Kind::Chi||d->kind==Kind::Stamina);}
inline bool accepts(int slot,int id){auto d=get(id);return valid(id)&&slot>=0&&slot<SlotCount&&(slot==0?d->kind==Kind::Ring:slot<=8?d->kind==Kind::Rune:d->kind==Kind::Talisman);}
inline const char* rarityName(Rarity r){constexpr const char* n[]={"COMUN","POCO COMUN","RARO","EPICO","LEGENDARIO","MITICO"};return n[int(r)];}
struct Inventory {
 int serial=1;int64_t yen=0;bool starter=false;
 std::unordered_map<int,int> stock;
 std::array<int,SlotCount> worn{};
 int count(int id)const{auto i=stock.find(id);return i==stock.end()?0:i->second;}
 bool equipped(int id)const{return id&&std::find(worn.begin(),worn.end(),id)!=worn.end();}
 bool grant(int id,int n=1){
  auto d=get(id);if(!d||id<Base||id>=Base+CatalogCount||n<=0||n>MaxStack)return false;
  if(d->kind==Kind::Currency){if(yen>1000000000-n)return false;yen+=n;return true;}
  if(unique(d->kind)){if(serial+n>MaxSerial||stock.size()+size_t(n)>10000)return false;for(int j=0;j<n;++j)stock[InstanceBase+serial++*Count+index(id)]=1;return true;}
  if(count(id)>MaxStack-n)return false;stock[id]+=n;return true;
 }
 bool take(int id){if(!count(id)||equipped(id))return false;if(--stock[id]==0)stock.erase(id);return true;}
 bool equip(int slot,int id){if(!accepts(slot,id)||count(id)!=1)return false;for(auto& x:worn)if(x==id)x=0;worn[slot]=id;return true;}
 bool unequip(int slot){if(slot<0||slot>=SlotCount||!worn[slot])return false;worn[slot]=0;return true;}
 void init(){if(starter)return;starter=true;grant(Yen,100);grant(Base+10,3);grant(Base+7,3);grant(Base+6,2);grant(Base+18);grant(Base);grant(Base+29);}
 rpg::Stats stats(rpg::Stats s)const{for(int id:worn){auto d=get(id);if(!d)continue;float p=float(d->power);switch(d->kind){case Kind::Ring:s.criticalRate+=p;s.chiMax+=p*2;break;case Kind::Rune:s.chiDamage+=p*.35f;s.chiRegen+=p*.08f;break;case Kind::Talisman:s.defense+=p;s.elementResist+=p*.5f;break;default:break;}}return s;}
 bool consume(int id,float& hp,float maxHp,PlayerVitals& v,bool creative=false){
  auto d=get(id);if(!consumable(id)||!count(id)||!d)return false;
  float* current=d->kind==Kind::Health?&hp:d->kind==Kind::Chi?&v.mana:&v.energy;
  float mx=d->kind==Kind::Health?maxHp:d->kind==Kind::Chi?v.chiMax:v.staminaMax;
  if(*current>=mx-.001f)return false;
  if(!creative&&!take(id))return false;*current=std::min(mx,*current+d->power);return true;
 }
 bool save(std::ostream& o)const{o<<"EDW_ITEMS_1 "<<serial<<' '<<yen<<' '<<starter<<' '<<stock.size()<<'\n';for(auto [id,n]:stock)o<<id<<' '<<n<<'\n';for(int id:worn)o<<id<<' ';o<<'\n';return bool(o);}
 bool load(std::istream& i){Inventory v;std::string tag;size_t n;if(!(i>>tag>>v.serial>>v.yen>>v.starter>>n)||tag!="EDW_ITEMS_1"||v.serial<1||v.serial>MaxSerial||v.yen<0||v.yen>1000000000||n>10000)return false;
  for(size_t j=0;j<n;++j){int id,q;if(!(i>>id>>q)||!valid(id)||q<1||q>MaxStack||(id>=InstanceBase&&(q!=1||(id-InstanceBase)/Count>=v.serial))||!v.stock.emplace(id,q).second)return false;}
  std::unordered_set<int> seen;for(int j=0;j<SlotCount;++j){int id;if(!(i>>id)||(id&&(!accepts(j,id)||!v.count(id)||!seen.insert(id).second)))return false;v.worn[j]=id;}*this=std::move(v);return true;
 }
};
struct UV {float x0,y0,x1,y1;};
inline UV uv(int id){
 constexpr float xs[]={10,162,313,465,617,769,921,1073,1224,1376,1527};
 constexpr float ys[]={55,212,372,532,691,865};
 int n=index(id);if(n<0||n>=Count)return {};int x=n%10,y=n/10;
 return {(xs[x]+5)/1536.f,(ys[y]+5)/883.f,(xs[x+1]-5)/1536.f,(ys[y+1]-5)/883.f};
}
}
