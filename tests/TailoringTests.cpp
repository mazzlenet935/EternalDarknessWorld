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
    for(auto sex:{"female","male"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1])/(std::string(sex)+".bin"));anatomy::prepare(body,std::string(sex)=="female",true);
        for(int s=0;s<Shapes;++s){
            auto grid=wrap(body,s);std::array<int,N> visited{};
            for(auto& t:grid){
                if(t.cell<0||t.cell>=N||!std::isfinite(t.a.p.x+t.b.p.y+t.c.p.z))return 10;
                ++visited[t.cell];
            }
            int used=N-int(std::count(visited.begin(),visited.end(),0));
            std::cout<<sex<<" "<<labels[s]<<" "<<used<<" cells, "<<grid.size()<<" triangles\n";
            if(used<300)return 11;
        }
        std::erase_if(body,[](auto& t){return t.bone==10||(t.bone>=15&&t.bone<=17);});
        if(!wrap(body,Cap).empty()||wrap(body,Shirt).empty())return 12;
    }
}
