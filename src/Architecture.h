#pragma once
#include "Adventure.h"
#include <optional>
#include <sstream>
namespace edw::architecture {
using voxel::I;using voxel::Block;using Mask=std::bitset<voxel::Units>;
enum Tool{Select,Wall,Room,Floor,Roof,Stairs,Fence,Doorway,Window,ToolCount};
inline constexpr const char* labels[]={"SELECCIONAR","PARED","HABITACION","SUELO","TECHO","ESCALERA","VALLA","PUERTA","VENTANA"};
constexpr int Scale=16,Base=5*16,Storey=48;
struct Prism{I lo,hi;bool operator==(const Prism&)const=default;};
struct Portal{Prism hole;bool window=false,open=false;float progress=0;};
struct Piece{Tool type=Wall;Block material=voxel::Stone;std::vector<Prism> boxes;std::vector<Portal> portals;};
inline bool in(Prism p,I q){return q.x>=p.lo.x&&q.x<p.hi.x&&q.y>=p.lo.y&&q.y<p.hi.y&&q.z>=p.lo.z&&q.z<p.hi.z;}
inline bool valid(Prism p){return p.lo.x>=voxel::Min*16&&p.hi.x<=voxel::Max*16&&p.lo.z>=voxel::Min*16&&p.hi.z<=voxel::Max*16&&p.lo.y>=Base&&p.hi.y<=(voxel::Top+1)*16&&p.hi.x>p.lo.x&&p.hi.y>p.lo.y&&p.hi.z>p.lo.z;}
inline int snap(float meters,int step){return int(std::lround(meters*16/step))*step;}
inline bool material(Block b){return b==voxel::Stone||b==voxel::Brick||b==voxel::Wood||b==voxel::Planks||b==voxel::Clay||b==voxel::Glass;}
inline Piece plan(Tool tool,I a,I b,int level,Block mat){
 Piece p{tool,mat,{}};int y=Base+Storey*level,l=std::min(a.x,b.x),r=std::max(a.x,b.x),n=std::min(a.z,b.z),f=std::max(a.z,b.z);
 if(r-l>16*16||f-n>16*16)return p;
 auto add=[&](int x,int yy,int z,int X,int Y,int Z){p.boxes.push_back({{x,yy,z},{X,Y,Z}});};
 auto wall=[&](I s,I t,bool fence=false){bool along=std::abs(t.x-s.x)>=std::abs(t.z-s.z);int h=fence?20:Storey,th=fence?2:3,bottom=y+(tool==Room?2:0);
   if(along){if(std::abs(s.x-t.x)<4)return;add(std::min(s.x,t.x),bottom,s.z-th/2,std::max(s.x,t.x),y+h,s.z+(th+1)/2);}
   else{if(std::abs(s.z-t.z)<4)return;add(s.x-th/2,bottom,std::min(s.z,t.z),s.x+(th+1)/2,y+h,std::max(s.z,t.z));}};
 if(tool==Wall||tool==Fence)wall(a,b,tool==Fence);
 else if(tool==Room&&r-l>=16&&f-n>=16){wall({l,0,n},{r,0,n});wall({l,0,f},{r,0,f});wall({l,0,n},{l,0,f});wall({r,0,n},{r,0,f});add(l,y,n,r,y+2,f);}
 else if((tool==Floor||tool==Roof)&&r-l>=4&&f-n>=4){int yy=tool==Roof?y+Storey:y;add(l,yy,n,r,yy+2,f);}
 else if(tool==Stairs&&std::min(r-l,f-n)>=16&&std::max(r-l,f-n)>=72){
   bool along=r-l>=f-n;int len=along?r-l:f-n,dir=along?b.x-a.x:b.z-a.z;
   for(int i=0;i<16;++i){int s=len*i/16,t=len*(i+1)/16;int start=dir>=0?s:len-t,end=dir>=0?t:len-s;int h=(Storey*(i+1))/16;
     if(along)add(l+start,y,n,l+end,y+h,f);else add(l,y,n+start,r,y+h,n+end);}
 }
 return p;
}
inline std::vector<Prism> subtract(Prism a,Prism b){
 Prism c{{std::max(a.lo.x,b.lo.x),std::max(a.lo.y,b.lo.y),std::max(a.lo.z,b.lo.z)},{std::min(a.hi.x,b.hi.x),std::min(a.hi.y,b.hi.y),std::min(a.hi.z,b.hi.z)}};
 if(c.lo.x>=c.hi.x||c.lo.y>=c.hi.y||c.lo.z>=c.hi.z)return {a};
 std::vector<Prism> v;auto add=[&](I l,I h){if(l.x<h.x&&l.y<h.y&&l.z<h.z)v.push_back({l,h});};
 add(a.lo,{c.lo.x,a.hi.y,a.hi.z});add({c.hi.x,a.lo.y,a.lo.z},a.hi);
 add({c.lo.x,a.lo.y,a.lo.z},{c.hi.x,c.lo.y,a.hi.z});add({c.lo.x,c.hi.y,a.lo.z},{c.hi.x,a.hi.y,a.hi.z});
 add({c.lo.x,c.lo.y,a.lo.z},{c.hi.x,c.hi.y,c.lo.z});add({c.lo.x,c.lo.y,c.hi.z},{c.hi.x,c.hi.y,a.hi.z});return v;
}
inline std::optional<Prism> opening(const Piece& p,I target,bool window){
 if(p.type!=Wall&&p.type!=Room)return {};
 for(auto q:p.boxes)if(in(q,target)&&q.hi.y-q.lo.y>=44){
   bool along=q.hi.x-q.lo.x>q.hi.z-q.lo.z;int c=along?target.x:target.z,w=window?20:16,low=c-w/2,high=low+w;
   if(low<(along?q.lo.x:q.lo.z)+3||high>(along?q.hi.x:q.hi.z)-3)return {};
   int y=q.lo.y+(window?15:0),Y=y+(window?18:33);if(Y>q.hi.y-3)return {};
   if(along)return Prism{{low,y,q.lo.z},{high,Y,q.hi.z}};
   return Prism{{q.lo.x,y,low},{q.hi.x,Y,high}};
 }return {};
}
inline std::vector<voxel::DynamicBox> panels(const Portal& u,float progress){
 auto q=u.hole;bool along=q.hi.x-q.lo.x>q.hi.z-q.lo.z;float x=(q.lo.x+q.hi.x)/32.f,z=(q.lo.z+q.hi.z)/32.f,y=q.lo.y/16.f+.03f,h=(q.hi.y-q.lo.y)/16.f-.06f;
 float wide=(along?q.hi.x-q.lo.x:q.hi.z-q.lo.z)/16.f-.08f;
 if(u.window){std::vector<voxel::DynamicBox> v;for(float side:{-1.f,1.f}){float pos=side*wide*.25f*(1-progress),depth=side*.032f;v.push_back({x+(along?pos:depth),y,z+(along?depth:pos),wide*.5f,h,.045f,along?0.f:1.5707963f});}return v;}
 float theta=progress*1.5707963f,offset=-wide*.5f+std::cos(theta)*wide*.5f,depth=std::sin(theta)*wide*.5f;
 return {{x+(along?offset:depth),y,z+(along?depth:offset),wide,h,.055f,along?-theta:theta-1.5707963f}};
}
struct Cell {Block type=voxel::Air;Mask bits{};int acidEnergy=0;};
using Cells=std::unordered_map<I,Cell,voxel::Hash>;
inline bool coverage(const std::vector<Piece>& pieces,Cells& cells){
 for(const auto& p:pieces){if(!material(p.material))return false;
   for(auto q:p.boxes){if(!valid(q))return false;
     for(int z=voxel::floorDiv(q.lo.z);z<=voxel::floorDiv(q.hi.z-1);++z)for(int y=voxel::floorDiv(q.lo.y);y<=voxel::floorDiv(q.hi.y-1);++y)for(int x=voxel::floorDiv(q.lo.x);x<=voxel::floorDiv(q.hi.x-1);++x){
       auto& c=cells[{x,y,z}];if(c.type!=voxel::Air&&c.type!=p.material)return false;c.type=p.material;
       int lx=std::max(0,q.lo.x-x*16),hx=std::min(16,q.hi.x-x*16),ly=std::max(0,q.lo.y-y*16),hy=std::min(16,q.hi.y-y*16),lz=std::max(0,q.lo.z-z*16),hz=std::min(16,q.hi.z-z*16);
       if(lx==0&&ly==0&&lz==0&&hx==16&&hy==16&&hz==16)c.bits.set();else for(int k=lz;k<hz;++k)for(int j=ly;j<hy;++j)for(int i=lx;i<hx;++i)c.bits.set(voxel::idx(i,j,k));
       if(cells.size()>12000)return false;
     }
   }
 }return true;
}
inline Cell readCell(const voxel::Terrain& t,I p){Cell c;c.type=t.get(p);c.acidEnergy=t.corrosion(p);if(voxel::liquid(c.type)){int level=t.fluidLevel(p)*2;for(int z=0;z<16;++z)for(int y=0;y<level;++y)for(int x=0;x<16;++x)c.bits.set(voxel::idx(x,y,z));}else if(c.type!=voxel::Air){auto it=t.matter.find(p);if(it==t.matter.end())c.bits.set();else c.bits=it->second;}return c;}
inline bool occupiedByPerson(I p,const Mask& mask,Vec at,float height=1.72f){
 for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x)if(mask.test(voxel::idx(x,y,z))){float X=p.x+x/16.f,Y=p.y+y/16.f,Z=p.z+z/16.f;
 if(X+1.f/16>at.x-.32f&&X<at.x+.32f&&Z+1.f/16>at.z-.32f&&Z<at.z+.32f&&Y+1.f/16>at.y+.035f&&Y<at.y+height)return true;}
 return false;
}
inline bool blocked(const voxel::Terrain& t,I p,const Mask& m,Vec player){if(m.none())return false;
 auto closeToCell=[&](Vec a){return std::abs(a.x-p.x-.5f)<1&&std::abs(a.z-p.z-.5f)<1&&a.y<p.y+1&&a.y+2>p.y;};
 if(closeToCell(player)&&occupiedByPerson(p,m,player))return true;for(auto& n:t.mobs)if(n.hp>0&&closeToCell({n.x,n.y,n.z})&&occupiedByPerson(p,m,{n.x,n.y,n.z}))return true;return false;}
