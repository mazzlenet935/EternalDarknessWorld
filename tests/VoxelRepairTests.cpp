#include "VoxelWorld.h"
#include <iostream>
#include <sstream>
using namespace edw::voxel;
int main(){
 Terrain t;t.generate();I p{2,4,2};Hit h{p,{2,5,2},{8,15,8},{40,80,40},Grass,true};
 if(!t.mine(h,4)||t.repairs.size()!=1)return 1;
 for(int i=0;i<90;++i)t.tick(.1f);
 if(t.integrity(p)>=1)return 2;
 h.micro={0,15,0};if(!t.mine(h,4))return 3;
 for(int i=0;i<90;++i)t.tick(.1f);
 if(t.integrity(p)>=1)return 4;
 std::stringstream save;if(!t.save(save))return 5;Terrain restored;if(!restored.load(save)||restored.repairs.empty())return 6;
 for(int i=0;i<11;++i)restored.tick(.1f,[](I){return true;});
 if(restored.integrity(p)>=1)return 7;
 restored.tick(.1f);for(int i=0;i<20&&restored.integrity(p)<1.f;++i)restored.tick(.1f);if(restored.integrity(p)!=1.f||restored.get(p)!=Grass)return 8;
 Hit full{p,{2,5,2},{8,8,8},{40,80,40},Grass,true};
 if(!restored.mine(full,30)||restored.get(p)!=Air)return 9;
 for(int i=0;i<101;++i)restored.tick(.1f);
 if(restored.get(p)!=Grass||restored.integrity(p)<=0||restored.integrity(p)>=1)return 10;
 for(int i=0;i<20;++i)restored.tick(.1f);if(restored.integrity(p)!=1)return 13;
 // Never replace a newly constructed block.
 restored.mine(full,30);Hit build{{2,3,2},p,{8,15,8},{40,64,40},Stone,true};
 if(!restored.place(build,Stone,false,16))return 11;
 for(int i=0;i<105;++i)restored.tick(.1f);
 if(restored.get(p)!=Stone)return 12;
 std::cout<<"10-second regeneration, reset on damage, complete blocks, persistence, player protection and construction safety passed\n";
}
