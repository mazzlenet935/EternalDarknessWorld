#include "SharedFeatures.h"
#include "Online.h"
#include "server/ServerWorld.hpp"
#include <iostream>
#include <limits>
using namespace edw::net;
using namespace edw::replication;
#define CHECK(expr) do{ if(!(expr)){std::cerr<<"Failed line "<<__LINE__<<" "<<#expr<<'\n';return 1;} }while(false)
int main(){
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
