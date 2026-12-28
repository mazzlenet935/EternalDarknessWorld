#include "CharacterStates.h"
#include "CharacterWorkshop.h"
#include "OriginalParts.h"
#include "RaceCatalog.h"
#include "SecondaryMotion.h"
#include "SurfaceDecals.h"
#include "ViewportTools.h"
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
    if(argc!=2)return 1;
    identity::Catalog bank(argv[1]);
    creator::Snapshot alien;
    alien.extra.race="Alien";alien.extra.rgb=0x24d12a;
    alien.extra.muscle=7;alien.extra.fat=9;alien.extra.chestType=6;alien.extra.chestGap=-5;
    alien.extra.chest=6;alien.extra.glutes=5;
    alien.extra.layers.push_back({true,4,1,0,.01f,.02f,.03f,.75f,30.f});
    alien.extra.layers[0].customRGB=0x123456;
    for(size_t i=0;i<states::Count;++i)alien.extra.actions[i]=i+1;
    auto list=races::defaults();list.push_back({alien,true});
    std::stringstream f;races::List loaded;
    if(!races::write(f,list)||!races::read(f,loaded,bank)||loaded.size()!=7)return 2;
    if(races::find(loaded,"ALIEN")!=6||!creator::same(loaded[6].model,alien))return 3;
    loaded[6].model.extra.race="Gris";
    if(races::find(loaded,"Alien")!=7)return 4;
    loaded.erase(loaded.begin()+6);
    std::stringstream gone;races::write(gone,loaded);
    if(!races::read(gone,list,bank)||list.size()!=6)return 5;
    World w;
    if(states::choose(w,0)!=states::Idle||states::choose(w,30)!=states::Afk)return 6;
    w.motionBlend=1;if(states::choose(w,0)!=states::Walk)return 7;
    states::Player controller;
    auto pose=controller.sample(w,0,alien.extra,bank);
    if(!pose||controller.current!=3)return 8;
    w.runBlend=1;
    if(!controller.sample(w,.02f,alien.extra,bank)||controller.current!=4)return 9;
    w.crouchBlend=1;if(states::choose(w,0)!=states::Sneak)return 10;
    w.grounded=false;w.vy=1;if(states::choose(w,0)!=states::Jump)return 11;
    w.vy=-1;if(states::choose(w,0)!=states::Fall)return 12;
    if(controller.sample(w,.03f,{},bank))return 13;
    auto rear=secondary::gluteVolume({.10f,.06f,.12f},33,5);
    if(rear.z<=.12f||secondary::gluteVolume({.10f,.06f,-.12f},33,5).z!=-.12f)return 14;
    secondary::HairContacts guard;
    auto m=appearance::transforms({},alien.look);
    guard.fit(m,alien.look,5);
    auto q=guard.bounds[1].a;
    if(lowpoly::dot(blank::sub(guard.resolve(q,{0,-.35f,.2f}),q),guard.back)<.1f)return 15;
    std::stringstream old;old<<"EDW_MODEL_3 \"Humano\" -1 0\n";
    appearance::write(old,alien.look);identity::write(old,alien.identity);
    old<<"-1 0 0 0 0 1 1 -1 0 0 -1 -1 -1\n";
    for(int i=0;i<7;++i)old<<"0 0 0 0 0 0 1 1 1\n";
    if(!creator::readModel(old,alien,bank)||alien.extra.glutes||alien.extra.actions[0])return 16;
    std::stringstream v4;
    v4<<"EDW_MODEL_4 \"Alien\" -1 1\n";
    appearance::write(v4,alien.look);identity::write(v4,alien.identity);
    v4<<"-1 0 -2 1 3 0 1 -1 0 1 -1 -1 -1 2";
    for(size_t i=0;i<states::Count;++i)v4<<" 0";
    v4<<'\n';
    for(int i=0;i<7;++i)v4<<"0 0 0 0 0 0 1 1 1\n";
    v4<<"1 0 3 0 0 0 0 1 0 0 0 0 0 -1\n";
    creator::Snapshot legacy;
    if(!creator::readModel(v4,legacy,bank)||legacy.extra.layers.size()!=1||
        legacy.extra.layers[0].side||legacy.extra.layers[0].iris||legacy.extra.layers[0].blink||
        legacy.extra.eyeGap!=1||legacy.extra.glutes!=2)return 24;
    creator::Layer eye{true,0,3};
    eye.eyeDistance=4;eye.side=-1;eye.iris=1;eye.irisRGB=0x81e6ff;
    auto second=eye;second.mirror=true;second.iris=22;second.y=.032f;second.irisRGB=0xff2345;
    alien.extra.layers={eye,second};
    creator::Snapshot restored;
    std::stringstream saved;
    if(!creator::writeModel(saved,alien)||!creator::readModel(saved,restored,bank)||!creator::same(alien,restored))return 17;
    creator::replacePiece(restored.extra.layers[1],5);
    if(restored.extra.layers[0]!=eye||restored.extra.layers[1].iris!=22)return 18;
    for(int i=0;i<42;++i)if(identity::oppositeBone(identity::oppositeBone(i))!=i)return 19;
    for(auto name:{"male.bin","female.bin"}){
        auto mesh=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/name);
        // Every catalog design projects onto actual skin triangles.
        for(size_t slot=0;slot<7;++slot)for(size_t i=0;i<bank.faces[slot].size();++i){
            creator::Layer layer{true,slot,i+1};
            auto layout=surface::layout(mesh,layer);
            if(surface::project(mesh,bank.faces[slot][i],slot,layout).empty())return 61;
        }
        for(int anchor=1;anchor<=6;++anchor)for(size_t slot:{0u,3u,4u,5u,6u})for(bool mirrored:{false,true}){
            creator::Layer layer{true,slot,1,0,.06f,-.025f,.24f,1.25f,25.f};
            layer.anchor=anchor;layer.mirror=mirrored;layer.ry=28;layer.rx=12;
            auto layout=surface::layout(mesh,layer);
            auto patch=surface::project(mesh,bank.faces[slot][0],slot,layout);
            if(patch.empty())return 62;
            // Test a moved and deformed pose, including a body scale and
            // bend at the anchor. All artwork stays on the same skin surface.
            appearance::Appearance look;look.body=std::string(name)=="female.bin"?1:0;
            look.morph[appearance::Build]=1.18f;
            blank::Pose pose{};pose[layout.bone].rotation={18,42,10};
            auto matrices=appearance::transforms(pose,look);
            for(auto& q:patch){
                const auto& t=mesh[q.skin];if(!surface::contains(layout.bone,t.bone))return 63;
                std::array<Vec,3> posed;
                for(size_t j=0;j<3;++j){
                    int joint=lowpoly::vertexBone(t.bone,t.joints[j]);
                    Vec p=lowpoly::rebase(t.points[j],t.bone,joint);
                    posed[j]=appearance::surfacePoint(matrices,joint,morphology::compose(joint,p,9,10),look);
                }
                auto points=surface::posed(q,posed,.001f);
                for(size_t j=0;j<3;++j){
                    Vec w=q.weights[j];
                    if(w.x<-.0001f||w.y<-.0001f||w.z<-.0001f||std::abs(w.x+w.y+w.z-1.f)>.0001f)return 64;
                    Vec delta=blank::sub(points[j],surface::interpolate(posed,w));
                    if(std::abs(std::sqrt(lowpoly::dot(delta,delta))-.001f)>.00001f)return 65;
                }
            }
        }
        for(size_t i=0;i<bank.faces[0].size();++i)for(int side:{-1,1}){
            creator::Layer layer{true,0,i+1};layer.side=side;
            auto layout=surface::layout(mesh,layer,0,.5f);
            if(surface::project(mesh,bank.faces[0][i],0,layout).empty())return 66;
            auto iris=surface::project(mesh,bank.faces[1][0],1,layout,&bank.faces[0][i]);
            if(iris.empty()!=identity::closedLid(i+1,side))return 67;
        }
        std::cout<<"All skin decals, six anchors, wrap, mirror and posed skin attachment passed\n";
        std::erase_if(mesh,[](const auto& t){return t.bone!=10;});
        for(auto& design:bank.faces[0]){
            auto left=identity::project(mesh,design,0,0,0,0,1,0,-1);
            auto right=identity::project(mesh,design,0,0,0,0,1,0,1);
            if(left.empty()||right.empty()||left.size()+right.size()!=identity::project(mesh,design,0).size())return 20;
            for(auto& tri:left){
                identity::reflect(tri);
                for(auto p:tri.points)if(p.x<-.0001f)return 21;
            }
        }
        for(size_t i=0;i<bank.faces[0].size();++i)for(auto& iris:bank.faces[1])for(int side:{-1,1}){
            auto pupil=identity::project(mesh,iris,1,0,0,.002f,1,0,side,0,&bank.faces[0][i]);
            if(pupil.empty()!=identity::closedLid(i+1,side))return 22;
            for(auto& tri:pupil)for(auto p:tri.points)if(p.x*side<=0)return 23;
        }
    }
    original::append(bank);
    creator::Snapshot custom;
    for(size_t slot:{2,5,7,9,10}){
        for(size_t j=0;j<bank.parts[slot].size();++j){
            auto& part=bank.parts[slot][j];
            if(slot==9&&part.name.find("CUERN")==std::string::npos)continue;
            auto both=part.fittedSlot>=0?original::fit(part,lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/"male.bin")):part.triangles;
            auto left=both,right=both;workshop::isolate(left,-1);workshop::isolate(right,1);
            if(left.empty()||right.empty()||left.size()+right.size()!=both.size())return 25;
            for(auto tri:left){identity::reflect(tri);if(workshop::sideOf(tri)!=1)return 26;}
            custom.extra.layers.push_back(workshop::place({false,slot,j+1},0,true));
        }
    }
    auto center=workshop::place(eye,0,true),top=workshop::place(eye,1,true);
    if(center.side!=-1||center.x!=.0558f||center.y||top.y<=0||top.iris!=eye.iris)return 27;
    auto male=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/"male.bin");
    for(auto p:{center,top}){
        auto iris=identity::project(male,bank.faces[1][p.iris-1],1,p.x,p.y,0,p.scale,0,p.side,0,&bank.faces[0][p.choice-1]);
        if(iris.empty())return 28;
        custom.extra.layers.push_back(p);
    }
    custom.extra.layers.push_back(workshop::place({true,2,1},0,true));
    std::stringstream encoded;
    if(!creator::writeModel(encoded,custom)||!creator::readModel(encoded,restored,bank)||!creator::same(custom,restored))return 29;
    creator::Extras many;
    many.layers={workshop::place(eye,0,false),{false,5,1}};
    for(int i=0;i<14;++i){
        auto next=workshop::nextIndividual(eye,many,creator::instances(many,true,0));
        for(auto& prev:many.layers)if(prev.face&&prev.x==next.x&&prev.y==next.y)return 31;
        many.layers.push_back(next);
    }
    for(size_t index:{15,3,2,0,8,1,10}){
        auto& p=many.layers[index];
        auto ids=creator::instances(many,p.face,p.slot);
        auto selected=workshop::ordinal(many,index,[](size_t){return true;});
        if(selected>=ids.size()||ids[selected]!=index)return 32;
    }
    // The same physical slot may contain a garment and its armor overlay.
    size_t kimono=0,armor=0,boots=0;
    for(size_t i=0;i<bank.parts[0].size();++i){
        if(bank.parts[0][i].name=="KIMONO LUNAR")kimono=i+1;
        if(identity::armor(bank.parts[0][i]))armor=i+1;
    }
    for(size_t i=0;i<bank.parts[2].size();++i)if(identity::armor(bank.parts[2][i]))boots=i+1;
    if(!kimono||!armor||!boots)return 91;
    creator::Snapshot wardrobe;
    wardrobe.extra.layers={{false,0,kimono},{false,0,armor},{false,2,boots}};
    wardrobe.extra.layers[0].customRGB=0x1733bb;wardrobe.extra.layers[0].secondaryRGB=0xdeb132;
    wardrobe.extra.layers[1].customRGB=0x541100;wardrobe.extra.layers[1].secondaryRGB=0xcceeff;
    wardrobe.extra.clothSecondaryRGB=0x556677;
    std::stringstream wardrobeFile;
    if(!creator::writeModel(wardrobeFile,wardrobe)||!creator::readModel(wardrobeFile,restored,bank)||!creator::same(wardrobe,restored))return 92;
    for(auto sex:{"male","female"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/(std::string(sex)+".bin"));
        anatomy::prepare(body,std::string(sex)=="female",true);
        for(auto key:{std::pair<size_t,size_t>{0,kimono},{0,armor},{2,boots}}){
            auto& part=bank.parts[key.first][key.second-1];
            auto mesh=original::fit(part,body);
            size_t primary=0,accent=0;
            for(auto& t:mesh){
                for(auto v:t.points)if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))return 93;
                if(t.channel==0)++primary;else if(t.channel==1)++accent;
                auto a=original::materialColor(t,0xff0000,0x00ff00,0),b=original::materialColor(t,0xff0000,0x0000ff,0);
                if(t.channel?(a.y<=0||b.z<=0||a.x||b.x):(a.x<=0||b.x!=a.x||a.y||b.z))return 94;
            }
            if(!primary||!accent||mesh.size()>80000)return 95;
            if(key.first==2)for(int bone:{38,41}){
                float skinFloor=1e6f,bootFloor=1e6f;size_t sole=0;
                for(auto& t:body)if(t.bone==bone)for(auto v:t.points)skinFloor=std::min(skinFloor,v.y);
                for(auto& t:mesh)if(t.bone==bone)for(auto v:t.points)bootFloor=std::min(bootFloor,v.y);
                for(auto& t:mesh)if(t.bone==bone&&t.channel==1&&std::all_of(t.points.begin(),t.points.end(),[&](Vec v){return std::abs(v.y-bootFloor)<1e-5f;}))++sole;
                if(bootFloor>=skinFloor-.01f||sole!=8)return 96;
            }
        }
    }
    auto& lunar=bank.parts[0][kimono-1];auto& plate=bank.parts[0][armor-1];
    identity::Triangle sample{4,{},original::wine};
    if(original::fabric(lunar,sample)!=original::Silk)return 97;
    sample.channel=1;if(original::fabric(lunar,sample)!=original::Metal)return 98;
    auto silk=original::fitted("PANTALON SEDA",1,2,original::jade);
    if(original::fabric(silk,sample)!=original::Suede)return 99;
    sample.channel=0;if(original::fabric(silk,sample)!=original::Silk)return 100;
    if(original::clearance(plate,{0,25,0},true)<=original::clearance(plate,{0,25,0},false)||
       original::clearance(plate,{0,25,0},false)>.026f)return 101;
    if(original::fabricFreedom(lunar,0,{4,28,0})!=0||
       original::fabricFreedom(lunar,0,{4,20.7f,0})<.3f||
       original::fabricFreedom(plate,0,{4,20.7f,0})!=0||
       original::fabricFreedom(silk,1,{2,12,0})<.3f)return 102;
    std::cout<<"Silk, suede, metallic relief, compact armor and pinned cloth weights passed\n";
    std::cout<<"Modular armor layering, independent palettes and closed boot soles for both bodies passed\n";
    // Expansion IDs are appended after the existing catalog, and material
    // choices are independent of RGB and persist in model version 8.
    original::appendExpansion(bank);
    size_t forged=0;
    for(size_t slot=0;slot<bank.parts.size();++slot)for(size_t j=0;j<bank.parts[slot].size();++j){
        auto& item=bank.parts[slot][j];if(!original::obsidian(item))continue;
        ++forged;
        if(!identity::armor(item)||!identity::dualColor(slot,item))return 103;
        for(auto sex:{"male","female"}){
            auto body=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/(std::string(sex)+".bin"));
            anatomy::prepare(body,std::string(sex)=="female",true);
            auto mesh=item.fittedSlot>=0?original::fit(item,body,true):item.triangles;
            if(mesh.empty()||mesh.size()>80000)return 104;
            size_t main=0,trim=0;
            for(auto& t:mesh){
                if(t.channel)++trim;else ++main;
                for(auto p:t.points)if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return 105;
                if(original::fabric(item,t,3,3)!=original::Metal)return 106;
            }
            if(!main||!trim){std::cerr<<item.name<<" missing channel\n";return 107;}
        }
        creator::Layer piece{false,slot,j+1};piece.primaryMaterial=3;piece.secondaryMaterial=2;
        piece.customRGB=0x228833;piece.secondaryRGB=0x555555;
        wardrobe.extra.layers.push_back(piece);
    }
    if(forged!=10)return 108;
    std::stringstream expansionFile;
    if(!creator::writeModel(expansionFile,wardrobe)||!creator::readModel(expansionFile,restored,bank)||!creator::same(wardrobe,restored))return 109;
    auto layer=wardrobe.extra.layers.back();
    if(gizmo::transform(layer,gizmo::Select,{0,0,1,0,0,1},50,0,false)!=layer||
       !gizmo::clickGesture(10,10,13,13)||gizmo::clickGesture(10,10,20,10))return 110;
    std::cout<<"Obsidian modular set, independent materials, model v8 and selection mode passed\n";
    original::appendHeraldry(bank);
    original::appendTailoring(bank);
    std::array<size_t,identity::ArmorSocketCount> newChoices{};
    size_t umbralCount=0;
    for(size_t slot=0;slot<bank.parts.size();++slot)for(size_t j=0;j<bank.parts[slot].size();++j){
        const auto& p=bank.parts[slot][j];if(!original::umbral(p))continue;
        size_t socket=identity::armorSocket(slot,p);
        if(socket>=identity::ArmorSocketCount||newChoices[socket])return 111;
        newChoices[socket]=j+1;++umbralCount;
        for(auto sex:{"male","female"}){
            auto body=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/(std::string(sex)+".bin"));
            anatomy::prepare(body,std::string(sex)=="female",true);
            auto mesh=p.fittedSlot>=0?original::fit(p,body,true):p.triangles;
            if(mesh.empty()||mesh.size()>80000){std::cerr<<p.name<<" empty or oversized\n";return 112;}
            size_t accent=0,main=0;float minY=999;
            for(const auto& t:mesh){
                if(t.channel)++accent;else ++main;
                for(auto v:t.points){auto rest=anatomy::rest(t.bone,v);
                    if(!std::isfinite(rest.x)||!std::isfinite(rest.y)||!std::isfinite(rest.z))return 113;
                    minY=std::min(minY,rest.y);
                }
                if(socket==identity::SkirtArmor&&t.bone!=33)return 114;
            }
            if(!accent||!main){std::cerr<<p.name<<" lacks material channel\n";return 115;}
            if(socket==identity::SkirtArmor&&minY>13.5f)return 116;
        }
    }
    if(umbralCount!=identity::ShieldArmor)return 117;
    creator::Extras wardrobeSockets;
    for(size_t i=0;i<identity::ShieldArmor;++i){
        wardrobeSockets.layers.push_back({false,identity::armorBanks[i],newChoices[i]});
        creator::exclusiveArmor(wardrobeSockets,bank,wardrobeSockets.layers.size()-1);
    }
    if(wardrobeSockets.layers.size()!=identity::ShieldArmor)return 118;
    wardrobeSockets.layers.push_back({false,10,newChoices[identity::Shoulders]});
    creator::exclusiveArmor(wardrobeSockets,bank,wardrobeSockets.layers.size()-1);
    if(wardrobeSockets.layers.size()!=identity::ShieldArmor)return 119;
    for(size_t socket=0;socket<identity::ShieldArmor;++socket){
        size_t n=0;for(auto& l:wardrobeSockets.layers)if(identity::armorSocket(l.slot,bank.parts[l.slot][l.choice-1])==socket)++n;
        if(n!=1)return 120;
    }
    std::cout<<"Heraldic crests, independent armor sockets and hanging faulds passed\n";
    // New leather/cloth underlayers, separate thigh and shin coverage,
    // rigid gemstones and the fitted shoulder-to-head hood.
    for(auto sex:{"male","female"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1]).parent_path()/"lowpoly"/(std::string(sex)+".bin"));
        anatomy::prepare(body,std::string(sex)=="female",true);
        auto& greave=bank.parts[1][newChoices[identity::LegArmor]-1];
        auto& thigh=bank.parts[1][newChoices[identity::ThighArmor]-1];
        auto& chest=bank.parts[0][newChoices[identity::Chest]-1];
        auto& belt=bank.parts[14][newChoices[identity::BeltArmor]-1];
        auto& hood=bank.parts[8][newChoices[identity::HoodArmor]-1];
        for(auto& t:body)if(t.bone==33&&(original::covers(greave,t)||original::covers(thigh,t)))return 121;
        for(auto* part:{&chest,&belt}){
            auto triangles=original::fit(*part,body,true);size_t rigid=0;
            for(auto& t:triangles)if(t.rigidDetail){++rigid;auto anchor=anatomy::rest(t.bone,t.detailAnchor);
                if(part==&chest&&anchor.y<26.4f)return 122;
                if(part==&belt&&anchor.y<19.8f)return 123;
            }
            if(rigid<30)return 124;
        }
        auto hoodMesh=original::fit(hood,body,true);bool shoulder=false,crown=false;
        for(auto& t:hoodMesh){shoulder|=t.bone==4;crown|=t.bone==10;}
        if(!shoulder||!crown)return 125;
        for(int bone:{17,23}){size_t count=0;for(auto& t:body)if(t.bone==bone)++count;if(count<500)return 126;}
    }
    std::cout<<"Separate greaves and thighs, solid gems, connected hood and unified hand surface passed\n";
    auto fresh=workshop::defaults();
    for(int i=0;i<dock::Count;++i){
        auto b=fresh.get(i);
        if(fresh.at(b.x+2,b.y+2)!=i||fresh.at(b.x+b.w-2,b.y+b.h-2)!=i)return 30;
    }
    auto prior=v4.str();
    prior.replace(0,11,"EDW_MODEL_5");
    prior.pop_back();
    std::stringstream v5(prior+" -1 1 -1 0 1 0\n");
    if(!creator::readModel(v5,legacy,bank)||legacy.extra.muscle||legacy.extra.fat||
       legacy.extra.chestGap||legacy.extra.chestType||legacy.extra.layers.at(0).eyeDistance)return 33;
    for(int i=0;i<morphology::count;++i){
        auto profile=morphology::profiles[i];
        Vec peak{.091f+profile.spread+.032f,profile.height,-.15f};
        if(morphology::chestWeight(peak,i,8)<.999f||morphology::chestWeight(peak,i,-8)>.98f)return 34;
        secondary::Rig rig;
        for(bool female:{true,false}){
            Vec anchor=peak;anchor.y=((female?27.82f:26.8f)-25)/16+(profile.height-.043f)/1.45f;
            auto small=rig.chest(anchor,1,female,i,8),large=rig.chest(anchor,6,female,i,8);
            if(large.z>=small.z)return 35;
        }
    }
    auto shape=[](int bone,Vec p,int muscle,int fat){
        return anatomy::rest(bone,morphology::compose(bone,anatomy::local(bone,p),muscle,fat));
    };
    for(int muscle:{-10,0,10})for(int fat:{-10,0,10}){
        auto seam=[&](int a,int b,Vec p){
            Vec d=blank::sub(shape(a,p,muscle,fat),shape(b,p,muscle,fat));
            return lowpoly::dot(d,d)<1.e-8f;
        };
        if(!seam(4,33,{2,20,-2})||!seam(33,36,{2,16,1})||!seam(15,16,{4,23,-1}))return 36;
    }
    Vec belly{2,20,-2},shoulder{5,27,1};
    if(shape(4,belly,0,10).z>=-4||shape(4,belly,-10,-10).x>=2||
       shape(15,shoulder,10,0).x<=5||shape(4,belly,0,0).z!=-2)return 37;
    std::cout<<"Body composition, chest profiles, seams and v5 migration passed\n";
    std::cout<<"Single parts, centered eyes and workshop layout passed\n";
    std::cout<<"Eye isolation, iris masks, reflection and model persistence passed\n";
    std::cout<<"Character Studio migration, races, physics and state bindings passed\n";
}

