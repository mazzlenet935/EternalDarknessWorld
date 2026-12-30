#pragma once
#include <array>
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
    using Brush=std::array<float,4>;
    std::vector<Brush> edits;
    uint32_t seed=12345;
    static bool valid(const Brush& b){
        return b[0]>=-48&&b[0]<48&&b[2]>=-48&&b[2]<48&&b[1]>=-97&&b[1]<=6&&b[3]>=.5f&&b[3]<=3;
    }
    bool persist(){
        if(file.empty())return true;
        auto tmp=file;tmp+=".tmp";
        std::ofstream out(tmp);
        out<<"ENE_WORLD_1 "<<seed<<" "<<edits.size()<<"\n"<<std::setprecision(9);
        for(auto& b:edits)out<<b[0]<<" "<<b[1]<<" "<<b[2]<<" "<<b[3]<<"\n";
        out.close();if(!out)return false;
#ifdef _WIN32
        return MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        std::error_code ec;std::filesystem::rename(tmp,file,ec);return !ec;
#endif
    }
public:
    const auto& changes()const{return edits;}
    std::filesystem::path directory()const{return file.parent_path();}
    std::string title="Eternal Server";
    ~ServerWorld(){close();}
    void close(){
#ifdef _WIN32
        if(lock!=INVALID_HANDLE_VALUE)CloseHandle(lock);
        lock=INVALID_HANDLE_VALUE;
#endif
        file.clear();edits.clear();
    }
    bool open(const std::filesystem::path& dir,const std::string& name)try{
        close();title=name.substr(0,36);
        std::filesystem::create_directories(dir);
#ifdef _WIN32
        lock=CreateFileW((dir/"world.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(lock==INVALID_HANDLE_VALUE)return false;
#endif
        file=dir/"terrain.edw";
        if(!std::filesystem::exists(file)){seed=std::random_device{}();return persist();}
        std::ifstream in(file);
        std::string magic;size_t n;
        if(!(in>>magic>>seed>>n)||magic!="ENE_WORLD_1"||n>128)return false;
        edits.resize(n);
        for(auto& b:edits)if(!(in>>b[0]>>b[1]>>b[2]>>b[3])||!valid(b))return false;
        return true;
    }catch(...){close();return false;}
    template<class Send> void snapshot(size_t capacity,Send send){
        send("WORLD "+std::to_string(seed)+" "+std::to_string(capacity)+" "+title);
        for(auto& b:edits)send("DIG "+std::string(reinterpret_cast<const char*>(b.data()),16));
        send("EDW/3 READY");
    }
    bool carve(const std::string& msg,const unsigned char* pose){
        if(msg.size()!=20||msg.compare(0,4,"DIG ")||edits.size()>=128)return false;
        Brush b;float p[3];
        std::memcpy(b.data(),msg.data()+4,16);std::memcpy(p,pose+12,12);
        if(!valid(b)||std::hypot(b[0]-p[0],b[1]-p[1],b[2]-p[2])>14)return false;
        edits.push_back(b);
        if(persist())return true;
        edits.pop_back();return false;
    }
};
}
