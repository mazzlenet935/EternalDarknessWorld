#include "Online.h"
#include "SavedSessions.h"
#include "Database.h"
#include "Saves.h"
#include "server/EDWRelay.hpp"
#include "NetMotion.h"
#include <thread>
#include <iostream>
using namespace edw::net;
int main(){
    ene::Runtime runtime;
    ENetAddress addr{};
    if(enet_address_set_host_ip(&addr,"127.0.0.1"))return 1;
    std::unique_ptr<ENetHost,decltype(&enet_host_destroy)> server(
        enet_host_create(&addr,8,2,0,0),enet_host_destroy);
    if(!server||!server->address.port)return 2;
    server->intercept=ene::statusQuery;
    ene::EDWRelay relay;
    relay.reset(8);
    auto tmp=edw::saves::fresh(std::filesystem::temp_directory_path(),"edw-ene-test-");
    if(!std::filesystem::create_directory(tmp))return 12;
    struct Cleanup {ene::ServerWorld& world;std::filesystem::path path;
        ~Cleanup(){world.close();std::error_code ec;std::filesystem::remove_all(path,ec);}
    } cleanup{relay.world,tmp};
    auto freshRoot=tmp/"Regen";
    auto worldPath=edw::database::world(freshRoot,"edw_test_regen");
    if(!relay.world.open(worldPath,"Fresh"))return 44;
    relay.warmup();relay.world.close();relay.reset(8);
    std::filesystem::remove_all(worldPath);
    auto generated=edw::database::world(freshRoot,"edw_test_regen");
    if(!relay.world.open(generated,"Fresh")||!relay.world.changes().empty())return 45;
    relay.warmup();
    if(!std::filesystem::exists(generated/"terrain.edw")||!std::filesystem::exists(generated/"Entities"/"npcs.edw"))return 46;
    relay.world.close();relay.reset(8);
    if(!relay.world.open(tmp/"Server"/"Worlds"/"test","Test"))return 13;
    auto log=[](const std::string& s){std::cout<<s<<std::endl;};
    relay.accounts=tmp/"Database"/"Accounts";
    relay.access=tmp/"Server"/"Permissions"/"test";
    Game a,b;
    using namespace edw::accounts;
    auto firstKey=a.login("alpha","testing-alpha"),secondKey=b.login("bravo","testing-bravo");
    if(firstKey.empty()||secondKey.empty())return 18;
    std::filesystem::create_directories(relay.accounts);
    std::ofstream(relay.accounts/"user-alpha.txt")<<firstKey;
    auto original=Registry(relay.accounts).find("alpha",firstKey);
    auto second=Registry(relay.accounts).update({},"bravo",secondKey);
    if(!original||!second||original.uuid==second.uuid||Registry(relay.accounts).update({},"alpha",secondKey))return 31;
    proof::Key stored,reopened;
    if(!stored.open("alpha","testing-alpha"))return 32;
    auto path=tmp/"Sessions"/(original.uuid+".session");
    remember(path.parent_path(),original,stored);
    if(restore(path,relay.accounts,reopened).uuid!=original.uuid||!a.useKey(reopened))return 33;
    proof::Key alt;
    if(!alt.open("bravo","testing-bravo"))return 57;
    remember(path.parent_path(),second,alt);
    if(latest(path.parent_path(),relay.accounts,reopened).uuid!=second.uuid)return 58;
    std::filesystem::remove(path.parent_path()/(second.uuid+".session"));
    if(latest(path.parent_path(),relay.accounts,reopened).uuid!=original.uuid)return 59;
    relay.whitelist=true;
    if(relay.allowed(second.uuid))return 60;
    relay.console(server.get(),"/allow "+second.uuid,log);
    if(!relay.allowed(second.uuid))return 61;
    relay.console(server.get(),"/ban "+second.uuid,log);
    if(relay.allowed(second.uuid))return 62;
    relay.console(server.get(),"/pardon "+second.uuid,log);
    if(!relay.allowed(second.uuid))return 66;
    relay.whitelist=false;
    relay.worldId=original.uuid;relay.content.chi=145;
    // Migrate a 0.0.106 save and admin flag once, including revocation.
    auto legacy=tmp/"Server"/"Worlds"/"legacy";
    auto perms=tmp/"Server"/"Permissions"/"legacy";
    std::filesystem::create_directories(legacy/"Players");
    std::filesystem::create_directories(perms/"Admins"/firstKey);
    std::ofstream(legacy/"Players"/(firstKey+".edw"))<<"PLAYER_1 \"Alpha\" 7 8 9\n\"\"\nalpha";
    ene::Record migrated;
    if(!migrated.open(legacy,perms,original,"Alpha")||!migrated.admin||migrated.pos[0]!=7||
       !migrated.role(false)||!migrated.open(legacy,perms,original,"Alpha")||migrated.admin)return 36;
    a.identify("Alpha");b.identify("Bravo");
    Pose pa{1,5,3},pb{9,5,3};
    auto address="127.0.0.1:"+std::to_string(server->address.port);
    auto pump=[&](auto done,int ms=3000){
        auto start=ene::millis();
        do{
            ENetEvent e{};
            while(enet_host_service(server.get(),&e,0)>0)relay.event(server.get(),e,log);
            relay.tick(server.get(),log);
            a.tick(pa,.005f);b.tick(pb,.005f);
            if(done())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }while(ene::millis()-start<uint64_t(ms));
        return false;
    };
    if(!pump([&]{return serverLatency(address)>=0;})||server->connectedPeers)return 67;
    if(a.command("join","localhost:65536")!="DIRECCION NO VALIDA")return 3;
    a.command("join",address);b.command("join",address);
    if(!pump([&]{return a.players().size()==1&&b.players().size()==1;}))return 4;
    if(a.content.chi!=145||b.scope!=original.uuid)return 63;
    if(a.players().begin()->second.pose.x!=9||b.players().begin()->second.pose.x!=1)return 5;
    if(!pump([&]{return a.receivedMobs&&b.receivedMobs&&a.mobs[0][4]>0;}))return 38;
    pb.x=2.5f;
    if(!pump([&]{return a.players().begin()->second.target.x==2.5f;}))return 39;
    std::string model="EDW_MODEL_8 test";
    std::string garment(7682,'\0');garment.back()=42;
    a.outfit(model);a.garments(garment);a.hands(edw::adventure::Magic,0);
    auto equipped=[&]{return b.roster().size()==2&&b.outfits[a.localId()]==model&&b.fabrics[a.localId()]==garment&&b.equipment[a.localId()].first==edw::adventure::Magic;};
    if(!pump(equipped))return 50;
    if(a.publish("LIFE","1")||a.publish("CAST","0 0 0 0 0 1 1")||a.publish("unknown","x"))return 54;
    a.swing(1.570796f,0,0,true,-1);
    if(!pump([&]{return !b.hits.empty();})||b.hits.front().first!=-1||b.hits.front().second<=0)return 40;
    if(b.casts.size()!=1||b.casts.front().id!=a.localId()||b.casts.front().side!=-1||!a.casts.empty())return 51;
    b.vitals(18,20,false);
    if(!pump([&]{return a.health.contains(b.localId())&&a.health.at(b.localId())<1;}))return 41;
    // Engage the same neutral NPC from both clients' shared scene.
    auto npc=a.mobs[0];
    pb={npc[0]-1,npc[1],npc[2]};
    if(!pump([&]{return std::abs(a.players().begin()->second.target.x-pb.x)<.01f;}))return 47;
    b.hits.clear();b.swing(1.570796f,0,0,false);
    if(!pump([&]{return a.mobs[0][4]<20&&a.mobs[0][4]==b.mobs[0][4]&&
        a.mobs[0][5]>0&&b.mobs[0][5]>0&&!b.hits.empty();}))return 48;
    if(b.hits.front().first!=0||!a.hits.empty())return 49;
    pb={9,5,3};
    auto first=a.players().begin()->first;
    pb.x=10;
    if(!pump([&]{return a.players().begin()->second.pose.x>9.8f;}))return 6;
    if(a.admin()||b.admin()||a.approve("/gm 2"))return 19;
    if(!a.carve(1,5,3,1)||!pump([&]{return a.rejected();}))return 20;
    relay.console(server.get(),"/Admin set Alpha",log);
    if(!pump([&]{return a.admin();})||b.admin())return 21;
    if(!a.approve("/gm 2")||!pump([&]{return !a.approved.empty();}))return 22;
    a.sendText("hola");
    if(!pump([&]{return !b.bubbles().empty();})||b.bubbles().back().text!="hola")return 23;
    edw::World pose(true,true);pose.evasion=edw::fluid::Evasion::Slide;pose.actionTime=.45f;
    pa.action=motion(pose);
    if(!pump([&]{return b.players().begin()->second.target.action.evasion==3;}))return 24;
    pose.evasion=edw::fluid::Evasion::None;pose.leftAttack.time=.13f;pa.action=motion(pose);
    if(!pump([&]{return b.players().begin()->second.target.action.hands[5]==1;}))return 25;
    edw::adventure::Bag bag;bag.rpgItems.init();pose.terrain->food=7;
    auto data=pack(bag,*pose.terrain);a.inventory(data);
    if(!a.carve(1,5,3,1)||!pump([&]{return a.terrainEdits().size()==1&&b.terrainEdits().size()==1;}))return 14;
    if(!a.carve(40,5,40,1)||!pump([&]{return a.rejected();}))return 15;
    auto seed=a.seed();
    a.vitals(15,20,false);
    auto lifeKnown=[&]{return b.health.contains(a.localId())&&b.health.at(a.localId())==.75f;};
    if(!pump(lifeKnown))return 55;
    b.command("leave");
    if(!pump([&]{return a.players().empty();})||a.status()!="ONLINE / Test / 1 DE 8")return 7;
    b.command("join",address);
    if(!pump([&]{return a.players().size()==1&&b.players().size()==1;}))return 8;
    if(a.players().begin()->first==first)return 9;
    if(!pump(equipped)||!b.casts.empty())return 52;
    if(!pump(lifeKnown))return 56;
    a.garments("");a.hands(0,0);
    if(!pump([&]{return b.fabrics[a.localId()].empty()&&!b.equipment[a.localId()].first;}))return 53;
    a.garments(garment);
    if(!pump([&]{return b.fabrics[a.localId()]==garment;}))return 65;
    if(!pump([&]{return a.latency.contains(a.localId())&&a.latency.contains(b.localId());},4500))return 68;
    a.command("leave");b.command("leave");
    if(!pump([&]{return !server->connectedPeers;}))return 10;
    if(!relay.flush()||!std::filesystem::exists(relay.world.directory()/"Entities"/"npcs.edw"))return 42;
    auto inv=relay.world.directory()/"Inventories"/(original.uuid+".edw");
    auto dest=tmp/"copy"/"Inventories";std::filesystem::create_directories(dest);
    std::filesystem::copy_file(inv,dest/inv.filename());
    ene::Record transfer;
    if(!transfer.open(tmp/"copy",tmp/"otherPermissions",original,"Transfer")||transfer.bag!=data||transfer.pos[0]!=.5f||transfer.admin)return 43;
    relay.world.close();
    relay.reset(8);
    if(!relay.world.open(tmp/"Server"/"Worlds"/"test","Test"))return 16;
    Game fake;
    fake.login("alpha","wrong-password");fake.identify("Alpha");
    fake.command("join",address);
    if(!pump([&]{fake.tick({},.005f);return !fake.active();}))return 26;
    auto nextKey=a.login("renamed_user","new-password");
    if(nextKey.empty())return 27;
    auto changed=Registry(relay.accounts).update(original,"renamed_user",nextKey);
    if(changed.uuid!=original.uuid||Registry(relay.accounts).find("alpha",firstKey))return 34;
    if(restore(path,relay.accounts,reopened))return 37;
    a.identify("Renamed");
    a.command("join",address);
    if(!pump([&]{return a.status()=="ONLINE / Test / 1 DE 8";}))return 11;
    if(a.dress!=model||a.sewn!=garment)return 64;
    if(a.terrainEdits().size()!=1||a.seed()!=seed||a.terrainEdits()[0][2]!=3)return 17;
    if(!a.admin()||a.inventory()!=data||a.position()[0]!=1||a.position()[2]!=3)return 28;
    fake.login("renamed_user","new-password");fake.identify("OtherTag");fake.command("join",address);
    if(!pump([&]{fake.tick({},.005f);return !fake.active();})||!a.admin()||!a.players().empty())return 35;
    relay.console(server.get(),"/admin del @renamed_user",log);
    if(!pump([&]{return !a.admin();}))return 29;
    if(!std::filesystem::exists(tmp/"Database"/"Accounts"/"user-alpha.txt")||
       !std::filesystem::exists(relay.access/"Players"/(original.uuid+".txt")))return 30;
    return 0;
}
