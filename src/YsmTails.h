#pragma once
#include "Identity.h"

namespace edw::tails {
inline void load(identity::Catalog& catalog,const std::filesystem::path& path,bool local){
    identity::Reader r(path,"YTL1");
    const auto n=r.count(20);
    if(n!=(local?2u:18u))throw std::runtime_error("Incomplete YSM tail bank");
    std::vector<identity::Part> batch;
    for(unsigned i=0;i<n;++i){
        identity::Part part{r.name(),{}};
        part.ysmTail=local?2:1;
        auto count=r.count(8192);
        if(!count||part.name.find("YSM ")!=0)throw std::runtime_error("Invalid YSM tail");
        part.triangles.reserve(count);
        auto coord=[&]{return float(r.get<int16_t>())/8192.f;};
        auto channel=[&]{return float(r.get<unsigned char>())/255.f;};
        while(count--){
            identity::Triangle triangle{};
            triangle.bone=33;
            for(auto& v:triangle.points)v={coord(),coord(),coord()};
            triangle.color={channel(),channel(),channel()};
            part.triangles.push_back(triangle);
        }
        batch.push_back(std::move(part));
    }
    if(r.f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected YSM data");
    for(auto& part:batch)catalog.parts[6].push_back(std::move(part));
}
// Preserve all previous IDs and never partially append a damaged local pack.
inline void append(identity::Catalog& catalog,const std::filesystem::path& dir){
    load(catalog,dir/"ysm-tails.edb",false);
    try{load(catalog,dir/"ysm-tails-local.edb",true);}
    catch(const std::runtime_error&){ /* optional local variants */ }
}
}
