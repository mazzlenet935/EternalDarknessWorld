#pragma once
#include "AccountCore.h"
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
    bool admin=false,builder=false,clothingChanged=false;
    std::string style,fabric;
    bool dirty=false;
    std::filesystem::path file,access,inventory;
    bool open(const std::filesystem::path& root,const std::filesystem::path& permissions,const edw::accounts::Identity& identity,const std::string& tag)try{
        if(!identity||permissions.empty())return false;
        user=identity.login;access=permissions;id=identity.uuid;name=tag;
        std::filesystem::create_directories(root/"Players");
        std::filesystem::create_directories(root/"Inventories");
        inventory=root/"Inventories"/(id+".edw");
        file=root/"Players"/(id+".edw");
        std::filesystem::create_directories(access/"Players");
        if(identity.legacyKey!="-"){
            auto old=root/"Players"/(identity.legacyKey+".edw");
            if(!std::filesystem::exists(file)&&std::filesystem::exists(old))
                std::filesystem::copy_file(old,file);
            auto oldAdmin=access/"Admins"/identity.legacyKey;
            if(std::filesystem::exists(oldAdmin)){
                std::filesystem::create_directories(access/"Admins"/id);
                std::filesystem::remove(oldAdmin);
            }
        }
        admin=std::filesystem::exists(access/"Admins"/id);
        builder=std::filesystem::exists(access/"Builders"/id);
        std::ostringstream member;member<<user<<" "<<std::quoted(name)<<" "<<id;
        edw::accounts::replace(access/"Players"/(id+".txt"),member.str());
        std::filesystem::create_directories(root/"Equipment");
        auto loadPiece=[&](std::string suffix,std::string& data){
            auto path=root/"Equipment"/(id+suffix);
            if(std::filesystem::exists(path)&&std::filesystem::file_size(path)<=48000){
                std::ifstream stream(path,std::ios::binary);
                data.assign(std::istreambuf_iterator<char>(stream),{});
            }
        };
        loadPiece(".model",style);loadPiece(".fabric",fabric);
        if(std::filesystem::exists(file)){
            std::ifstream in(file,std::ios::binary);
            std::string version,prior;
            if(!(in>>version>>std::quoted(prior)>>pos[0]>>pos[1]>>pos[2]))return false;
            if(version=="PLAYER_1"){if(!(in>>std::quoted(bag)))return false;}
            else if(version!="PLAYER_2")return false;
            for(auto f:pos)if(!std::isfinite(f)||std::abs(f)>10000)return false;
        }
        if(std::filesystem::exists(inventory)){
            std::ifstream in(inventory,std::ios::binary);
            bag.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
            if(!in||bag.empty())return false;
            if(bag=="EMPTY")bag.clear();
        }
        if(!bag.empty()&&!edw::net::BagRecord{}.read(bag))return false;
        dirty=true;return save();
    }catch(...){return false;}
    bool save(){
        if(!dirty||file.empty())return true;
        auto temp=file;temp+=".tmp";
        std::ofstream out(temp,std::ios::binary);
        out<<"PLAYER_2 "<<std::quoted(name)<<' '<<std::setprecision(9)<<pos[0]<<' '<<pos[1]<<' '<<pos[2]<<'\n'<<user;
        try{
            if(clothingChanged){
                auto dir=file.parent_path().parent_path()/"Equipment";
                edw::accounts::replace(dir/(id+".model"),style);
                edw::accounts::replace(dir/(id+".fabric"),fabric);
                clothingChanged=false;
            }
            edw::accounts::replace(inventory,bag.empty()?"EMPTY":bag);}catch(...){return false;}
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
