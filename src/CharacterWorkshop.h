#pragma once
#include "CreatorUI.h"
#include "ECCLayout.h"
namespace edw::workshop {
inline bool modern=true;
inline std::filesystem::path root;
inline dock::Layout defaults(){
    dock::Layout l;
    if(modern)l.panels={{{266,48,675,562},{266,617,675,123},{8,516,250,224},{8,48,250,462},{948,48,411,692}}};
    return l;
}
inline dock::Box canvas(int id){
    if(modern&&id!=dock::Viewport&&id!=dock::Inspector){
        constexpr dock::Box original[]={{},{266,592,674,145},{8,496,250,241},{8,46,250,444}};
        return original[id];
    }
    return dock::source[id];
}
inline void loadLayout(){
    dock::file=root/(modern?"ecc-workshop.ini":"ecc-layout.ini");
    dock::layout=defaults();
    std::ifstream in(dock::file);
    if(in)dock::layout.read(in);
}
inline void init(const std::filesystem::path& path){
    root=path;std::ifstream f(root/"ecc-interface.ini");int style=1;
    if(f>>style)modern=style!=0;
    loadLayout();
}
inline void toggle(){
    dock::persist();modern=!modern;
    std::ofstream(root/"ecc-interface.ini")<<int(modern);
    loadLayout();
}
inline int sideOf(const identity::Triangle& t){
    // Limbs are authored around their own bone origins.
    int b=t.bone;
    if((b>=15&&b<=18)||(b>=36&&b<=38))return 1;
    if((b>=21&&b<=24)||(b>=39&&b<=41))return -1;
    return t.points[0].x+t.points[1].x+t.points[2].x<0?-1:1;
}
inline void isolate(std::vector<identity::Triangle>& mesh,int side){
    if(side)std::erase_if(mesh,[side](const auto& t){return sideOf(t)!=side;});
}
template<class Matches>
inline size_t ordinal(const creator::Extras& model,size_t index,Matches eligible){
    const auto& part=model.layers[index];
    size_t n=0;
    for(size_t i=0;i<index;++i){
        const auto& q=model.layers[i];
        if(q.face==part.face&&q.slot==part.slot&&eligible(q.choice))++n;
    }
    return n;
}
inline creator::Layer place(creator::Layer p,size_t occupied,bool single){
    p.side=single?-1:0;p.mirror=false;p.reset();
    if(p.face&&p.slot<2){
        // Center the source half before projection. Leave an existing pair intact.
        if(single){
            p.x=.0558f;
            if(occupied){
                constexpr float x[]={0,-.047f,.047f,-.05f,.05f,0,-.081f,.081f};
                constexpr float y[]={.058f,-.048f,-.048f,.093f,.093f,-.083f,.047f,.047f};
                size_t i=occupied-1;
                if(i<std::size(x)){
                    p.x+=x[i];p.y=y[i];p.scale=.62f;
                }else{
                    // Distribute further eyes over the forehead instead of repeating a position.
                    float angle=float(i-std::size(x))*2.39996323f;
                    float r=std::sqrt(float(i-std::size(x)+1)/256.f);
                    p.x+=.105f*r*std::cos(angle);p.y=.064f+.057f*r*std::sin(angle);p.scale=.30f;
                }
            }
        }else if(occupied){p.y=.058f;p.scale=.78f;}
    }else if(occupied)p.y=.035f*float(1+(occupied-1)%5);
    return p;
}
inline creator::Layer nextIndividual(creator::Layer piece,const creator::Extras& model,const std::vector<size_t>& ids){
    if(!piece.face||piece.slot>1||ids.empty())return place(piece,ids.size(),true);
    for(size_t n=1;n<=256;++n){
        auto candidate=place(piece,n,true);
        bool available=true;
        for(auto i:ids){
            auto& other=model.layers[i];
            float x=other.x+other.side*.0558f;
            if(other.mirror)x=-x;
            if(std::abs(other.y-candidate.y)<.006f&&std::abs(x-(candidate.x-.0558f))<.008f){available=false;break;}
        }
        if(available)return candidate;
    }
    return place(piece,ids.size(),true);
}
}
