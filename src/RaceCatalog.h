#pragma once
#include "CreatorUI.h"
#include "NpcAppearance.h"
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
inline bool saved(const List& list,const std::string& name){
    size_t i=find(list,name);return i<list.size()&&list[i].preset;
}
inline std::vector<size_t> spawnable(const List& list){std::vector<size_t> out;for(size_t i=0;i<list.size();++i)if(list[i].preset)out.push_back(i);return out;}
struct Citizen {creator::Snapshot model;std::string name;};
inline Citizen variant(const Entry& entry,uint32_t seed,size_t id,const identity::Catalog& bank){
    auto random=npc::generate(seed,id,&bank);
    std::mt19937 rng(seed^uint32_t(0x85ebca6bu*(id+1)));
    Citizen c{entry.model,random.name};auto& m=c.model;
    // Race owns skeleton, base mesh, skin, distinctive appendages and body
    // sliders. Small deterministic variation is relative to its own baseline.
    for(size_t i=0;i<appearance::MorphCount;++i){
        float delta=(float(rng()%1001)/1000.f-.5f)*(i<8?.10f:.20f);
        m.look.morph[i]=std::clamp(entry.model.look.morph[i]*(1+delta),appearance::low[i],appearance::high[i]);
    }
    constexpr const char* female[]={"AKARI","YUNA","MEI","RIN","SORA","HIKARI"};
    constexpr const char* male[]={"REN","KAITO","HARU","RYU","SHIN","AKIO"};
    c.name=(lowpoly::femaleBody(m.look.body)?female:male)[id%6];
    m.look.eyeColor=random.look.eyeColor;m.look.hairColor=random.look.hairColor;m.look.hair=random.look.hair;m.look.clothColor=random.look.clothColor;
    m.extra.hairRGB=-1;m.extra.hairTone=-1;m.extra.eyeRGB=-1;
    std::erase_if(m.extra.layers,[](const creator::Layer& l){return l.face||(!l.face&&l.slot==4);});
    m.identity.part[4]=0;m.identity.face=random.identity.face;m.identity.nose=random.identity.nose;
    // Variation keeps the race's horns, ears, wings, tails, custom limbs and
    // rig. Only wardrobe and non-anatomical accessories may be exchanged.
    if(id%3!=0){
        for(size_t slot:{0u,1u,2u,3u,8u,10u,11u,13u,14u,15u}){
            std::erase_if(m.extra.layers,[&](const creator::Layer& l){return !l.face&&l.slot==slot;});
            m.identity.part[slot]=random.identity.part[slot];m.identity.partColor[slot]=random.identity.partColor[slot];
        }
        m.look.cloth=random.look.cloth;m.extra.clothRGB=m.extra.clothSecondaryRGB=-1;
    }
    return c;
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
