#pragma once
#include "../WorldJournal.h"
#include "../Fixtures.h"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <random>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace ene {
class ServerWorld {
    std::filesystem::path file;
#ifdef _WIN32
    HANDLE lock=INVALID_HANDLE_VALUE;
#endif
    using Edit=edw::net::TerrainEdit;
    edw::net::WorldJournal<Edit> edits;
    uint32_t seed=12345;
    bool persist(){
        if(file.empty())return true;
        auto tmp=file;tmp+=".tmp";
        std::ofstream out(tmp);
        out<<"ENE_WORLD_1 "<<seed<<" "<<edits.entries().size()<<"\n"<<std::setprecision(9);
        for(auto& b:edits.entries())out<<b[0]<<" "<<b[1]<<" "<<b[2]<<" "<<b[3]<<"\n";
        out.close();if(!out)return false;
#ifdef _WIN32
        return MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        std::error_code ec;std::filesystem::rename(tmp,file,ec);return !ec;
#endif
    }
public:
    edw::fixtures::Layout layout;
    const auto& changes()const{return edits.entries();}
    std::filesystem::path directory()const{return file.parent_path();}
    std::string title="Eternal Server";
    ~ServerWorld(){close();}
    void close(){
#ifdef _WIN32
        if(lock!=INVALID_HANDLE_VALUE)CloseHandle(lock);
        lock=INVALID_HANDLE_VALUE;
#endif
        file.clear();edits.clear();layout={};
    }
    bool open(const std::filesystem::path& dir,const std::string& name,uint32_t initialSeed=0)try{
        close();title=name.substr(0,36);
        std::filesystem::create_directories(dir);
#ifdef _WIN32
        lock=CreateFileW((dir/"world.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(lock==INVALID_HANDLE_VALUE)return false;
#endif
        file=dir/"terrain.edw";
        if(!layout.load(dir/"fixtures.edw"))return false;
        if(!std::filesystem::exists(file)){seed=initialSeed?initialSeed:std::random_device{}();return persist();}
        std::ifstream in(file);
        std::string magic;size_t n;
        if(!(in>>magic>>seed>>n)||magic!="ENE_WORLD_1"||n>Edit::limit)return false;
        for(size_t i=0;i<n;++i){
            Edit::Value b{};
            if(!(in>>b[0]>>b[1]>>b[2]>>b[3])||!edits.commit(b,[]{return true;}))return false;
        }
        return true;
    }catch(...){close();return false;}
    template<class Send> void snapshot(size_t capacity,Send send){
        send("WORLD "+std::to_string(seed)+" "+std::to_string(capacity)+" "+title);
        edits.replay(send);send(layout.encode(false));
        send("EDW/4 READY");
    }
    bool carve(const std::string& msg,const unsigned char* pose){
        Edit::Value b{};float p[3];
        if(!Edit::decode(msg,b))return false;
        std::memcpy(p,pose+12,12);
        if(!(std::hypot(b[0]-p[0],b[1]-p[1],b[2]-p[2])<=14))return false;
        return edits.commit(b,[&]{return persist();});
    }
};
}
