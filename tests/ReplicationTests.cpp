#include "SharedFeatures.h"
#include "Online.h"
#include "NetMotion.h"
#include "ClientConfig.h"
#include "server/ServerWorld.hpp"
#include <iostream>
#include <limits>
using namespace edw::net;
using namespace edw::replication;
#define CHECK(expr) do{ if(!(expr)){std::cerr<<"Failed line "<<__LINE__<<" "<<#expr<<'\n';return 1;} }while(false)
int main(){
    {edw::World local,remote;
     for(bool mode:{true,false}){
        local.combatMode=mode;
        edw::net::animate(remote,edw::net::motion(local));
        CHECK(remote.combatMode==mode&&!remote.leftAttack.active());
     }}
    namespace packs=edw::packs;
    auto dir=std::filesystem::temp_directory_path()/("EDW-Packs-"+std::to_string(std::random_device{}()));
    packs::setup(dir,true);
    std::ofstream(dir/"Mods"/"a.edwpack")<<"chiRegenPercent=250";
    std::ofstream(dir/"Shaders"/"a.edwpack")<<"blue=75";
    std::ofstream(dir/"TexturePacks"/"a.edwpack")<<"terrain8="<<std::string(64,'e');
    auto local=packs::resolve(dir);CHECK(local.chi==250&&local.light[2]==75&&local.tile.size()==64);
    packs::Profile remote,wire;remote.chi=125;
    CHECK(wire.parse(remote.wire())&&!wire.parse("PACK1 999 1 1 1 - 0 0"));
    CHECK(packs::resolve(dir,&wire).wire()==remote.wire());
    wire.externalShaders=true;
    auto mixed=packs::resolve(dir,&wire);CHECK(mixed.chi==125&&mixed.light[2]==75&&mixed.tile=="-");
    wire.externalTextures=true;CHECK(packs::resolve(dir,&wire).tile==local.tile);
    edw::fixtures::Layout work,restored;
    edw::World stage(true,true);
    edw::fixtures::Unit desk{0,0,1,5,6,"owner"};
    CHECK(work.items.empty()&&desk.supported(*stage.terrain));
    CHECK(work.add(desk)&&!work.add(desk));
    CHECK(work.add({0,1,-1,5,6,"owner"})&&work.add({0,2,3,5,6,"owner"}));
    auto moved=work.items.front();moved.x=1;moved.z=4;
    CHECK(!work.relocate(moved,"other",false,1,5,3));
    CHECK(!work.relocate(moved,"owner",false,1,5,30));
    CHECK(work.relocate(moved,"owner",false,1,5,3));
    CHECK(work.items.front().id==1&&work.items.front().z==4);
    moved.x=-1;moved.z=6;CHECK(!work.relocate(moved,"owner",false,1,5,3));
    CHECK(work.encode(false).find("owner")==std::string::npos);
    std::ofstream(dir/"fixtures.edw")<<work.encode(true);
    CHECK(restored.load(dir/"fixtures.edw")&&restored.items.size()==3);
    CHECK(!restored.remove(1,"other",false,1,5,3)&&!restored.remove(1,"owner",false,1,5,-40));
    CHECK(restored.remove(1,"owner",false,1,5,3)&&restored.remove(2,"other",true,1,5,3));
    std::istringstream invalid("FIX1 2 1 1 3 1 5 6");
    CHECK(!restored.decode(invalid,false)&&restored.items.size()==1);
    std::filesystem::remove_all(dir);
    edw::graphics::Settings settings,copySettings;
    std::istringstream prefs("[client]\nquality = 2 # high\nminimap = false\nviewDistance = 9999\n");
    edw::clientConfig::load(prefs,settings);
    std::istringstream saved(edw::clientConfig::save(settings));
    edw::clientConfig::load(saved,copySettings);
    CHECK(copySettings.quality==2&&!copySettings.map&&copySettings.distance==75);
    State state;
    RemoteState view;
    std::map<uint64_t,std::string> names{{4,"One"},{9,"Two"}};
    std::vector<std::string> sent;
    auto emit=[&](const std::string& packet){
        sent.push_back(packet);
        features::apply(view,features::parse(packet),9,names);
    };
    auto request=[&](const std::string& packet,uint64_t time){
        return state.receive(features::parse(packet),4,time,emit);
    };
    CHECK(!request("UNKNOWN payload",1));
    CHECK(!request("CAST 0 1 2 0 0 1 1",1));
    CHECK(!request("LIFE 1",1));
    CHECK(!request("HANDS 9 0 0",1));
    CHECK(!request("LOOK "+std::string(48001,'x'),1));
    CHECK(!request("WEAR malformed",1));
    CHECK(request("HANDS 22 0",1));
    CHECK(view.equipment.at(4).first==22);
    CHECK(request("HANDS 22 0",2));
    CHECK(request("HANDS 21 0",3));
    CHECK(request("HANDS 0 0",4));
    CHECK(sent.size()==1);
    state.flush(52,emit);
    CHECK(sent.size()==2&&view.equipment.at(4).first==0);
    CHECK(state.publish(features::channel("LIFE"),4,"0.5",60,emit));
    CHECK(state.publish(features::channel("CAST"),4,"0 5 0 1 0 0.5 -1",61,emit));
    CHECK(view.casts.size()==1&&view.casts.front().side==-1);
    RemoteState newcomer;
    state.snapshot([&](const auto& packet){features::apply(newcomer,features::parse(packet),9,names);});
    CHECK(newcomer.casts.empty()&&newcomer.equipment.at(4).first==0&&newcomer.health.at(4)==.5f);
    features::forget(newcomer,4);
    CHECK(newcomer.equipment.empty()&&newcomer.health.empty());
    WorldJournal<TerrainEdit> history,copy;
    TerrainEdit::Value fill{525,-70,20,-1.25f},decoded{};
    CHECK(TerrainEdit::decode(TerrainEdit::encode(fill),decoded)&&decoded==fill);
    fill[3]=-4;CHECK(!TerrainEdit::valid(fill));
    TerrainEdit::Value edit{2,4,5,1};
    CHECK(!history.commit(edit,[]{return false;})&&history.entries().empty());
    CHECK(history.commit(edit,[]{return true;}));
    history.replay([&](const auto& data){copy.receive(data);});
    CHECK(copy.entries()==history.entries());
    edit[2]=std::numeric_limits<float>::quiet_NaN();
    CHECK(!copy.receive(TerrainEdit::encode(edit))&&!copy.receive("DIG short"));
    CHECK(copy.entries().size()==1);
    return 0;
}
