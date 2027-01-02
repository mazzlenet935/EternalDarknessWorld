#include "AdaptiveMesh.h"
#include "SecondaryMotion.h"
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
    if(argc!=2)return 1;
    adaptive::Stats totals;
    lowpoly::Catalog models(argv[1]);
    size_t bodyId=0;
    for(auto sex:{"male","female","female16","female35"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1])/(std::string(sex)+".bin"));
        if(std::string(sex)=="male")anatomy::prepare(body,false,true);
        auto shirt=original::fitted("CAMISA DE PRUEBA",0,2,{.6f,.2f,.1f});
        auto armor=original::fitted("VIGILIA OBSIDIANA - PETO",0,1,{.1f,.1f,.1f});
        auto trousers=original::fitted("PANTALON",1,0,{.2f,.3f,.4f});
        auto boots=original::fitted("VIGILIA OBSIDIANA - ESCARPES",2,2,{.1f,.1f,.1f});
        auto shirtMesh=original::fit(shirt,body);
        auto pantsMesh=original::fit(trousers,body);
        adaptive::Coverage coverage;
        // Use the same clipped source as the live ECC viewport for seam tests.
        const auto& sections=models.sections[bodyId++];
        for(int style=30;style<=38;++style){
            auto inner=original::fitted("INTERIOR - TEST",1,style,original::plum);
            coverage.update(sections,{{&inner,1,size_t(style)}});
            auto shell=original::fit(inner,sections);
            std::vector<bool> emitted(sections.size());
            for(auto& face:shell)if(face.skinSource<sections.size())emitted[face.skinSource]=true;
            size_t culled=0,border=0;
            float seam=original::inseamHeight(sections);
            for(size_t i=0;i<sections.size();++i){
                if(!coverage.skin[i]){border+=emitted[i];continue;}
                if(!emitted[i])return 41;
                ++culled;
                for(auto pt:sections[i].points){
                    auto q=anatomy::rest(sections[i].bone,pt);
                    auto h=original::pattern(inner,sections[i].bone,q,seam);
                    if(q.y<h.lo||q.y>h.hi)return 43;
                }
            }
            if(!culled||!border)return 44;
        }
        for(const auto* top:{&shirt,&armor}){
            bool shoulder[2]{};
            for(auto& t:original::fit(*top,sections))for(auto pt:t.points){
                auto p=anatomy::rest(t.bone,pt);
                if(std::abs(p.x)>1.65f&&p.y>29.65f)shoulder[p.x<0]=true;
            }
            if(!shoulder[0]||!shoulder[1])return 42;
        }
        adaptive::AdjustedMask moved;
        adaptive::AdjustedMask::Entry entry{&shirt,0,{0,.001f,0,0,0,0,1}};
        if(!moved.update(sections,{entry})||moved.update(sections,{entry}))return 45;
        if(std::count(moved.skin.begin(),moved.skin.end(),1)==0)return 46;
        entry.edit[1]=1;
        if(!moved.update(sections,{entry})||std::count(moved.skin.begin(),moved.skin.end(),1))return 47;
        if(!moved.update(sections,{})||!moved.skin.empty())return 48;
        std::vector<adaptive::Equipped> items{{&shirt,0,0,0,false,false},{&armor,0,1,0,true,false},{&trousers,1,2,0,false,false},{&boots,2,3,0,true,false}};
        if(!coverage.update(body,items)||coverage.update(body,items))return 2;
        adaptive::Plan<identity::Triangle> plan;
        if(!plan.update(shirtMesh,coverage.epoch,0,0,false,[&](size_t,const auto& t){return coverage.hide(0,t);}))return 3;
        if(!plan.stats.hidden||plan.stats.hidden>=shirtMesh.size())return 4;
        bool sleeves=false;
        for(auto& e:plan.active){auto& t=plan.triangle(e);if(t.bone==16||t.bone==22)sleeves=true;}
        if(!sleeves)return 5;
        if(plan.update(shirtMesh,coverage.epoch,0,0,false,[&](size_t,const auto& t){return coverage.hide(0,t);}))return 6;
        adaptive::Plan<identity::Triangle> pantsPlan;
        pantsPlan.update(pantsMesh,coverage.epoch,0,0,false,[&](size_t,const auto& t){return coverage.hide(2,t);});
        if(!pantsPlan.stats.hidden||pantsPlan.stats.hidden>=pantsMesh.size())return 7;
        std::cout<<sex<<" shirt "<<plan.stats.hidden<<"/"<<shirtMesh.size()<<" hidden, pants "<<pantsPlan.stats.hidden<<"/"<<pantsMesh.size()<<" hidden\n";
        totals.add(plan.stats);totals.add(pantsPlan.stats);
        items.erase(items.begin()+1);items.pop_back();
        coverage.update(body,items);
        plan.update(shirtMesh,coverage.epoch,0,0,false,[&](size_t,const auto& t){return coverage.hide(0,t);});
        if(plan.stats.hidden)return 8;
        adaptive::Plan<lowpoly::Triangle> near,far;
        auto visible=[](size_t,const auto&){return false;};
        near.update(body,0,0,0,false,visible,true);
        far.update(body,0,0,3,false,visible,true);
        if(far.active.size()>=near.active.size()||far.active.size()<body.size()/5||far.pointCount>=far.active.size()*3)return 9;
        size_t head=0,farHead=0;
        for(auto& e:near.active)if(near.triangle(e).bone==10)++head;
        for(auto& e:far.active)if(far.triangle(e).bone==10)++farHead;
        if(head!=farHead)return 10;
        std::cout<<sex<<" body "<<near.active.size()<<" -> "<<far.active.size()<<" LOD3; shared vertices "<<far.pointCount<<"\n";
    }
    original::Builder b("SOLID TEST");
    b.box(10,{0,34,0},{4,4,4},{.2f,.3f,.4f});
    b.box(10,{0,34,0},{1,1,1},{.6f,.2f,.1f});
    auto hulls=adaptive::volumes(b.part.triangles);
    if(hulls.size()!=2)return 11;
    adaptive::Plan<identity::Triangle> solid;
    solid.update(b.part.triangles,0,0,0,true,[](size_t,const auto&){return false;});
    if(solid.stats.internal!=12||solid.active.size()!=12)return 12;
    original::Builder open("OPEN");
    open.tri(10,{0,33,0},{1,33,0},{0,34,0},{1,1,1});
    open.tri(10,{0,33,0},{0,34,0},{1,33,0},{1,1,1});
    adaptive::Plan<identity::Triangle> sheet;
    sheet.update(open.part.triangles,0,0,0,true,[](size_t,const auto&){return false;});
    if(sheet.active.size()!=2||!adaptive::volumes(open.part.triangles).empty())return 13;
    if(adaptive::chooseLod(5)!=0||adaptive::chooseLod(10)!=1||adaptive::chooseLod(22)!=2||adaptive::chooseLod(48)!=3||adaptive::chooseLod(95)!=4||adaptive::chooseLod(8.5f,0)!=0)return 14;
    secondary::Rig restRig,moving;
    moving.flex=12.f;moving.twist=4.f;moving.recoil={.025f,.018f,-.015f};moving.stepLag=.014f;
    moving.breast.x=blank::rotate({1,0,0},{12,4,0});
    moving.breast.y=blank::rotate({0,1,0},{12,4,0});
    moving.breast.z=blank::rotate({0,0,1},{12,4,0});
    Vec chest{.09f,.176f,-.16f},hip=anatomy::local(33,{1.38f,20.95f,2.f});
    auto same=[](Vec a,Vec b){return joints::distance2(a,b)<1.e-10f;};
    if(!same(restRig.chest(chest,5,true),moving.chest(chest,5,true,0,0,0))||same(restRig.chest(chest,5,true),moving.chest(chest,5,true)))return 15;
    if(!same(restRig.glutes(hip,33,5),moving.glutes(hip,33,5,0))||same(restRig.glutes(hip,33,5),moving.glutes(hip,33,5)))return 16;
    auto chestPiece=original::fitted("VIGILIA OBSIDIANA - PETO",0,1,{.1f,.1f,.1f});
    auto skirtPiece=original::fitted("VIGILIA OBSIDIANA - FALDON",3,0,{.1f,.1f,.1f});
    auto pantsPiece=original::fitted("VIGILIA OBSIDIANA - GREBAS",1,0,{.1f,.1f,.1f});
    if(!adaptive::restrainsChest(chestPiece,0)||!adaptive::restrainsGlutes(skirtPiece,3)||adaptive::restrainsGlutes(pantsPiece,1))return 17;
    std::cout<<"Rigid chest and hip restraint preserves static anatomy; unarmored motion remains active\n";
    std::cout<<"Adaptive mesh coverage, restore, closed solid, two-sided preservation, LOD and cache passed\n";
}
