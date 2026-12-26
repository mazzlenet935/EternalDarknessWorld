#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace edw::colorwheel {
struct RGB {float r,g,b;};
inline RGB sample(float x,float y){
    constexpr float pi=3.14159265358979323846f;
    float h=std::atan2(y,x)*3.f/pi;if(h<0)h+=6.f;
    float radius=std::clamp(std::sqrt(x*x+y*y),0.f,1.f);
    float q=1.f-std::abs(std::fmod(h,2.f)-1.f);
    RGB c{};
    switch(int(h)%6){case 0:c={1,q,0};break;case 1:c={q,1,0};break;case 2:c={0,1,q};break;case 3:c={0,q,1};break;case 4:c={q,0,1};break;default:c={1,0,q};break;}
    float v=std::min(1.f,radius*2.f),w=std::max(0.f,radius*2.f-1.f);
    return {c.r*v*(1-w)+w,c.g*v*(1-w)+w,c.b*v*(1-w)+w};
}
inline std::uint32_t packed(RGB c){
    auto channel=[](float v){return std::uint32_t(std::clamp(v,0.f,1.f)*255.f+.5f);};
    return (channel(c.r)<<16)|(channel(c.g)<<8)|channel(c.b);
}
// Hit bounds already include the current dock transform, in NDC (Y up).
inline int pick(float x,float y,float left,float top,float width,float height){
    if(width<=0||height<=0)return -1;
    float u=2*(x-left)/width-1,v=1+2*(y-top)/height;
    if(u*u+v*v>1.00001f)return -1;
    return int(packed(sample(u,v)));
}
}
