#pragma once
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>
namespace edw::eter {
namespace fs=std::filesystem;
inline void require(bool ok){if(!ok)throw std::runtime_error("Invalid Eter document");}
inline constexpr size_t limit=256u*1024*1024;
inline std::string bytes(const fs::path& file,size_t cap=limit){
    auto n=fs::file_size(file);require(n<=cap);
    std::ifstream in(file,std::ios::binary);
    std::string result(size_t(n),'\0');require(bool(in.read(result.data(),std::streamsize(n))));
    return result;
}
inline void put(const fs::path& file,const std::string& data){
    std::ofstream out(file,std::ios::binary);out.write(data.data(),std::streamsize(data.size()));out.close();require(bool(out));
}
inline std::string trim(const std::string& s){
    auto i=s.find_first_not_of(" \t\r");return i==s.npos?"":s.substr(i,s.find_last_not_of(" \t\r")-i+1);
}
struct Document {
    std::map<std::string,std::string> fields;
    std::vector<std::string> order;
    void add(std::string key,std::string value){
        require(!key.empty()&&key.size()<128&&key.find_first_of("=\r\n")==key.npos&&order.size()<4096);
        require(fields.emplace(key,std::move(value)).second);order.push_back(key);
    }
    template<class... T> void set(std::string key,const T&... values){
        std::ostringstream out;out<<std::setprecision(9);((out<<values<<' '),...);add(key,trim(out.str()));
    }
    const std::string& at(const std::string& key)const{return fields.at(key);}
    template<class... T> void get(const std::string& key,T&&... values)const{
        std::istringstream in(at(key));require(bool((in>>...>>values)));in>>std::ws;require(in.eof());
    }
    std::string encode(const std::string& kind)const{
        std::string s="ETER "+kind+" 1\n# EDW 0.1.45 / UTF-8\n";
        for(auto& k:order){
            auto& v=at(k);
            if(v.find('\n')==v.npos&&v!="<<<")s+=k+" = "+v+"\n";
            else{
                require(("\n"+v+"\n").find("\n>>>\n")==v.npos);
                s+=k+" = <<<\n"+v+"\n>>>\n";
            }
            require(s.size()<=limit);
        }
        return s+"END\n";
    }
    static Document parse(const std::string& s,const std::string& kind){
        require(s.size()<=limit&&s.find('\0')==s.npos);
        std::istringstream in(s);std::string line;Document d;
        auto next=[&](){if(!std::getline(in,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();return true;};
        require(next());if(line.starts_with("\xEF\xBB\xBF"))line.erase(0,3);
        require(line=="ETER "+kind+" 1");
        while(next()){
            line=trim(line);if(line.empty()||line[0]=='#')continue;
            if(line=="END"){in>>std::ws;require(in.eof());return d;}
            auto i=line.find('=');require(i!=line.npos);
            auto key=trim(line.substr(0,i)),v=trim(line.substr(i+1));
            if(v=="<<<"){
                v.clear();while(next()&&line!=">>>"){v+=line;v+='\n';}
                require(line==">>>"&&!v.empty());v.pop_back();
            }
            d.add(key,std::move(v));
        }
        throw std::runtime_error("Incomplete Eter document");
    }
    void embed(std::string key,const fs::path& path){
        auto data=bytes(path,64u<<20);std::string out;out.reserve(2*data.size());
        constexpr char hex[]="0123456789abcdef";
        for(unsigned char c:data){out+=hex[c>>4];out+=hex[c&15];}
        add(key,std::move(out));
    }
    std::string decode(std::string key)const{
        auto& s=at(key);require(s.size()%2==0&&s.size()<=(128u<<20));
        auto digit=[](char c){if(c>='0'&&c<='9')return c-'0';require(c>='a'&&c<='f');return c-'a'+10;};
        std::string out(s.size()/2,' ');for(size_t i=0;i<out.size();++i)out[i]=char(16*digit(s[i*2])+digit(s[i*2+1]));return out;
    }
};
// Split the named fields from the native record without duplicating values.
inline void split(Document& d,std::istream& in,const std::string& keys){
    std::string line;require(bool(std::getline(in,line)));
    std::istringstream names(keys),src(line);std::string name,value;
    while(names>>name){
        if(name.back()=='*'){name.pop_back();std::getline(src,value);d.add(name,trim(value));return;}
        src>>std::ws;auto pos=src.tellg();require(bool(src>>std::quoted(value)));
        auto end=src.tellg();d.add(name,line.substr(size_t(pos),end<0?line.npos:size_t(end-pos)));
    }
    src>>std::ws;require(src.eof());
}
inline std::string join(const Document& d,const std::string& keys){
    std::istringstream names(keys);std::string key,out;
    while(names>>key){if(key.back()=='*')key.pop_back();out+=d.at(key)+" ";}
    return out+"\n";
}
inline constexpr auto model="format.model character.race skin.palette layers.count";
inline constexpr auto appearance="body.sexModel hair.style clothing.style skin.tone hair.color clothing.color eyes.color eyes.visible";
inline constexpr auto morph="height build shoulders waist hips head arms legs eye.size eye.spacing";
inline constexpr auto identity="format.identity animation.slot voice nose faceParts_equipment_colors*";
inline constexpr auto details="skin.rgb chest eye.y eye.gap eye.scale blink glint hair.tone legs.mode eye.tint hair.rgb eye.rgb clothing.rgb hips.volume actions_face_zones_material*";
inline void character(Document& d,std::string native){
    std::istringstream in(native);
    for(auto keys:{model,"format.appearance",appearance,morph,identity,details})split(d,in,keys);
    for(int i=0;i<7;++i)split(d,in,"body.transform."+std::to_string(i)+"*");
    std::string line;int i=0;while(std::getline(in,line))d.add("layer."+std::to_string(i++),line);
}
inline std::string character(const Document& d){
    std::string s;for(auto keys:{model,"format.appearance",appearance,morph,identity,details})s+=join(d,keys);
    for(int i=0;i<7;++i)s+=d.at("body.transform."+std::to_string(i))+"\n";
    size_t n;d.get("layers.count",n);require(n<=256);
    for(size_t i=0;i<n;++i)s+=d.at("layer."+std::to_string(i))+"\n";
    return s;
}
}
