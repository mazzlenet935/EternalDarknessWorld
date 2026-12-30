#pragma once
#include "NetIdentity.h"
#include "NetBag.h"
#include "GameTag.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <set>
namespace ene {
inline bool clean(const std::string& value){
    if(value.empty()||value.find_first_not_of(' ')==std::string::npos)return false;
    for(unsigned char c:value)if(c<32||c==127)return false;
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),int(value.size()),nullptr,0)>0;
}
inline bool validName(const std::string& value){
    if(!clean(value))return false;
    wchar_t w[50]{};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),int(value.size()),w,50);
    return n&&edw::profile::validTag(std::wstring_view(w,n));
}
struct Record {
    std::string id,name,bag,user;
    std::array<float,3> pos{.5f,5,.5f};
    bool admin=false;
    bool dirty=false;
    std::filesystem::path file,access;
    bool open(const std::filesystem::path& root,const std::filesystem::path& permissions,const std::filesystem::path& users,const std::string& key,const std::string& tag,const std::string& login)try{
        user=login;access=permissions;
        if(access.empty())return false;
        if(users.empty())return false;
        std::filesystem::create_directories(users);
        auto binding=users/("user-"+user+".txt");
        if(!std::filesystem::exists(binding)){
            auto tmp=users/("new-"+key+".tmp");
            std::ofstream out(tmp);out<<key;out.close();
            if(!out||!MoveFileExW(tmp.c_str(),binding.c_str(),MOVEFILE_WRITE_THROUGH))return false;
        }
        std::ifstream auth(binding);std::string expected;
        if(!(auth>>expected)||expected!=key)return false;
        id=key;name=tag;
        std::filesystem::create_directories(root/"Players");
        file=root/"Players"/(id+".edw");
        std::filesystem::create_directories(access/"Players");
        admin=std::filesystem::exists(access/"Admins"/id);
        std::ofstream member(access/"Players"/("user-"+user+".txt"));
        member<<user<<" "<<std::quoted(name)<<" "<<id;member.close();if(!member)return false;
        if(std::filesystem::exists(file)){
            std::ifstream in(file,std::ios::binary);
            std::string version,prior;
            if(!(in>>version>>std::quoted(prior)>>pos[0]>>pos[1]>>pos[2]>>std::quoted(bag))
              ||version!="PLAYER_1"||(!bag.empty()&&!edw::net::BagRecord{}.read(bag)))return false;
            for(auto f:pos)if(!std::isfinite(f)||std::abs(f)>10000)return false;
        }
        dirty=true;return save();
    }catch(...){return false;}
    bool save(){
        if(!dirty||file.empty())return true;
        auto temp=file;temp+=".tmp";
        std::ofstream out(temp,std::ios::binary);
        out<<"PLAYER_1 "<<std::quoted(name)<<' '<<std::setprecision(9)<<pos[0]<<' '<<pos[1]<<' '<<pos[2]<<'\n'<<std::quoted(bag)<<'\n'<<user;
        out.close();
        if(!out||!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
        dirty=false;return true;
    }
    bool role(bool enable)try{
        auto dir=access/"Admins";
        std::filesystem::create_directories(dir);
        if(enable)std::filesystem::create_directory(dir/id);
        else std::filesystem::remove(dir/id);
        admin=enable;return true;
    }catch(...){return false;}
};
}
