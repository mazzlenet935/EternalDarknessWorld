#pragma once
#include "CreatorUI.h"
#include <cctype>
namespace edw::races {
struct Entry {creator::Snapshot model;bool preset=false;};
using List=std::vector<Entry>;
inline std::string key(std::string s){
    for(char& ch:s)ch=char(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
inline size_t find(const List& list,const std::string& name){
    auto k=key(name);
    for(size_t i=0;i<list.size();++i)if(key(list[i].model.extra.race)==k)return i;
    return list.size();
}
inline List defaults(){
    List list;
    for(auto name:{"Humano","Oni","Elfo","Orco","Demonio","Bestial"}){
        Entry item;item.model.extra.race=name;list.push_back(item);
    }
    return list;
}
inline bool write(std::ostream& f,const List& list){
    f<<"EDW_RACES_1 "<<list.size()<<'\n';
    for(auto& item:list){
        f<<item.preset<<' ';
        if(!creator::writeModel(f,item.model))return false;
    }
    return bool(f);
}
inline bool read(std::istream& f,List& list,const identity::Catalog& catalog){
    List result;std::string tag;size_t count;
    if(!(f>>tag>>count)||tag!="EDW_RACES_1"||count>4096)return false;
    for(size_t i=0;i<count;++i){
        Entry item;
        if(!(f>>item.preset)||!creator::readModel(f,item.model,catalog)||item.model.extra.race.empty()||
           find(result,item.model.extra.race)!=result.size())return false;
        result.push_back(std::move(item));
    }
    list=std::move(result);return true;
}
}
