#include "Online.h"
#include "ene/EDWRelay.hpp"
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
    ene::EDWRelay relay;
    relay.reset(8);
    auto log=[](const std::string& s){std::cout<<s<<std::endl;};
    Game a,b;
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
    if(a.command("join","localhost:65536")!="DIRECCION NO VALIDA")return 3;
    a.command("join",address);b.command("join",address);
    if(!pump([&]{return a.players().size()==1&&b.players().size()==1;}))return 4;
    if(a.players().begin()->second.pose.x!=9||b.players().begin()->second.pose.x!=1)return 5;
    auto first=a.players().begin()->first;
    pb.x=10;
    if(!pump([&]{return a.players().begin()->second.pose.x>9.8f;}))return 6;
    b.command("leave");
    if(!pump([&]{return a.players().empty();})||a.status()!="ONLINE / JUGADORES 1")return 7;
    b.command("join",address);
    if(!pump([&]{return a.players().size()==1&&b.players().size()==1;}))return 8;
    if(a.players().begin()->first==first)return 9;
    a.command("leave");b.command("leave");
    if(!pump([&]{return !server->connectedPeers;}))return 10;
    a.command("join",address);
    if(!pump([&]{return a.status()=="ONLINE / JUGADORES 1";}))return 11;
    return 0;
}
