#pragma once
#include "LowPoly.h"
namespace edw::hairCatalog {
// Shared ECC/F11 ordering, retaining the two native storage identifiers.
inline constexpr size_t layeredStart=lowpoly::hairCount+1;
inline size_t position(size_t basic,size_t layer){return layer?layeredStart+layer-1:basic;}
inline const char* source(size_t position){
    if(position>=layeredStart)return "YSM";
    if(position<=8)return "BASE BLANK";
    if(position<=12)return "MOREPLAYERMODELS";
    return position<=12+std::size(jrhc::codes)?"JRHC 1.4.1":"CUSTOMNPCS";
}
template<class Look,class Selection> void select(Look& app,Selection& selection,size_t position){
    app.hair=position<layeredStart?position:0;
    selection.part[4]=0;
}
}