inline bool roofSupported(const voxel::Terrain& t,const Piece& p){
 if(p.type!=Roof)return true;
 for(auto b:p.boxes){float y=b.lo.y/16.f-.032f,x=b.lo.x/16.f+.025f,X=b.hi.x/16.f-.025f,z=b.lo.z/16.f+.025f,Z=b.hi.z/16.f-.025f;
   bool xa=true,xb=true;for(float q=x;q<=X+.001f;q+=.125f){xa=xa&&t.solidAt(q,y,z);xb=xb&&t.solidAt(q,y,Z);}
   bool za=true,zb=true;for(float q=z;q<=Z+.001f;q+=.125f){za=za&&t.solidAt(x,y,q);zb=zb&&t.solidAt(X,y,q);}
   if(!(xa&&xb)&&!(za&&zb))return false;
 }return true;
}
struct Patch {I p;Cell before,after;bool oldArch,newArch;};
struct Record {std::vector<Piece> before,after;std::vector<Patch> patches;std::array<int64_t,voxel::StockSize> stockBefore,stockAfter;};
struct Editor{
 std::vector<Piece> pieces;std::vector<Record> undo,redo;std::string message;
 void mark(voxel::Terrain& t)const{t.architectural.clear();Cells c;if(coverage(pieces,c))for(auto& [p,v]:c)t.architectural.insert(p);}
 static void writeCell(voxel::Terrain& t,I p,const Cell& c,bool arch){t.raw(p,c.bits.any()?c.type:voxel::Air);t.matter.erase(p);if(c.bits.any()&&!c.bits.all())t.matter[p]=c.bits;t.repairs.erase(p);t.fluid.erase(p);t.acidPower.erase(p);if(voxel::corrosive(c.type))t.acidPower[p]=c.acidEnergy;t.altered.insert(p);t.critical.erase(p);t.stability.erase(p);if(arch)t.architectural.insert(p);else t.architectural.erase(p);t.dirty(p);t.wake(p);}
 bool transact(voxel::Terrain& t,std::vector<Piece> next,Vec player,bool dry=false){
   Cells old,newc;if(next.size()>256||!coverage(pieces,old)||!coverage(next,newc)){message="LIMITE O MATERIALES INCOMPATIBLES";return false;}
   Record r{pieces,next,{},t.stock,t.stock};std::unordered_set<I,voxel::Hash> keys;for(auto& [p,c]:old)keys.insert(p);for(auto& [p,c]:newc)keys.insert(p);
   for(auto p:keys){Cell a=old.contains(p)?old.at(p):Cell{},b=newc.contains(p)?newc.at(p):Cell{};if(a.type==b.type&&a.bits==b.bits)continue;
     if(t.campActive&&!t.campContains(p)){message="FUERA DEL C.A.M.P.";return false;}Cell current=readCell(t,p),dest=current;Mask removed=a.type==b.type?a.bits&~b.bits:a.bits,added=a.type==b.type?b.bits&~a.bits:b.bits;
     if(current.type==a.type){auto refund=removed&current.bits;if(!t.creative&&a.type!=voxel::Air)r.stockAfter[a.type]+=int64_t(refund.count());dest.bits&=~removed;}
     if(added.any()){
       if(dest.bits.any()&&dest.type!=b.type){message="OTRO MATERIAL OCUPA LA CELDA";return false;}
       if((added&dest.bits).any()){message="YA EXISTE MATERIA EN ESA ZONA";return false;}
       if(blocked(t,p,added,player)){message="UN PERSONAJE OCUPA LA ZONA";return false;}
       dest.type=b.type;dest.bits|=added;if(!t.creative)r.stockAfter[b.type]-=int64_t(added.count());
     }
     if(dest.bits.none())dest.type=voxel::Air;
     r.patches.push_back({p,current,dest,old.contains(p),newc.contains(p)});
   }
   for(auto n:r.stockAfter)if(n<0){message="MATERIA INSUFICIENTE";return false;}
   if(r.patches.empty()){message="SIN CAMBIOS";return false;}
   if(dry)return true;for(auto& q:r.patches)writeCell(t,q.p,q.after,q.newArch);t.stock=r.stockAfter;pieces=std::move(next);undo.push_back(std::move(r));if(undo.size()>20)undo.erase(undo.begin());redo.clear();syncPanels(t);message="CONSTRUCCION APLICADA";return true;
 }
 bool append(voxel::Terrain& t,Piece p,Vec player,bool dry=false){if(!roofSupported(t,p)){message="TECHO REQUIERE DOS PAREDES OPUESTAS";return false;}if(p.boxes.empty()){message="DIMENSION INSUFICIENTE";return false;}auto n=pieces;n.push_back(std::move(p));return transact(t,std::move(n),player,dry);}
 int select(I micro)const{for(int i=int(pieces.size())-1;i>=0;--i)for(auto b:pieces[i].boxes)if(in(b,micro))return i;return -1;}
 bool erase(voxel::Terrain& t,int i,Vec player){if(i<0||i>=int(pieces.size()))return false;auto n=pieces;n.erase(n.begin()+i);return transact(t,std::move(n),player);}
 bool cut(voxel::Terrain& t,int i,Prism hole,Vec player,bool window=false){if(i<0||i>=int(pieces.size()))return false;auto n=pieces;std::vector<Prism> boxes;for(auto b:n[i].boxes){auto v=subtract(b,hole);boxes.insert(boxes.end(),v.begin(),v.end());}n[i].boxes=std::move(boxes);n[i].portals.push_back({hole,window,false,0});return transact(t,std::move(n),player);}
 bool history(voxel::Terrain& t,bool forward,Vec player){auto& src=forward?redo:undo;auto& dst=forward?undo:redo;if(src.empty())return false;
   auto& r=src.back();for(auto& p:r.patches){if(t.campActive&&!t.campContains(p.p))return false;auto& c=forward?p.after:p.before;auto current=readCell(t,p.p);if(blocked(t,p.p,c.bits&~current.bits,player)){message="UN PERSONAJE OCUPA LA ZONA";return false;}}
   for(auto& p:r.patches)writeCell(t,p.p,forward?p.after:p.before,forward?p.newArch:p.oldArch);
   pieces=forward?r.after:r.before;t.stock=forward?r.stockAfter:r.stockBefore;dst.push_back(std::move(r));src.pop_back();syncPanels(t);message=forward?"REHECHO":"DESHECHO";return true;
 }
 void syncPanels(voxel::Terrain& t)const{t.dynamicBoxes.clear();for(auto& p:pieces)for(auto& u:p.portals){auto b=panels(u,u.progress);t.dynamicBoxes.insert(t.dynamicBoxes.end(),b.begin(),b.end());}}
 bool toggleNearest(Vec player){Portal* nearest=nullptr;float dist=2.5f;for(auto& p:pieces)for(auto& u:p.portals){auto q=u.hole;float d=std::hypot(std::hypot(player.x-(q.lo.x+q.hi.x)/32.f,player.z-(q.lo.z+q.hi.z)/32.f),player.y+.8f-(q.lo.y+q.hi.y)/32.f);if(d<dist){dist=d;nearest=&u;}}if(!nearest)return false;nearest->open=!nearest->open;return true;}
 void advance(voxel::Terrain& t,Vec player,float dt){
    for(auto& p:pieces)for(auto& u:p.portals){float target=float(u.open);if(std::abs(u.progress-target)<.001f)continue;float next=u.progress+std::clamp(target-u.progress,-dt*2.3f,dt*2.3f);bool clear=true;
       for(auto b:panels(u,next)){if(voxel::intersects(b,player.x,player.y,player.z,.32f,1.72f))clear=false;for(auto& m:t.mobs)if(m.hp>0&&voxel::intersects(b,m.x,m.y,m.z,.28f,1.7f))clear=false;
          for(float s:{-.43f,0.f,.43f})for(float f:{.12f,.5f,.88f})if(t.staticSolidAt(b.x+s*b.w*std::cos(b.yaw),b.y+f*b.h,b.z-s*b.w*std::sin(b.yaw)))clear=false;}
       if(clear)u.progress=next;
    }syncPanels(t);
 }
 bool save(std::ostream& out)const{out<<"EDW_ARCH_2 "<<pieces.size()<<'\n';for(auto& p:pieces){out<<int(p.type)<<' '<<int(p.material)<<' '<<p.boxes.size()<<'\n';for(auto q:p.boxes)out<<q.lo.x<<' '<<q.lo.y<<' '<<q.lo.z<<' '<<q.hi.x<<' '<<q.hi.y<<' '<<q.hi.z<<'\n';out<<p.portals.size()<<'\n';for(auto u:p.portals){auto q=u.hole;out<<q.lo.x<<' '<<q.lo.y<<' '<<q.lo.z<<' '<<q.hi.x<<' '<<q.hi.y<<' '<<q.hi.z<<' '<<u.window<<' '<<u.open<<'\n';}}return bool(out);}
 bool load(std::istream& in,voxel::Terrain& t){std::string tag;size_t count;if(!(in>>tag>>count)||(tag!="EDW_ARCH_1"&&tag!="EDW_ARCH_2")||count>256)return false;std::vector<Piece> n;
    for(size_t i=0;i<count;++i){int k,b;size_t c;if(!(in>>k>>b>>c)||k<Wall||k>Fence||b<0||b>voxel::Fence||!material(Block(b))||c>128)return false;Piece p{Tool(k),Block(b),{}};for(size_t j=0;j<c;++j){Prism q;if(!(in>>q.lo.x>>q.lo.y>>q.lo.z>>q.hi.x>>q.hi.y>>q.hi.z)||!valid(q))return false;p.boxes.push_back(q);}
      if(tag=="EDW_ARCH_2"){size_t portals;if(!(in>>portals)||portals>64)return false;for(size_t j=0;j<portals;++j){Portal u;auto& q=u.hole;if(!(in>>q.lo.x>>q.lo.y>>q.lo.z>>q.hi.x>>q.hi.y>>q.hi.z>>u.window>>u.open)||!valid(q)||std::min(q.hi.x-q.lo.x,q.hi.z-q.lo.z)>4||q.hi.y-q.lo.y<6)return false;u.progress=float(u.open);p.portals.push_back(u);}}
      n.push_back(std::move(p));}
    Cells check;if(!coverage(n,check))return false;pieces=std::move(n);mark(t);syncPanels(t);return true;
 }
};
}
