#include "Identity.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
 if(argc!=2)return 1;identity::Catalog c(argv[1]);
 if(c.faces[0].size()!=12||c.faces[3].size()!=54||c.faces[4].size()!=107||c.parts[0].empty()||c.motions.empty()||c.voices.size()!=9)return 2;
 identity::Selection s,t;s.face[3]=54;s.voice=9;s.motion=1;s.nose=1.2f;
 std::stringstream f;identity::write(f,s);if(!identity::read(f,t,c)||s!=t)return 3;
 for(auto& m:c.motions){auto p=m.sample(.5f);for(auto& b:p)if(!std::isfinite(b.rotation.x))return 4;}
 for(auto& v:c.voices)for(auto& wav:v.sounds)if(wav.size()<44||std::string(wav.begin(),wav.begin()+4)!="RIFF")return 5;
 std::cout<<"Native identity banks, persistence, motion and audio validated\n";
}
