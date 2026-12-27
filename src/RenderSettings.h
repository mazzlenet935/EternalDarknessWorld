#pragma once
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>
#include <string>
namespace edw::graphics {
struct Settings {
    int distance=75,entities=50,quality=0,animation=1;bool effects=true,labels=true,map=true;
    int detailedBudget()const{return quality==0?2:quality==1?3:6;}
    int lod(float d,int rank)const{
        if(rank>=detailedBudget())return 4;
        if(quality==0)return d<7?1:d<14?2:d<24?3:4;
        if(quality==1)return d<8?0:d<16?1:d<28?2:d<38?3:4;
        return d<8?0:d<20?1:d<34?2:d<45?3:4;
    }
    float interval(int lod)const{return (animation==0?.10f:animation==1?.05f:.025f)*(lod>=3?3.f:lod==2?2.f:1.f);}
    bool within(float dx,float dy,float dz)const{return dx*dx+dy*dy+dz*dz<=float(entities*entities);}
    void change(int row,int delta){switch(row){
        case 0:distance=std::clamp(distance+delta*10,25,105);break;
        case 1:entities=std::clamp(entities+delta*5,10,50);break;
        case 2:quality=std::clamp(quality+delta,0,2);break;
        case 3:animation=std::clamp(animation+delta,0,2);break;
        case 4:effects=!effects;break;case 5:labels=!labels;break;case 6:map=!map;break;
    }}
    bool save(std::ostream& o)const{o<<"EDW_RENDER_1 "<<distance<<' '<<entities<<' '<<quality<<' '<<animation<<' '<<effects<<' '<<labels<<' '<<map<<'\n';return bool(o);}
    bool load(std::istream& i){Settings s;std::string tag;if(!(i>>tag>>s.distance>>s.entities>>s.quality>>s.animation>>s.effects>>s.labels>>s.map)||tag!="EDW_RENDER_1"||s.distance<25||s.distance>105||s.entities<10||s.entities>50||s.quality<0||s.quality>2||s.animation<0||s.animation>2)return false;*this=s;return true;}
};
inline bool rightAlt(unsigned key,bool extended){return key==0xA5||(key==0x12&&extended);}
inline bool leftAlt(unsigned key,bool extended){return key==0xA4||(key==0x12&&!extended);}
}
