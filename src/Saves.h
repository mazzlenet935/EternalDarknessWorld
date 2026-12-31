#pragma once
#include <algorithm>
#include "WorldRules.h"
#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>
#include <vector>
namespace edw::saves {
namespace fs=std::filesystem;
struct Entry {
    fs::path dir;
    std::string label,address;
    bool favorite=false;
    worlds::Rules rules{};
};
inline bool validAddress(const std::string& s){
    if(s.empty()||s.size()>164||s.find_first_not_of("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz.:-")!=s.npos)return false;
    auto i=s.find(':');
    if(!i)return false;
    if(i==s.npos)return true;
    unsigned port=0;
    auto end=s.data()+s.size();
    auto r=std::from_chars(s.data()+i+1,end,port);
    return r.ec==std::errc{}&&r.ptr==end&&port>=1&&port<=65535;
}
inline fs::path fresh(const fs::path& root,const char* prefix){
    fs::create_directories(root);
    auto id=std::chrono::system_clock::now().time_since_epoch().count();
    fs::path p;
    do{p=root/(prefix+std::to_string(id++));}while(fs::exists(p));
    return p;
}
inline worlds::Rules readRules(std::istream& in){
    std::string marker;
    if(!(in>>marker))return {};
    int type;uint32_t seed;
    if(marker!="EDW_RULES_1"||!(in>>type>>seed)||type<1||type>4)throw std::runtime_error("Invalid world type");
    return {worlds::Type(type),seed};
}
inline void record(const fs::path& dir,const std::string& label,const std::string& addr,worlds::Rules rules={}){
    if(label.empty()||label.size()>1024||label.find_first_of("\r\n")!=label.npos||(!addr.empty()&&!validAddress(addr)))
        throw std::runtime_error("Invalid entry");
    std::ofstream out(dir/"entry.edw",std::ios::binary);
    out<<label<<'\n'<<addr<<'\n';
    if(rules.type!=worlds::Type::Legacy)out<<"EDW_RULES_1 "<<int(rules.type)<<' '<<rules.seed<<'\n';
    out.close();
    if(!out)throw std::runtime_error("Cannot write entry");
}
inline fs::path add(const fs::path& root,const std::string& label,const std::string& address={},worlds::Rules rules={}){
    auto dir=fresh(root,"slot-");
    if(!fs::create_directory(dir))throw std::runtime_error("Cannot create slot");
    try{record(dir,label,address,rules);}catch(...){std::error_code ec;fs::remove(dir/"entry.edw",ec);fs::remove(dir,ec);throw;}
    return dir;
}
// Copy legacy files once. Preserve originals and a tombstone after deletion.
inline void migrate(const fs::path& game){
    auto root=game/"Worlds",dest=root/"slot-legacy";
    if(fs::exists(dest)||fs::exists(root/"deleted-legacy")||
       (!fs::exists(game/"world-surface.edw")&&!fs::exists(game/"world.edw")))return;
    auto staging=fresh(root,"import-");
    fs::create_directory(staging);
    for(auto f:{"world-surface.edw","world.edw","inventory.edw","chat.edw","tailoring.edw"})
        if(fs::is_regular_file(game/f))fs::copy_file(game/f,staging/f);
    record(staging,"Mi mundo","");
    fs::rename(staging,dest);
}
inline std::vector<Entry> list(const fs::path& root,bool servers){
    std::vector<Entry> out;
    if(!fs::exists(root))return out;
    for(auto& d:fs::directory_iterator(root)){
        if(!d.is_directory()||d.is_symlink()||!d.path().filename().string().starts_with("slot-"))continue;
        std::ifstream in(d.path()/"entry.edw",std::ios::binary);
        Entry e{d.path()};
        if(!std::getline(in,e.label)||e.label.empty()||e.label.size()>1024||!std::getline(in,e.address))continue;
        if(servers?!validAddress(e.address):!e.address.empty())continue;
        if(!servers)e.rules=readRules(in);
        e.favorite=servers&&fs::exists(e.dir/"favorite");
        out.push_back(e);
    }
    std::sort(out.begin(),out.end(),[](const Entry& a,const Entry& b){
        if(a.favorite!=b.favorite)return a.favorite;
        return a.label==b.label?a.dir<b.dir:a.label<b.label;
    });
    return out;
}
inline void toggle(const Entry& e){
    if(e.favorite)fs::remove(e.dir/"favorite");
    else if(!fs::create_directory(e.dir/"favorite"))throw std::runtime_error("Cannot mark favorite");
}
inline void discard(const Entry& e){
    auto key=e.dir.filename().string();
    if(!key.starts_with("slot-"))throw std::runtime_error("Unknown slot");
    fs::rename(e.dir,e.dir.parent_path()/(key=="slot-legacy"?fs::path("deleted-legacy"):fresh(e.dir.parent_path(),"deleted-").filename()));
}
}
