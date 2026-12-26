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
    using namespace edw;
    static_assert(lowpoly::hairCount==54);
    auto legacy=jrhc::decode(jrhc::codes[2]);
    check(legacy.strands[0].length==1&&legacy.strands[0].raw[1]==80&&legacy.trailer==20,"legacy conversion");
    check(jrhc::root(4).x<0&&jrhc::root(14).x>0&&jrhc::root(24).z>4&&jrhc::root(55).y==-7.5f,"root groups");
    for(auto bad:{std::string("bad"),std::string(392,'a'),std::string(786,'-')}){
        try{jrhc::decode(bad);check(false,"bad code accepted");}catch(const std::invalid_argument&){}
    }
    for(size_t body=0;body<2;body++)for(size_t i=0;i<c.hair.size();i++){
        auto& mesh=c.hairstyle(body,i);
        check(mesh.empty()==(i==12),"only JRHC 01 is bald");
        if(i>=8&&i<12){
            bool attached=false;
            for(auto& t:mesh)for(auto p:t.points)
                if(std::abs(p.x)<.001f&&std::abs(p.y-.25f)<.001f&&std::abs(p.z-.141f)<.002f)attached=true;
            check(attached,"MPM nape attachment");
        }
        if(i>=8)for(auto& t:mesh){
            check(t.bone==10&&t.shade>0&&t.shade<=1,"head attachment and tint");
            for(auto p:t.points){
                auto q=lowpoly::point(m,10,p);
                check(std::isfinite(q.x+q.y+q.z)&&lowpoly::dot(p,p)<2.f,"valid mesh");
            }
        }
    }
    check(c.hair[13].size()==1020&&c.hair[14].size()==708&&c.hair[37].size()==2688,"JRHC lengths");
    for(auto& h:c.maleClothes)check(!h.empty(),"male clothing");
    for(auto& h:c.femaleClothes)check(!h.empty(),"female clothing");
    std::cout<<"54 hairstyles validated on both bodies\n";
}
