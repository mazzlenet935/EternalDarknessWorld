#pragma once
#include "JRHCHair.h"
#include "JRHCGeometry.h"
#include "JRHCPresets.h"

namespace edw::jrhc {
// HairModel.renderHairsV2, local Minecraft coordinates, in API record order.
inline Vec root(size_t i){
    constexpr int row[]={0,0,0,0,1,1,1,2,2,3};
    constexpr int side[]={3,2,1,0,3,2,1,3,2,3};
    if(i<4)return {-2.999f+2*i,-7.5f,-3.999f};
    if(i<24){
        size_t k=(i-4)%10;
        return {i<14?-3.999f:4.001f,-7.f+2*row[k],-2.999f+2*(i<14?side[k]:3-side[k]+row[k])};
    }
    if(i<40)return {-2.999f+2*(i%4),-7.f+2*((i-24)/4),4.001f};
    return {-2.999f+2*(i%4),-7.5f,-3.099f+2*((i-40)/4)};
}
inline size_t buildChain(size_t i,const Strand& s,std::array<Segment,4>& chain){
    if(!s.active())return 0;
    auto [x,y,z,bend,bias]=s.angles;
    chain[0]={root(i),{x,y,z}};
    const bool lateral=(i>=4&&i<24)||i>=40;
    if(lateral&&!(i>=14&&i<24))bend=-bend;
    const float taper[]={.99f,.89f,.8f};
    for(int j=0;j<3;++j){
        float fraction=std::min(1.f,(s.length-33*j)/33.f);
        if(fraction<.15f)return j+1;
        float a=.3f*bend;
        if(j==0)a*=bias>.5f?1-.3f*bias:bias<-.5f?1-.1f*bias:1;
        if(j==2)a*=bias>.5f?1+.1f*bias:bias<-.5f?1+.3f*bias:1;
        // The original immediately cancels the Y scale before translation.
        chain[j+1]={{0,(j?2.5f:1.5f)+fraction*.2f-.2f,0},lateral?Vec{0,0,a}:Vec{a,0,0},taper[j]};
    }
    return 4;
}
inline lowpoly::Mesh generate(std::string_view code){
    auto preset=decode(code);
    lowpoly::Mesh mesh;
    for(size_t i=0;i<strandCount;++i){
        std::array<Segment,4> chain{};
        auto n=buildChain(i,preset.strands[i],chain);
        appendStrand(mesh,chain,n);
    }
    return mesh;
}
}
