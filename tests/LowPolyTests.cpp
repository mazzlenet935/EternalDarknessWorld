#include "LowPoly.h"
#include <iostream>
#include <cstdlib>
void check(bool b,const char* message){if(!b){std::cerr<<message<<'\n';std::exit(1);}}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    edw::lowpoly::Catalog c(argv[1]);
    check(c.bodies[0].size()==4826,"male triangle count");
    check(c.bodies[1].size()==6494,"female triangle count");
    auto m=edw::blank::transforms(edw::blank::sampleClip(0,0));
    for(auto& b:c.bodies){
        check(!b.empty(),"body mesh");
        float low=edw::lowpoly::footHeight(b,m),high=-100;
        for(auto& t:b)for(auto p:t.points){auto v=edw::lowpoly::point(m,t.bone,p);high=std::max(high,v.y);}
        check(high-low>1.6f&&high-low<2.0f,"body scale");
        float z;check(edw::lowpoly::faceDepth(b,.067f,.225f,z),"face attachment");
    }
    for(auto& h:c.hair)check(!h.empty(),"hair mesh");
    for(auto& h:c.maleClothes)check(!h.empty(),"male clothing");
    for(auto& h:c.femaleClothes)check(!h.empty(),"female clothing");
    std::cout<<"All 24 original ECC meshes decoded and validated\n";
}
