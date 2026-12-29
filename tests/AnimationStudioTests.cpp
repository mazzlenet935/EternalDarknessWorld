#include "AnimationStudio.h"
#include <sstream>
using namespace edw;
int main(){
    auto layout=eas::defaults();
    if(layout.at(520,300)!=dock::Viewport||layout.at(520,670)!=dock::Parts||
       layout.at(100,680)!=dock::Library||layout.at(1250,250)!=dock::Inspector)return 1;
    std::stringstream data;
    dock::Layout copy;
    if(!layout.write(data)||!copy.read(data)||!copy.panels[dock::Settings].hidden)return 2;
    eas::Studio a;
    a.tree();
    if(a.count!=int(blank::boneCount))return 3;
    a.folded[0]=true;a.scroll=9;a.tree();
    if(a.count!=1||a.scroll!=0)return 4;
    a.choose(16,15);
    if(a.clip!=14||a.page!=2)return 5;
    a.toggle(1);a.tick(1.25f,1);
    if(!a.playing||a.time!=.25f)return 6;
    a.loop=false;a.rate=4;a.tick(.5f,1);
    if(a.playing||a.time!=1||a.sampleTime(1)>=1)return 7;
    a.toggle(1);a.tick(.1f,1);
    if(!a.playing||a.time!=.2f)return 8;
    layout.toggleFull(dock::Parts);
    auto r=layout.get(dock::Parts);
    a.seek(a.cursor(r.x+424*r.w/756,r),1);
    if(a.playing||std::abs(a.time-.5f)>.001f)return 9;
    return 0;
}
