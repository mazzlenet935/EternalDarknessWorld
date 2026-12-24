#pragma once
#include "Architecture.h"
namespace edw::camp {
using namespace architecture;
inline bool same(const Cell& a,const Cell& b){return a.type==b.type&&a.bits==b.bits&&a.acidEnergy==b.acidEnergy;}
inline Cell natural(I p){Cell c;c.type=p.y==voxel::Bottom?voxel::Bedrock:p.y<5?(p.y==4?voxel::Grass:voxel::Stone):voxel::Air;if(c.type)c.bits.set();return c;}
inline I shift(I p,I d){return p+d;}
inline bool inRadius(I p,I center){float x=std::abs(p.x-center.x)+.5f,z=std::abs(p.z-center.z)+.5f;return x*x+z*z<=256.f;}
inline bool overlapsRadius(const Piece& p,I c){for(auto q:p.boxes){int x=std::clamp(c.x,voxel::floorDiv(q.lo.x),voxel::floorDiv(q.hi.x-1)),z=std::clamp(c.z,voxel::floorDiv(q.lo.z),voxel::floorDiv(q.hi.z-1));if(inRadius({x,0,z},c))return true;}return false;}
inline void write(voxel::Terrain& t,I p,const Cell& c){Editor::writeCell(t,p,c,false);if(voxel::liquid(c.type)){t.matter.erase(p);t.fluid[p]=uint8_t(std::clamp(int(c.bits.count())/512,1,8));t.enqueue(p);}if(same(c,natural(p)))t.altered.erase(p);}
struct Change{I p;Cell before,after;};
struct Camp {
 bool active=false,visible=true,firePlaced=false;I center{0,5,0},fire{0,5,0};Cells baseline;std::vector<Change> packed;Editor stored;std::string message;
 void sync(voxel::Terrain& t){t.campActive=active;t.campCenter=center;t.campfireAvailable=!firePlaced;}
 bool contains(I p)const{return active&&inRadius(p,center);}
 Vec clampFlight(Vec p)const{float dx=p.x-center.x-.5f,dy=p.y-center.y,dz=p.z-center.z-.5f,d=std::sqrt(dx*dx+dy*dy+dz*dz);if(d>18){float k=18/d;p={center.x+.5f+dx*k,center.y+dy*k,center.z+.5f+dz*k};}return p;}
 Cell original(I p)const{auto it=baseline.find(p);return it==baseline.end()?natural(p):it->second;}
 bool deploy(voxel::Terrain& t,Editor& e,I c,Vec player){
  if(active){message="RETIRA EL C.A.M.P. PRIMERO";return false;}
  c.y=5;if(c.x<voxel::Min+16||c.x>=voxel::Max-16||c.z<voxel::Min+16||c.z>=voxel::Max-16||t.get({c.x,4,c.z})==voxel::Air||t.get(c)!=voxel::Air){message="BUSCA TERRENO LIBRE Y PLANO";return false;}
  for(auto& p:e.pieces)if(overlapsRadius(p,c)){message="HAY ARQUITECTURA PREEXISTENTE";return false;}
  I d{c.x-center.x,c.y-center.y,c.z-center.z};auto moved=stored.pieces;
  auto move=[&](Prism& b){I m{16*d.x,16*d.y,16*d.z};b.lo=b.lo+m;b.hi=b.hi+m;};for(auto& p:moved){for(auto& b:p.boxes)move(b);for(auto& u:p.portals)move(u.hole);}
  Cells coverageCheck;if(!coverage(moved,coverageCheck)||e.pieces.size()+moved.size()>256){message="C.A.M.P. NO CABE";return false;}
  for(auto& k:packed){I p=k.p+d;auto now=readCell(t,p);if(!voxel::inside(p)||p.y<=voxel::Bottom||!inRadius(p,c)||!same(now,k.before)||(k.after.bits.any()&&blocked(t,p,k.after.bits&~now.bits,player))){message="C.A.M.P. BLOQUEADO POR TERRENO O PERSONAJE";return false;}}
  baseline.clear();for(auto p:t.altered)if(inRadius(p,c))baseline[p]=readCell(t,p);
  // Pending pre-camp repairs are restored on withdrawal, not imported into the portable camp.
  for(auto& [p,r]:t.repairs)if(inRadius(p,c))baseline[p]={r.type,r.mask};
  center=c;active=true;fire=c;firePlaced=true;sync(t);
  for(auto& k:packed)write(t,k.p+d,k.after);
  e.pieces.insert(e.pieces.end(),moved.begin(),moved.end());e.undo.clear();e.redo.clear();e.mark(t);e.syncPanels(t);packed.clear();stored.pieces.clear();message="C.A.M.P. COLOCADO";return true;
 }
 bool withdraw(voxel::Terrain& t,Editor& e,Vec player){
  if(!active)return false;std::unordered_set<I,voxel::Hash> cells;for(auto& [p,b]:baseline)cells.insert(p);for(auto p:t.altered)if(contains(p))cells.insert(p);
  std::vector<Change> next;
  for(auto p:cells){auto before=original(p),after=readCell(t,p);if(same(before,after))continue;if(before.bits.any()&&blocked(t,p,before.bits&~after.bits,player)){message="DESPEJA LA ZONA ANTES DE RETIRAR";return false;}next.push_back({p,before,after});}
  stored.pieces.clear();std::vector<Piece> other;for(auto& p:e.pieces){if(overlapsRadius(p,center))stored.pieces.push_back(p);else other.push_back(p);}
  for(auto& k:next)write(t,k.p,k.before);
  // Cancel old repair timers in the area now that its previous terrain is restored.
  for(auto it=t.repairs.begin();it!=t.repairs.end();)if(contains(it->first))it=t.repairs.erase(it);else ++it;
  packed=std::move(next);baseline.clear();active=false;firePlaced=false;sync(t);e.pieces=std::move(other);e.undo.clear();e.redo.clear();e.mark(t);e.syncPanels(t);message="C.A.M.P. GUARDADO";return true;
 }
 bool breakFire(voxel::Terrain& t){if(!active||!firePlaced)return false;firePlaced=false;sync(t);message="HOGUERA RECUPERADA";return true;}
 bool placeFire(voxel::Terrain& t,Editor& e,I p,Vec player){
   if(firePlaced){message="RECUPERA LA HOGUERA PRIMERO";return false;}
   if(!voxel::inside(p)||p.y<=voxel::Bottom||t.get(p)!=voxel::Air||!t.solidAt(p.x+.5f,p.y-.035f,p.z+.5f)){message="BUSCA UNA SUPERFICIE LIBRE";return false;}
   if(active&&contains(p)){fire=p;firePlaced=true;sync(t);message="HOGUERA RECOLOCADA / RADIO SIN CAMBIOS";return true;}
   if(!active){if(!deploy(t,e,p,player))return false;fire=p;sync(t);return true;}
   // A relocation is transactional, including overlapping territories and architecture.
   auto trial=t;auto editor=e;Camp next=*this;
   if(!next.withdraw(trial,editor,player)||!next.deploy(trial,editor,p,player)){message=next.message;return false;}
   if(trial.get(p)!=voxel::Air||!trial.solidAt(p.x+.5f,p.y-.035f,p.z+.5f)){message="NUEVA POSICION BLOQUEADA";return false;}
   next.fire=p;next.firePlaced=true;next.sync(trial);t=std::move(trial);e=std::move(editor);*this=std::move(next);message="C.A.M.P. REUBICADO";return true;
 }
 bool fireAt(Vec v,float margin=.05f)const{return active&&firePlaced&&std::abs(v.x-fire.x-.5f)<.32f+margin&&std::abs(v.z-fire.z-.5f)<.32f+margin&&v.y>=fire.y-margin&&v.y<=fire.y+.52f+margin;}
 bool aimFire(const voxel::Terrain& t,Vec from,Vec dir,float range)const{
   if(!active||!firePlaced)return false;for(float d=0;d<range;d+=.05f){Vec p{from.x+dir.x*d,from.y+dir.y*d,from.z+dir.z*d};if(fireAt(p))return true;if(t.solidAt(p.x,p.y,p.z))return false;}return false;
 }
 static void cellOut(std::ostream& o,const Cell& c){o<<int(c.type)<<' '<<(c.bits.none()?"-":c.bits.all()?"+":c.bits.to_string())<<' '<<c.acidEnergy<<' ';}
 static bool cellIn(std::istream& i,Cell& c,bool energy){int b;std::string s;if(!(i>>b>>s)||!voxel::validBlock(b)||b==voxel::Bedrock)return false;c.type=Block(b);if(s=="+")c.bits.set();else if(s=="-")c.bits.reset();else if(s.size()==voxel::Units&&s.find_first_not_of("01")==std::string::npos)c.bits=Mask(s);else return false;if(energy){if(!(i>>c.acidEnergy)||c.acidEnergy<0||c.acidEnergy>5*voxel::Units)return false;}else if(voxel::corrosive(c.type))c.acidEnergy=5*int(c.bits.count());return (c.type==voxel::Air)==c.bits.none();}
 bool save(std::ostream& o)const{o<<"EDW_CAMP_3 "<<active<<' '<<visible<<' '<<center.x<<' '<<center.y<<' '<<center.z<<' '<<baseline.size()<<' '<<packed.size()<<' '<<firePlaced<<' '<<fire.x<<' '<<fire.y<<' '<<fire.z<<'\n';for(auto& [p,b]:baseline){o<<p.x<<' '<<p.y<<' '<<p.z<<' ';cellOut(o,b);o<<'\n';}for(auto& k:packed){o<<k.p.x<<' '<<k.p.y<<' '<<k.p.z<<' ';cellOut(o,k.before);cellOut(o,k.after);o<<'\n';}return stored.save(o);}
 bool load(std::istream& i,voxel::Terrain& t,Editor& e){std::string tag;size_t a,b;Camp n;if(!(i>>tag>>n.active>>n.visible>>n.center.x>>n.center.y>>n.center.z>>a>>b)||(tag!="EDW_CAMP_1"&&tag!="EDW_CAMP_2"&&tag!="EDW_CAMP_3")||!voxel::inside(n.center)||n.center.y!=5||a>400000||b>400000)return false;
  if(tag=="EDW_CAMP_2"||tag=="EDW_CAMP_3"){if(!(i>>n.firePlaced>>n.fire.x>>n.fire.y>>n.fire.z)||!voxel::inside(n.fire)||(n.firePlaced&&(!n.active||!inRadius(n.fire,n.center))))return false;}else{n.fire=n.center;n.firePlaced=n.active;}
  auto pos=[&](I& p){return bool(i>>p.x>>p.y>>p.z)&&voxel::inside(p)&&p.y>voxel::Bottom&&inRadius(p,n.center);};
  for(size_t j=0;j<a;++j){I p;Cell c;if(!pos(p)||!cellIn(i,c,tag=="EDW_CAMP_3"))return false;n.baseline[p]=c;}for(size_t j=0;j<b;++j){Change k;if(!pos(k.p)||!cellIn(i,k.before,tag=="EDW_CAMP_3")||!cellIn(i,k.after,tag=="EDW_CAMP_3"))return false;n.packed.push_back(k);}
  bool ok=n.stored.load(i,t);e.mark(t);e.syncPanels(t);if(!ok)return false;*this=std::move(n);sync(t);return true;
 }
};
// Bounded whole-block drag volumes, with spherical or cubic removal.
inline Prism volume(I a,I b,int size){int n=std::clamp(size,1,8);return {{16*std::min(a.x,b.x),16*std::min(a.y,b.y),16*std::min(a.z,b.z)},{16*(std::max(a.x,b.x)+n),16*(std::max(a.y,b.y)+n),16*(std::max(a.z,b.z)+n)}};}
inline bool brush(voxel::Terrain& t,Editor& e,Prism q,Block material,bool remove,bool sphere,Vec player,bool dry=false){
 if(!t.campActive||q.hi.x-q.lo.x>16*32||q.hi.y-q.lo.y>16*32||q.hi.z-q.lo.z>16*32||q.hi.x<=q.lo.x||q.hi.y<=q.lo.y||q.hi.z<=q.lo.z)return false;
 std::vector<std::pair<I,Cell>> changes;int64_t cost=0;auto stock=t.stock;
 for(int z=q.lo.z/16;z<q.hi.z/16;++z)for(int y=q.lo.y/16;y<q.hi.y/16;++y)for(int x=q.lo.x/16;x<q.hi.x/16;++x){I p{x,y,z};
  if(!voxel::inside(p)||p.y<=voxel::Bottom||!t.campContains(p))return false;
  if(remove&&sphere){auto axis=[](int p,int lo,int hi){return (2*(p+.5f)*16-lo-hi)/(hi-lo);};float a=axis(x,q.lo.x,q.hi.x),b=axis(y,q.lo.y,q.hi.y),c=axis(z,q.lo.z,q.hi.z);if(a*a+b*b+c*c>1.f)continue;}
  Cell old=readCell(t,p);if(remove){if(old.type==voxel::Air||old.type==voxel::Bedrock||voxel::liquid(old.type))continue;if(!t.creative)stock[old.type]+=voxel::liquid(old.type)?int(old.bits.count()):voxel::recovered(int(old.bits.count()));changes.push_back({p,{}});}
  else{if(material==voxel::Air||material==voxel::Bedrock||!voxel::validBlock(material)||old.type!=voxel::Air)continue;Cell next{material,{}};next.bits.set();if(voxel::corrosive(material))next.acidEnergy=5*voxel::Units;if(blocked(t,p,next.bits,player))return false;cost+=voxel::Units;changes.push_back({p,next});}
 }
 if(changes.empty()||(!remove&&!t.creative&&stock[material]<cost))return false;if(dry)return true;
 if(!remove&&!t.creative)stock[material]-=cost;
 // Demoted partially demolished pieces retain their actual voxel matter, not phantom portals.
 if(remove){std::unordered_set<I,voxel::Hash> touched;for(auto& [p,c]:changes)touched.insert(p);std::erase_if(e.pieces,[&](const Piece& piece){for(auto b:piece.boxes)for(int z=voxel::floorDiv(b.lo.z);z<=voxel::floorDiv(b.hi.z-1);++z)for(int y=voxel::floorDiv(b.lo.y);y<=voxel::floorDiv(b.hi.y-1);++y)for(int x=voxel::floorDiv(b.lo.x);x<=voxel::floorDiv(b.hi.x-1);++x)if(touched.contains({x,y,z}))return true;return false;});}
 for(auto& [p,c]:changes){auto mask=remove?readCell(t,p).bits:c.bits;auto type=remove?t.get(p):c.type;t.transferMask(p,type,mask,!remove);write(t,p,c);}t.stock=stock;e.undo.clear();e.redo.clear();e.mark(t);e.syncPanels(t);return true;
}
}
