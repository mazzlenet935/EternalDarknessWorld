#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string_view>

namespace edw::jrhc {
inline constexpr std::size_t strandCount=56;
inline constexpr std::size_t recordWidth=14;
struct Strand {
    int length=0;
    std::array<int,7> raw{};
    std::array<float,5> angles{};
    float factor=0;
    bool active() const {return length!=0;}
};
struct Preset {
    std::array<Strand,strandCount> strands{};
    int trailer=0;
};
inline int pair(std::string_view code,std::size_t offset){
    if(offset+2>code.size())throw std::invalid_argument("Truncated JRHC record");
    char a=code[offset],b=code[offset+1];
    if(a<'0'||a>'9'||b<'0'||b>'9')throw std::invalid_argument("Invalid JRHC digit");
    return (a-'0')*10+(b-'0');
}
// HairSalonScreen.dnsHairG1toG2: L XX YY ZZ -> LL XX YY ZZ 50 50 00.
// The renderer clamps the last six pairs but leaves length untouched.
inline Preset decode(std::string_view code){
    const bool legacy=code.size()==strandCount*7;
    if(!legacy&&code.size()!=strandCount*recordWidth+2&&code.size()!=strandCount*recordWidth)
        throw std::invalid_argument("Unsupported JRHC preset length");
    Preset result;
    for(std::size_t i=0;i<strandCount;++i){
        auto& s=result.strands[i];
        if(legacy){
            const auto k=i*7;
            int length=pair(code,k)/10;
            s.raw={std::max(0,length*11-10),pair(code,k+1),pair(code,k+3),pair(code,k+5),50,50,0};
        }else for(std::size_t j=0;j<7;++j)s.raw[j]=pair(code,i*recordWidth+j*2);
        s.length=s.raw[0];
        for(std::size_t j=0;j<5;++j)
            s.angles[j]=(std::clamp(s.raw[j+1],18,82)-50)*.1f;
        s.factor=static_cast<int>((std::clamp(s.raw[6],18,82)-18)*1.62f)*.01f;
    }
    result.trailer=code.size()==786?pair(code,strandCount*recordWidth):20;
    return result;
}
}
