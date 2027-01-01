#include "SurfaceDecals.h"
#include "AssetLibrary.h"
#include "OriginalParts.h"
#include "ClothPhysics.h"
#include "CreatorUI.h"
#include "ViewportTools.h"
#include "RaceCatalog.h"
#include <iostream>
#include "Tailoring.h"
using namespace edw;
// Check the actual outer surface in the tightest setting, along the foot axis, including the heel.
static bool covered(const edw::lowpoly::Mesh& body,const edw::lowpoly::Mesh& shell,int bone){
    using namespace edw::tailor;
    Piece piece;piece.shape=Feet;piece.easeCm=0;
    std::vector<std::array<Vec,3>> triangles;
    for(auto& f:shell)if(f.bone==bone){
        auto& a=triangles.emplace_back();
        for(int j=0;j<3;++j){
            Vec pos=anatomy::rest(bone,f.points[j]);
            a[j]=blank::add(pos,fitting({pos,f.normals[j],0,0,bone},piece));
        }
    }
    int samples=0;
    for(auto& t:body)if(t.bone==bone)for(auto pt:t.points){
        Vec q=anatomy::rest(bone,pt);if(q.y>2.05f)continue;
        ++samples;float high=-100,low=100;
        for(auto& a:triangles){
            auto l=blank::sub(a[1],a[0]),r=blank::sub(a[2],a[0]),s=blank::sub(q,a[0]);
            float d=l.x*r.y-l.y*r.x;if(std::abs(d)<.000001f)continue;
            float u=(s.x*r.y-s.y*r.x)/d,v=(s.y*l.x-s.x*l.y)/d;
            if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
            float z=a[0].z+l.z*u+r.z*v;
            low=std::min(low,z);high=std::max(high,z);
        }
        if(low>q.z||high<q.z)return false;
    }
    return samples>0;
}
int main(int argc,char** argv){
    using namespace edw::tailor;
    if(argc!=2)return 1;
    {
        Inventory worn;worn.start();
        if(!worn.equip({false,true,false}))return 40;
        std::stringstream save;worn.write(save);
        Inventory loaded;if(!loaded.read(save))return 41;
        auto ids=loaded.installedIds();
        if(ids.size()!=1||ids[0]!=Inventory::pickBase+Shirt)return 42;
        std::vector<Vec> v={{0,0,1},{1,0,1},{0,1,1}};
        size_t picked=gizmo::pick(v,{{0,3,ids[0],{}}},{.2f,.2f,0},{0,0,1});
        auto stock=loaded.stock;
        if(!loaded.detach(picked)||loaded.stock!=stock||!loaded.installedIds().empty())return 43;
        if(loaded.detach(gizmo::none)||!loaded.equip({false,true,false}))return 44;
        loaded.remove(loaded.current);
        if(loaded.installed(picked)||loaded.stock.size()+1!=stock.size())return 45;
    }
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
    for(int id:{0,1})if(std::abs(DressForm(id,2).point(front,4).z-front.z)>.0001f)return 22;
    inv.reshape(Feet);if(inv.equip({true,true,true,true,false}))return 23;
    if(!inv.equip({true,true,true,true,true}))return 24;
    std::stringstream saved;inv.write(saved);
    if(!copy.read(saved)||copy.worn[Feet]!=inv.current)return 25;
    inv.start();inv.active().easeCm=6;
    if(!inv.cut(0,3*W+5)||inv.stock.back().easeCm!=6)return 31;
    inv.current=5;if(!inv.move(1,1)||inv.active().easeCm!=6)return 32;
    inv.reshape(Hands);
    if(inv.equip({true,true,true,true,true,false})||!inv.equip({true,true,true,true,true,true}))return 33;
    std::stringstream gloves;inv.write(gloves);
    if(!copy.read(gloves)||copy.worn[Hands]!=5||copy.active().easeCm!=6)return 34;
    std::stringstream old3;old3<<"EDW_TAILOR_3 1 0 -1 -1 -1 -1 0 4";
    for(int i=0;i<N;++i)old3<<" 2";
    if(!copy.read(old3)||copy.worn[Hands]!=-1||copy.worn[Feet]!=0)return 35;
    for(auto sex:{"female","male","female16","female35"}){
        auto body=lowpoly::load(std::filesystem::path(argv[1])/(std::string(sex)+".bin"));if(std::string(sex)=="male")anatomy::prepare(body,false,true);
        auto shell=sockShell(body);
        if(shell.size()!=960||!covered(body,shell,38)||!covered(body,shell,41))return 36;
        for(auto& t:shell)for(auto n:t.normals)if(!std::isfinite(n.x+n.y+n.z))return 37;
        for(int side:{-1,1})for(int pose:{0,1,2}){
            int id=std::string(sex)=="male"?0:1;
            DressForm form(id,pose);
            Vec seam=appearance::shapes[id].shoulder;seam.x*=side;
            auto arm=form.point(seam,side>0?15:21);
            auto torso=form.point(seam,4);
            if(std::abs(arm.x-torso.x)+std::abs(arm.y-torso.y)>.0001f)return 38;
        }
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
            for(int id:{0,1}){
                int bone=side>0?17:23;
                Vec hand=appearance::shapes[id].wrist;hand.x*=side;
                Vec shoulder=appearance::shapes[id].shoulder;shoulder.x*=side;
                DressForm raised(id,0);
                auto t=raised.point(hand,bone),a=DressForm(id,1).point(hand,bone),rest=DressForm(id,2).point(hand,bone);
                auto pivot=raised.point(shoulder,bone-2);
                if(std::abs(t.y-pivot.y)>.01f||t.x*side<12||a.y>=t.y||a.y<=rest.y)return 30;
            }
        }
        std::erase_if(body,[](auto& t){return t.bone==10||(t.bone>=15&&t.bone<=17);});
        if(!wrap(body,Cap).empty()||wrap(body,Shirt).empty())return 12;
    }
}
