#pragma once
#include "JRHCAdapter.h"
#include "HairTextures.h"
#include "Anatomy.h"
namespace edw::lowpoly {
inline constexpr const char* hairLabels[]={"PEINADO 1","PEINADO 2","PEINADO 3","PEINADO 4","PEINADO 5","PEINADO 6","PEINADO 7","PEINADO 8","MPM LONG","MPM THIN","MPM STYLED","MPM PONYTAIL",
    "JRHC 01 SIN PELO", "JRHC 02", "JRHC 03", "JRHC 04", "JRHC 05", "JRHC 06", "JRHC 07", "JRHC 08", "JRHC 09", "JRHC 10", "JRHC 11", "JRHC 12", "JRHC 13", "JRHC 14", "JRHC 15", "JRHC 16", "JRHC 17", "JRHC 18", "JRHC 19", "JRHC 20", "JRHC 21", "JRHC 22", "JRHC 23", "JRHC 24", "JRHC 25", "JRHC 26", "JRHC 27", "JRHC 28", "JRHC 29", "JRHC 30", "JRHC 31", "JRHC 32", "JRHC 33", "JRHC 34", "JRHC 35", "JRHC 36",
    "NPC M1","NPC M2","NPC M3","NPC M4","NPC F1","NPC F2"};
inline constexpr size_t hairCount=std::size(hairLabels);
static_assert(hairCount==12+std::size(jrhc::codes)+std::size(hairdata::skin));
// Render both sides of the original MPM 8x12 simple part. Keep the
// authored 0.748/0.75 pixel scale and move the original Z=3 pivot
// to the Base Blank nape. At Y=.25 both meshes have a rear depth of .141.
inline Mesh mpmHair(size_t style){
    Mesh mesh;
    auto p=[](float x,float y){return Vec{(x-4.f)*.748f/16.f,(4.f-y*.75f)/16.f, .141f};};
    for(int y=0;y<12;++y)for(int x=0;x<8;++x){
        int pixel=hairdata::mpm[style][8*y+x];
        if(!pixel)continue;
        auto add=[&](Vec a,Vec b,Vec c){
            Vec n=unit(cross(blank::sub(b,a),blank::sub(c,a)));
            mesh.push_back({10,0,{a,b,c},{n,n,n},pixel/255.f});
            n=blank::mul(n,-1.f);
            mesh.push_back({10,0,{a,c,b},{n,n,n},pixel/255.f});
        };
        Vec a=p(float(x),float(y)),b=p(float(x+1),float(y)),c=p(float(x+1),float(y+1)),d=p(float(x),float(y+1));
        add(a,b,c);add(a,c,d);
    }
    return mesh;
}
// Sample the two Minecraft head UV layers on the actual Base Blank surface.
// Subdivide before sampling so the original hairline survives large triangles.
inline Mesh skinHair(const Mesh& body,size_t style){
    Mesh mesh;
    auto emit=[&](auto& self,Vec a,Vec b,Vec c,int depth)->void{
        if(depth){
            auto ab=blank::mix(a,b,.5f),bc=blank::mix(b,c,.5f),ca=blank::mix(c,a,.5f);
            self(self,a,ab,ca,depth-1);self(self,ab,b,bc,depth-1);
            self(self,ca,bc,c,depth-1);self(self,ab,bc,ca,depth-1);return;
        }
        Vec mid=blank::mul(blank::add(a,blank::add(b,c)),1.f/3.f);
        float x=mid.x/.169f,y=(mid.y-.208f)/.196f,z=(mid.z+.0375f)/.182f;
        float d=std::max({std::abs(x),std::abs(y),std::abs(z),.001f});
        int u=8,v=8;float s=x,t=-y;
        if(std::abs(y)==d){u=y>0?8:16;v=0;t=-z;}
        else if(std::abs(x)==d){u=x>0?16:0;s=x>0?z:-z;}
        else if(z>0){u=24;s=-x;}
        auto pixel=[&](float q){return std::clamp(int(4+4*q/d),0,7);};
        int k=(v+pixel(t))*64+u+pixel(s);
        auto& tex=hairdata::skin[style];
        int value=tex[k+32]?tex[k+32]:tex[k];if(!value)return;
        Vec center{0,.208f,-.0375f};
        auto lift=[&](Vec p){return blank::mix(center,p,1.035f);};
        Vec n=unit(cross(blank::sub(b,a),blank::sub(c,a)));
        mesh.push_back({10,0,{lift(a),lift(b),lift(c)},{n,n,n},value/255.f});
    };
    for(auto& t:body)if(t.bone==10)emit(emit,t.points[0],t.points[1],t.points[2],2);
    return mesh;
}
struct Catalog {
    std::array<Mesh,bodyCount> bodies;
    std::array<Mesh,hairCount> hair;
    std::array<Mesh,hairCount-8> fittedFemale;
    const Mesh& hairstyle(size_t body,size_t index)const{
        return femaleBody(body)&&index>=8?fittedFemale.at(index-8):hair.at(index);
    }
    std::array<Mesh,3> maleClothes,femaleClothes;
    explicit Catalog(const std::filesystem::path& base){
        for(size_t i=0;i<bodyCount;++i)bodies[i]=load(base/(std::string(bodyFiles[i])+".bin"));
        for(size_t i=0;i<bodyCount;++i)if(i!=mujerBase)anatomy::prepare(bodies[i],femaleBody(i),true);
        for(size_t i=0;i<8;++i)hair[i]=load(base/("hair"+std::to_string(i+1)+".bin"));
        for(size_t i=8;i<hair.size();++i){
            if(i>=48){
                hair[i]=skinHair(bodies[0],i-48);
                fittedFemale[i-8]=skinHair(bodies[1],i-48);
            }else{
                hair[i]=i<12?mpmHair(i-8):jrhc::generate(jrhc::codes[i-12]);
                auto& fitted=fittedFemale[i-8];fitted=hair[i];
                // The female head has the same height/depth but is 3% narrower.
                for(auto& t:fitted){
                    for(auto& p:t.points)p.x*=.164f/.1691f;
                    for(auto& n:t.normals)n=unit({n.x*.1691f/.164f,n.y,n.z});
                }
            }
        }
        for(size_t i=0;i<3;++i){
            maleClothes[i]=load(base/("cloth_male"+std::to_string(i+1)+".bin"));
            femaleClothes[i]=load(base/("cloth_female"+std::to_string(i+1)+".bin"));
            anatomy::prepare(maleClothes[i],false,false);
            anatomy::prepare(femaleClothes[i],true,false);
        }
    }
};
// Cast along the original face's forward (-Z) direction to attach procedural eyes
// to the actual selected head surface rather than hard-coding depth.
inline bool faceDepth(const Mesh& mesh,float x,float y,float& z){
    bool hit=false;z=std::numeric_limits<float>::infinity();
    for(auto& t:mesh)if(t.bone==10){
        const auto& a=t.points[0];const auto& b=t.points[1];const auto& c=t.points[2];
        float det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
        if(std::abs(det)<1e-9f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/det;
        float v=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/det;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f){z=std::min(z,u*a.z+v*b.z+(1-u-v)*c.z);hit=true;}
    }
    return hit;
}
}
