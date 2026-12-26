#pragma once
#include <array>
#include <cmath>
namespace voxelAnimals {
enum class Species { Wolf, Pig };
struct Part { float x,y,z,w,h,l; int tile,front; int gait; };
// Original Eternal Voxel 0.20.24a drawLife coordinates, in pixels.
inline constexpr std::array<Part,12> wolf{{
{-4,7,-8,8,8,17,87,87,0},
{-4.5f,8,-9,9,9,7,87,87,0},
{-4,12,-14,8,8,8,87,123,0},
{-2.8f,12,-18,5.6f,4,5,124,125,0},
{-3.8f,20,-12,2.5f,4,3,87,124,0},
{1.3f,20,-12,2.5f,4,3,87,124,0},
{-3.8f,0,-7,2.6f,8,3,87,87,1},
{-3.8f,0,6,2.6f,8,3,87,87,-1},
{1.2f,0,-7,2.6f,8,3,87,87,-1},
{1.2f,0,6,2.6f,8,3,87,87,1},
{-1.5f,9,9,3,3,7,87,87,0},
{-1.3f,7,15,2.6f,3,4,87,87,0}
}};
inline constexpr std::array<Part,6> pig{{
{-6,5,-9,12,9,18,16,16,0},
{-5,7,-14,10,9,8,28,17,0},
{-5,0,-7,3,6,3,16,16,1},
{-5,0,5,3,6,3,16,16,-1},
{3,0,-7,3,6,3,16,16,-1},
{3,0,5,3,6,3,16,16,1}
}};
inline constexpr float meters(float pixels){return pixels/16.f;}
inline float gaitOffset(const Part& p,float seconds,float phase,float movement=1.f){
    return meters(2.f*std::sin(seconds*9.f+phase)*p.gait*movement);
}
template<class Visitor> void visit(Species species,Visitor&& visitor){
    if(species==Species::Wolf){for(const auto& p:wolf)visitor(p);}
    else{for(const auto& p:pig)visitor(p);}
}
}
