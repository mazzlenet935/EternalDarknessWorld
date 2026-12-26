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
// HairModel bytecode: 56 records of seven decimal pairs, followed by two digits.
// Preserve the raw fields and trailer until their complete rendering semantics
// are ported. The legacy 392-character encoding is deliberately not guessed.
inline Preset decode(std::string_view code){
    if(code.size()!=strandCount*recordWidth+2)
        throw std::invalid_argument("Unsupported JRHC preset length");
    Preset result;
    for(std::size_t i=0;i<strandCount;++i){
        auto& s=result.strands[i];
        for(std::size_t j=0;j<7;++j)s.raw[j]=pair(code,i*recordWidth+j*2);
        s.length=s.raw[0];
        for(std::size_t j=0;j<5;++j)
            s.angles[j]=(std::clamp(s.raw[j+1],18,82)-50)*.1f;
        s.factor=static_cast<int>((std::clamp(s.raw[6],18,82)-18)*1.62f)*.01f;
    }
    result.trailer=pair(code,strandCount*recordWidth);
    return result;
}
}
