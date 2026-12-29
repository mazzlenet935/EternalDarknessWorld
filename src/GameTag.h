#pragma once
#include <string_view>
#include <cstddef>

namespace edw::profile {
// Count Unicode scalars, including supplementary characters as a single unit.
template<class C> bool validTag(std::basic_string_view<C> value){
    if(value.empty())return false;
    size_t count=0;
    for(size_t i=0;i<value.size();++i){
        unsigned c=value[i];
        if(!c||c==10||c==13||++count>25)return false;
        if(c>=0xd800&&c<=0xdbff){
            if(++i==value.size()||value[i]<0xdc00||value[i]>0xdfff)return false;
        }else if(c>=0xdc00&&c<=0xdfff)return false;
    }
    return true;
}
}
