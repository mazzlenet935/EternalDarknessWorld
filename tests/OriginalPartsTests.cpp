#include "OriginalParts.h"
#include "CreatorUI.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
 if(argc!=3)return 1;
 identity::Catalog c(argv[1]);lowpoly::Catalog models(argv[2]);
 std::array<size_t,identity::partSlots> previous{};for(size_t i=0;i<previous.size();++i)previous[i]=c.parts[i].size();
 original::append(c);size_t count=0;identity::Selection saved;
 for(size_t i=0;i<c.parts.size();++i){
  if(i!=4&&c.parts[i].size()<=previous[i])return 2;
  for(size_t j=previous[i];j<c.parts[i].size();++j){
   ++count;auto& p=c.parts[i][j];if(p.name.empty())return 3;
   for(auto& body:models.bodies){
    auto ts=p.fittedSlot>=0?original::fit(p,body):p.triangles;if(ts.empty())return 4;
    for(auto& t:ts){if(t.bone<0||size_t(t.bone)>=blank::boneCount)return 5;for(auto q:t.points)if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||std::abs(q.x)>4||std::abs(q.y)>4||std::abs(q.z)>4)return 6;}
   }
  }
  saved.part[i]=c.parts[i].size();saved.partColor[i]=i%9;
 }
 if(count<40)return 7;
 std::stringstream f;identity::write(f,saved);identity::Selection loaded;if(!identity::read(f,loaded,c)||loaded!=saved)return 8;
 std::stringstream old;old<<"EDW_IDENTITY_1 0 0 1 ";for(size_t i=0;i<7;++i)old<<"0 ";for(size_t i=0;i<11;++i)old<<(i==0?1:0)<<" ";
 if(!identity::read(old,loaded,c)||loaded.part[0]!=1||loaded.part[11]!=0||loaded.partColor[0]!=0)return 9;
 creator::Browser b;b.open(creator::Equipment);for(size_t i=0;i<5;++i){b.choose(i);if(creator::partSlot(b)!=11+i)return 10;}
 std::cout<<"Validated "<<count<<" original items, fitted meshes on all 10 bodies, wardrobe save migration and slots\n";
}
