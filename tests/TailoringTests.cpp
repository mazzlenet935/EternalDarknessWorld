#include "SurfaceDecals.h"
#include "AssetLibrary.h"
#include "OriginalParts.h"
#include "ClothPhysics.h"
#include "CreatorUI.h"
#include "RaceCatalog.h"
#include <iostream>
#include "Tailoring.h"
using namespace edw;
int main(int argc,char** argv){
    using namespace edw::tailor;
    if(argc!=2)return 1;
    Inventory inv;inv.start();
    auto originalPiece=inv.active();
    if(!inv.cut(0,5*W+6)||inv.active().area()+inv.stock.back().area()!=N)return 2;
    if(!inv.sew(5)||inv.active()!=originalPiece)return 3;
    if(!inv.cut(6,12)||inv.sew(1)||inv.move(1,0))return 4;
    inv.current=5;if(!inv.move(1,2)||inv.sew(0))return 5;
    inv.reshape(Cap);if(inv.equip({false,true,true}))return 6;
    inv.reshape(Shirt);if(!inv.equip({false,true,false}))return 7;
    std::stringstream buffer;inv.write(buffer);Inventory copy;
    if(!copy.read(buffer)||copy.stock!=inv.stock||copy.current!=5||copy.worn!=inv.worn)return 8;
    std::istringstream bad("EDW_TAILOR_1 90000 0");if(copy.read(bad))return 9;
    Trace mark;
    inv.start();
    for(int form:{Round,Oval,Straight,Freehand}){
        mark.clear();mark.update(20*W+20,form);mark.update(20*W+60,form);
        if(form!=Straight)mark.update(40*W+60,form);
        if(form==Freehand)mark.update(40*W+20,form);
        if(!mark.area[30*W+40]||mark.edge[30*W+40]||inv.active()!=originalPiece)return 13;
        if((form==Round||form==Oval)&&mark.area[20*W+20])return 14;
        if(form==Round&&mark.area[30*W+21])return 15;
        if(form==Oval&&!mark.area[30*W+21])return 16;
        if(!inv.cut(mark.area)||inv.stock.back().area()+inv.active().area()!=N)return 17;
        if(!inv.sew(5)||inv.active()!=originalPiece)return 18;
    }
    if(!inv.decorate(mark.area,4)||!inv.decorate(mark.edge,7,2))return 19;
    std::stringstream stitched;inv.write(stitched);
    if(!copy.read(stitched)||copy.stock!=inv.stock)return 20;
    std::stringstream old;old<<"EDW_TAILOR_1 1 0 -1 -1 -1 0";
    for(int i=0;i<480;++i)old<<(i?" 40":" 0");
    if(!copy.read(old)||copy.active().area()!=N-16||copy.active().cells[4]!=40)return 21;
    Vec front{1,24,-2.6f};
    if(formPoint(front,true).z<=front.z||formPoint(front,false).z!=front.z)return 22;
    inv.reshape(Feet);if(inv.equip({true,true,true,true,false}))return 23;
    if(!inv.equip({true,true,true,true,true}))return 24;
    std::stringstream saved;inv.write(saved);
    if(!copy.read(saved)||copy.worn[Feet]!=inv.current)return 25;
    for(auto sex:{"female","male"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1])/(std::string(sex)+".bin"));anatomy::prepare(body,std::string(sex)=="female",true);
        for(int s=0;s<Shapes;++s){
            auto lines=patternGuides(body,s);
            if(lines.empty()||!std::any_of(lines.begin(),lines.end(),[](auto g){return g.rim;}))return 26;
            for(auto g:lines)if(g.x<0||g.x>W||g.y<0||g.y>H||!std::isfinite(g.x+g.y+g.u+g.v))return 27;
            auto grid=wrap(body,s);std::array<int,N> visited{};
            for(auto& t:grid){
                if(t.cell<0||t.cell>=N||!std::isfinite(t.a.p.x+t.b.p.y+t.c.p.z))return 10;
                ++visited[t.cell];
                for(auto q:{t.a,t.b,t.c}){
                    if(std::abs(q.u-t.cell%W-.5f)>.501f||std::abs(q.v-t.cell/W-.5f)>.501f)return 28;
                    if(s==Shirt&&t.bone!=4&&q.v<56)return 29;
                }
            }
            int used=N-int(std::count(visited.begin(),visited.end(),0));
            std::cout<<sex<<" "<<labels[s]<<" "<<used<<" cells, "<<grid.size()<<" triangles\n";
            if(used<300)return 11;
        }
        for(int side:{-1,1}){
            Vec hand{side*3.85f,16,0};int bone=side>0?17:23;
            auto t=posePoint(hand,bone,true,0),a=posePoint(hand,bone,true,1),rest=posePoint(hand,bone,true,2);
            if(std::abs(t.y-27.7f)>.01f||t.x*side<14||a.y>=t.y||a.y<=rest.y)return 30;
        }
        std::erase_if(body,[](auto& t){return t.bone==10||(t.bone>=15&&t.bone<=17);});
        if(!wrap(body,Cap).empty()||wrap(body,Shirt).empty())return 12;
    }
}
