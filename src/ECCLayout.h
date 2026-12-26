#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
namespace edw::dock {
enum Panel {Viewport,Parts,Settings,Library,Inspector,Count};
inline constexpr const char* titles[]={"VISTA 3D","PARTES","AJUSTES","BIBLIOTECA","PERSONALIZACION"};
struct Box {
    float x,y,w,h;
    bool hidden=false,folded=false;
    bool contains(float a,float b)const{return a>=x&&a<x+w&&b>=y&&b<y+(folded?26:h);}
};
inline constexpr std::array<Box,Count> source={{{201,34,785,550},{6,164,190,317},{10,492,186,246},{210,592,1054,148},{992,21,368,563}}};
struct Layout {
    std::array<Box,Count> panels=source;
    std::array<int,Count> order{0,1,2,3,4};
    int full=-1,drag=-1;
    bool sizing=false,snap=true;
    float startX=0,startY=0;
    Box original{};
    Layout(){panels[Inspector].y=42;panels[Inspector].h=542;panels[Viewport].y=42;panels[Viewport].h=542;}
    Box get(int i)const{
        if(full==i)return {4,41,1358,699};
        auto r=panels[i];if(full>=0)r.hidden=true;return r;
    }
    int at(float x,float y)const{
        for(auto it=order.rbegin();it!=order.rend();++it){
            auto r=get(*it);if(!r.hidden&&r.contains(x,y))return *it;
        }return -1;
    }
    void raise(int i){
        if(i<=0)return;
        auto it=std::find(order.begin(),order.end(),i);
        if(it!=order.end())std::rotate(it,it+1,order.end());
    }
    void show(int i){full=-1;panels[i].hidden=panels[i].folded=false;raise(i);}
    void toggleFull(int i){panels[i].folded=panels[i].hidden=false;full=full==i?-1:i;raise(i);}
    void begin(int i,float x,float y,bool resize){
        if(full>=0)return;
        drag=i;sizing=resize;startX=x;startY=y;original=panels[i];raise(i);
    }
    void move(float x,float y){
        if(drag<0)return;
        auto& b=panels[drag];float dx=x-startX,dy=y-startY;
        if(sizing){
            b.w=std::clamp(original.w+dx,std::min(1366-b.x,std::max(165.f,source[drag].w*.56f)),1366-b.x);
            b.h=std::clamp(original.h+dy,std::min(744-b.y,std::max(118.f,source[drag].h*.6f)),744-b.y);
        }else{
            b.x=original.x+dx;b.y=original.y+dy;
            if(snap){
                auto close=[](float& v,float t){if(std::abs(v-t)<8)v=t;};
                for(int j=0;j<Count;++j)if(j!=drag&&!panels[j].hidden){
                    auto r=panels[j];close(b.x,r.x+r.w+4);close(b.x,r.x-b.w-4);
                    close(b.y,r.y+(r.folded?26:r.h)+4);close(b.y,r.y-b.h-4);
                }
                close(b.x,0);close(b.y,40);close(b.x,1366-b.w);close(b.y,744-b.h);
            }
            b.x=std::clamp(b.x,0.f,1366-b.w);b.y=std::clamp(b.y,40.f,744-b.h);
        }
    }
    bool write(std::ostream& f)const{
        f.precision(9);f<<"ECC_DOCK_1 "<<full<<' '<<snap<<'\n';
        for(int i:order){auto r=panels[i];f<<i<<' '<<r.x<<' '<<r.y<<' '<<r.w<<' '<<r.h<<' '<<r.hidden<<' '<<r.folded<<'\n';}
        return bool(f);
    }
    bool read(std::istream& f){
        Layout tmp;std::string tag;std::array<bool,Count> seen{};
        if(!(f>>tag>>tmp.full>>tmp.snap)||tag!="ECC_DOCK_1"||tmp.full< -1||tmp.full>=Count)return false;
        for(auto& i:tmp.order){
            Box r{};if(!(f>>i>>r.x>>r.y>>r.w>>r.h>>r.hidden>>r.folded)||i<0||i>=Count||seen[i])return false;
            if(!(r.x>=0&&r.y>=40&&r.w>=165&&r.h>=118&&r.x+r.w<=1366.01f&&r.y+r.h<=744.01f))return false;
            seen[i]=true;tmp.panels[i]=r;
        }
        if(tmp.order.front()!=Viewport)return false;
        *this=tmp;return true;
    }
};
inline Layout layout;
inline std::filesystem::path file;
inline void persist(){if(file.empty())return;std::ofstream out(file);layout.write(out);}
}
