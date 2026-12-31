#include "Saves.h"
using namespace edw::saves;
int main(){
    auto tmp=fresh(fs::temp_directory_path(),"edw-menu-test-");
    if(!fs::create_directory(tmp))return 1;
    struct Cleanup {fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{tmp};
    auto worlds=tmp/"Worlds",servers=tmp/"Servers";
    std::ofstream(tmp/"world-surface.edw")<<"before";
    std::ofstream(tmp/"inventory.edw")<<"bag";
    migrate(tmp);migrate(tmp);
    auto items=list(worlds,false);
    if(items.size()!=1||!fs::exists(items[0].dir/"inventory.edw"))return 2;
    auto a=add(worlds,"A/../B"),b=add(worlds,"other");
    if(a.parent_path()!=worlds||a==b||fs::exists(b/"inventory.edw"))return 3;
    discard(items[0]);migrate(tmp);
    if(list(worlds,false).size()!=2||!fs::exists(tmp/"world-surface.edw"))return 4;
    add(servers,"A","localhost");add(servers,"Z","127.0.0.1:27015");
    auto entries=list(servers,true);
    if(entries.size()!=2||validAddress(":10")||validAddress("host:65536")||validAddress("host:0"))return 5;
    toggle(entries.back());entries=list(servers,true);
    if(entries.front().label!="Z"||!entries.front().favorite)return 6;
    toggle(entries.front());discard(entries.front());
    if(list(servers,true).size()!=1||list(worlds,false).size()!=2)return 7;
    for(int i=1;i<=4;++i){
        auto path=add(worlds,"profile"+std::to_string(i),"",{edw::worlds::Type(i),123u});
        bool found=false;
        for(auto& entry:list(worlds,false))if(entry.dir==path)
            found=int(entry.rules.type)==i&&entry.rules.seed==123;
        if(!found)return 8;
    }
    if(items[0].rules.type!=edw::worlds::Type::Legacy)return 9;
}
