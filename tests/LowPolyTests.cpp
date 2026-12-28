#include "SecondaryMotion.h"
#include <iostream>
#include <cstdlib>
void check(bool b,const char* message){if(!b){std::cerr<<message<<'\n';std::exit(1);}}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    edw::lowpoly::Catalog c(argv[1]);
    check(edw::lowpoly::load(std::filesystem::path(argv[1])/"male.bin").size()==4826,"male source triangle count");
    check(edw::lowpoly::load(std::filesystem::path(argv[1])/"female.bin").size()==6494,"female source triangle count");
    auto& imported=c.bodies[edw::lowpoly::mujerBase];
    check(imported.size()==11752,"Mujer Base GLB triangle count");
    std::array<int,5> parts{};
    for(auto& t:imported)++parts.at(t.region);
    check(parts==std::array<int,5>{10758,44,270,194,486},"all GLB materials");
    for(auto& body:c.bodies){
        check(body.size()<12000,"bounded prepared mesh");
        for(int bone:{17,23}){
            size_t hand=0;for(auto& t:body)if(t.bone==bone)++hand;
            check(hand>500&&hand<3000,"continuous hand geometry");
        }
    }
    for(size_t body=0;body<2;++body){
        using namespace edw;
        auto& mesh=c.bodies[body];
        // The palm now goes directly to the wrist ring. The old collar
        // placed a second thumb root at y=17.4, protruding towards -Z.
        for(int side:{-1,1}){
            float heel=-10,sole=-10,toe=10,wrist=10;
            float widths[3]{};
            for(const auto& t:mesh)for(auto v:t.points){
                Vec p=anatomy::rest(t.bone,v);
                if(t.bone==(side==1?17:23)&&p.y>17.25f)wrist=std::min(wrist,p.z);
                if(t.bone==(side==1?38:41)){
                    if(p.y>.35f&&p.y<.9f)heel=std::max(heel,p.z);
                    if(p.y<.16f)sole=std::max(sole,p.z);
                    toe=std::min(toe,p.z);
                }
                if(t.bone==(side==1?37:40)){
                    int i=p.y<5?0:p.y<8?1:2;
                    widths[i]=std::max(widths[i],std::abs(p.x));
                }
            }
            check(wrist>(body==0?-.96f:-.86f)&&wrist<-.4f,"smooth wrist contour");
            check(heel>sole+.1f&&heel-toe>5.5f,"rounded heel and foot length");
            check(widths[0]<widths[2]&&widths[2]<widths[1],"calf tapers at both ends");
        }
        if(body==1){
            // Cross sections through each phalanx must have four separate
            // finger spans, even before the editor applies any pose.
            for(int hand:{17,23})for(float level:{15.55f,15.74f,15.92f}){
                std::vector<std::pair<float,float>> spans;
                for(auto& t:mesh)if(t.bone==hand){
                    float lo=10,hi=-10;
                    for(int i=0;i<3;++i){
                        auto a=anatomy::rest(hand,t.points[i]),b=anatomy::rest(hand,t.points[(i+1)%3]);
                        if((a.y>level)==(b.y>level))continue;
                        float z=a.z+(b.z-a.z)*(level-a.y)/(b.y-a.y);
                        lo=std::min(lo,z);hi=std::max(hi,z);
                    }
                    if(hi>=lo)spans.emplace_back(lo,hi);
                }
                std::sort(spans.begin(),spans.end());
                float end=-10;int digits=0;
                for(auto [a,b]:spans){if(a>end+.045f)++digits;end=std::max(end,b);}
                check(digits==4,"atlas finger separation");
            }
        }
        // Check both topology and the bone used for each end of an edge.
        using Vertex=std::pair<int,joints::Key>;
        std::map<std::pair<Vertex,Vertex>,int> edges;
        auto corners=[](const lowpoly::Triangle& t){
            std::array<Vertex,3> result;
            for(int i=0;i<3;++i){
                int b=lowpoly::vertexBone(t.bone,t.joints[i]);
                auto p=lowpoly::rebase(t.points[i],t.bone,b);
                result[i]={b,joints::key(anatomy::rest(b,p))};
            }
            return result;
        };
        for(auto& t:mesh){
            auto v=corners(t);
            for(int i=0;i<3;++i)++edges[{v[i],v[(i+1)%3]}];
        }
        std::map<int,int> joined;
        for(auto& t:mesh)if(t.joints[0]||t.bone==17||t.bone==23){
            auto v=corners(t);++joined[t.bone];
            for(int i=0;i<3;++i){
                // The wrist boundary is matched geometrically to the forearm below.
                if((t.bone==17||t.bone==23)&&anatomy::rest(t.bone,t.points[i]).y>17.79f
                    &&anatomy::rest(t.bone,t.points[(i+1)%3]).y>17.79f)continue;
                check(edges[{v[(i+1)%3],v[i]}]==1,"open skin edge or mismatched skin weights");
            }
        }
        for(int b:{4,7,15,21,38,41})check(joined[b]>0,"missing joint surface");
        for(auto [upper,lower,y]:{std::tuple{4,33,20.f},{4,7,30.f},{33,36,15.6f},{33,39,15.6f},
                {36,37,10.f},{39,40,10.f},{37,38,2.1f},{40,41,2.1f},{15,16,23.f},{21,22,23.f},{16,17,17.8f},{22,23,17.8f}}){
            std::vector<Vec> rings[2];
            for(auto& t:mesh)if(t.bone==upper||t.bone==lower)for(auto p:t.points){
                auto q=anatomy::rest(t.bone,p);
                if(std::abs(q.y-y)>.0002f||(upper==33&&(lower==36?q.x<0:q.x>0)))continue;
                rings[t.bone==lower].push_back(q);
            }
            for(int i:{0,1})for(auto q:rings[i]){
                bool match=false;
                for(auto r:rings[1-i]){
                    auto d=blank::sub(q,r);if(lowpoly::dot(d,d)<1.e-8f){match=true;break;}
                }
                check(match,"unmatched joint ring vertex");
            }
            check(!rings[0].empty(),"missing joint ring");
            for(float angle:{-110.f,0.f,90.f}){
                blank::Pose pose{};pose[lower].rotation.x=angle;
                appearance::Appearance look;look.body=body;look.morph[appearance::Hips]=1.23f;
                auto matrices=appearance::transforms(pose,look);
                for(auto q:rings[0]){
                    auto map=[&](int b){
                        auto v=secondary::gluteVolume(anatomy::local(b,q),b,6);
                        return appearance::surfacePoint(matrices,b,v,look);
                    };
                    auto d=blank::sub(map(upper),map(lower));
                    check(lowpoly::dot(d,d)<1.e-8f,"joint separated during rotation");
                }
            }
        }
    }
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
