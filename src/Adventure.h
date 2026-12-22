#pragma once
#include "World.h"
namespace edw::adventure {
enum Item:int {Empty=0,Pick=18,Axe,Shovel,Sword,Magic,Berries,Campfire,ItemCount};
enum Category:int {All,Blocks,Food,Weapons,Tools};
inline constexpr const char* categories[]={"TODOS","BLOQUES","COMIDAS","ARMAS","HERRAMIENTAS"};
inline bool block(int id){return id>0&&id<=voxel::Fence&&id!=voxel::Bedrock;}
inline int category(int id){return block(id)?Blocks:id==Berries?Food:id==Sword||id==Magic?Weapons:(id>=Pick&&id<=Shovel)||id==Campfire?Tools:All;}
inline const char* name(int id){if(id>=0&&id<=voxel::Fence)return id?voxel::names[id]:"MANO VACIA";switch(id){case Pick:return "PICO";case Axe:return "HACHA";case Shovel:return "PALA";case Sword:return "ESPADA";case Magic:return "ORBE ESPIRITUAL";case Berries:return "BAYAS";case Campfire:return "HOGUERA C.A.M.P.";default:return "VACIO";}}
inline double count(const voxel::Terrain& t,int id){return block(id)?double(t.stock[id])/voxel::Units:id==Berries?t.food:(id>=Pick&&id<=Magic)||id==Campfire?1:0;}
inline bool available(const voxel::Terrain& t,int id){return category(id)!=All&&(t.creative||count(t,id)>0);}
inline int heldItem(const voxel::Terrain& t,int item){return available(t,item)?item:Empty;}
inline bool canMineWith(int id){return id==Empty||block(id)||(id>=Pick&&id<=Shovel);}
inline bool canPlaceWith(const voxel::Terrain& t,int id){return block(id)&&available(t,id);}
inline bool canFightWith(int id){return id==Empty||id==Sword||id==Magic||(id>=Pick&&id<=Shovel);}
inline int toolFor(int id){return id>=Pick&&id<=Shovel?id-Pick+1:0;}
struct Bag {
 static constexpr int Slots=9;
 std::array<int,Slots> hot{Empty,Empty,voxel::Grass,voxel::Stone,Pick,Sword,Magic,Berries,Campfire};
 int selected=2,tab=All,pending=0;float shown=0;
 int item()const{return hot[selected];}
 int held(const voxel::Terrain& t)const{return heldItem(t,item());}
 int left(const voxel::Terrain& t)const{return heldItem(t,hot[0]);}
 int right(const voxel::Terrain& t)const{return selected>=2?held(t):heldItem(t,hot[1]);}
 bool nextTool(){for(int i=1;i<=Slots;++i){int j=(selected+i)%Slots;if(toolFor(hot[j])){select(j);return true;}}return false;}
 void clearSelected(){hot[selected]=Empty;pending=0;shown=3;}
 void select(int i){selected=(i%Slots+Slots)%Slots;shown=3;}
 void assign(int i,int id){if(i<0||i>=Slots||id<0||id>=ItemCount||id==voxel::Bedrock)return;hot[i]=id;select(i);pending=0;}
 std::vector<int> items(const voxel::Terrain& t)const{std::vector<int> v;for(int i=1;i<ItemCount;++i)if(available(t,i)&&(tab==All||category(i)==tab))v.push_back(i);return v;}
 bool save(std::ostream& o)const{o<<"EDW_BAG_2 "<<selected;for(int id:hot)o<<' '<<id;o<<'\n';return bool(o);}
 bool load(std::istream& i){std::string tag;int s;std::array<int,Slots> a{};if(!(i>>tag>>s))return false;
   if(tag=="EDW_BAG_1"){if(s<0||s>=8)return false;std::array<int,8> old{};for(int& n:old)if(!(i>>n)||n<0||n>=Campfire||n==voxel::Bedrock)return false;
     // Old shortcuts were not equipped hands. Keep the selected item and six others.
     int skip=s==7?6:7;int j=2;int translated=2;for(int k=0;k<8;++k)if(k!=skip){if(k==s)translated=j;a[j++]=old[k];}s=translated;
   }else if(tag=="EDW_BAG_2"){if(s<0||s>=Slots)return false;for(int& n:a)if(!(i>>n)||n<0||n>=ItemCount||n==voxel::Bedrock)return false;}else return false;
   hot=a;selected=s;return true;}

};
inline const char* mobName(size_t i,bool hostile){static const char* n[]={"AKARI","REN","YUNA","KAITO","MEI","HARU"};return hostile?"SOMBRA ERRANTE":n[i%6];}
inline void populate(voxel::Terrain& t){
 if(!t.mobs.empty())return;
 for(int i=0;i<12;++i){float a=i*6.2831853f/12,r=i<6?12.f:23.f;float x=std::cos(a)*r,z=std::sin(a)*r;float y=t.floorBelow(x,voxel::Top,z);t.mobs.push_back({x,y,z,a,20,uint8_t(i<6?0:3)});}
}
inline bool clearAt(const voxel::Terrain& t,float x,float y,float z){
 for(float a:{-.25f,.25f})for(float b:{-.25f,.25f})for(float h:{.08f,.7f,1.4f})if(t.solidAt(x+a,y+h,z+b))return false;
 return true;
}
inline void updateMobs(voxel::Terrain& t,Vec player,float dt,bool immune=false){
 for(size_t i=0;i<t.mobs.size();++i){auto& m=t.mobs[i];
   if(m.hp<=0){m.respawn+=dt;if(m.respawn>=20){float a=i*6.2831853f/12,r=i<6?12.f:23.f;m.x=std::cos(a)*r;m.z=std::sin(a)*r;m.y=t.floorBelow(m.x,voxel::Top,m.z);m.hp=20;m.angry=false;m.respawn=0;}continue;}
   m.attack=std::max(0.f,m.attack-dt);m.phase+=dt;
   float dx=player.x-m.x,dz=player.z-m.z,dist=std::hypot(dx,dz);bool chase=(m.kind==3||m.angry)&&dist<14&&std::abs(player.y-m.y)<4;
   float angle=chase?std::atan2(dx,dz):m.phase*.30f+float(i)*1.1f;float speed=chase?2.25f:.65f;
   if(chase&&dist<1.55f){speed=0;if(m.attack<=0&&std::abs(player.y-m.y)<1.5f){if(!t.creative&&!immune)t.health=std::max(0.f,t.health-2.f);m.attack=1.1f;}}
   float oldX=m.x,oldZ=m.z; m.yaw=angle;
   for(float turn:{0.f,.9f,-.9f,1.8f,-1.8f}){float nx=m.x+std::sin(angle+turn)*dt*speed,nz=m.z+std::cos(angle+turn)*dt*speed;
      if(nx<voxel::Min+1||nx>voxel::Max-1||nz<voxel::Min+1||nz>voxel::Max-1)continue;float y=t.floorBelow(nx,m.y+.6f,nz);
      if(std::abs(y-m.y)<=1.01f&&clearAt(t,nx,y,nz)){m.x=nx;m.y=y;m.z=nz;break;}}
   float distMoved=std::hypot(m.x-oldX,m.z-oldZ);m.gait+=distMoved/(chase?1.05f:.7f);m.motion+=(std::clamp(distMoved/(dt*std::max(.01f,speed)),0.f,1.f)*(speed>0)-m.motion)*std::min(1.f,dt*9);m.run+=(float(chase)-m.run)*std::min(1.f,dt*6);
 }
}
struct Drop{int id;int64_t units;Vec p;float age=0,vy=0;};
inline bool dropSelected(voxel::Terrain& t,std::vector<Drop>& drops,int id,Vec p,float yaw){
 if(!block(id)&&id!=Berries)return false;int64_t n=1;
 if(block(id)){n=t.creative?voxel::Units:std::min<int64_t>(voxel::Units,t.stock[id]);if(n<=0)return false;if(!t.creative)t.stock[id]-=n;}
 else{if(!t.creative&&t.food<=0)return false;if(!t.creative)--t.food;}
 p.x+=std::sin(yaw)*1.2f;p.z+=std::cos(yaw)*1.2f;p.y+=.65f;
 if(p.x<voxel::Min+.2f||p.x>voxel::Max-.2f||p.z<voxel::Min+.2f||p.z>voxel::Max-.2f){if(block(id)&&!t.creative)t.stock[id]+=n;else if(id==Berries&&!t.creative)++t.food;return false;}
 drops.push_back({id,n,p,0,1.5f});return true;
}
inline void updateDrops(voxel::Terrain& t,std::vector<Drop>& drops,Vec player,float dt){
 for(auto& d:drops){d.age+=dt;d.vy-=14.f*dt;float y=d.p.y+d.vy*dt;
    if(t.solidAt(d.p.x,y-.1f,d.p.z)){d.vy=0;}else d.p.y=y;
    if(d.p.y<voxel::Bottom)d.age=301;
 }
 for(auto it=drops.begin();it!=drops.end();){auto& d=*it;
    if(d.age>1.f&&std::hypot(d.p.x-player.x,d.p.z-player.z)<1.35f&&std::abs(d.p.y-player.y)<1.8f){
       if(block(d.id))t.stock[d.id]+=d.units;else if(d.id==Berries)t.food+=int(d.units);it=drops.erase(it);}
    else if(d.age>300)it=drops.erase(it);else ++it;
 }
}
inline bool overlaps(const voxel::Terrain::Placement& p,Vec pos,float radius=.32f,float height=1.7f){
 float x=p.cell.x+p.start.x/16.f,y=p.cell.y+p.start.y/16.f,z=p.cell.z+p.start.z/16.f,s=p.size/16.f;
 return x+s>pos.x-radius&&x<pos.x+radius&&z+s>pos.z-radius&&z<pos.z+radius&&y+s>pos.y+.035f&&y<pos.y+height;
}
}
