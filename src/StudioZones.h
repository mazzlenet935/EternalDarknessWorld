#pragma once
#include "ViewportTools.h"
namespace edw::studioZones {
// Masks identify surfaces. Only their drivers may enter the bone palette.
inline constexpr int drivers[]={10,7,4,33,15,16,17,21,22,23,36,37,38,39,40,41,
    15,21,17,23,16,22,37,40,4,4,33,33,17,23,38,41,38,41,
    17,23,17,23,17,23,17,23,10,10,10,10,38,41,38,41,38,41,38,41};
static_assert(std::size(drivers)==std::size(gizmo::byPanel));
inline constexpr int face[]={gizmo::BrowZone,gizmo::LashZone,gizmo::WhiteZone,gizmo::LidZone,
    gizmo::NoseZone,gizmo::EarZone,gizmo::MouthZone,gizmo::ChinZone};
inline constexpr const char* labels[]={"CEJAS","PESTANAS","ESCLERA","PARPADOS","NARIZ","OREJAS","BOCA","BARBILLA"};
inline constexpr int panels=int(std::size(drivers)),count=panels+int(std::size(face)),pageSize=14;
inline int page=0;
inline constexpr int pages=(count+pageSize-1)/pageSize;
inline int zone(int i){return i<0||i>=count?-1:i<panels?int(gizmo::byPanel[i]):face[i-panels];}
inline const char* label(int i){return i<panels?lowpoly::panelNames[i]:labels[i-panels];}
inline int driver(int id){
    if(!gizmo::native(id))return id;
    int i=gizmo::panel(id);return i<0?10:drivers[i];
}
inline int row(int i){return i<0||i>=pageSize?-1:zone(page*pageSize+i);}
}
