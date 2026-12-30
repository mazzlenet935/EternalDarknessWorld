#pragma once
#include "AccountCore.h"
#include <wincrypt.h>
#include <ctime>
#include <algorithm>
#include <cstring>
namespace edw::accounts {
inline void remember(const fs::path& dir,const Identity& r,const proof::Key& key){
    fs::create_directories(dir);
    std::string plain=std::to_string(std::time(nullptr))+" "+r.login+" ";
    plain.append(reinterpret_cast<const char*>(key.secret),64);
    DATA_BLOB raw{DWORD(plain.size()),reinterpret_cast<BYTE*>(plain.data())},sealed{};
    BOOL ok=CryptProtectData(&raw,L"EDW",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&sealed);
    SecureZeroMemory(plain.data(),plain.size());
    if(!ok)throw std::runtime_error("Session encryption");
    std::string data(reinterpret_cast<char*>(sealed.pbData),sealed.cbData);
    LocalFree(sealed.pbData);
    replace(dir/(r.uuid+".session"),data);
    replace(dir/"last.txt",r.uuid);
}
inline Identity restore(const fs::path& path,const fs::path& db,proof::Key& key){
    key.clear();
    if(fs::file_size(path)>8192)return {};
    std::ifstream in(path,std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)),{});
    DATA_BLOB sealed{DWORD(bytes.size()),reinterpret_cast<BYTE*>(bytes.data())},raw{};
    if(!CryptUnprotectData(&sealed,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&raw))return {};
    if(raw.cbData>64){
        std::istringstream meta(std::string(reinterpret_cast<char*>(raw.pbData),raw.cbData-64));
        long long issued=0;auto now=std::time(nullptr);
        if(meta>>issued>>key.user&&issued>0&&issued<=now&&now-issued<30LL*86400){
            std::memcpy(key.secret,raw.pbData+raw.cbData-64,64);
            std::memcpy(key.pub,key.secret+32,32);
        }else key.clear();
    }
    SecureZeroMemory(raw.pbData,raw.cbData);LocalFree(raw.pbData);
    if(key.user.empty())return {};
    auto r=Registry(db).find(key.user,proof::hex(key.pub));
    if(!r||path.filename()!=fs::path(r.uuid+".session")){key.clear();return {};}
    return r;
}

inline Identity latest(const fs::path& dir,const fs::path& db,proof::Key& key){
    key.clear();
    if(!fs::is_directory(dir))return {};
    std::string last;std::ifstream(dir/"last.txt")>>last;
    std::vector<fs::path> files;
    for(auto& e:fs::directory_iterator(dir))if(e.path().extension()==".session"&&e.is_regular_file())files.push_back(e.path());
    std::sort(files.begin(),files.end(),[&](auto& a,auto& b){
        bool x=a.stem()==last,y=b.stem()==last;
        return x!=y?x:fs::last_write_time(a)>fs::last_write_time(b);
    });
    for(auto& f:files)try{if(auto r=restore(f,db,key))return r;}catch(...){key.clear();}
    return {};
}
}
