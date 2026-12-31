#pragma once
#include "RpgFoundation.h"
#include "StatusEngine.h"
#include "SmoothTerrain.h"
#include <array>
#include <bitset>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <fstream>
#include <limits>
#include <iomanip>
#include <optional>
namespace edw::voxel {
constexpr int CS=16, Side=96, Min=-48, Max=48, Bottom=-100, Top=400, Micro=16, Units=4096, Layers=33;
enum Block:uint8_t{Air,Grass,Dirt,Stone,Wood,Leaves,Sand,Brick,Glass,Water,Bedrock,Planks,Path,Snow,Clay,Lava,Door,Fence,Acid=25};
constexpr int StockSize=26;
inline bool validBlock(int b){return (b>=Air&&b<=Fence)||b==Acid;}
inline int recovered(int removed){return removed*95/100;}
struct I{int x{},y{},z{};bool operator==(const I&)const=default;};
inline I operator+(I a,I b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
struct Hash{size_t operator()(I p)const noexcept{return size_t(uint32_t(p.x)*73856093u ^ uint32_t(p.y)*19349663u ^ uint32_t(p.z)*83492791u);}};
constexpr I directions[]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
inline int floorDiv(int x){return x>=0?x/16:(x-15)/16;}
inline int local(int x){return x-floorDiv(x)*16;}
inline int idx(int x,int y,int z){return x+16*y+256*z;}
inline bool inside(I p){return p.x>=Min&&p.x<Max&&p.z>=Min&&p.z<Max&&p.y>=Bottom&&p.y<=Top;}
inline bool liquid(Block b){return b==Water||b==Lava||b==Acid;}
inline bool corrosive(Block b){return b==Lava||b==Acid;}
inline bool solid(Block b){return b!=Air&&!liquid(b)&&b!=Leaves;}
inline const char* names[]={"AIRE","GRASS BLOCK","TIERRA","STONE","MADERA","HOJAS","ARENA","LADRILLO","CRISTAL","AGUA","BEDROCK","TABLONES","CAMINO","NIEVE","ARCILLA","LAVA","PUERTA","VALLA","","","","","","","","ACIDO"};
inline float hardness(Block b){switch(b){case Stone:return 1.5f;case Brick:return 2.6f;case Grass:return .6f;case Wood:case Planks:return 1.2f;case Glass:return .45f;case Bedrock:return 1e6f;default:return .65f;}}
enum class ImpactShape { Sphere, Slash, Pierce, Axe, Scoop };
struct MaterialProfile {float hardness,density,cohesion,adhesion,fragility;};
inline MaterialProfile profile(Block b){
 switch(b){case Stone:case Brick:return {hardness(b),2.6f,.9f,.5f,.35f};case Wood:case Planks:return {hardness(b),.7f,.85f,.55f,.25f};case Sand:return {hardness(b),1.6f,.12f,.02f,.9f};case Glass:return {hardness(b),2.5f,.6f,.35f,.95f};case Grass:case Dirt:return {hardness(b),1.5f,.3f,.2f,.65f};default:return {hardness(b),1.6f,.55f,.35f,.45f};}
}
struct Fragment {float x,y,z,vx,vy,vz,age,scale;Block type;};
struct AcidDrop {I micro;float life;Block type=Acid;};
struct MatterParticle {std::array<float,3> position;float age,duration;Block type;bool outgoing;};
struct AssistPoint {float yaw,pitch;I micro;};
inline I microPosition(int n){return {n%16,(n/16)%16,n/256};}
inline std::vector<std::vector<int>> connected(const std::bitset<Units>& mask){
 std::bitset<Units> seen;std::vector<std::vector<int>> groups;
 for(int n=0;n<Units;++n)if(mask[n]&&!seen[n]){
   auto& g=groups.emplace_back();g.push_back(n);seen.set(n);
   for(size_t k=0;k<g.size();++k){I a=microPosition(g[k]);for(auto d:directions){I b=a+d;if(b.x<0||b.x>=16||b.y<0||b.y>=16||b.z<0||b.z>=16)continue;int j=idx(b.x,b.y,b.z);if(mask[j]&&!seen[j]){seen.set(j);g.push_back(j);}}}
 }return groups;
}
struct Quad{std::array<float,3> p; float u,v;uint8_t axis,side;Block type;};
struct Chunk{std::array<uint8_t,Units> cells{};std::vector<Quad> mesh;bool dirty=true;int count=0;uint64_t meshRevision=0;};
struct Hit{I cell{},previous{},micro{},previousMicro{};Block type=Air;bool hit=false;};
struct PrecisionBrush {
 int size=4;bool sphere=true;
 I start(const Hit& h)const{int r=(size-1)/2;I g{h.cell.x*16+h.micro.x,h.cell.y*16+h.micro.y,h.cell.z*16+h.micro.z};
   return {h.micro.x-r-(size%2==0&&h.previousMicro.x<g.x),h.micro.y-r-(size%2==0&&h.previousMicro.y<g.y),h.micro.z-r-(size%2==0&&h.previousMicro.z<g.z)};}
 bool contains(const Hit& h,I m)const{auto a=start(h);if(m.x<a.x||m.x>=a.x+size||m.y<a.y||m.y>=a.y+size||m.z<a.z||m.z>=a.z+size)return false;
   if(!sphere)return true;float c=(size-1)*.5f,x=m.x-a.x-c,y=m.y-a.y-c,z=m.z-a.z-c;return x*x+y*y+z*z<=size*size*.25f;}
};
struct Repair{Block type;std::bitset<Units> mask;float due;};
struct Mob {float x,y,z,phase,hp=20;uint8_t kind=0;float yaw=0,attack=0,respawn=0;bool angry=false;float gait=0,motion=0,run=0;rpg::Progression profile{};status::State statuses{};};
struct DynamicBox{float x,y,z,w,h,d,yaw;};
inline bool intersects(const DynamicBox& b,float x,float y,float z,float r,float h){
 if(y+h<=b.y||y>=b.y+b.h)return false;
 // Squared distance from the capsule spine to the box in its local frame.
 r=std::min(r,h*.5f);
 float dx=x-b.x,dz=z-b.z,c=std::cos(b.yaw),s=std::sin(b.yaw);
 float u=std::max(0.f,std::abs(dx*c-dz*s)-b.w*.5f);
 float v=std::max(0.f,std::abs(dx*s+dz*c)-b.d*.5f);
 float gap=std::max({0.f,b.y-(y+h-r),y+r-(b.y+b.h)});
 return u*u+v*v+gap*gap<r*r;
}
class Terrain{
public:
 bool smooth=false;surfaceworld::Terrain surfaceField;
 uint32_t seed=12345;std::unordered_map<I,Chunk,Hash> chunks;
 // A set bit means solid matter; unmodified blocks use no per-cell allocation.
 std::unordered_map<I,std::bitset<Units>,Hash> matter;
 std::unordered_map<I,uint8_t,Hash> fluid;
 std::unordered_map<I,int,Hash> acidPower;
 int corrosion(I p)const{auto it=acidPower.find(p);return it==acidPower.end()?0:it->second;}
 std::unordered_map<I,float,Hash> fluidDue,burning;
 std::unordered_map<I,float,Hash> stability,critical;
 std::unordered_map<I,Repair,Hash> repairs;
 static constexpr float RepairDelay=10.f;
 bool campActive=false,campfireAvailable=true;I campCenter{};
 // The full cell footprint must be inside the horizontal 16m boundary.
 bool campContains(I p)const{float x=std::abs(p.x+.5f-(campCenter.x+.5f))+.5f,z=std::abs(p.z+.5f-(campCenter.z+.5f))+.5f;return campActive&&x*x+z*z<=256.f;}

 std::unordered_set<I,Hash> altered,queued,architectural;
 std::deque<I> wakeQueue;
 std::array<int64_t,StockSize> stock{};std::vector<Mob> mobs;std::vector<DynamicBox> dynamicBoxes;std::vector<Fragment> fragments;std::vector<MatterParticle> transfers;std::vector<AcidDrop> acidDrops;
 int food=3;int selected=Grass;int microSize=4;bool creative=false,microMode=false;float clock=0,health=20,hunger=20,xp=0,hazardTime=0;Block hazardType=Air;
 static I chunk(I p){return {floorDiv(p.x),floorDiv(p.y),floorDiv(p.z)};}
 static int index(I p){return idx(local(p.x),local(p.y),local(p.z));}
 Block get(I p)const{if(smooth)return Air;if(!inside(p))return Air;auto it=chunks.find(chunk(p));return it==chunks.end()?Air:Block(it->second.cells[index(p)]);}
 int fluidLevel(I p)const{if(!liquid(get(p)))return 0;auto i=fluid.find(p);return i==fluid.end()?8:i->second;}
 float integrity(I p)const{if(liquid(get(p)))return fluidLevel(p)/8.f;auto it=matter.find(p);return it==matter.end()?(get(p)!=Air?1.f:0.f):float(it->second.count())/Units;}
 bool occupied(I p,I m)const{if(!solid(get(p)))return false;auto it=matter.find(p);return it==matter.end()||it->second.test(idx(m.x,m.y,m.z));}
 bool solidAt(float x,float y,float z)const{if(staticSolidAt(x,y,z))return true;for(auto& b:dynamicBoxes)if(intersects(b,x,y,z,.001f,.001f))return true;return false;}
 bool staticSolidAt(float x,float y,float z)const{
    if(smooth)return !surfaceField.inside(x,z)||y<surfaceworld::Terrain::bottom||surfaceField.solid({x,y,z});
    I p{int(std::floor(x)),int(std::floor(y)),int(std::floor(z))};if(!inside(p))return p.y<Bottom||p.x<Min||p.x>=Max||p.z<Min||p.z>=Max;
    auto micro=[&](float v,int a){return std::clamp(int((v-a)*16),0,15);};return occupied(p,{micro(x,p.x),micro(y,p.y),micro(z,p.z)});
 }
 void dirty(I p){auto c=chunk(p);if(auto it=chunks.find(c);it!=chunks.end())it->second.dirty=true;for(auto d:directions){auto q=chunk(p+d);if(q!=c)if(auto it=chunks.find(q);it!=chunks.end())it->second.dirty=true;}}
 void raw(I p,Block b){if(smooth||!inside(p))return;auto key=chunk(p);auto it=chunks.find(key);if(it==chunks.end()){if(!b)return;it=chunks.try_emplace(key).first;}auto& c=it->second;auto& a=c.cells[index(p)];if(a==b)return;c.count+=(b!=Air)-(a!=Air);a=b;c.dirty=true;dirty(p);}
 void enqueue(I p){if(!inside(p)||get(p)==Air)return;if(liquid(get(p))){fluidDue.try_emplace(p,clock+(get(p)==Water?.1f:get(p)==Acid?.2f:.5f));return;}if(queued.insert(p).second)wakeQueue.push_back(p);}
 void wake(I p){for(int y=0;y<=20;++y){I q=p+I{0,y,0};if(y>1&&get(q)==Air)break;enqueue(q);for(auto d:directions)enqueue(q+d);}}
 void set(I p,Block b){if(smooth||!inside(p)||get(p)==Bedrock||b==Bedrock)return;raw(p,b);matter.erase(p);fluid.erase(p);fluidDue.erase(p);burning.erase(p);acidPower.erase(p);if(liquid(b))fluid[p]=8;if(corrosive(b))acidPower[p]=5*Units;altered.insert(p);stability.erase(p);critical.erase(p);wake(p);}
 uint32_t hash(int x,int z)const{uint32_t h=uint32_t(x)*374761393u+uint32_t(z)*668265263u+seed*2246822519u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
 float noise(float x,float z,int s)const{int a=int(std::floor(x/s)),b=int(std::floor(z/s));float u=x/s-a,v=z/s-b;u=u*u*(3-2*u);v=v*v*(3-2*v);auto r=[&](int i,int j){return float(hash(i,j)&65535)/65535;};return (r(a,b)*(1-u)+r(a+1,b)*u)*(1-v)+(r(a,b+1)*(1-u)+r(a+1,b+1)*u)*v;}
 static constexpr int SurfaceY=4;
 static constexpr float BlockMeters=1.f;
 int elevation(int,int)const{return SurfaceY+1;}
 Block surface(int,int)const{return Grass;}
 void generateSmooth(uint32_t s=12345){*this=Terrain{};smooth=true;seed=s;campfireAvailable=false;selected=Air;}
 void generate(uint32_t s=12345){
    smooth=false;surfaceField.clear();
    seed=s;creative=false;hazardTime=0;hazardType=Air;campActive=false;campfireAvailable=true;chunks.clear();matter.clear();fluid.clear();acidPower.clear();fluidDue.clear();burning.clear();altered.clear();stability.clear();critical.clear();queued.clear();wakeQueue.clear();mobs.clear();repairs.clear();architectural.clear();dynamicBoxes.clear();fragments.clear();transfers.clear();acidDrops.clear();
    // Flat world: exactly 36 horizontal columns, with independently allocated vertical chunks.
    for(int cz=-3;cz<3;++cz)for(int cx=-3;cx<3;++cx)
      for(int cy=floorDiv(Bottom);cy<=floorDiv(SurfaceY);++cy){
        auto& c=chunks[{cx,cy,cz}];
        for(int y=0;y<CS;++y){int wy=cy*CS+y;if(wy<Bottom||wy>SurfaceY)continue;
          Block b=wy==Bottom?Bedrock:wy==SurfaceY?Grass:Stone;
          for(int z=0;z<CS;++z)for(int x=0;x<CS;++x)c.cells[idx(x,y,z)]=b;
          c.count+=CS*CS;
        }
      }
    food=3;stock.fill(0);stock[Grass]=stock[Stone]=8*Units;stock[Water]=2*Units;stock[Lava]=stock[Acid]=Units;
 }
 Block topBlock(int x,int z)const{
    if(smooth){
        float u=x+.5f,v=z+.5f;
        if(!surfaceField.inside(u,v))return Air;
        float depth=surfaceField.height(u,v)-surfaceField.floorBelow(u,Top,v);
        return depth>2?Stone:depth>.25f?Dirt:Grass;
    }
    for(int cy=floorDiv(Top);cy>=floorDiv(Bottom);--cy){auto it=chunks.find({floorDiv(x),cy,floorDiv(z)});if(it==chunks.end()||!it->second.count)continue;for(int y=15;y>=0;--y){auto b=Block(it->second.cells[idx(local(x),y,local(z))]);if(b!=Air)return b;}}return Air;
 }
 float floorBelow(float x,float y,float z)const{
    if(smooth){float floor=surfaceField.floorBelow(x,y,z);for(auto& b:dynamicBoxes)if(std::abs(x-b.x)<b.w*.5f&&std::abs(z-b.z)<b.d*.5f&&b.y+b.h<=y+.05f)floor=std::max(floor,b.y+b.h);return floor;}
    int bx=int(std::floor(x)),bz=int(std::floor(z));int mx=std::clamp(int((x-bx)*16),0,15),mz=std::clamp(int((z-bz)*16),0,15);
    for(int by=std::min(Top,int(std::floor(y)));by>=Bottom;--by){I p{bx,by,bz};if(!solid(get(p)))continue;auto m=matter.find(p);if(m==matter.end())return float(by+1);
       for(int my=15;my>=0;--my)if(m->second.test(idx(mx,my,mz)))return by+(my+1)/16.f;}return Bottom;
 }
 Hit ray(float x,float y,float z,float dx,float dy,float dz,float length=6,bool includeLiquids=true)const{
    if(smooth){auto r=surfaceField.ray({x,y,z},{dx,dy,dz},length);float nearestDistance=r.hit?surfaceworld::length(r.p-surfaceworld::Point{x,y,z}):length;bool hit=r.hit;
      for(auto& b:dynamicBoxes){float lo=0,hi=nearestDistance;float p[]={x,y,z},d[]={dx,dy,dz},mn[]={b.x-b.w*.5f,b.y,b.z-b.d*.5f},mx[]={b.x+b.w*.5f,b.y+b.h,b.z+b.d*.5f};bool valid=true;
        for(int i=0;i<3;++i){if(std::abs(d[i])<.00001f){if(p[i]<mn[i]||p[i]>mx[i]){valid=false;break;}continue;}float a=(mn[i]-p[i])/d[i],c=(mx[i]-p[i])/d[i];if(a>c)std::swap(a,c);lo=std::max(lo,a);hi=std::min(hi,c);if(lo>hi){valid=false;break;}}
        if(valid&&lo<nearestDistance){nearestDistance=lo;hit=true;}}
      if(!hit)return {};I p{int(std::floor(x+dx*nearestDistance)),int(std::floor(y+dy*nearestDistance)),int(std::floor(z+dz*nearestDistance))};return {p,p,{}, {},Grass,true};}
    // Exact grid traversal at microvoxel resolution; every crossing has a single face.
    float v[3]={x,y,z},d[3]={dx,dy,dz};int g[3],step[3];float next[3],delta[3];
    for(int i=0;i<3;++i){g[i]=int(std::floor(v[i]*Micro));step[i]=d[i]>=0?1:-1;
      delta[i]=std::abs(d[i])>1e-7f?1.f/(Micro*std::abs(d[i])):std::numeric_limits<float>::infinity();
      next[i]=std::isfinite(delta[i])?((g[i]+(step[i]>0?1:0))/float(Micro)-v[i])/d[i]:delta[i];}
    I pm{g[0],g[1],g[2]},prev{floorDiv(g[0]),floorDiv(g[1]),floorDiv(g[2])};
    for(float t=0;t<=length;){I p{floorDiv(g[0]),floorDiv(g[1]),floorDiv(g[2])},m{local(g[0]),local(g[1]),local(g[2])};auto id=get(p);
      if(id!=Air&&((includeLiquids&&liquid(id)&&m.y<fluidLevel(p)*2)||(id==Leaves?(!matter.contains(p)||matter.at(p).test(idx(m.x,m.y,m.z))):occupied(p,m))))return {p,prev,m,pm,id,true};
      int axis=next[0]<=next[1]&&next[0]<=next[2]?0:next[1]<=next[2]?1:2;
      pm={g[0],g[1],g[2]};I old=p;g[axis]+=step[axis];I cell{floorDiv(g[0]),floorDiv(g[1]),floorDiv(g[2])};if(cell!=old)prev=old;
      t=next[axis];next[axis]+=delta[axis];if(!std::isfinite(t))break;
    }return {};

 }
 void recordDamage(I p){
    Block b=get(p);if(b==Air||b==Bedrock||liquid(b)||campContains(p))return;
    auto it=repairs.find(p);
    if(it!=repairs.end()){it->second.due=clock+RepairDelay;return;}
    auto m=matter.find(p);std::bitset<Units> before;if(m==matter.end())before.set();else before=m->second;
    repairs.emplace(p,Repair{b,before,clock+RepairDelay});
 }
 void debris(I p,Block b,const std::vector<int>& removed,bool falling=false){
    if(removed.empty())return;
    const size_t count=std::min<size_t>(falling?24:10,removed.size());
    for(size_t j=0;j<count&&fragments.size()<256;++j){I m=microPosition(removed[j*removed.size()/count]);float a=float(removed[j*removed.size()/count])*2.39996f;
      fragments.push_back({p.x+(m.x+.5f)/16,p.y+(m.y+.5f)/16,p.z+(m.z+.5f)/16,
        std::cos(a)*(falling?.35f:1.2f),falling?-.1f:1.1f,std::sin(a)*(falling?.35f:1.2f),0,falling?.085f:.044f,b});}
 }
 void transfer(I p,Block b,const std::vector<int>& units,bool outgoing){
   if(units.empty())return;size_t count=std::min<size_t>(48,units.size());
   for(size_t j=0;j<count&&transfers.size()<640;++j){I m=microPosition(units[j*units.size()/count]);transfers.push_back({{p.x+(m.x+.5f)/16,p.y+(m.y+.5f)/16,p.z+(m.z+.5f)/16},0,.28f+float(j%7)*.028f,b,outgoing});}
 }
 void transferMask(I p,Block b,const std::bitset<Units>& mask,bool outgoing){
   std::vector<int> units;units.reserve(mask.count());for(int n=0;n<Units;++n)if(mask[n])units.push_back(n);transfer(p,b,units,outgoing);
 }
 void advanceTransfers(float dt){for(auto& p:transfers)p.age+=dt;std::erase_if(transfers,[](const MatterParticle& p){return p.age>=p.duration;});}
 bool removeMatter(I p,Block b,std::bitset<Units> mask,const std::vector<int>& removed,bool collect,bool cascade=true,bool emitDebris=true){
    if(removed.empty())return false;recordDamage(p);
    int before=int(mask.count());for(int n:removed)mask.reset(n);
    bool collapse=cascade&&mask.count()<=Units/20;
    int after=collapse?0:int(mask.count());
    std::vector<int> extracted=removed;
    if(collapse){for(int n=0;n<Units;++n)if(mask[n])extracted.push_back(n);mask.reset();}
    if(collect){int credit=recovered(Units-after)-recovered(Units-before);stock[b]+=credit;xp+=float(credit)/Units;
      if(b==Leaves&&removed.size()>150&&hash(p.x,p.z)%4==0)++food;
      std::vector<int> gained,lost;gained.reserve(credit);for(size_t j=0;j<extracted.size();++j){
        if((j+1)*size_t(credit)/extracted.size()>j*size_t(credit)/extracted.size())gained.push_back(extracted[j]);else lost.push_back(extracted[j]);}
      transfer(p,b,gained,false);debris(p,b,lost,true);
    }else if(emitDebris)debris(p,b,extracted,true);
    altered.insert(p);if(mask.none()){raw(p,Air);matter.erase(p);critical.erase(p);stability.erase(p);}else matter[p]=mask;
    dirty(p);wake(p);return true;
 }
 bool mine(const Hit& h,int radius=4,ImpactShape shape=ImpactShape::Sphere,float dx=0,float dy=0,float dz=1,bool materialBudget=false){
    if(smooth)return false;
    if(!h.hit||h.type==Bedrock||liquid(h.type)||get(h.cell)!=h.type)return false;
    radius=std::clamp(radius,1,32);
    auto it=matter.find(h.cell);auto mask=it==matter.end()?std::bitset<Units>{}.set():it->second;
    float len=std::sqrt(dx*dx+dy*dy+dz*dz);if(len<.001f){dx=0;dy=0;dz=1;len=1;}dx/=len;dy/=len;dz/=len;
    float horizontal=std::hypot(dx,dz),sx=horizontal>.001f?dz/horizontal:1.f,sz=horizontal>.001f?-dx/horizontal:0.f;
    std::vector<std::pair<float,int>> candidates;
    int reach=shape==ImpactShape::Sphere?radius:radius*2;
    for(int z=std::max(0,h.micro.z-reach);z<=std::min(15,h.micro.z+reach);++z)for(int y=std::max(0,h.micro.y-reach);y<=std::min(15,h.micro.y+reach);++y)for(int x=std::max(0,h.micro.x-reach);x<=std::min(15,h.micro.x+reach);++x){
      int n=idx(x,y,z);if(!mask[n])continue;float a=float(x-h.micro.x),b=float(y-h.micro.y),c=float(z-h.micro.z),d=a*dx+b*dy+c*dz,side=a*sx+c*sz,dist=a*a+b*b+c*c,score=dist;
      switch(shape){case ImpactShape::Slash:score=side*side*.36f+b*b*5.5f+d*d*1.5f;break;case ImpactShape::Pierce:score=std::max(0.f,dist-d*d)*2.4f+d*d*.35f;break;case ImpactShape::Axe:score=side*side*.85f+b*b*.65f+d*d*1.8f;break;case ImpactShape::Scoop:score=side*side*.6f+b*b*1.5f+d*d*.8f;break;default:break;}
      if(score<=radius*radius)candidates.emplace_back(score,n);
    }
    if(materialBudget&&!creative){auto mat=profile(h.type);float resistance=std::max(.25f,mat.hardness*(.7f+.3f*mat.cohesion));int budget=std::max(1,int(radius*radius*radius*2.2f/resistance));if(int(candidates.size())>budget){std::partial_sort(candidates.begin(),candidates.begin()+budget,candidates.end());candidates.resize(budget);}}
    std::vector<int> removed;removed.reserve(candidates.size());for(auto c:candidates)removed.push_back(c.second);
    return removeMatter(h.cell,h.type,mask,removed,true,materialBudget);
 }
 bool precisionMine(const Hit& h,PrecisionBrush brush){
    if(smooth)return false;
    if(!h.hit||h.type==Air||h.type==Bedrock||liquid(h.type)||get(h.cell)!=h.type)return false;
    if(creative){repairs.erase(h.cell);set(h.cell,Air);return true;}
    brush.size=std::clamp(brush.size,1,16);auto it=matter.find(h.cell);auto mask=it==matter.end()?std::bitset<Units>{}.set():it->second;
    std::vector<int> removed;for(int n=0;n<Units;++n)if(mask[n]&&brush.contains(h,microPosition(n)))removed.push_back(n);
    return removeMatter(h.cell,h.type,mask,removed,true,false);
 }
 // Impact footprint crosses cell boundaries with a common direction.
 bool blast(float x,float y,float z,int radius,ImpactShape shape=ImpactShape::Sphere,float dx=0,float dy=0,float dz=1,bool materialBudget=false){
    radius=std::clamp(radius,1,20);int extent=shape==ImpactShape::Sphere?radius:radius*2;I g{int(std::floor(x*16)),int(std::floor(y*16)),int(std::floor(z*16))};bool changed=false;
    for(int cz=floorDiv(g.z-extent);cz<=floorDiv(g.z+extent);++cz)for(int cy=floorDiv(g.y-extent);cy<=floorDiv(g.y+extent);++cy)for(int cx=floorDiv(g.x-extent);cx<=floorDiv(g.x+extent);++cx){
      I p{cx,cy,cz};auto b=get(p);if(b==Air||b==Bedrock||liquid(b))continue;
      Hit h;h.hit=true;h.cell=p;h.type=b;h.micro={g.x-cx*16,g.y-cy*16,g.z-cz*16};changed|=mine(h,radius,shape,dx,dy,dz,materialBudget);
    }return changed;
 }
 std::optional<AssistPoint> ruptureAssist(I p,float x,float y,float z,float yaw,float pitch,float range)const{
    auto it=matter.find(p);if(it==matter.end()||!solid(get(p)))return {};
    struct Candidate{int group,neighbors;float distance,angle;I micro;float yaw,pitch;};
    std::vector<Candidate> candidates;float ax=std::sin(yaw)*std::cos(pitch),ay=-std::sin(pitch),az=std::cos(yaw)*std::cos(pitch);
    for(const auto& group:connected(it->second))for(int n:group){I m=microPosition(n);int neighbors=0;
      for(auto d:directions){I a=m+d;if(a.x>=0&&a.x<16&&a.y>=0&&a.y<16&&a.z>=0&&a.z<16&&it->second[idx(a.x,a.y,a.z)])++neighbors;}
      if(neighbors==6)continue;float dx=p.x+(m.x+.5f)/16-x,dy=p.y+(m.y+.5f)/16-y,dz=p.z+(m.z+.5f)/16-z,l=std::sqrt(dx*dx+dy*dy+dz*dz);
      if(l<.06f||l>range)continue;float dot=(dx*ax+dy*ay+dz*az)/l;if(dot<.94f)continue;
      candidates.push_back({int(group.size()),neighbors,l,1-dot,m,std::atan2(dx,dz),-std::asin(std::clamp(dy/l,-1.f,1.f))});
    }
    std::sort(candidates.begin(),candidates.end(),[](const Candidate&a,const Candidate&b){if(a.group!=b.group)return a.group<b.group;if(a.neighbors!=b.neighbors)return a.neighbors<b.neighbors;if(a.distance!=b.distance)return a.distance<b.distance;return a.angle<b.angle;});
    size_t tries=0;for(const auto& a:candidates){if(tries++>=96)break;float cp=std::cos(a.pitch);auto h=ray(x,y,z,std::sin(a.yaw)*cp,-std::sin(a.pitch),std::cos(a.yaw)*cp,range,false);if(h.hit&&h.cell==p&&h.micro==a.micro)return AssistPoint{a.yaw,a.pitch,a.micro};}
    return {};
 }
 struct Placement {I cell{};I start{};int size=16;bool valid=false;};
 Placement planPlace(const Hit& h,Block b,bool micro,int size)const{
    Placement r;if(!h.hit||b==Air||b==Bedrock||!validBlock(b))return r;
    r.cell=h.previous;
    if(micro){if(liquid(b))return r;auto g=h.previousMicro;r.cell={floorDiv(g.x),floorDiv(g.y),floorDiv(g.z)};
      size=std::clamp(size,1,16);r.size=size;r.start={local(g.x)/size*size,local(g.y)/size*size,local(g.z)/size*size};
      if(!inside(r.cell)||r.cell.y==Bottom)return r;Block old=get(r.cell);if(old!=Air&&(old!=b||!matter.contains(r.cell)))return r;
      int added=0;for(int z=r.start.z;z<std::min(16,r.start.z+size);++z)for(int y=r.start.y;y<std::min(16,r.start.y+size);++y)for(int x=r.start.x;x<std::min(16,r.start.x+size);++x)if(old==Air||!matter.at(r.cell).test(idx(x,y,z)))++added;
      r.valid=added>0&&(creative||stock[b]>=added);return r;
    }
    r.valid=inside(r.cell)&&r.cell.y>Bottom&&get(r.cell)==Air&&(creative||stock[b]>=Units);return r;
 }
 std::bitset<Units> placementMask(const Placement& r)const{
    std::bitset<Units> mask;for(int z=r.start.z;z<r.start.z+r.size;++z)for(int y=r.start.y;y<r.start.y+r.size;++y)for(int x=r.start.x;x<r.start.x+r.size;++x)mask.set(idx(x,y,z));
    auto it=matter.find(r.cell);if(it!=matter.end())mask&=~it->second;return mask;
 }
 bool place(const Hit& h,Block b,bool micro,int size,bool particles=true){
    if(smooth)return false;
    auto r=planPlace(h,b,micro,size);if(!r.valid)return false;I p=r.cell;
    if(micro){auto mask=get(p)==Air?std::bitset<Units>{}:matter.at(p);int before=int(mask.count());
      for(int z=r.start.z;z<std::min(16,r.start.z+r.size);++z)for(int y=r.start.y;y<std::min(16,r.start.y+r.size);++y)for(int x=r.start.x;x<std::min(16,r.start.x+r.size);++x)mask.set(idx(x,y,z));
      if(!creative)stock[b]-=int(mask.count())-before;
      std::bitset<Units> oldMask;if(auto it=matter.find(p);it!=matter.end())oldMask=it->second;
      if(particles)transferMask(p,b,mask&~oldMask,true);repairs.erase(p);raw(p,b);if(mask.all())matter.erase(p);else matter[p]=mask;altered.insert(p);dirty(p);wake(p);return true;
    }
    if(!creative)stock[b]-=Units;repairs.erase(p);set(p,b);if(particles)transferMask(p,b,std::bitset<Units>{}.set(),true);return true;
 }
 float support(I p)const{
    if(!solid(get(p)))return 0;
    if(get(p)==Bedrock||architectural.contains(p))return 100;
    auto anchor=[&](I q){return solid(get(q))&&!altered.contains(q)&&!matter.contains(q)&&q.y<elevation(q.x,q.z)-2;};
    if(anchor(p))return 100;auto it=stability.find(p);if(it!=stability.end())return it->second;
    if(altered.contains(p)||matter.contains(p))return 0;
    for(int i=1;i<=3;++i){I q=p+I{0,-i,0};if(anchor(q))return 100.f-5.f*i;if(!solid(get(q))||altered.contains(q)||matter.contains(q))break;}return 0;
 }
 float contact(I p,I q,int axis,int side)const{
    if(!solid(get(q)))return 0;const auto a=matter.find(p),b=matter.find(q);if(a==matter.end()&&b==matter.end())return 1;
    int count=0;for(int u=0;u<16;++u)for(int v=0;v<16;++v){int m[3]{},n[3]{};m[axis]=side?15:0;n[axis]=side?0:15;m[(axis+1)%3]=n[(axis+1)%3]=u;m[(axis+2)%3]=n[(axis+2)%3]=v;if((a==matter.end()||a->second.test(idx(m[0],m[1],m[2])))&&(b==matter.end()||b->second.test(idx(n[0],n[1],n[2]))))++count;}return count/256.f;
 }
 // Rebuild bottom-up in batches after the same ten-second quiet period.
 template<class Blocked> void restoreDue(Blocked blocked){
    std::vector<I> ready;for(const auto& [p,r]:repairs)if(!campContains(p)&&clock+.0005f>=r.due)ready.push_back(p);
    std::sort(ready.begin(),ready.end(),[](I a,I b){if(a.y!=b.y)return a.y<b.y;if(a.x!=b.x)return a.x<b.x;return a.z<b.z;});
    int budget=32;for(auto p:ready){if(budget--<=0)break;if(blocked(p)||repairs.contains(p+I{0,-1,0}))continue;
       auto& r=repairs.at(p);Block current=get(p);
       if(liquid(current)){int remaining=fluidLevel(p),capacity=0;std::vector<I> dest;
         for(auto d:{I{0,1,0},I{1,0,0},I{-1,0,0},I{0,0,1},I{0,0,-1}}){I q=p+d;if(inside(q)&&!campContains(q)&&(get(q)==Air||get(q)==current)){capacity+=8-fluidLevel(q);dest.push_back(q);}}
         if(capacity<remaining)continue;
         for(auto q:dest){int v=fluidLevel(q),n=std::min(remaining,8-v);if(n){moveFluid(p,q,current,n);remaining-=n;}if(!remaining)break;}
         current=Air;
       }
       if(current!=Air&&current!=r.type){repairs.erase(p);continue;}
       std::bitset<Units> mask;auto m=matter.find(p);if(current==r.type){if(m==matter.end())mask.set();else mask=m->second;}
       int batch=256;for(int y=0;y<16&&batch>0;++y)for(int z=0;z<16&&batch>0;++z)for(int x=0;x<16&&batch>0;++x){int n=idx(x,y,z);if(r.mask[n]&&!mask[n]){mask.set(n);--batch;}}
       raw(p,r.type);if(mask.all())matter.erase(p);else matter[p]=mask;
       critical.erase(p);stability.erase(p);dirty(p);wake(p);
       if((r.mask&~mask).none()){Block original=p.y==SurfaceY?Grass:p.y<SurfaceY?Stone:Air;
         if(mask.all()&&r.type==original)altered.erase(p);else altered.insert(p);repairs.erase(p);
       }else{altered.insert(p);r.due=clock+.1f;}
    }
 }
 // Detached components fall as short-lived physical debris; they no longer obstruct terrain.
 bool detach(I p,Block b){
    auto it=matter.find(p);if(it==matter.end())return false;
    auto mask=it->second;auto groups=connected(mask);if(groups.size()<2)return false;
    std::vector<int> detached;
    for(const auto& g:groups){bool attached=false;for(int n:g){I m=microPosition(n);for(auto d:directions){I q=m+d;I cell=p;if(q.x<0||q.x>=16||q.y<0||q.y>=16||q.z<0||q.z>=16){cell=p+d;q={local(q.x),local(q.y),local(q.z)};if(occupied(cell,q)){attached=true;break;}}}if(attached)break;}
      if(!attached)detached.insert(detached.end(),g.begin(),g.end());}
    return removeMatter(p,b,mask,detached,false,false);
 }
 void writeFluid(I p,Block b,int n){
    if(!inside(p)||get(p)==Bedrock)return;n=std::clamp(n,0,8);
    raw(p,n?b:Air);matter.erase(p);if(!n||!corrosive(b))acidPower.erase(p);if(n)fluid[p]=uint8_t(n);else{fluid.erase(p);fluidDue.erase(p);}
    altered.insert(p);dirty(p);wake(p);
 }
 void moveFluid(I p,I q,Block b,int amount){
    int n=fluidLevel(p),v=fluidLevel(q);amount=std::clamp(amount,0,std::min(n,8-v));if(!amount)return;
    int energy=corrosion(p),share=corrosive(b)?energy*amount/n:0,dest=corrosion(q);
    writeFluid(q,b,v+amount);writeFluid(p,b,n-amount);
    if(corrosive(b)){if(n>amount)acidPower[p]=energy-share;acidPower[q]=dest+share;}
    unsigned phase=unsigned(clock*100.f);
    for(int j=0;j<amount*5&&acidDrops.size()<4096;++j){unsigned h=hash(p.x*31+j+int(phase),p.z*17+p.y);int mx=int(h%16),mz=int((h>>8)%16);
       acidDrops.push_back({{p.x*16+mx,p.y*16+(q.y<p.y?0:std::max(0,n*2-1)),p.z*16+mz},b==Water?.5f:1.5f,b});}
 }
 // Corrosion advances one exposed microvoxel per column, in staggered droplets.
 bool corrodeFace(I source,I target,I direction,int level){
    auto b=get(target),fluidType=get(source);if(!solid(b)||b==Bedrock)return false;
    int limit=fluidType==Acid?std::min(24,corrosion(source)):fluidType==Lava?std::min(16,corrosion(source)):(b==Sand||b==Dirt||b==Grass||b==Path?1:0);if(!limit)return false;
    auto it=matter.find(target);auto mask=it==matter.end()?std::bitset<Units>{}.set():it->second;
    std::vector<int> removed;unsigned phase=unsigned(clock*5.f);int axis=direction.x?0:direction.y?1:2;
    for(int k=0;k<256&&int(removed.size())<limit;++k){unsigned j=(unsigned(k)*73u+hash(source.x+int(phase),source.z+source.y))%256u;int u=j%16,v=j/16;
      if(axis!=1&&u>=level*2)continue;
      for(int depth=0;depth<16;++depth){int a=(direction.x+direction.y+direction.z)<0?15-depth:depth;
        I m=axis==0?I{a,u,v}:axis==1?I{u,a,v}:I{v,u,a};int n=idx(m.x,m.y,m.z);if(!mask[n])continue;
        // Different columns are etched at different times; avoid uniform layers.
        if((hash(target.x*16+m.x+int(phase),target.z*16+m.z+target.y*31+m.y)&3u)==0)break;
        removed.push_back(n);if(acidDrops.size()<4096)acidDrops.push_back({{target.x*16+m.x,target.y*16+m.y,target.z*16+m.z},1.5f+float(j%7)*.1f,fluidType});break;
      }
    }
    if(corrosive(fluidType))acidPower[source]-=int(removed.size());
    bool changed=removeMatter(target,b,mask,removed,false,false,false);
    if(changed&&fluidType==Water)repairs.erase(target); // erosion is permanent on natural soft soil
    return changed;
 }
 void tickAcidDrops(float dt){
    for(auto& a:acidDrops){a.life-=dt;for(int k=0;k<(a.type==Water?5:a.type==Lava?1:2);++k){I g=a.micro+I{0,-1,0},p{floorDiv(g.x),floorDiv(g.y),floorDiv(g.z)},from{floorDiv(a.micro.x),floorDiv(a.micro.y),floorDiv(a.micro.z)};if(!inside(p)||campContains(p)!=campContains(from)||occupied(p,{local(g.x),local(g.y),local(g.z)}))break;a.micro=g;}}
    std::erase_if(acidDrops,[](auto& a){return a.life<=0;});
 }
 void stepFluid(I p){
    Block b=get(p);int n=fluidLevel(p);if(!n)return;
    auto permissible=[&](I q){return inside(q)&&campContains(q)==campContains(p);};
    I below=p+I{0,-1,0};
    auto react=[&](I q){Block other=get(q);if(liquid(other)&&other!=b){if(b!=Water||other!=Water){set(q,Stone);return true;}}return false;};
    if(permissible(below)){
      if(get(below)==Air||get(below)==b){int v=fluidLevel(below),move=std::min(b==Water?2:1,std::min(n,8-v));if(move){moveFluid(p,below,b,move);return;}}
      else react(below);
    }
    if(permissible(below)&&solid(get(below))&&get(below)!=Bedrock&&(corrosive(b)&&corrosion(p)>0)){
      corrodeFace(p,below,{0,-1,0},n);enqueue(p);return;
    }
    std::array<I,4> sides={p+I{-1,0,0},p+I{1,0,0},p+I{0,0,-1},p+I{0,0,1}};
    std::sort(sides.begin(),sides.end(),[&](I a,I c){return fluidLevel(a)<fluidLevel(c);});
    for(auto q:sides){if(!permissible(q)||react(q))continue;Block old=get(q);if(old!=Air&&old!=b)continue;int v=fluidLevel(q);if(n-v>=2){moveFluid(p,q,b,1);--n;}}
    // Lava ignites wood, acid corrodes adjacent exposed matter; never consume bedrock.
    bool active=false;for(auto d:directions){I q=p+d;if(!permissible(q))continue;Block old=get(q);
      
      if((d.y==0||(b==Water&&d.y==-1))&&solid(old)&&old!=Bedrock){if(!corrosive(b)||corrosion(p)>0)active|=corrodeFace(p,q,d,n);}
    }
    if(active)enqueue(p);
 }
 void tickFluids(){
    tickAcidDrops(.1f);
    std::vector<I> ready;for(auto [p,due]:fluidDue)if(due<=clock+.0005f)ready.push_back(p);
    int budget=96;for(auto p:ready){if(budget--<=0)break;auto it=fluidDue.find(p);if(it==fluidDue.end()||it->second>clock+.0005f)continue;fluidDue.erase(it);if(liquid(get(p)))stepFluid(p);}
    std::vector<I> burned;for(auto [p,due]:burning)if(due<=clock)burned.push_back(p);
    for(auto p:burned){burning.erase(p);auto b=get(p);if(b==Wood||b==Planks||b==Leaves||b==Door||b==Fence){recordDamage(p);set(p,Air);for(auto d:directions){I q=p+d;auto c=get(q);if(campContains(q)==campContains(p)&&(c==Wood||c==Planks||c==Leaves||c==Door||c==Fence))burning.try_emplace(q,clock+4.f);}}}
 }
 Block fluidAt(float x,float y,float z)const{I p{int(std::floor(x)),int(std::floor(y)),int(std::floor(z))};auto b=get(p);return liquid(b)&&y-p.y<fluidLevel(p)/8.f?b:Air;}
 bool survivalTick(float dt,float x,float y,float z,bool sprint=false,float elementResist=0,bool statusHazards=false){
    if(creative){hazardTime=0;hazardType=Air;return false;}hunger=std::max(0.f,hunger-dt*(sprint?.065f:.025f));
    if(hunger<=0)health=std::max(0.f,health-dt*.6f);
    auto a=fluidAt(x,y+.08f,z),b=fluidAt(x,y+.9f,z);
    Block contact=a==Acid||b==Acid?Acid:a==Lava||b==Lava?Lava:Air;
    if(contact!=Air){hazardTime=4;hazardType=contact;}else if(a==Water||b==Water){hazardTime=0;hazardType=Air;}
    float hazard=contact==Acid?6.f:contact==Lava?8.f:!statusHazards&&hazardTime>0?(hazardType==Acid?3.f:2.f):0.f;
    health=std::max(0.f,health-dt*hazard*(1.f-std::clamp(elementResist,0.f,80.f)*.01f));hazardTime=std::max(0.f,hazardTime-dt);return health<=0;
 }
 template<class Blocked> void tick(float dt,Blocked blocked){
    if(smooth){clock+=dt;return;}
    clock+=dt;tickFluids();float step=std::min(dt,.1f);for(auto& f:fragments){f.age+=dt;f.vy-=9.8f*step;float ny=f.y+f.vy*step;if(staticSolidAt(f.x,ny,f.z)){f.vy=std::abs(f.vy)*.22f;f.vx*=.45f;f.vz*=.45f;}else f.y=ny;f.x+=f.vx*step;f.z+=f.vz*step;}std::erase_if(fragments,[](const Fragment& f){return f.age>1.6f;});int budget=100,groupBudget=12;while(budget--&&!wakeQueue.empty()){
      I p=wakeQueue.front();wakeQueue.pop_front();queued.erase(p);Block b=get(p);if(b==Air||b==Bedrock)continue;
      if(liquid(b)){enqueue(p);continue;}
      I below=p+I{0,-1,0};if(b==Sand&&(get(below)==Air||liquid(get(below)))&&inside(below)&&campContains(p)==campContains(below)){
        auto m=matter.find(p);std::bitset<Units> copy;if(m!=matter.end())copy=m->second;bool partial=m!=matter.end();Block displaced=get(below);int level=fluidLevel(below);int charge=corrosion(below);set(below,b);if(partial)matter[below]=copy;if(liquid(displaced)){writeFluid(p,displaced,level);if(corrosive(displaced))acidPower[p]=charge;}else set(p,Air);continue;
      }
      if(architectural.contains(p)){critical.erase(p);continue;}
      if(!solid(b)||(!altered.contains(p)&&!matter.contains(p)&&p.y<elevation(p.x,p.z)-2))continue;
      float best=0;for(int i:{2,0,1,4,5}){if(b==Sand&&i!=2)continue;I q=p+directions[i];auto area=contact(p,q,i/2,i%2);if(area>0)best=std::max(best,support(q)*integrity(q)*std::sqrt(area)-(i==2?5.f:10.f));}
      float old=support(p);stability[p]=best;if(std::abs(old-best)>.05f)for(auto d:directions)enqueue(p+d);
      if(best<=0){if(!critical.contains(p))critical[p]=clock+3;}else{critical.erase(p);if(matter.contains(p)&&!repairs.contains(p)){if(groupBudget>0){--groupBudget;detach(p,b);}else enqueue(p);}else if(matter.contains(p)&&repairs.contains(p)&&repairs.at(p).due>clock+1.f){if(groupBudget>0){--groupBudget;detach(p,b);}else enqueue(p);}}
    }
    std::vector<I> fall;for(auto& [p,t]:critical)if(clock>=t)fall.push_back(p);for(auto p:fall){critical.erase(p);if(support(p)<=0&&get(p)!=Bedrock){auto m=matter.find(p);auto mask=m==matter.end()?std::bitset<Units>{}.set():m->second;std::vector<int> rest;for(int n=0;n<Units;++n)if(mask[n])rest.push_back(n);removeMatter(p,get(p),mask,rest,false,false);}}
    restoreDue(blocked);

 }
 void tick(float dt){tick(dt,[](I){return false;});}
 // Greedy merge each exposed plane within a chunk; damaged blocks use the same exposed-face algorithm at 1/16 scale.
 void rebuild(I key,Chunk& c){
    ++c.meshRevision;c.mesh.clear();if(!c.count){c.dirty=false;return;}I origin{key.x*16,key.y*16,key.z*16};
    auto emit=[&](int axis,int side,int plane,int u,int v,int w,int h,Block b,float scale,I base){std::array<float,3> p{float(base.x),float(base.y),float(base.z)};p[axis]+=plane*scale;p[(axis+1)%3]+=u*scale;p[(axis+2)%3]+=v*scale;c.mesh.push_back({p,w*scale,h*scale,uint8_t(axis),uint8_t(side),b});};
    auto merge=[&](std::array<Block,256>& mask,int axis,int side,int plane,float scale,I base){for(int v=0;v<16;++v)for(int u=0;u<16;){auto b=mask[u+v*16];if(!b){++u;continue;}int w=1,h=1;while(u+w<16&&mask[u+w+v*16]==b)++w;bool more=true;while(v+h<16&&more){for(int x=0;x<w;++x)if(mask[u+x+(v+h)*16]!=b){more=false;break;}if(more)++h;}for(int y=0;y<h;++y)for(int x=0;x<w;++x)mask[u+x+(v+y)*16]=Air;emit(axis,side,plane,u,v,w,h,b,scale,base);u+=w;}};
    for(int axis=0;axis<3;++axis)for(int side=0;side<2;++side)for(int p=0;p<16;++p){
      std::array<Block,256> mask{};for(int v=0;v<16;++v)for(int u=0;u<16;++u){I l{};int a[3]{};a[axis]=p;a[(axis+1)%3]=u;a[(axis+2)%3]=v;l={a[0],a[1],a[2]};I pos=origin+l;Block b=get(pos);if(!b||liquid(b)||matter.contains(pos))continue;I q=pos+directions[axis*2+side];Block adjacent=get(q);if(matter.contains(q)){
         // Subdivide only the contact face and emit the uncovered microcells.
         std::array<Block,256> exposed{};
         for(int j=0;j<16;++j)for(int i=0;i<16;++i){
             int n[3]{};n[axis]=side?0:15;n[(axis+1)%3]=i;n[(axis+2)%3]=j;
             if(!occupied(q,{n[0],n[1],n[2]}))exposed[i+j*16]=b;
         }
         merge(exposed,axis,side,side?16:0,1.f/16,pos);continue;
      }
      if((!adjacent||((liquid(adjacent)||adjacent==Glass||adjacent==Leaves)&&adjacent!=b)))mask[u+v*16]=b;}
      merge(mask,axis,side,p+side,1,origin);
    }
    for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){I p=origin+I{x,y,z};auto it=matter.find(p);if(it==matter.end())continue;Block b=get(p);
      for(int axis=0;axis<3;++axis)for(int side=0;side<2;++side)for(int a=0;a<16;++a){std::array<Block,256> mask{};for(int v=0;v<16;++v)for(int u=0;u<16;++u){int m[3]{};m[axis]=a;m[(axis+1)%3]=u;m[(axis+2)%3]=v;if(!it->second.test(idx(m[0],m[1],m[2])))continue;int n[3]={m[0],m[1],m[2]};n[axis]+=side?1:-1;I q=p;if(n[axis]<0||n[axis]>15){q=q+directions[axis*2+side];n[axis]=side?0:15;}if(!occupied(q,{n[0],n[1],n[2]}))mask[u+v*16]=b;}merge(mask,axis,side,a+side,1.f/16,p);}
    }
    for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
       I p=origin+I{x,y,z};Block b=get(p);if(!liquid(b))continue;float h=fluidLevel(p)/8.f;
       for(int axis=0;axis<3;++axis)for(int side=0;side<2;++side){I q=p+directions[axis*2+side];Block other=get(q);float low=other==b?fluidLevel(q)/8.f:0.f;
         if(axis==1){if(side?(h>=1&&other!=Air):(other==b||solid(other)))continue;
           c.mesh.push_back({{float(p.x),p.y+(side?h:0.f),float(p.z)},1,1,uint8_t(axis),uint8_t(side),b});
         }else{if(solid(other)&&!matter.contains(q))continue;if(low>=h)continue;std::array<float,3> a{float(p.x),p.y+low,float(p.z)};a[axis]+=side;c.mesh.push_back({a,axis==0?h-low:1.f,axis==2?h-low:1.f,uint8_t(axis),uint8_t(side),b});}
       }
    }
    c.dirty=false;
 }
 bool save(std::ostream& out)const{
    if(smooth){out<<std::setprecision(9)<<"EDW_SURFACE_1 "<<seed<<' '<<clock<<' '<<creative<<' '<<health<<' '<<hunger<<' '<<xp<<' '<<food<<'\n';return surfaceField.save(out);}

    out<<std::setprecision(9)<<"EDW_FLAT_4 "<<seed<<' '<<clock<<' '<<creative<<' '<<health<<' '<<hunger<<' '<<xp<<' '<<food<<' '<<altered.size()<<'\n';for(auto n:stock)out<<n<<' ';out<<'\n';
    for(auto p:altered){out<<p.x<<' '<<p.y<<' '<<p.z<<' '<<int(get(p))<<' ';auto m=matter.find(p);out<<(m==matter.end()?"-":m->second.to_string())<<' '<<(fluid.contains(p)?int(fluid.at(p)):0)<<' '<<corrosion(p)<<'\n';}
    out<<repairs.size()<<'\n';for(const auto& [p,r]:repairs)out<<p.x<<' '<<p.y<<' '<<p.z<<' '<<int(r.type)<<' '<<std::max(0.f,r.due-clock)<<' '<<r.mask.to_string()<<'\n';return bool(out);
 }
 bool loadSmooth(std::istream& in){
    std::string tag;uint32_t s;float time,hp,hn,ex;int foods;bool mode;
    if(!(in>>tag>>s>>time>>mode>>hp>>hn>>ex>>foods)||tag!="EDW_SURFACE_1"||!std::isfinite(time)||!std::isfinite(hp)||!std::isfinite(hn)||!std::isfinite(ex)||foods<0)return false;
    surfaceworld::Terrain field;field.rules=surfaceField.rules;if(!field.load(in))return false;
    generateSmooth(s);surfaceField=std::move(field);clock=time;creative=mode;health=std::clamp(hp,0.f,10000.f);hunger=std::clamp(hn,0.f,20.f);xp=std::max(0.f,ex);food=foods;return true;
 }
 bool load(std::istream& in){if(smooth)return loadSmooth(in);std::string tag;uint32_t s;float time,hp,hn,experience;int foods;bool mode;size_t count;if(!(in>>tag>>s>>time>>mode>>hp>>hn>>experience>>foods>>count)||(tag!="EDW_FLAT_1"&&tag!="EDW_FLAT_2"&&tag!="EDW_FLAT_3"&&tag!="EDW_FLAT_4")||!std::isfinite(time)||!std::isfinite(hp)||!std::isfinite(hn)||!std::isfinite(experience)||count>Side*Side*501u)return false;
    std::array<int64_t,StockSize> inv{};for(int j=0;j<((tag=="EDW_FLAT_3"||tag=="EDW_FLAT_4")?StockSize:18);++j)if(!(in>>inv[j])||inv[j]<0)return false;
    if(tag!="EDW_FLAT_3"&&tag!="EDW_FLAT_4")inv[Acid]=Units;
    struct Change{I p;Block b;std::string mask;int level,charge;};std::vector<Change> edits;for(size_t i=0;i<count;++i){I p;int b,level;std::string m;if(!(in>>p.x>>p.y>>p.z>>b>>m>>level)||!inside(p)||p.y==Bottom||!validBlock(b)||level<0||level>8||(m!="-"&&(m.size()!=Units||m.find_first_not_of("01")!=std::string::npos)))return false;int charge=corrosive(Block(b))?5*Units*std::max(1,level)/8:0;if(tag=="EDW_FLAT_4"&&(!(in>>charge)||charge<0||charge>5*Units))return false;edits.push_back({p,Block(b),std::move(m),level,charge});}
    std::unordered_map<I,Repair,Hash> pending;
    if(tag=="EDW_FLAT_2"||tag=="EDW_FLAT_3"||tag=="EDW_FLAT_4"){
        size_t n;if(!(in>>n)||n>Side*Side*501u)return false;
        for(size_t i=0;i<n;++i){I p;int b;float remaining;std::string mask;
           if(!(in>>p.x>>p.y>>p.z>>b>>remaining>>mask)||!inside(p)||p.y==Bottom||b<=Air||!validBlock(b)||b==Bedrock||liquid(Block(b))||!std::isfinite(remaining)||remaining<0||remaining>RepairDelay+.1f||mask.size()!=Units||mask.find_first_not_of("01")!=std::string::npos)return false;
           pending.emplace(p,Repair{Block(b),std::bitset<Units>(mask),time+remaining});
        }
    }else{
        // Recover pre-update damage to natural terrain without replacing constructed materials.
        for(const auto& e:edits){Block natural=e.p.y==SurfaceY?Grass:e.p.y<SurfaceY?Stone:Air;
          if(natural!=Air&&(e.b==Air||(e.b==natural&&e.mask!="-"))){std::bitset<Units> full;full.set();pending.emplace(e.p,Repair{natural,full,time+RepairDelay});}}
    }
    generate(s);clock=time;creative=mode;health=std::clamp(hp,0.f,10000.f);hunger=std::clamp(hn,0.f,20.f);xp=std::max(0.f,experience);food=std::max(0,foods);stock=inv;for(auto& e:edits){set(e.p,e.b);if(liquid(e.b)&&e.level>0)fluid[e.p]=uint8_t(e.level);if(corrosive(e.b))acidPower[e.p]=e.charge;if(e.b!=Air&&e.mask!="-"){matter[e.p]=std::bitset<Units>(e.mask);dirty(e.p);}}repairs=std::move(pending);return true;
 }
};
}

