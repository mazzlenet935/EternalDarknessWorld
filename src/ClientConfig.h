#pragma once
#include "ContentPacks.h"
#include "RenderSettings.h"
namespace edw::clientConfig {
inline int sensitivity=100;
inline std::string trim(std::string s){
    auto i=s.find_first_not_of(" \t\r");
    return i==s.npos?"":s.substr(i,s.find_last_not_of(" \t\r")-i+1);
}
// EDW's TOML subset uses one section, integer and Boolean options.
inline packs::Fields parse(std::istream& in,const std::string& section){
    packs::Fields values;std::string line;bool active=false;
    while(std::getline(in,line)){
        line=trim(line.substr(0,line.find('#')));
        if(line.starts_with("[")){active=line=="["+section+"]";continue;}
        auto eq=line.find('=');
        if(active&&eq!=line.npos)values[trim(line.substr(0,eq))]=trim(line.substr(eq+1));
    }
    return values;
}
inline bool flag(std::string s,bool fallback){return s=="true"?true:s=="false"?false:fallback;}
inline void load(std::istream& in,graphics::Settings& s){
    auto f=parse(in,"client");
    s.distance=packs::number(f["viewDistance"],s.distance,25,105);
    s.entities=packs::number(f["entityDistance"],s.entities,10,50);
    s.quality=packs::number(f["quality"],s.quality,0,2);
    s.animation=packs::number(f["animation"],s.animation,0,2);
    s.effects=flag(f["effects"],s.effects);
    s.labels=flag(f["labels"],s.labels);
    s.map=flag(f["minimap"],s.map);
    sensitivity=packs::number(f["mouseSensitivity"],100,10,300);
}
inline std::string save(const graphics::Settings& s){
    std::ostringstream out;
    out<<"[client]\n# Distancias en metros. Calidad y animacion de 0 a 2.\nviewDistance = "<<s.distance
       <<"\nentityDistance = "<<s.entities<<"\nquality = "<<s.quality<<"\nanimation = "<<s.animation
       <<std::boolalpha<<"\neffects = "<<s.effects<<"\nlabels = "<<s.labels<<"\nminimap = "<<s.map
       <<"\nmouseSensitivity = "<<sensitivity<<"\n";
    return out.str();
}
}
