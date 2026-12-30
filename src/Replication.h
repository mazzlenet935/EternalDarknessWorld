#pragma once
#include <charconv>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>

// Reliable, binary-safe EDW/3 channels. Only the server supplies the actor ID.
namespace edw::replication {
enum class Flow { Cosmetic, ServerState, ServerEvent };
struct Channel {
    std::string_view key;
    Flow flow;
    size_t limit;
    unsigned intervalMs;
    bool (*validate)(std::string_view);
    bool accepts(std::string_view data)const{
        return data.size()<=limit&&validate(data);
    }
    std::string packet(uint64_t actor,std::string_view data)const{
        return std::string(key)+" "+std::to_string(actor)+" "+std::string(data);
    }
};
template<size_t N> constexpr bool consistent(const Channel (&catalog)[N]){
    for(size_t i=0;i<N;++i){
        auto& c=catalog[i];
        if(c.key.empty()||c.key.size()>32||c.key.find(' ')!=c.key.npos||c.limit>48000||!c.validate)return false;
        for(size_t j=0;j<i;++j)if(c.key==catalog[j].key)return false;
    }
    return true;
}
struct Message {
    const Channel* type=nullptr;
    std::string_view body;
    bool actor(uint64_t& id){
        auto end=body.data()+body.size();
        auto r=std::from_chars(body.data(),end,id);
        if(r.ec!=std::errc{}||r.ptr==end||*r.ptr!=' '||!id)return false;
        body.remove_prefix(size_t(r.ptr-body.data())+1);
        return type->accepts(body);
    }
};
template<size_t N> Message parse(const Channel (&catalog)[N],std::string_view bytes){
    auto split=bytes.find(' ');
    if(split==bytes.npos)return {};
    for(auto& c:catalog)if(c.key==bytes.substr(0,split))return {&c,bytes.substr(split+1)};
    return {};
}

// Owned by one authenticated connection. Coalesce bursts, but never lose the last change.
class State {
    struct Slot {
        std::string packet;
        uint64_t next=0;
        unsigned interval=0;
        bool pending=false;
    };
    std::map<std::string,Slot> slots;
public:
    template<class Emit>
    bool publish(const Channel& c,uint64_t actor,std::string_view data,uint64_t now,Emit emit){
        if(!actor||!c.accepts(data))return false;
        auto packet=c.packet(actor,data);
        if(c.flow==Flow::ServerEvent){emit(packet);return true;}
        auto& slot=slots[std::string(c.key)];
        if(slot.packet==packet)return true;
        slot.packet=std::move(packet);
        slot.interval=c.intervalMs;
        slot.pending=now<slot.next;
        if(!slot.pending){slot.next=now+c.intervalMs;emit(slot.packet);}
        return true;
    }
    template<class Emit> bool receive(Message m,uint64_t actor,uint64_t now,Emit emit){
        return m.type&&m.type->flow==Flow::Cosmetic&&publish(*m.type,actor,m.body,now,emit);
    }
    template<class Emit> void flush(uint64_t now,Emit emit){
        for(auto& [key,slot]:slots)if(slot.pending&&now>=slot.next){
            slot.pending=false;emit(slot.packet);
            slot.next=now+slot.interval;
        }
    }
    template<class Emit> void snapshot(Emit send)const{
        for(auto& [key,slot]:slots)send(slot.packet);
    }
};
}
