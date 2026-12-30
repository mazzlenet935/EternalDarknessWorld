#pragma once
#include "NetIdentity.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include <stdexcept>
#include <sstream>

namespace edw::accounts {
namespace fs=std::filesystem;
struct Identity {
    std::string uuid,login,key,legacyKey="-",legacyLogin="-";
    explicit operator bool()const{return !uuid.empty();}
};
inline bool validKey(const std::string& key){
    return key.size()==64&&key.find_first_not_of("0123456789abcdef")==key.npos;
}
inline std::string newId(){
    auto bytes=proof::nonce();
    if(bytes.size()!=32)throw std::runtime_error("UUID");
    auto p=reinterpret_cast<unsigned char*>(bytes.data());
    p[6]=(p[6]&15)|64;p[8]=(p[8]&63)|128;
    auto s=proof::hex(p);
    return s.substr(0,8)+"-"+s.substr(8,4)+"-"+s.substr(12,4)+"-"+s.substr(16,4)+"-"+s.substr(20,12);
}
inline void replace(const fs::path& dest,const std::string& data){
    auto tmp=dest;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    std::ofstream out(tmp,std::ios::binary);out<<data;out.close();
    if(!out||!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());throw std::runtime_error("Account write");
    }
}
// Serialize read/modify/replace across independent game windows and the server.
struct Lock {
    HANDLE handle=INVALID_HANDLE_VALUE;
    explicit Lock(const fs::path& dir){
        fs::create_directories(dir);
        for(int i=0;i<200;i++){
            handle=CreateFileW((dir/"registry.lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(handle!=INVALID_HANDLE_VALUE)return;
            if(GetLastError()!=ERROR_SHARING_VIOLATION)break;
            Sleep(5);
        }
        throw std::runtime_error("Account lock");
    }
    ~Lock(){CloseHandle(handle);}
    Lock(const Lock&)=delete;
};
class Registry {
    Lock guard;
    fs::path file;
    std::vector<Identity> rows;
    void save(){
        std::ostringstream out;out<<"EDW_ACCOUNTS_1\n";
        for(auto& r:rows)out<<r.uuid<<' '<<r.login<<' '<<r.key<<' '<<r.legacyKey<<' '<<r.legacyLogin<<'\n';
        replace(file,out.str());
    }
public:
    explicit Registry(const fs::path& dir):guard(dir),file(dir/"accounts.edw"){
        if(!fs::exists(file)){
            for(auto& item:fs::directory_iterator(dir)){
                auto name=item.path().filename().string();
                if(!name.starts_with("user-")||!name.ends_with(".txt"))continue;
                auto login=name.substr(5,name.size()-9);
                std::string key;std::ifstream in(item.path());
                if(!proof::valid(login)||!(in>>key)||!validKey(key))throw std::runtime_error("Legacy account");
                rows.push_back({newId(),login,key,key,login});
            }
            save();return;
        }
        std::ifstream in(file);std::string line;
        if(!std::getline(in,line)||line!="EDW_ACCOUNTS_1")throw std::runtime_error("Account header");
        while(std::getline(in,line)){
            Identity r;std::istringstream s(line);
            if(!(s>>r.uuid>>r.login>>r.key>>r.legacyKey>>r.legacyLogin)||r.uuid.size()!=36||
               r.uuid.find_first_not_of("0123456789abcdef-")!=r.uuid.npos||!proof::valid(r.login)||!validKey(r.key)||
               (r.legacyKey!="-"&&!validKey(r.legacyKey))||(r.legacyLogin!="-"&&!proof::valid(r.legacyLogin)))
                throw std::runtime_error("Account data");
            rows.push_back(r);
        }
        if(!in.eof())throw std::runtime_error("Account read");
    }
    Identity find(const std::string& login,const std::string& key)const{
        for(auto& r:rows)if(r.login==login&&r.key==key)return r;
        return {};
    }
    Identity update(const Identity& old,const std::string& login,const std::string& key){
        if(!proof::valid(login)||!validKey(key))return {};
        for(auto& r:rows)if(r.uuid!=old.uuid&&(r.login==login||r.key==key||r.legacyKey==key))return {};
        if(!old){rows.push_back({newId(),login,key});save();return rows.back();}
        for(auto& r:rows)if(r.uuid==old.uuid&&r.key==old.key&&r.login==old.login){
            r.login=login;r.key=key;save();return r;
        }
        return {};
    }
};
}
