#pragma once
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <string>
namespace edw::database {
namespace fs=std::filesystem;
inline fs::path accounts(){
    wchar_t buf[32768]{};
    auto n=GetEnvironmentVariableW(L"EDW_DATABASE",buf,32768);
    if(n&&n<32768){
        fs::path p(buf);if(!p.is_absolute())throw std::runtime_error("EDW_DATABASE requires an absolute path");
        return p;
    }
    fs::path runner=LR"(D:\actions-runner-ene\actions-runner)";
    if(fs::is_directory(runner))return runner/L"BaseDeDatos EDW";
    n=GetEnvironmentVariableW(L"LOCALAPPDATA",buf,32768);
    if(!n||n>=32768)throw std::runtime_error("Database path unavailable");
    return fs::path(buf)/L"BaseDeDatos EDW";
}
// Avatar and client preferences stay on this PC. Only account bindings
// belong in the external registry. The multiplayer server owns all saves.
inline fs::path profile(const std::string& user){
    wchar_t buf[32768]{};
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",buf,32768);
    if(!n||n>=32768)throw std::runtime_error("Profile path unavailable");
    return fs::path(buf)/L"EternalDarknessWorld"/"Profiles"/("user-"+user);
}
inline fs::path world(const fs::path& server,const std::string& id){
    auto dir=server/"Worlds"/id;
    auto marker=server/"Worlds"/("."+id+".initialized");
    auto legacy=fs::path(LR"(D:\EternalNetworkEngine\Worlds)")/id/"terrain.edw";
    bool existed=fs::exists(dir);
    if(existed&&fs::exists(dir/"world.lock")&&!fs::exists(dir/"terrain.edw")){
        auto backup=dir;
        backup+=L".backup-"+std::to_wstring(GetTickCount64());
        fs::rename(dir,backup);
    }
    fs::create_directories(dir);
    if(!existed&&!fs::exists(marker)&&fs::is_regular_file(legacy))
        fs::copy_file(legacy,dir/"terrain.edw",fs::copy_options::skip_existing);
    std::ofstream stamp(marker);stamp<<"EDW";
    return dir;
}
}
