#pragma once
#include "Replication.h"
#include "Adventure.h"
#include <sstream>
#include "RemoteState.h"
#include <type_traits>

namespace edw::net {
namespace features {
using namespace edw::replication;
template<class... Args> bool fields(std::string_view data,Args&... args){
    std::istringstream in{std::string(data)};
    if(!(in>>...>>args))return false;
    in>>std::ws;return in.eof();
}
inline bool hands(std::string_view data,std::pair<int,int>& value){
    return fields(data,value.first,value.second)&&adventure::validItem(value.first)&&adventure::validItem(value.second);
}
inline bool life(std::string_view data,float& value){
    return fields(data,value)&&value>=0&&value<=1;
}
inline bool cast(std::string_view data,Cast& c){
    return fields(data,c.x,c.y,c.z,c.yaw,c.pitch,c.charge,c.side)&&
        std::abs(c.x)<=10000&&std::abs(c.y)<=10000&&std::abs(c.z)<=10000&&std::isfinite(c.yaw)&&
        std::abs(c.pitch)<=1.58f&&c.charge>=0&&c.charge<=1&&(c.side==1||c.side==-1||c.side==2||c.side==-2);
}
inline bool outfit(std::string_view data,std::string& out){
    if(!data.starts_with("EDW_MODEL_8 "))return false;
    out=data;return true;
}
inline bool wear(std::string_view data,std::string& out){
    constexpr size_t stride=96*80+2;
    if(data.size()%stride||data.size()>6*stride)return false;
    unsigned mask=0;
    for(size_t i=0;i<data.size();i+=stride){
        auto shape=static_cast<unsigned char>(data[i]);
        if(shape>=6||static_cast<unsigned char>(data[i+1])>6||(mask&(1u<<shape)))return false;
        mask|=1u<<shape;
        for(unsigned char cell:data.substr(i+2,stride-2))if(cell>120)return false;
    }
    out=data;return true;
}
struct Binding {
    Channel channel;
    void (*apply)(RemoteState&,uint64_t,std::string_view);
    void (*erase)(RemoteState&,uint64_t);
};
template<auto Member,auto Decode> constexpr Binding state(std::string_view key,Flow flow,size_t bytes,unsigned ms){
    using Map=decltype(std::declval<RemoteState>().*Member);
    using Value=typename std::remove_reference_t<Map>::mapped_type;
    return {{key,flow,bytes,ms,[](std::string_view data){Value v{};return Decode(data,v);}},
        [](RemoteState& view,uint64_t id,std::string_view data){
            Value v{};if(Decode(data,v))(view.*Member)[id]=std::move(v);
        },
        [](RemoteState& view,uint64_t id){(view.*Member).erase(id);}};
}
template<auto Member,auto Decode> constexpr Binding event(std::string_view key,size_t bytes){
    using Queue=decltype(std::declval<RemoteState>().*Member);
    using Value=typename std::remove_reference_t<Queue>::value_type;
    return {{key,Flow::ServerEvent,bytes,0,[](std::string_view data){Value v{};return Decode(data,v);}},
        [](RemoteState& view,uint64_t id,std::string_view data){
            Value v{};v.id=id;auto& q=view.*Member;
            if(q.size()<64&&Decode(data,v))q.push_back(std::move(v));
        },[](RemoteState&,uint64_t){}};
}
// One binding drives validation, ownership, replay, decoding and cleanup.
inline constexpr Binding catalog[]={
    state<&RemoteState::outfits,outfit>("LOOK",Flow::Cosmetic,48000,200),
    state<&RemoteState::fabrics,wear>("WEAR",Flow::Cosmetic,48000,200),
    state<&RemoteState::equipment,hands>("HANDS",Flow::Cosmetic,32,50),
    state<&RemoteState::health,life>("LIFE",Flow::ServerState,32,0),
    event<&RemoteState::casts,cast>("CAST",128)
};
inline constexpr auto channels=[]{
    struct Table { Channel entries[std::size(catalog)]; } table{};
    for(size_t i=0;i<std::size(catalog);++i)table.entries[i]=catalog[i].channel;
    return table;
}();
static_assert(consistent(channels.entries));
inline constexpr const Channel& channel(std::string_view key){
    for(auto& c:channels.entries)if(c.key==key)return c;
    throw "Unknown replication channel";
}
inline Message parse(std::string_view packet){return replication::parse(channels.entries,packet);}
inline void forget(RemoteState& view,uint64_t id){
    for(auto& binding:catalog)binding.erase(view,id);
}
inline void apply(RemoteState& view,Message m,uint64_t self,const std::map<uint64_t,std::string>& names){
    uint64_t id=0;
    if(!m.type||!m.actor(id)||!names.contains(id)||(id==self&&m.type->flow!=Flow::ServerState))return;
    for(auto& b:catalog)if(b.channel.key==m.type->key){b.apply(view,id,m.body);return;}
}
}
}
