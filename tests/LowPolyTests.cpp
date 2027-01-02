#include "ViewportTools.h"
#include "Chibi.h"
#include "Portrait.h"
#include "SecondaryMotion.h"
#include "ZoraRig.h"
#include <iostream>
#include <cstdlib>
void check(bool b,const char* message){if(!b){std::cerr<<message<<'\n';std::exit(1);}}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    edw::lowpoly::Catalog c(argv[1]);
    check(edw::lowpoly::load(std::filesystem::path(argv[1])/"male.bin").size()==11500,"male source triangle count");
    {
        using namespace edw::gizmo;
        std::vector<edw::Vec> pts{{0,0,2},{1,0,2},{0,1,2}};
        std::vector<Range> ranges{{0,3,WhiteZone,{}}};
        EyeFace triangle{};
        triangle.uv={edw::Vec{0,0,0},edw::Vec{2,0,0},edw::Vec{0,2,0}};
        std::vector<EyeFace> eyes{triangle};
        check(pick(pts,ranges,{.2f,.2f,0},{0,0,1},&eyes)==IrisZone,"iris center");
        check(pick(pts,ranges,{.8f,.1f,0},{0,0,1},&eyes)==WhiteZone,"eye white");
        pts.insert(pts.end(),{{0,0,1},{1,0,1},{0,1,1}});
        check(pick(pts,ranges,{.2f,.2f,0},{0,0,1},&eyes)==none,"occluded iris");
        ranges.push_back({3,6,LashZone,{}});
        check(pick(pts,ranges,{.2f,.2f,0},{0,0,1},&eyes)==LashZone,"foreground eyelash");
        check(clickGesture(1,1,0,0)&&!clickGesture(8,1,0,0),"orbit gesture");
        for(size_t id=0;id<c.sections.size();++id){
            std::map<size_t,int> counts;
            for(auto& t:c.sections[id])++counts[target(t,id,id!=0,{})];
            for(auto zone:byPanel)check(counts[zone]>0,"body pick zone");
            edw::creator::Extras edits;
            setHidden(edits,Toe5R,true);
            check(hidden(edits,Toe5R)&&!hidden(edits,Toe5L)&&!hidden(edits,HeadZone),"digit visibility");
            setHidden(edits,Toe5R,false);
            auto& d=edw::lowpoly::digits[id];
            for(int k=0;k<5;++k){
                float x=(d.toes[k]+d.toes[k+1])*.5f;
                for(int side:{0,1}){
                    int key=edw::lowpoly::panelKey(side?41:38,{side?-x:x,.45f,d.ball-.25f},id);
                    check(key==(k?70+2*k:58)+side,"toe mapping");
                }
            }
            check(edw::lowpoly::panelKey(10,{0,36.4f,0},id)==71,"scalp zone");
            check(edw::lowpoly::panelKey(10,{0,34.8f,-2},id)==70,"forehead zone");
            const auto& rig=edw::appearance::shapes[id];
            using namespace edw::lowpoly;
            for(auto& t:c.sections[id]){
                auto p=edw::anatomy::rest(t.bone,edw::blank::mul(edw::blank::add(t.points[0],edw::blank::add(t.points[1],t.points[2])),1.f/3));
                if((id==1||id==3)&&p.y>25&&p.y<27.7f&&std::abs(p.x)>2.41f)
                    check(panelKey(t.bone,p,id)!=4,"torso patch inside upper arm");
                if(t.feature==edw::portrait::LipSurface){
                    auto h=edw::portrait::heads[id];
                    for(int i=0;i<3;++i){
                        auto bind=edw::anatomy::rest(t.bone,t.points[i]);
                        auto verify=[](uint16_t atlas,float local){
                            float pair=edw::creator::lipCoordinate(atlas,local);
                            float tile=std::floor(pair/2048.f);
                            check(std::abs(tile/8191.f-atlas/65535.f)<.000062f,"lip atlas discontinuity");
                            check(std::abs((pair-2048*tile-1024)/128-local)<.004f,"lip mask distortion");
                        };
                        verify(t.uv[i].u,(bind.x-h.center)/(.413f*h.scale));
                        verify(t.uv[i].v,(bind.y-h.mouth+.007f)/(.150f*h.scale));
                    }
                }
            }
            auto eye=orbit(id);
            check(panelKey(10,eye,id)==68,"orbit center");
            eye.y-=.49f;
            check(panelKey(10,eye,id)==70,"socket overlaps cheek");
            check(panelKey(10,{0,33.4f,1.3f},id)==10,"posterior skull");
            auto chest=chestCenter(id);
            edits.zones[ChestL].values[0]=.1f;
            check(bodyEdit(chest,4,id,edits).x>chest.x+1,"chest edit absent");
            chest.y-=1.28f;
            check(bodyEdit(chest,4,id,edits).x==chest.x,"chest moves abdomen");
            edits.zones.clear();edits.zones[HipZone].values[0]=.1f;
            for(float x:{-.9f,.9f,-1.6f,1.6f}){
                edw::Vec thigh{x,0,-1.4f};
                thigh.y=legLine(thigh,id)-.05f;
                check(bodyEdit(thigh,33,id,edits).x==x,"pelvis moves thigh");
            }
            edits.zones.clear();
            edits.zones[TorsoZone].values[0]=.1f;
            check(bodyEdit({0,26,1},4,id,edits).x>1,"torso selection");
            check(bodyEdit({1.5f,21,1},4,id,edits).x==1.5f,"torso displaced seat");
            check(bodyEdit({1.5f,17,0},36,id,edits).x==1.5f,"torso displaced thigh");
            edits.zones.clear();edits.zones[GluteL].values[0]=.1f;
            check(bodyEdit({1.5f,22,1},33,id,edits).x>2.5f&&bodyEdit({-1.5f,22,1},33,id,edits).x==-1.5f,"glute isolation");
            edits.zones.clear();edits.zones[KneeL].values[0]=.1f;
            check(bodyEdit(rig.knee,36,id,edits).x>rig.knee.x+1&&bodyEdit(rig.ankle,37,id,edits).x==rig.ankle.x,"knee isolation");
            edits.zones.clear();edits.zones[ElbowL].values[0]=.1f;
            check(bodyEdit(rig.elbow,15,id,edits).x>rig.elbow.x+1&&bodyEdit(rig.wrist,16,id,edits).x==rig.wrist.x,"elbow isolation");
            edits.zones.clear();edits.zones[HeadZone].values[0]=.1f;
            auto lower=edw::lowpoly::neckBase({},id);
            auto upper=edw::lowpoly::jaw({},id);
            edw::Vec neck{0,(lower+upper)*.5f,0};
            check(bodyEdit(neck,10,id,edits).x==0,"skull displaced neck");
            edits.zones.clear();edits.zones[NeckZone].values[0]=.1f;
            check(bodyEdit(neck,7,id,edits).x>1&&bodyEdit({0,upper+.4f,0},10,id,edits).x==0,"neck isolation");
            edits.zones.clear();edits.zones[ThumbL].values[0]=.1f;
            check(bodyEdit({3.7f,16.4f,0},17,id,edits).x==3.7f&&bodyEdit({3.7f,16.45f,-1.4f},17,id,edits).x>4,"thumb isolation");
            if(id)for(auto zone:{BrowZone,LashZone,WhiteZone,NoseZone,EarZone,MouthZone,ChinZone,LidZone})
                check(counts[zone]>0,"portrait pick zone");
        }
    }
    for(size_t id=1;id<c.bodies.size();++id){
        // Verify the asset and check exact preservation of imported faces.
        const auto mesh=edw::lowpoly::load(std::filesystem::path(argv[1])/
            (std::string(edw::lowpoly::bodyFiles[id])+".bin"));
        check(mesh.size()==10680,"age variant triangle count");
        std::array<int,4> parts{};
        for(auto& t:mesh){
            ++parts.at(t.region);
            for(auto joint:t.joints)check(joint>0&&joint<edw::blank::boneCount,"age variant bone");
        }
        check(parts[1]==3824&&parts[2]+parts[3]==6856,"head and body");
        check((parts[3]>0)==(id==edw::lowpoly::age16),"age variant base outfit");

        std::array<int,8> features{};
        for(const auto& t:c.bodies[id])if(t.region==1)++features.at(t.feature);
        check(features[1]==156&&features[2]==492&&features[3]==232&&features[4]==48,"portrait islands");
        edw::portrait::Style style;
        for(const auto& t:c.sections[id])if(t.region==1){
            auto point=edw::anatomy::rest(t.bone,t.points[0]);
            auto neutral=edw::portrait::deform(point,id,t.feature,style);
            auto delta=edw::blank::sub(point,neutral);
            check(edw::lowpoly::dot(delta,delta)<1.e-10f,"neutral face");
        }
        check(features[5]==32&&features[6]==456&&features[7]>0,"ear and mouth bindings");
        for(int side:{-10,10}){
            edw::portrait::Style brows;
            brows.shape[edw::portrait::BrowGap]=side;
            brows.shape[edw::portrait::BrowHeight]=side;
            brows.shape[edw::portrait::BrowTilt]=10;
            brows.shape[edw::portrait::BrowThickness]=10;
            edw::portrait::Forehead forehead;
            forehead.build(c.sections[id],id,brows);
            for(auto& t:c.sections[id])if(t.feature==edw::portrait::Brow)for(auto point:t.points){
                auto pos=edw::portrait::deform(edw::anatomy::rest(t.bone,point),id,t.feature,brows);
                pos.z=0;
                check(forehead.fit(pos,edw::portrait::heads[id].scale).z<0,"brow misses forehead");
            }
        }
        for(int ear=1;ear<edw::portrait::options[edw::portrait::EarKind];++ear){
            edw::portrait::Style edit;
            edit.type[edw::portrait::EarKind]=ear;
            edit.shape[edw::portrait::EarGap]=10;
            int changed=0;
            for(auto& t:c.sections[id])if(t.region==1)for(int i=0;i<3;++i){
                auto p=edw::anatomy::rest(t.bone,t.points[i]);
                auto d=edw::blank::sub(edw::portrait::deform(p,id,t.feature,edit,t.ear[i]),p);
                if(edw::lowpoly::dot(d,d)>1.e-10f){
                    ++changed;
                    check(t.ear[i][0]||t.ear[i][1]||t.ear[i][2],"ear moved skull");
                }
            }
            check(changed>30,"ear preset inactive");
        }
        for(float side:{-1.f,1.f}){
            auto h=edw::portrait::heads[id];
            edw::Vec center{h.center+side*h.x,h.y,0};
            auto shifted=edw::portrait::eyeUV(center,id,style,{.02f,.016f,0});
            check(shifted.x*side<0&&shifted.y<0,"native gaze axis");
        }
        const auto& prepared=c.bodies[id];
        check(prepared.size()==mesh.size(),"source topology");
        for(const auto& t:c.sections[id])if(t.region==1)
            for(auto uv:t.uv)check(uv.u>0&&uv.v>0,"missing facial UV after sectioning");
        for(size_t k=0;k<mesh.size();++k)for(int j=0;j<3;++j){
            auto v=edw::blank::sub(mesh[k].points[j],prepared[k].points[j]);
            check(edw::lowpoly::dot(v,v)==0,"source vertex moved");
        }
    }
    check(c.chibi.size()==16942,"chibi import");
    auto rig=edw::chibi::rig({});
    for(auto& t:c.chibi)for(int i=0;i<3;++i){
        auto q=edw::blank::point(rig[t.joints[i]],edw::chibi::rest(t,i));
        check(q.y>=-.01f&&q.y<29.f&&std::abs(q.x)<6,"chibi bind pose");
        if(q.y>7&&q.y<20&&std::abs(q.x)<3){
            auto color=edw::chibi::tint(t.tint[i],{0,0,0});
            check(color.z>0,"opaque base outfit");
        }
    }
    for(size_t i=0;i<c.bodies.size();++i){
        auto area=[](const edw::lowpoly::Mesh& m){
            double sum=0;
            for(auto& t:m){
                auto a=edw::blank::sub(t.points[1],t.points[0]),b=edw::blank::sub(t.points[2],t.points[0]);
                auto n=edw::lowpoly::cross(a,b);
                sum+=std::sqrt(edw::lowpoly::dot(n,n));
            }
            return sum;
        };
        check(std::abs(area(c.sections[i])-area(c.bodies[i]))<.0001,"section area preserved");
        const auto& rig=edw::appearance::shapes[i];
        auto collar=edw::lowpoly::collars[i];
        std::array<bool,16> found{};
        for(auto& t:c.sections[i]){
            int part=edw::lowpoly::panelIndex(t.bone);
            check(part>=0,"unmapped section");found[part]=true;
            for(auto q:t.points){
                auto v=edw::anatomy::rest(t.bone,q);
                auto uv=edw::lowpoly::panelCoords(v,t.bone,i);
                auto id=edw::lowpoly::panelId(t.bone,uv);
                check(id.size()==2&&id[0]=='A'+part&&id[1]>='1'&&id[1]<='4',"panel address");
                if(v.y>25.0001f&&v.y<collar.neck-.0001f){
                    if(t.bone==4)check(std::abs(v.x)<=edw::lowpoly::armEdge(v,i)+.0001f,"torso crosses armhole");
                    else check((t.bone==15||t.bone==21)&&std::abs(v.x)>=edw::lowpoly::armEdge(v,i)-.0001f,"arm crosses torso");
                }
            }
        }
        for(bool present:found)check(present,"missing panel");
        for(auto& t:c.sections[i])for(float y:{collar.neck,collar.skull,25.f,rig.wrist.y,rig.ankle.y,rig.knee.y,15.6f,18.f,20.f,rig.elbow.y,26.f,rig.shoulder.y}){
            bool lo=false,hi=false;
            for(auto q:t.points){
                float h=edw::anatomy::rest(t.bone,q).y;
                lo|=h<y-.0001f;hi|=h>y+.0001f;
            }
            check(!lo||!hi,"continuous guide cut");
        }
    }
    for(auto& body:c.bodies){
        check(body.size()<12000,"bounded prepared mesh");
        for(int bone:{17,23}){
            size_t hand=0;for(auto& t:body)if(t.bone==bone)++hand;
            check(hand>500&&hand<3000,"continuous hand geometry");
        }
    }
    // The indexed imports use per-vertex bones instead of the old cut rings.
    // Every copy of a position must follow the same path, even through skin seams.
    static_assert(edw::zora::count==67);
    edw::zora::Grip grip;grip.build(1,0);
    edw::Vec finger{0,-.19f,0};
    check(grip.bend(17,finger).x<-.005f&&grip.bend(23,finger).x==0,"independent hand grip");
    for(int i=0;i<67;++i){
        auto j=edw::zora::joints[i];
        check(j.parent<i&&j.driver>=0&&j.driver<int(edw::blank::boneCount),"Zora hierarchy");
        check(edw::zora::find(j.name)==i,"unique Zora channel");
    }
    for(size_t body=0;body<c.bodies.size();++body){
        using namespace edw;
        appearance::Appearance look;look.body=body;
        blank::Pose pose{};pose[4].rotation.x=32;pose[10].rotation.y=55;
        pose[10].rotation.x=-25;pose[36].rotation.x=-68;pose[37].rotation.x=110;
        auto matrices=appearance::transforms(pose,look);
        constexpr float chinY[]={31.2f,31.7f,31.2f,31.9f};
        Vec chin{0,chinY[body],-1.8f};
        auto jawPoint=appearance::surfacePoint(matrices,7,anatomy::local(7,chin),look);
        check(joints::distance2(jawPoint,appearance::point(matrices,10,anatomy::local(10,chin),look))<1e-9f,"rigid chin during head turn");
        check(lowpoly::headWeight({0,lowpoly::neckBase({},body),0},body)==0,"collar stays with torso");
        zora::Grip closed;closed.build(1,1,body);
        for(int digit=0;digit<5;++digit){
            auto curl=[&](int bone){
                Vec end=zora::fingerPivot(body,digit,3,bone==17);
                check(lowpoly::handDigit(end,body)==digit,"finger aligned with tip");
                Vec bent=anatomy::rest(bone,closed.bend(bone,anatomy::local(bone,end),body));
                check(std::abs(bent.x)<std::abs(end.x),"finger curls inward");
                return bent;
            };
            Vec l=curl(17),r=curl(23);
            check(std::abs(l.x+r.x)+std::abs(l.y-r.y)+std::abs(l.z-r.z)<.0001f,"mirrored grip");
        }
        zora::crouch(matrices,look,32);
        zora::Pose extra{};
        extra[zora::find("mixamorig:LeftHandIndex1")].rotation.z=40;
        auto hand=zora::evaluate(matrices,extra,look);
        Vec tip=zora::joints[20].pivot;
        check(joints::distance2(blank::point(hand[20],tip),blank::point(matrices[17],tip))>.01f,"finger FK");
        std::map<std::array<int,3>,std::pair<Vec,int>> seen;
        std::array<int,42> bones{};
        int seam=0;
        for(auto& t:c.bodies[body])for(int i=0;i<3;++i){
            int b=lowpoly::vertexBone(t.bone,t.joints[i]);++bones.at(b);
            Vec q=anatomy::rest(t.bone,t.points[i]);
            auto p=appearance::surfacePoint(matrices,b,anatomy::local(b,q),look);
            check(std::isfinite(p.x+p.y+p.z),"finite pose");
            std::array<int,3> key{int(std::round(q.x*800)),int(std::round(q.y*800)),int(std::round(q.z*800))};
            auto [it,fresh]=seen.emplace(key,std::pair{p,int(t.region)});
            if(!fresh){
                check(joints::distance2(p,it->second.first)<1e-8f,"split skinned vertex");
                if(t.region!=it->second.second&&q.y>29)++seam;
            }
        }
        check(body==0||seam>=12,"neck seam continuity");
        for(int id:{4,7,10,15,16,17,21,22,23,33,36,37,38,39,40,41})
            check(bones.at(id)>0,"missing limb influence");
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
