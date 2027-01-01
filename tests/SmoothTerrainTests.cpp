#include "World.h"
#include "Adventure.h"
#include "CommandTools.h"
#include <iostream>
#include <sstream>
using namespace edw;
int main(){
    World world(true,true);
    auto& t=*world.terrain;
    auto& f=t.surfaceField;
    if(!t.smooth||!t.chunks.empty()||!t.mobs.empty()||world.collides(0,5,0)||!world.collides(0,4.7f,0))return 1;
    if(f.floorBelow(0,20,0)!=5||!f.solid({0,4,0})||f.solid({0,6,0}))return 2;
    if(!f.carve({0,5,0},2)||f.solid({0,4,0})||!f.solid({0,2,0}))return 3;
    if(std::abs(f.floorBelow(0,10,0)-3)>.04f||f.capsule(0,3.1f,0,.3f,1.8f))return 4;
    if(!f.carve({8,1,0},1.5f)||!f.solid({8,4,0})||f.solid({8,1,0}))return 5;
    auto hit=f.ray({0,8,0},{0,-1,0},10);
    if(!hit.hit||std::abs(hit.p.y-3)>.04f)return 6;
    auto& mesh=f.mesh(0,0);if(mesh.empty()||f.changed.at({0,0}).dirty)return 7;
    for(auto& tri:mesh)for(size_t i=0;i<3;++i)if(std::abs(surfaceworld::length(tri.normals[i])-1)>.01f||std::abs(f.density(tri.p[i]))>.09f)return 8;
    auto count=mesh.size();if(f.mesh(0,0).size()!=count)return 9;
    t.set({0,5,0},voxel::Stone);if(!t.chunks.empty()||t.get({0,5,0})!=voxel::Air)return 10;
    if(adventure::available(t,voxel::Grass)||adventure::available(t,adventure::Campfire))return 11;
    std::stringstream ss;if(!t.save(ss))return 12;
    World next(true,true);if(!next.terrain->load(ss)||next.terrain->surfaceField.brushes.size()!=2||next.terrain->surfaceField.solid({0,4,0}))return 13;
    commands::smoothCommands=true;auto names=commands::commandNames();
    if(std::find(names.begin(),names.end(),"/terrain")==names.end()||std::find(names.begin(),names.end(),"/set")!=names.end())return 14;
    using Surface=surfaceworld::Terrain;
    {
        // Dig through a tile boundary while the player stands over the cut.
        World pit(true,true);
        auto& ground=pit.terrain->surfaceField;
        pit.player={4,5,4};
        if(!pit.collides(4,4.95f,4)||!ground.carve({4,5,4},2.f))return 31;
        if(pit.collides(4,4.95f,4)||pit.collides(4,3.15f,4))return 32;
        pit.step({},1.f/60);
        if(pit.grounded||pit.vy>=0)return 33;
        for(int i=0;i<120;++i)pit.step({},1.f/120);
        if(!pit.grounded||std::abs(pit.player.y-3.f)>.05f)return 34;
        if(!ground.carve({4,3,4},1.f)||pit.collides(4,2.9f,4))return 35;
        auto ray=World::footRay(*pit.terrain,4,4,2.10f);
        if(!ray.hit||std::abs(ray.y-2.f)>.01f)return 39;
        if(World::footRay(*pit.terrain,4,4,4.95f).hit)return 40;
        pit.terrain->dynamicBoxes={{-.12f,5,0,.24f,.225f,.5f,0},{.12f,5,0,.24f,.45f,.5f,0}};
        auto left=World::footRay(*pit.terrain,-.085f,0,5.35f);
        auto right=World::footRay(*pit.terrain,.085f,0,5.35f);
        if(!left.hit||!right.hit||std::abs(right.y-left.y-.225f)>.001f)return 41;
        // Avoid false collisions beyond the ends of a finite triangle.
        surfaceworld::Triangle face{{surfaceworld::Point{0,0,0},{0,0,1},{1,0,0}}};
        if(Surface::touches(face,{.9f,.1f,.9f},1,.31f)||
           !Surface::touches(face,{.25f,.3f,.25f},1,.31f))return 36;
    }
    {
        World edge(true,true);
        edge.terrain->dynamicBoxes={{0,6,0,2,1,2,0}};
        edge.player={.95f,7,0};
        for(int i=0;i<30;++i)edge.step({},1.f/120);
        if(!edge.grounded||!edge.centerRay().hit)return 42;
        edge.player.x=1.025f;
        edge.step({},1.f/120);
        if(edge.grounded||edge.centerRay().hit)return 43;
        for(int i=0;i<240;++i)edge.step({},1.f/120);
        if(!edge.grounded||edge.player.x<1.30f||std::abs(edge.player.y-5)>.04f)return 44;
    }
    {
        World hill(true,true);
        auto& ground=hill.terrain->surfaceField;
        ground.rules.type=worlds::Type::Story;
        hill.player={26,ground.height(26,1),1};
        Input walk{};walk.forward=1;
        for(int i=0;i<1080;++i){
            hill.step(walk,1.f/120);
            if(i>90&&(!hill.grounded||hill.airBlend>.02f||hill.landingBlend>.001f))return 37;
        }
        if(hill.player.z<29)return 38;
    }
    Surface a,b;
    a.rules={worlds::Type::Procedural,12345};b.rules=a.rules;
    if(a.height(100,45)!=b.height(100,45)||a.height(0,0)!=5)return 21;
    b.rules.seed=908172;
    if(a.height(100,45)==b.height(100,45))return 22;
    a.rules.type=worlds::Type::Flat;
    if(!a.inside(2000,2000)||a.inside(2053,0)||a.height(2000,2000)!=5)return 23;
    if(!a.carve({2000,5,2000},1))return 24;
    std::stringstream plane;a.save(plane);b.rules=a.rules;
    if(!b.load(plane)||b.solid({2000,4.9f,2000}))return 25;
    b.rules.type=worlds::Type::Debug;if(b.carve({0,5,0},1))return 26;
    b.rules.type=worlds::Type::Story;if(b.height(-25,18)<11)return 27;
    Surface leveled;
    if(!leveled.carve({4,5.5f,4},Surface::levelBrush+2.f))return 28;
    if(std::abs(leveled.floorBelow(4,8,4)-5.5f)>.015f||leveled.solid({7,5.25f,4}))return 29;
    std::stringstream journal;Surface replay;
    if(!leveled.save(journal)||!replay.load(journal)||!replay.solid({4,5.25f,4}))return 30;
    static_assert(Surface::radius==2052.f);
    if(!Surface::inBounds({2000,0,0})||Surface::inBounds({1600,0,1600}))return 15;
    float hill=f.height(560,0);
    if(hill>=0||world.blocked(55,0)||!f.solid({560,hill-.1f,0}))return 16;
    if(!f.carve({560,hill,0},-1.25f)||!f.solid({560,hill+.95f,0}))return 17;
    if(std::abs(f.floorBelow(560,hill+3,0)-hill-1.25f)>.04f||f.mesh(140,0).empty())return 18;
    std::stringstream edits;Surface restored;
    if(!f.save(edits)||!restored.load(edits)||!restored.solid({560,hill+.95f,0}))return 19;
    if(!restored.carve({560,hill+1,0},1.25f)||restored.solid({560,hill+.95f,0}))return 20;
    std::cout<<"Planet bounds, excavation, fill, mesh, collision and save replay passed\n";
}
