#pragma once
#include "VoxelWorld.h"
#include <optional>
#include <string_view>
#include <cctype>
#include <sstream>
namespace edw::commands {
inline std::string lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
inline std::vector<std::string> words(const std::string& s){std::vector<std::string> v;std::istringstream i(s);std::string w;while(i>>w)v.push_back(lower(w));return v;}
inline bool smoothCommands=false;
inline const std::vector<std::string>& commandNames(){static const std::vector<std::string> surface={"/effect","/particle","/sound","/playsound","/list","/help","/terrain","/time","/gamemode","/gm","/fly","/flyspeed","/giveitem","/status","/estado","/online"};if(smoothCommands)return surface;static const std::vector<std::string> a={"/effect","/particle","/sound","/playsound","/list","/help","/set","/replace","/sphere","/hsphere","/walls","/poss1","/poss2","/pos1","/pos2","/wand","/undo","/redo","/deselect","/time","/gamemode","/gm","/fly","/flyspeed","/giveitem","/status","/estado","/online"};return a;}
inline const std::vector<std::string>& particles(){static const std::vector<std::string> a={"fire","smoke","water","chi","spark","poison","blood","heal","darkness","dust"};return a;}
inline const std::vector<std::string>& sounds(){static const std::vector<std::string> a={"attack_left","attack_right","voice","stop"};return a;}
inline const std::vector<std::string>& targets(){static const std::vector<std::string> a={"me","target","npcs","all"};return a;}
inline std::vector<std::string> effects(){std::vector<std::string> a;for(auto& d:status::definitions)a.emplace_back(d.key);return a;}
inline const std::vector<std::pair<std::string,voxel::Block>>& blockRegistry(){using namespace voxel;static const std::vector<std::pair<std::string,Block>> b={{"air",Air},{"grass_block",Grass},{"dirt",Dirt},{"stone",Stone},{"wood",Wood},{"leaves",Leaves},{"sand",Sand},{"brick",Brick},{"glass",Glass},{"water",Water},{"planks",Planks},{"path",Path},{"snow",Snow},{"clay",Clay},{"lava",Lava},{"door",Door},{"fence",Fence},{"acid",Acid}};return b;}
inline std::vector<std::string> blocks(){std::vector<std::string> v;for(auto& p:blockRegistry())v.push_back(p.first);return v;}
inline std::optional<voxel::Block> block(std::string s){s=lower(s);if(s=="grass")s="grass_block";for(auto& p:blockRegistry())if(s==p.first)return p.second;return {};}
inline std::vector<std::string> choices(const std::vector<std::string>& w,size_t n){
 if(n==0)return commandNames();if(w.empty())return {};auto c=w[0];
 if(c=="/effect"){if(n==1)return targets();if(n==2){auto e=effects();e.insert(e.begin(),"clear");return e;}if(n==3&&w.size()>2&&w[2]=="clear")return effects();if(n==3)return {"1","5","10","30","60"};if(n==4)return {"0.5","1","2","3","5"};}
 if(c=="/particle"){if(n==1)return particles();if(n==2)return {"1","10","30","60","100"};if(n==3)return {"1","3","5","10"};if(n==4)return targets();}
 if(c=="/sound"||c=="/playsound")return n==1?sounds():std::vector<std::string>{};
 if(smoothCommands&&c=="/terrain"){if(n==1)return {"dig"};if(n==2)return {"0.5","1","2","3"};return {};}
 if(smoothCommands&&c=="/list"&&n==1)return {"terrain","effects","particles","sounds","commands"};
 if(smoothCommands&&std::find(commandNames().begin(),commandNames().end(),c)==commandNames().end())return {};
 if(c=="/list"&&n==1)return {"blocks","effects","particles","sounds","commands"};
 if((c=="/set"||c=="/sphere"||c=="/hsphere"||c=="/walls")&&n==1)return blocks();
 if(c=="/replace"&&(n==1||n==2))return blocks();
 if((c=="/sphere"||c=="/hsphere")&&n==2)return {"1","2","3","5","8","12"};
 if(c=="/time"){if(n==1)return {"set"};if(n==2&&w.size()>1&&w[1]=="set"){std::vector<std::string> a={"day","night"};for(int i=1;i<=24;++i)a.push_back(std::to_string(i));return a;}return {};}
 if(c=="/online"&&n==1)return {"join","status","leave"};
 if((c=="/gm"||c=="/gamemode")&&n==1)return {"1","2","3"};
 if((c=="/status"||c=="/estado")&&n==1){auto v=effects();v.push_back("clear");return v;}
 if((c=="/status"||c=="/estado")&&n==2)return {"1","5","10","30","60","target"};
 if((c=="/status"||c=="/estado")&&n==3)return {"self","target"};
 if(c=="/wand"&&n==1)return {"on","off"};if(c=="/flyspeed"&&n==1)return {"1","5","10","20","30"};
 if(c=="/giveitem"&&n==1){std::vector<std::string> a;for(int i=1;i<=(smoothCommands?53:50);++i)a.push_back(std::to_string(i));return a;}if(c=="/giveitem"&&n==2)return {"1","5","10","25","99"};
 return {};
}
inline std::vector<std::string> suggest(const std::string& line){
 if(line.empty()||line.front()!='/')return {};auto w=words(line);bool endSpace=std::isspace(static_cast<unsigned char>(line.back()));size_t n=endSpace?w.size():w.empty()?0:w.size()-1;std::string prefix=endSpace||w.empty()?"":w.back();auto all=choices(w,n);std::erase_if(all,[&](const std::string& s){return s.rfind(prefix,0)!=0;});return all;
}
inline bool complete(std::string& line,size_t selected,bool space){auto options=suggest(line);if(options.empty())return false;auto pos=line.find_last_of(" ");size_t start=pos==std::string::npos?0:pos+1;auto token=lower(line.substr(start));selected=std::min(selected,options.size()-1);if(space&&options[selected]==token)return false;line.replace(start,std::string::npos,options[selected]);line+=' ';return true;}

// Completion is based on the argument under the caret, not the end of the input.
inline std::vector<std::string> suggestAt(const std::string& line,size_t caret){
 caret=std::min(caret,line.size());return caret?suggest(line.substr(0,caret)):std::vector<std::string>{};
}
inline bool completeAt(std::string& line,size_t& caret,size_t selected,size_t limit=180){
 caret=std::min(caret,line.size());auto options=suggestAt(line,caret);if(options.empty())return false;
 size_t start=caret,end=caret;while(start>0&&!std::isspace(static_cast<unsigned char>(line[start-1])))--start;
 while(end<line.size()&&!std::isspace(static_cast<unsigned char>(line[end])))++end;
 const auto& choice=options[std::min(selected,options.size()-1)];
 std::string next=line;next.replace(start,end-start,choice);
 size_t cursor=start+choice.size();
 if(cursor==next.size()||!std::isspace(static_cast<unsigned char>(next[cursor])))next.insert(cursor,1,' ');
 if(next.size()>limit)return false;
 line=std::move(next);caret=cursor+1;return true;
}

struct Cell {
 voxel::I p{};voxel::Block type=voxel::Air;std::optional<std::bitset<voxel::Units>> matter;std::optional<voxel::Repair> repair;
 int level=0,acid=0;bool altered=false;
 static Cell read(const voxel::Terrain& t,voxel::I p){Cell c;c.p=p;c.type=t.get(p);if(auto it=t.matter.find(p);it!=t.matter.end())c.matter=it->second;if(auto it=t.repairs.find(p);it!=t.repairs.end())c.repair=it->second;c.level=t.fluidLevel(p);c.acid=t.corrosion(p);c.altered=t.altered.contains(p);return c;}
 void restore(voxel::Terrain& t)const{t.repairs.erase(p);t.set(p,type);if(matter)t.matter[p]=*matter;if(repair)t.repairs[p]=*repair;if(voxel::liquid(type))t.fluid[p]=uint8_t(level);if(voxel::corrosive(type))t.acidPower[p]=acid;if(!altered)t.altered.erase(p);t.dirty(p);t.wake(p);}
};
struct Edit {std::vector<Cell> before,after;};
struct Editor {
 static constexpr size_t Limit=8192,History=12;
 std::optional<voxel::I> first,second;bool wand=false;std::vector<Edit> undo,redo;
 static bool safe(const voxel::Terrain& t,voxel::I p){return voxel::inside(p)&&t.get(p)!=voxel::Bedrock&&!t.architectural.contains(p);}
 bool select(int n,voxel::I p){if(!voxel::inside(p))return false;(n==1?first:second)=p;return true;}
 bool region(std::vector<voxel::I>& out,bool walls=false)const{
  if(!first||!second)return false;auto a=*first,b=*second;voxel::I lo{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)},hi{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};
  if(int64_t(hi.x-lo.x+1)*(hi.y-lo.y+1)*(hi.z-lo.z+1)>int64_t(Limit))return false;
  for(int y=lo.y;y<=hi.y;++y)for(int z=lo.z;z<=hi.z;++z)for(int x=lo.x;x<=hi.x;++x)if(!walls||x==lo.x||x==hi.x||z==lo.z||z==hi.z)out.push_back({x,y,z});return true;
 }
 static bool sphere(std::vector<voxel::I>& out,voxel::I center,int r,bool hollow){if(r<1||r>12)return false;for(int y=-r;y<=r;++y)for(int z=-r;z<=r;++z)for(int x=-r;x<=r;++x){int d=x*x+y*y+z*z;if(d<=r*r&&(!hollow||d>(r-1)*(r-1))){out.push_back(center+voxel::I{x,y,z});if(out.size()>Limit)return false;}}return true;}
 template<class CanPlace> size_t apply(voxel::Terrain& t,const std::vector<voxel::I>& cells,voxel::Block b,std::optional<voxel::Block> from,CanPlace allow){
  if(!t.creative||!voxel::validBlock(b)||b==voxel::Bedrock||cells.size()>Limit)return 0;
  Edit e;for(auto p:cells){if(!safe(t,p)||(from&&t.get(p)!=*from)||!allow(p,b))continue;if(t.get(p)==b&&t.integrity(p)==(b==voxel::Air?0.f:1.f)&&!t.repairs.contains(p))continue;
   e.before.push_back(Cell::read(t,p));t.repairs.erase(p);t.set(p,b);e.after.push_back(Cell::read(t,p));}
  size_t n=e.before.size();if(n){undo.push_back(std::move(e));if(undo.size()>History)undo.erase(undo.begin());redo.clear();}return n;
 }
 template<class CanPlace> size_t replay(voxel::Terrain& t,bool forward,CanPlace allow){
  auto& source=forward?redo:undo;auto& dest=forward?undo:redo;if(!t.creative||source.empty())return 0;auto& e=source.back();auto& list=forward?e.after:e.before;
  for(auto& c:list)if(!safe(t,c.p)||!allow(c.p,c.type))return 0;for(auto& c:list)c.restore(t);size_t n=list.size();dest.push_back(std::move(e));source.pop_back();return n;
 }
};
inline constexpr int atlasCells[status::Count]={0,1,2,3,4,5,7,8,9,10,11,12,13,14,6,16,17,18,15};
}
