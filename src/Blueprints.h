#pragma once
#include <optional>
#include "BuildingMaterials.h"
#include "VoxelWorld.h"
#include "ItemArchitecture.h"
namespace edw::building {
using voxel::DynamicBox;using surfaceworld::Point;
enum Type {Foundation,Floor,Wall,DoorFrame,WindowFrame,Frame,Roof,Stairs,Trim,Count,Table=Count,ManA,ManB,PlanCount};
struct Recipe{const char* name;int wood,stone,fiber;};
inline constexpr Recipe legacyRecipes[]={{"BASE",4,6,2},{"PISO",5,0,1},{"PARED",5,0,2},{"MARCO PUERTA",4,0,2},{"MARCO VENTANA",4,0,2},{"MARCO",3,0,1},{"TECHO",6,0,2},{"ESCALERA",6,0,2}};
inline constexpr float deckHeight=.16f,module=3.f,wallHeight=2.7f,wallDepth=.26f;
inline constexpr Recipe recipes[]={{"BASE CONCRETO",0,9,0},{"PISO TABLAS",12,0,0},{"PARED",12,0,2},{"MARCO PUERTA",21,0,2},{"MARCO VENTANA",16,0,2},{"MARCO",3,0,2},{"TECHO",12,0,2},{"ESCALERA",14,0,2},{"TABLA DE REMATE",1,0,0},{"MESA DE SASTRERIA",6,0,3},{"MANIQUI HOMBRE",4,0,2},{"MANIQUI MUJER",4,0,2}};
enum Shape{Log,Rock,Plank,Lashing};
struct Part{int material;Shape shape;Point a,b;float radius,depth;};
inline constexpr int surfaceId(Shape s){return craft::first+(s==Log?0:s==Plank?1:s==Rock?6:11);}
inline bool vertical(int type){return type==Wall||type==DoorFrame||type==WindowFrame||type==Frame;}
inline const std::vector<Part>& templateParts(int type){
    static const auto all=[]{
        std::array<std::vector<Part>,Count> v;
        for(int t=0;t<Count;++t){
            auto add=[&](int m,Shape s,Point a,Point b,float r,float d){v[t].push_back({m,s,a,b,r,d});};
            auto log=[&](Point a,Point b,float r=.13f){add(0,Log,a,b,r,r);};
            auto plank=[&](Point a,Point b,float r,float d){add(0,Plank,a,b,r,d);};
            auto tie=[&](Point a,Point b){add(2,Lashing,a,b,.035f,.035f);};
            if(t==Foundation){
                // Nine pours, joined into one slab when complete.
                for(int i=0;i<9;++i){
                    float z=(i-4)/3.f;
                    add(1,Plank,{-1.5f,deckHeight/2,z},{1.5f,deckHeight/2,z},1.f/6,deckHeight/2);
                }
            }else if(t==Floor||t==Roof){
                for(int i=0;i<12;++i)plank({-1.5f,.08f,-1.375f+i*.25f},{1.5f,.08f,-1.375f+i*.25f},.125f,.08f);
                if(t==Roof)for(float x:{-1.25f,1.25f})tie({x,.02f,-1.48f},{x,.02f,1.48f});
            }else if(vertical(t)){
                if(t==Frame){for(float x:{-1.37f,1.37f})log({x,0,0},{x,wallHeight,0});log({-1.5f,2.57f,0},{1.5f,2.57f,0});}
                else for(int i=0;i<12;++i){
                    float y=(i+.5f)*.225f;bool opening=(t==DoorFrame&&i<9)||(t==WindowFrame&&i>=4&&i<8);
                    if(opening){plank({-1.5f,y,0},{-.57f,y,0},.1125f,.13f);plank({.57f,y,0},{1.5f,y,0},.1125f,.13f);}
                    else plank({-1.5f,y,0},{1.5f,y,0},.1125f,.13f);
                }
                for(float x:{-1.33f,1.33f})tie({x,2.44f,-.145f},{x,2.68f,-.145f});
            }else if(t==Trim){
                plank({0,0,0},{0,wallHeight,0},.13f,.04f);
            }else if(t==Stairs){
                for(float x:{-.48f,.48f})log({x,.03f,-1.48f},{x,2.60f,1.48f},.10f);
                for(int i=0;i<12;++i)plank({-.62f,(i+1)*.225f-.065f,-1.375f+i*.25f},{.62f,(i+1)*.225f-.065f,-1.375f+i*.25f},.125f,.065f);
                for(float x:{-.48f,.48f})tie({x,2.50f,1.32f},{x,2.68f,1.32f});
            }
        }return v;
    }();return all[type];
}
inline constexpr int materialIds[]={items::Base+50,items::Base+51,items::Base+52};
inline constexpr size_t maxPlans=256;
struct Plan{
    int type=0,rotation=0;Point p{};std::array<int,3> paid{};bool legacy=false;
    std::array<int,3> required()const{auto r=legacy&&type<Count?legacyRecipes[type]:recipes[type];return {r.wood,r.stone,r.fiber};}
    bool complete()const{return paid==required();}
    Point transform(Point q)const{for(int i=0;i<rotation;++i){float x=q.x;q.x=q.z;q.z=-x;}return p+q;}
    Part worldPart(Part q)const{q.a=transform(q.a);q.b=transform(q.b);return q;}
    bool installed(const Part& part,std::array<int,3>& seen)const{return seen[part.material]++<paid[part.material];}
    std::vector<DynamicBox> boxes()const{
        std::vector<DynamicBox> out;auto add=[&](float x,float y,float z,float w,float h,float d){
            for(int i=0;i<rotation;++i){float a=x;x=z;z=-a;std::swap(w,d);}
            out.push_back({p.x+x,p.y+y,p.z+z,w,h,d,0});
        };
        auto beam=[&](float x,float y,float h){add(x,y,0,.16f,h,.18f);};
        if(!legacy){
            switch(type){
                case Trim:add(0,0,0,.08f,wallHeight,.26f);break;
                case Table:add(0,0,0,2,.94f,1.18f);break;
                case ManA:case ManB:add(0,0,0,.65f,1.9f,.56f);break;
                case Foundation:
                case Floor:case Roof:add(0,0,0,3,deckHeight,3);break;
                case Wall:add(0,0,0,3,wallHeight,wallDepth);break;
                case DoorFrame:add(-1.035f,0,0,.93f,wallHeight,wallDepth);add(1.035f,0,0,.93f,wallHeight,wallDepth);add(0,2.025f,0,1.14f,.675f,wallDepth);break;
                case WindowFrame:add(0,0,0,3,.9f,wallDepth);add(0,1.8f,0,3,.9f,wallDepth);add(-1.035f,.9f,0,.93f,.9f,wallDepth);add(1.035f,.9f,0,.93f,.9f,wallDepth);break;
                case Frame:add(-1.37f,0,0,.26f,wallHeight,.26f);add(1.37f,0,0,.26f,wallHeight,.26f);add(0,2.44f,0,3,.26f,.26f);break;
                case Stairs:for(int i=0;i<12;++i)add(0,0,-1.375f+i*.25f,1.24f,.225f*(i+1),.25f);break;
            }return out;
        }
        switch(type){
            case Foundation:
            case Floor:case Roof:add(0,0,0,2,deckHeight,2);break;
            case Wall:add(0,0,0,2,2,.16f);break;
            case DoorFrame:beam(-.81f,0,2);beam(.81f,0,2);add(0,1.78f,0,1.46f,.22f,.18f);break;
            case WindowFrame:add(0,0,0,2,.8f,.16f);add(0,1.65f,0,2,.35f,.16f);add(-.83f,.8f,0,.34f,.85f,.16f);add(.83f,.8f,0,.34f,.85f,.16f);break;
            case Frame:beam(-.84f,0,2);beam(.84f,0,2);add(0,1.82f,0,1.52f,.18f,.18f);break;
            case Stairs:for(int i=0;i<10;++i)add(0,0,-.9f+i*.2f,2,.2f*(i+1),.2f);break;
        }
        return out;
    }
    int fundAll(items::Inventory& inv,bool creative){int count=0;while(fund(inv,creative))++count;return count;}
    bool fund(items::Inventory& inv,bool creative){
        auto req=required();for(int j=0;j<3;++j){int i=type==Foundation?(j==0?1:j==1?0:2):j;if(paid[i]<req[i]&&(creative||inv.take(materialIds[i]))){++paid[i];return true;}}return false;
    }
};
inline bool overlap(const DynamicBox& a,const DynamicBox& b){return std::abs(a.x-b.x)<(a.w+b.w)*.5f-.025f&&std::abs(a.z-b.z)<(a.d+b.d)*.5f-.025f&&a.y<b.y+b.h-.025f&&b.y<a.y+a.h-.025f;}
inline float distance(Point a,Point b){return surfaceworld::length(a-b);}
inline float rayBox(Point o,Point d,const DynamicBox& b,float range,float pad=0){
    float lo=0,hi=range;
    float p[]={o.x,o.y,o.z},v[]={d.x,d.y,d.z},mn[]={b.x-b.w*.5f-pad,b.y-pad,b.z-b.d*.5f-pad},mx[]={b.x+b.w*.5f+pad,b.y+b.h+pad,b.z+b.d*.5f+pad};
    for(int i=0;i<3;++i){if(std::abs(v[i])<1e-5f){if(p[i]<mn[i]||p[i]>mx[i])return -1;continue;}float a=(mn[i]-p[i])/v[i],z=(mx[i]-p[i])/v[i];if(a>z)std::swap(a,z);lo=std::max(lo,a);hi=std::min(hi,z);if(lo>hi)return -1;}
    return lo;
}
struct Site{
    std::vector<Plan> plans;bool starter=false;
    struct End {
        bool corner=false,trim=false,joined=false,reverseTrim=false;
        float extension(int row,int rotation)const{
            if(joined)return reverseTrim?-.08f:0.f;
            if(!corner)return 0;
            if(trim)return .13f;
            return (row+rotation)%2==0?.295f:-.055f;
        }
    };
    End joint(const Plan& wall,int sign,bool physical=false,const Plan* preview=nullptr)const{
        End e;
        Point at=wall.transform({sign*1.5f,0,0});
        auto check=[&](const Plan& b){
            if(b.legacy||(physical&&!b.complete())||std::abs(at.y-b.p.y)>.025f)return;
            if(b.type==Trim&&b.rotation%2==wall.rotation%2&&distance(at,b.p)<.065f){
                if(distance(wall.p,b.p)>1.5f)e.trim=true;else e.reverseTrim=true;
            }else if(vertical(b.type)&&distance(wall.p,b.p)>.1f){
                if(distance(at,b.transform({1.5f,0,0}))>.035f&&distance(at,b.transform({-1.5f,0,0}))>.035f)return;
                if(b.rotation%2==wall.rotation%2)e.joined=true;
                else if(b.type!=Frame)e.corner=true;
            }
        };
        for(auto& b:plans)check(b);
        if(preview)check(*preview);
        return e;
    }
    Plan resolvedTrim(Plan trim,bool physical=false,const Plan* preview=nullptr)const{
        if(trim.type==Trim)for(auto& wall:plans)if(fitsTrim(trim,wall)){
            int sign=distance(trim.p,wall.transform({1.54f,0,0}))<.02f?1:-1;
            auto end=joint(wall,sign,physical,preview);
            if(end.corner&&!end.joined)trim.p=wall.transform({sign*1.67f,0,0});
            break;
        }
        return trim;
    }
    bool hasRim(const Plan& p,bool physical=false)const{
        if(!vertical(p.type)||p.type==Frame||p.legacy)return false;
        for(auto& lower:plans)if(!lower.legacy&&vertical(lower.type)&&lower.type!=Frame&&
            (!physical||lower.complete())&&lower.rotation%2==p.rotation%2&&
            std::hypot(p.p.x-lower.p.x,p.p.z-lower.p.z)<.03f&&
            std::abs(p.p.y-lower.p.y-wallHeight-.16f)<.03f)return true;
        return false;
    }
    std::vector<DynamicBox> shapes(const Plan& p,bool physical)const{
        if(p.type==Trim)return resolvedTrim(p,physical).boxes();
        auto boxes=p.boxes();
        if(p.legacy||!vertical(p.type)||p.type==Frame)return boxes;
        if(hasRim(p,physical))boxes.push_back({p.p.x,p.p.y-.16f,p.p.z,p.rotation%2?wallDepth:3.f,.16f,p.rotation%2?3.f:wallDepth,0});
        for(int sign:{-1,1}){
            auto e=joint(p,sign,physical);
            if(!e.corner||e.joined)continue;
            for(int i=0;i<12;++i){
                float len=e.extension(i,p.rotation);if(len<=0)continue;
                Point c=p.transform({sign*(1.5f+len*.5f),i*.225f,0});
                boxes.push_back({c.x,c.y,c.z,p.rotation%2?wallDepth:len,.225f,p.rotation%2?len:wallDepth,0});
            }
        }
        return boxes;
    }
    void sync(voxel::Terrain& t)const{
        t.dynamicBoxes.clear();for(auto& p:plans)if(p.complete())for(auto b:shapes(p,true))t.dynamicBoxes.push_back(b);
        else if(!p.legacy&&p.type<Count){
            std::array<int,3> seen{};for(auto q:templateParts(p.type))if(p.installed(q,seen)&&q.shape==Plank){
                auto a=p.worldPart(q);bool axisX=std::abs(a.a.x-a.b.x)>.01f;
                float w=axisX?std::abs(a.a.x-a.b.x):2*q.radius,d=axisX?2*q.radius:std::abs(a.a.z-a.b.z);
                if(vertical(p.type)){w=axisX?std::abs(a.a.x-a.b.x):2*q.depth;d=axisX?2*q.depth:std::abs(a.a.z-a.b.z);}
                float h=vertical(p.type)?q.radius:q.depth;
                t.dynamicBoxes.push_back({(a.a.x+a.b.x)*.5f,a.a.y-h,(a.a.z+a.b.z)*.5f,w,h*2,d,0});
            }
        }
    }
    static bool sharedCorner(const Plan& a,const Plan& b){
        if(a.legacy||b.legacy||!vertical(a.type)||!vertical(b.type)||(a.rotation%2)==(b.rotation%2)||std::abs(a.p.y-b.p.y)>.03f)return false;
        return std::abs(std::abs(a.p.x-b.p.x)-1.5f)<.025f&&std::abs(std::abs(a.p.z-b.p.z)-1.5f)<.025f;
    }
    // A level deck rests on the highest point of the footprint. Keep room for the wall perimeter.
    static bool deck(const Plan& p){return p.type==Floor||p.type==Foundation;}
    static float ground(const Plan& p,const voxel::Terrain& t){
        float high=surfaceworld::Terrain::bottom;
        for(int x=-6;x<=6;++x)for(int z=-6;z<=6;++z){
            float y=t.surfaceField.floorBelow(p.p.x+.25f*x,p.p.y+3.5f,p.p.z+.25f*z);
            high=std::max(high,y);
        }
        return high;
    }
    static void fit(Plan& p,const voxel::Terrain& t){
        if(deck(p))p.p.y=ground(p,t)+.025f;
    }
    static bool fitsTrim(const Plan& trim,const Plan& wall){
        if(trim.type!=Trim||wall.legacy||!vertical(wall.type)||trim.rotation%2!=wall.rotation%2)return false;
        return distance(trim.p,wall.transform({1.54f,0,0}))<.015f||distance(trim.p,wall.transform({-1.54f,0,0}))<.015f;
    }
    bool trimSupported(const Plan& p,bool finished)const{
        for(auto& wall:plans)if(fitsTrim(p,wall)&&(!finished||wall.complete()))return true;
        return false;
    }
    bool hasTrim(const Plan& wall)const{
        for(auto& trim:plans)if(fitsTrim(trim,wall))return true;
        return false;
    }
    static bool trimJoint(const Plan& trim,const Plan& wall){
        if(trim.type!=Trim||!vertical(wall.type)||wall.legacy)return false;
        for(float x:{-1.5f,1.5f})if(distance(wall.transform({x,0,0}),trim.p)<.065f)return true;
        return false;
    }
    bool valid(const Plan& p,const voxel::Terrain& t,Point player,float h)const{
        if(p.type<0||p.type>=PlanCount||p.rotation<0||p.rotation>3||p.p.y<surfaceworld::Terrain::bottom||p.p.y>340||plans.size()>=maxPlans)return false;
        bool supported=p.type==Trim&&trimSupported(p,false);
        if(p.type==Trim&&!supported)return false;
        if(vertical(p.type)&&p.type!=Frame){
            for(int sign:{-1,1}){
                auto end=joint(p,sign);
                if(!end.corner||end.joined)continue;
                float reach=end.trim?.13f:.295f;
                auto c=p.transform({sign*(1.5f+reach*.5f),0,0});
                DynamicBox tip{c.x,c.y,c.z,p.rotation%2?wallDepth:reach,wallHeight,p.rotation%2?reach:wallDepth,0};
                if(voxel::intersects(tip,player.x,player.y,player.z,.31f,h))return false;
                for(auto& m:t.mobs)if(m.hp>0&&voxel::intersects(tip,m.x,m.y,m.z,.30f,1.8f))return false;
            }
        }
        if(deck(p)){
            float gap=p.p.y-ground(p,t);
            if(gap<-.004f)return false;
            supported=gap<.1f;
        }
        for(auto b:resolvedTrim(p).boxes()){
            if(!t.surfaceField.inside(std::abs(b.x)+b.w*.5f,std::abs(b.z)+b.d*.5f))return false;
            if(voxel::intersects(b,player.x,player.y,player.z,.32f,h))return false;
            for(auto& m:t.mobs)if(m.hp>0&&voxel::intersects(b,m.x,m.y,m.z,.30f,1.8f))return false;
            for(auto& other:plans){
                if(distance(p.p,other.p)>7)continue;
                if(trimJoint(p,other)||trimJoint(other,p))continue;
                if(p.type==Trim&&other.type==Trim&&distance(p.p,other.p)<.09f){
                    if(p.rotation%2==other.rotation%2)return false;
                    continue;
                }
                for(auto a:other.boxes()){
                    if(overlap(a,b)&&!sharedCorner(p,other))return false;
                    if(std::abs(b.y-a.y-a.h)<.055f&&std::abs(a.x-b.x)<(a.w+b.w)*.5f&&std::abs(a.z-b.z)<(a.d+b.d)*.5f)supported=true;
                }
            }
            for(auto a:t.dynamicBoxes)if(overlap(a,b)&&!vertical(p.type)&&p.type!=Trim)return false;
            if(t.surfaceField.solid({b.x,b.y+.05f,b.z}))return false;
            if(t.surfaceField.solid({b.x,b.y-.12f,b.z}))supported=true;
            for(auto a:t.dynamicBoxes)if(std::abs(b.y-(a.y+a.h))<.06f&&std::abs(a.x-b.x)<(a.w+b.w)*.5f&&std::abs(a.z-b.z)<(a.d+b.d)*.5f)supported=true;
        }
        return supported;
    }
    // Snap against planned and complete structural modules. Aiming at the wall top or
    // through the room is sufficient; the center never follows the corner hit.
    std::optional<Plan> snap(int type,int rotation,Point o,Point d,Point player,float h,const voxel::Terrain& t)const{
        std::optional<Plan> best;float score=1.55f;
        auto candidate=[&](Point at,int r,float bias=0.f){
            Point center=at;center.y+=(vertical(type)||type==Trim)?wallHeight*.5f:type==Stairs?1.15f:.08f;
            if(type==Trim)center.y=std::clamp(o.y+d.y*std::hypot(at.x-o.x,at.z-o.z)/std::max(.01f,std::hypot(d.x,d.z)),at.y,at.y+wallHeight);
            auto delta=center-o;float along=delta.x*d.x+delta.y*d.y+delta.z*d.z;
            if(along<0||along>8.f)return;
            float cost=distance(center,o+d*along)+along*.015f+bias;
            if(cost>=score)return;
            Plan p;p.type=type;p.rotation=r;p.p=at;
            if(valid(p,t,player,h)){score=cost;best=p;}
        };
        for(auto& a:plans){
            if(a.legacy||a.type>=Table||distance(a.p,player)>11.f)continue;
            if(type==Trim){
                if(vertical(a.type))for(float sign:{-1.f,1.f})candidate(a.transform({sign*1.54f,0,0}),a.rotation);
                continue;
            }
            bool flat=a.type==Foundation||a.type==Floor||a.type==Roof;
            float top=a.p.y+deckHeight;
            if(flat){
                if(vertical(type))for(int r=0;r<2;++r)for(float sign:{-1.f,1.f}){
                    Point pos=a.p;pos.y=top;if(r==0)pos.z+=sign*1.5f;else pos.x+=sign*1.5f;
                    candidate(pos,r,(r==rotation%2)?0.f:.09f);
                }
                else if(type==Foundation||type==Floor||type==Roof){
                    for(Point offset: {Point{3,0,0},Point{-3,0,0},Point{0,0,3},Point{0,0,-3}}){
                        Plan neighbor;neighbor.type=type;neighbor.p=a.p+offset;
                        if(deck(neighbor)&&a.type!=Roof&&distance(neighbor.p,player)<10.f)fit(neighbor,t);
                        candidate(neighbor.p,rotation);
                    }
                    if(type==Roof||type==Floor){Point pos=a.p;pos.y=top+wallHeight;candidate(pos,rotation,-.12f);}
                }else if(type==Stairs){Point pos=a.p;pos.y=top;candidate(pos,rotation);}
            }
            if(vertical(a.type)){
                bool x=a.rotation%2==0;
                Point tangent=x?Point{1,0,0}:Point{0,0,1},normal=x?Point{0,0,1}:Point{1,0,0};
                if(vertical(type)){
                    for(float sign:{-1.f,1.f}){
                        candidate(a.p+tangent*(sign*3),a.rotation%2);
                        for(float side:{-1.f,1.f})candidate(a.p+tangent*(sign*1.5f)+normal*(side*1.5f),1-a.rotation%2);
                    }
                }else if(type==Roof||type==Floor){
                    for(float side:{-1.f,1.f}){Point pos=a.p+normal*(side*1.5f);pos.y+=wallHeight;
                        float bias=0;for(auto& f:plans)if(!f.legacy&&(f.type==Foundation||f.type==Floor)&&std::abs(f.p.x-pos.x)<.03f&&std::abs(f.p.z-pos.z)<.03f&&std::abs(f.p.y+deckHeight+wallHeight-pos.y)<.03f){bias=-.28f;break;}
                        candidate(pos,rotation,bias);
                    }
                }
            }
        }
        return best;
    }
    int target(Point o,Point d,float limit)const{
        int best=-1;float nearestDistance=limit;
        for(size_t i=0;i<plans.size();++i){
            if(distance(o,plans[i].p)>limit+4)continue;
            for(auto b:shapes(plans[i],false)){
                float s=rayBox(o,d,b,nearestDistance,.035f);
                if(s>=0&&s<nearestDistance){nearestDistance=s;best=int(i);}
            }
        }return best;
    }
    bool save(std::ostream& o)const{o<<"EDW_BLUEPRINTS_4 "<<starter<<' '<<plans.size()<<'\n';for(auto& p:plans)o<<p.type<<' '<<p.rotation<<' '<<p.p.x<<' '<<p.p.y<<' '<<p.p.z<<' '<<p.paid[0]<<' '<<p.paid[1]<<' '<<p.paid[2]<<' '<<p.legacy<<'\n';return bool(o);}
    bool load(std::istream& in){Site s;std::string tag;size_t n;if(!(in>>tag>>s.starter>>n)||(tag!="EDW_BLUEPRINTS_1"&&tag!="EDW_BLUEPRINTS_2"&&tag!="EDW_BLUEPRINTS_3"&&tag!="EDW_BLUEPRINTS_4")||n>maxPlans)return false;for(size_t i=0;i<n;++i){Plan p;if(!(in>>p.type>>p.rotation>>p.p.x>>p.p.y>>p.p.z>>p.paid[0]>>p.paid[1]>>p.paid[2])||p.type<0||p.type>=PlanCount||p.rotation<0||p.rotation>3||!std::isfinite(p.p.x)||!std::isfinite(p.p.y)||!std::isfinite(p.p.z)||std::max(std::abs(p.p.x),std::abs(p.p.z))>=surfaceworld::Terrain::radius||p.p.y<surfaceworld::Terrain::bottom||p.p.y>340)return false;p.legacy=tag=="EDW_BLUEPRINTS_1";if(tag!="EDW_BLUEPRINTS_1"&&!(in>>p.legacy))return false;
        if((tag=="EDW_BLUEPRINTS_1"||tag=="EDW_BLUEPRINTS_2")&&p.type>=Trim)++p.type;
        if(p.type>=PlanCount||(p.legacy&&p.type>=Trim))return false;
        if(tag!="EDW_BLUEPRINTS_4"&&!p.legacy){
            if(p.type==Foundation)p.paid[0]=0;
            if(deck(p))p.paid[2]=0;
        }
        if(p.type>=Table&&(p.legacy||p.complete()))return false;auto req=p.required();for(int j=0;j<3;++j)if(p.paid[j]<0||p.paid[j]>req[j])return false;s.plans.push_back(p);}
        if(tag!="EDW_BLUEPRINTS_4"){
            // Follow only supported pieces in the original coordinates, once per save.
            std::vector<size_t> queue;std::vector<bool> moved(n);
            for(size_t i=0;i<n;++i)if(s.plans[i].type==Foundation)queue.push_back(i);
            for(size_t k=0;k<queue.size();++k){
                const auto& parent=s.plans[queue[k]];
                for(auto a:parent.boxes()){
                    if(parent.type==Foundation)a.h=.35f;
                    for(size_t i=0;i<n;++i){
                        auto& child=s.plans[i];
                        if(moved[i]||child.type==Foundation||std::abs(child.p.y-a.y-a.h)>.04f)continue;
                        for(auto b:child.boxes())if(std::abs(b.x-a.x)<(a.w+b.w)*.5f+.01f&&
                            std::abs(b.z-a.z)<(a.d+b.d)*.5f+.01f){
                            moved[i]=true;queue.push_back(i);break;
                        }
                    }
                }
            }
            for(size_t i=0;i<n;++i)if(moved[i])s.plans[i].p.y-=.35f-deckHeight;
        }
        *this=std::move(s);return true;}
};
}
