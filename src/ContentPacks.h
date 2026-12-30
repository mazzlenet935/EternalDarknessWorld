#pragma once
#include <algorithm>
#include <stdexcept>
#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <cstdint>

namespace edw::packs {
namespace fs=std::filesystem;
inline void defaults(const fs::path& file,const std::string& sample){
    if(!fs::exists(file)){
        fs::create_directories(file.parent_path());
        std::ofstream out(file);out<<sample;out.close();
        if(!out)throw std::runtime_error("Cannot initialize "+file.string());
    }
}
using Fields=std::map<std::string,std::string>;
inline Fields read(const fs::path& file){
    Fields fields;
    if(!fs::is_regular_file(file)||fs::file_size(file)>16384)return fields;
    std::ifstream in(file);std::string line;
    while(std::getline(in,line)){
        if(line.ends_with('\r'))line.pop_back();
        auto eq=line.find('=');
        if(eq==line.npos||!eq||line[0]=='#'||line.size()>256)continue;
        fields[line.substr(0,eq)]=line.substr(eq+1);
    }
    return fields;
}
inline int number(const std::string& value,int fallback,int lo,int hi){
    if(value.empty()||value.size()>9||value.find_first_not_of("0123456789")!=value.npos)return fallback;
    auto n=std::stoi(value);return n>=lo&&n<=hi?n:fallback;
}
struct Profile {
    int chi=100;
    std::array<int,3> light{100,100,100};
    std::string tile="-";
    bool externalShaders=false,externalTextures=false;
    static bool texture(const std::string& s){return s.size()==64&&s.find_first_not_of("0123456789abcdef")==s.npos;}
    std::string wire()const{
        std::ostringstream out;
        out<<"PACK1 "<<chi<<' '<<light[0]<<' '<<light[1]<<' '<<light[2]<<' '<<tile<<' '<<externalShaders<<' '<<externalTextures;
        return out.str();
    }
    bool parse(const std::string& packet){
        Profile p;std::istringstream in(packet);std::string key,tail;
        if(packet.size()>120||!(in>>key>>p.chi>>p.light[0]>>p.light[1]>>p.light[2]>>p.tile>>p.externalShaders>>p.externalTextures)
           ||key!="PACK1"||p.chi<25||p.chi>300||(p.tile!="-"&&!texture(p.tile))||(in>>tail))return false;
        for(int c:p.light)if(c<25||c>200)return false;
        *this=p;return true;
    }
};
inline void setup(const fs::path& root,bool server){
    defaults(root/"Mods"/"chi.edwpack.example","chiRegenPercent=140\n");
    defaults(root/"Shaders"/"dawn.edwpack.example","red=115\ngreen=100\nblue=85\n");
    defaults(root/"TexturePacks"/"stone.edwpack.example","terrain8=888888888bbbbbb88cbbbb988bbbbbb88888888899989999bbb8bbbb99989999\n");
    if(server)defaults(root/"Plugins"/"welcome.edwpack.example","welcome=Bienvenido a EDW\nblockChat=false\n");
}
inline Fields collect(const fs::path& dir){
    Fields result;std::vector<fs::path> paths;
    if(fs::is_directory(dir))for(auto& f:fs::directory_iterator(dir))
        if(f.is_regular_file()&&f.path().extension()==".edwpack")paths.push_back(f.path());
    std::sort(paths.begin(),paths.end());
    for(auto& file:paths)for(auto& [k,v]:read(file))result[k]=v;
    return result;
}
// Only resolved, bounded data crosses the connection. Never accept paths or code.
inline Profile resolve(const fs::path& dir,const Profile* remote=nullptr){
    Profile p=remote?*remote:Profile{};
    if(!remote)p.chi=number(collect(dir/"Mods")["chiRegenPercent"],100,25,300);
    if(!remote||remote->externalShaders){
        auto f=collect(dir/"Shaders");int i=0;
        for(auto key:{"red","green","blue"}){p.light[i]=number(f[key],p.light[i],25,200);++i;}
    }
    if(!remote||remote->externalTextures){
        auto t=collect(dir/"TexturePacks")["terrain8"];if(Profile::texture(t))p.tile=t;
    }
    return p;
}
inline Profile active;
}
