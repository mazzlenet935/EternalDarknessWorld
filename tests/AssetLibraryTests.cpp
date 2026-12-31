#include "SolarClock.h"
#include "AssetLibrary.h"
#include "OriginalParts.h"
#include "MPMParts.h"
#include "YsmTails.h"
#include "SecondaryMotion.h"
#include "CreatorUI.h"
#include <chrono>
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
    if(argc!=2&&argc!=3)return 1;
    {
        World previewWorld(true,true);
        auto& terrain=*previewWorld.terrain;
        building::Site site;
        building::Plan floor;
        floor.type=building::Floor;
        floor.p={10,5,10};
        building::Site::fit(floor,terrain);
        surfaceworld::Point visitor{10,5,6};
        if(!site.valid(floor,terrain,visitor,1.8f))return 181;
        site.plans.push_back(floor);
        building::Plan panel;panel.type=building::Wall;
        panel.p={10,floor.p.y+.16f,11.5f};
        if(!site.valid(panel,terrain,visitor,1.8f))return 182;
        site.plans.push_back(panel);
        building::Plan trim;trim.type=building::Trim;trim.p=panel.transform({1.54f,0,0});
        if(!site.trimSupported(trim,false)||site.trimSupported(trim,true))return 189;
        if(!site.valid(trim,terrain,visitor,1.8f))return 190;
        site.plans.push_back(trim);
        if(!site.hasTrim(panel)||site.valid(trim,terrain,visitor,1.8f))return 191;
        site.plans.pop_back();
        {
            building::Site corners;
            auto wall=panel;wall.paid=wall.required();
            auto side=wall;side.rotation=1;side.p=wall.transform({1.5f,0,-1.5f});
            corners.plans={wall,side};
            if(!corners.valid(trim,terrain,visitor,1.8f))return 196;
            auto before=corners.shapes(wall,true);
            if(before.size()!=7)return 197;
            trim.paid=trim.required();corners.plans.push_back(trim);
            auto after=corners.shapes(wall,true);
            if(after.size()!=13||std::abs(after.back().w-.13f)>.001f)return 198;
            if(std::abs(corners.resolvedTrim(trim).p.x-wall.p.x-1.67f)>.001f)return 199;
            corners.plans={floor,wall,trim};
            if(!corners.valid(side,terrain,visitor,1.8f))return 200;
            auto upper=wall;upper.p.y+=building::wallHeight+.16f;
            if(!corners.hasRim(upper))return 201;
            voxel::DynamicBox block{0,0,0,1,1,1,0};
            if(voxel::intersects(block,.75f,0,.75f,.31f,1.69f)||
               !voxel::intersects(block,.7f,0,.7f,.31f,1.69f)||
               voxel::intersects(block,.74f,.95f,0,.31f,1.69f))return 202;
        }
        building::Site oldSite;
        std::stringstream legacyPlans("EDW_BLUEPRINTS_2 1 1 8 0 1 5 2 0 0 0 0");
        if(!oldSite.load(legacyPlans)||oldSite.plans.at(0).type!=building::Table)return 192;
        if(sunclock::parse("/time set day")!=24||sunclock::parse("/time set NIGHT")!=12)return 193;
        for(int i=1;i<=24;++i)if(sunclock::parse("/time set "+std::to_string(i))!=i)return 194;
        if(sunclock::parse("/time set 25")||sunclock::parse("/time set 0")||sunclock::parse("/time set 9 extra"))return 195;
        building::Plan roof;roof.type=building::Roof;
        roof.p={10,panel.p.y+building::wallHeight,10};
        if(!site.valid(roof,terrain,visitor,1.8f))return 183;
        site.sync(terrain);if(!terrain.dynamicBoxes.empty())return 184;
        items::Inventory empty;
        if(!floor.fundAll(empty,true)||!floor.complete()||!empty.stock.empty())return 185;
        for(int i=0;i<3;++i){
            if(!items::valid(items::Table+i)||!items::fixture(items::Table+i))return 186;
            building::Plan station;station.type=building::Table+i;
            if(station.complete()||station.boxes().size()!=1||station.fund(empty,false))return 187;
            site.plans.push_back(station);
        }
        std::stringstream buffer;building::Site restored;
        if(!site.save(buffer)||!restored.load(buffer)||restored.plans.size()!=5)return 188;
    }
    namespace fs=std::filesystem;
    const fs::path base=argv[1];
    identity::Catalog identity(base/"assets"/"identity");
    library::Catalog c;c.rememberBank(identity);original::append(identity);
    mpm::append(identity,base/"assets"/"identity"/"mpm.edb");
    const size_t oldTails=identity.parts[6].size();
    tails::append(identity,base/"assets"/"identity");
    std::array<size_t,identity::partSlots> beforeExpansion{};
    for(size_t i=0;i<beforeExpansion.size();++i)beforeExpansion[i]=identity.parts[i].size();
    original::appendExpansion(identity);
    original::appendHeraldry(identity);
    original::appendTailoring(identity);
    c.refresh(base,identity);
    std::set<std::string> uniqueResourceIds;
    for(auto& e:c.entries)if(!e.resourceId.starts_with("edw:")||!uniqueResourceIds.insert(e.resourceId).second)return 98;
    if(c.entries.empty()||c.filter(library::All,c.entries.front().resourceId).empty())return 99;
    const size_t added=identity.parts[6].size()-oldTails;
    if((added!=18&&added!=20)||c.filter(library::Accessories,"YSM").size()!=added)return 81;
    for(size_t i=oldTails;i<oldTails+added;++i){
        const auto& tail=identity.parts[6][i];
        if(tail.triangles.empty()||tail.ysmTail!=(i<oldTails+18?1:2))return 82;
        for(const auto& tri:tail.triangles)if(tri.bone!=33)return 83;
    }
    creator::Layer dyed{false,6,oldTails+1};
    dyed.customRGB=0x345678;
    auto other=dyed;
    creator::replacePiece(other,oldTails+2);
    if(other.customRGB!=-1||other.tint||other.skin||dyed.customRGB!=0x345678)return 84;
    // Exercise every loaded mesh, including the user-installed optional bank.
    secondary::Appendages motion;
    for(int i=0;i<31;++i)motion.update(1.f/60.f,110.f,5.f,1.f,4.f,true,false);
    size_t animated=0;
    for(size_t slot:{6u,7u})for(const auto& part:identity.parts[slot]){
        float peak=0;
        for(const auto& tri:part.triangles)for(Vec point:tri.points){
            Vec q=motion.deform(point,tri.bone,slot,part.mpm,part.ysmTail!=0,part.alignedWing);
            if(!std::isfinite(q.x+q.y+q.z))return 85;
            auto d=blank::sub(q,point);
            peak=std::max(peak,lowpoly::dot(d,d));
        }
        if(peak<.000001f||peak>2.f){std::cerr<<"Invalid appendage motion: "<<part.name<<'\n';return 86;}
        ++animated;
    }
    size_t repaired=0;
    for(const auto& part:identity.parts[7])if(part.alignedWing){
        ++repaired;
        if(part.triangles.size()%2)return 87;
        size_t half=part.triangles.size()/2;
        for(size_t i=0;i<half;++i){
            auto t=part.triangles[i];identity::reflect(t);
            const auto& other=part.triangles[half+i];
            for(size_t j=0;j<3;++j){
                if(lowpoly::dot(blank::sub(t.points[j],other.points[j]),blank::sub(t.points[j],other.points[j]))>1.e-12f)return 88;
            }
        }
    }
    if(repaired!=4)return 89;
    std::cout<<"Four imported wing pairs aligned and reflected\n";
    std::cout<<"Animated appendages: "<<animated<<" ("<<identity.parts[6].size()<<" tails, "<<identity.parts[7].size()<<" wings)\n";
    if(argc==3){
        auto count=[&](library::Category cat){return std::count_if(c.entries.begin(),c.entries.end(),[&](const auto& e){return e.category==cat&&e.origin=="FX V2";});};
        std::cout<<"Installed FX V2: "<<c.fxReady<<" / "<<c.package.size()<<" files, "<<count(library::Particles)<<" particles, "<<count(library::Sounds)<<" sounds, "<<count(library::Textures)<<" textures\n";
        if(std::string(argv[2])=="--local")return c.fxReady==c.package.size()?0:22;
        return c.fxReady==979&&c.package.size()==979&&count(library::Particles)==331&&count(library::Sounds)==592&&count(library::Textures)==56?0:21;
    }
    if(identity.parts[4].size()!=26||c.filter(library::Hair,"YSM").size()!=24)return 49;
    for(const auto& hair:identity.parts[4]){
        if(hair.triangles.empty())return 50;
        for(auto& tri:hair.triangles){
            if(tri.bone!=10||tri.color.x!=tri.color.y||tri.color.x!=tri.color.z)return 51;
            for(auto& p:tri.points)if(!std::isfinite(p.x+p.y+p.z))return 52;
        }
    }
    size_t records=0,alternatives=0,hats=0,packs=0;
    creator::Snapshot mixed,restored;
    for(size_t s=0;s<identity.parts.size();++s){
        auto& list=identity.parts[s];
        for(size_t i=0;i<list.size();++i){
            auto& part=list[i];if(!part.mpm)continue;
            ++records;alternatives+=part.replacesLegs;hats+=s==8;packs+=s==11;
            if(part.triangles.empty()||(part.replacesLegs&&s!=1))return 53;
            for(auto& t:part.triangles){
                if(t.bone<0||t.bone>=blank::boneCount)return 54;
                for(auto q:t.points)if(!std::isfinite(q.x+q.y+q.z)||lowpoly::dot(q,q)>16)return 55;
            }
            mixed.extra.layers.push_back({false,s,i+1});
        }
    }
    if(records!=91||alternatives!=6||hats!=19||packs!=5)return 56;
    if(std::count_if(c.entries.begin(),c.entries.end(),[](const auto& e){return e.origin=="MPM"&&e.preview==library::Preview::Part;})!=91)return 57;
    std::stringstream parts;
    if(!creator::writeModel(parts,mixed)||!creator::readModel(parts,restored,identity)||!creator::same(mixed,restored))return 58;
    std::set<size_t> styles;
    for(auto& e:c.entries)if(e.preview==library::Preview::Hair)styles.insert(e.index);
    if(styles.size()!=lowpoly::hairCount||*styles.begin()!=1||*styles.rbegin()!=lowpoly::hairCount)return 48;
    creator::Snapshot model,loaded;
    model.extra.race="Orco verde";model.extra.skin=1;
    model.extra.layers={{true,0,1,0,.025f,.03f,0,.8f,15},{true,0,1,0,-.025f,.03f,0,.8f,-15},{true,3,1,0,0,.04f},{false,7,1,0}};
    model.look.hair=lowpoly::hairCount;
    model.identity.part[4]=24;
    model.extra.hairTone=11;model.extra.legs=1;model.extra.eyeTint=true;
    model.extra.hairRGB=0x123456;model.extra.eyeRGB=0xabcdef;model.extra.clothRGB=0x000000;model.extra.layers[0].customRGB=0xffffff;
    model.extra.rgb=0xf3d7bb;model.extra.body[3].values[6]=1.3f;
    model.extra.layers[0].anchor=2;model.extra.layers[0].rx=45;model.extra.layers[0].skin=true;
    auto piece=model.extra.layers[0];creator::replacePiece(piece,2);
    if(piece.choice!=2||piece.rx!=45||piece.anchor!=2||!piece.skin||creator::instances(model.extra,true,0).size()!=2)return 36;
    std::stringstream legacy;
    legacy<<"EDW_MODEL_1 \"Orco verde\" 1 0\n";appearance::write(legacy,model.look);identity::write(legacy,model.identity);
    if(!creator::readModel(legacy,loaded,identity)||loaded.extra.rgb!=-1)return 37;
    auto rig=appearance::transforms(blank::Pose{},model.look);
    auto before=rig;
    creator::applyRig(rig,model.extra,model.look);
    if(rig[21].x.x==before[21].x.x||rig[15].x.x!=before[15].x.x)return 38;
    std::stringstream file;
    if(!creator::writeModel(file,model)||!creator::readModel(file,loaded,identity)||!creator::same(model,loaded)){std::cerr<<"EDW_MODEL_3 RGB roundtrip failed\n";return 31;}
    creator::History edits;edits.record(loaded);loaded.extra.layers.pop_back();
    if(!edits.undo(loaded)||loaded.extra.layers.size()!=4||!edits.redo(loaded)||loaded.extra.layers.size()!=3)return 32;
    std::stringstream badModel;model.extra.layers[0].choice=999999;
    if(!creator::writeModel(badModel,model)||creator::readModel(badModel,loaded,identity))return 33;
    if(c.filter(library::Bodies,"").size()!=lowpoly::familyCount||c.filter(library::Sounds,"").size()!=27)return 2;
    size_t original=0;for(const auto& e:c.entries)if(e.origin=="GENERADO C++")++original;
    if(original!=120){std::cerr<<"Expected 120 generated entries, got "<<original<<"\n";return 3;}
    std::array<bool,craft::count> samples{};
    for(auto& e:c.entries)if(e.category==library::Materials&&e.preview==library::Preview::Material&&craft::valid(int(e.index)))samples[e.index-craft::first]=true;
    for(bool present:samples)if(!present)return 95;
    if(c.filter(library::Armor,"SACRED FLOWERS").size()!=9)return 94;
    if(c.filter(library::Armor,"VESPERO - ").size()!=12)return 93;
    if(c.filter(library::All,"SOMBRA CARMESI").size()!=7||c.filter(library::Armor,"SOMBRA CARMESI").size()!=7||!c.filter(library::Clothes,"SOMBRA CARMESI").empty()){std::cerr<<"Crimson Shadow catalog incomplete\n";return 90;}
    if(c.filter(library::Armor,"CORAZON UMBRIO").size()!=13||c.filter(library::Armor,"VIGILIA OBSIDIANA").size()!=11||c.filter(library::Clothes,"VIAJERO NOCTURNO").size()!=3||c.filter(library::Clothes,"PEREGRINO DEL ALBA").size()!=3)return 91;
    for(size_t i=0;i<beforeExpansion.size();++i)for(size_t j=0;j<beforeExpansion[i];++j)if(original::obsidian(identity.parts[i][j]))return 92;
    if(c.filter(library::All,"mochila").empty()||c.filter(library::Bodies,"MASCULINO").size()!=1)return 4;
    auto tmp=fs::temp_directory_path()/("edw-library-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup{fs::path path;~Cleanup(){std::error_code ec;fs::remove_all(path,ec);}} cleanup{tmp};
    fs::create_directories(tmp/"assets"/"lowpoly");
    auto bodyFile=tmp/"assets"/"lowpoly"/(std::string(lowpoly::bodyFiles[0])+".bin");
    std::ofstream(bodyFile)<<"body";
    c.refresh(tmp,identity);
    auto templatePath=c.folder(library::Models)/"template.edmodel";
    {std::ofstream out(templatePath);if(!creator::writeModel(out,loaded))return 34;}
    c.refresh(tmp,identity);if(c.filter(library::Models,"orco verde").size()!=1){std::cerr<<"EDW_MODEL_3 race indexing failed\n";return 35;}
    fs::remove(templatePath);
    auto body=c.entries[c.filter(library::Bodies,"").at(0)];fs::path bodyPath;
    if(!c.renameFile(body,"Nuevo Base",bodyPath)||bodyPath!=bodyFile||!fs::exists(bodyFile))return 29;
    c.refresh(tmp,identity);
    if(c.filter(library::Bodies,"Nuevo Base").size()!=1)return 30;
    for(size_t i=1;i<library::Count;++i)if(!fs::is_directory(c.folder(library::Category(i))))return 5;
    std::ofstream(c.root/"muestra.PNG")<<"png";
    std::ofstream(c.folder(library::Models)/"piedra.glb")<<"model";
    fs::create_directories(c.folder(library::Clothes)/"sub");
    std::ofstream(c.folder(library::Clothes)/"sub"/"traje.fbx")<<"clothes";
    c.refresh(tmp,identity);
    if(c.filter(library::Textures,"MUESTRA").size()!=1||c.filter(library::Models,"piedra").size()!=1||c.filter(library::Clothes,"traje.fbx").size()!=1)return 6;
    library::View v;v.update(c);if(v.pages()<2||v.selected!=v.filtered.front())return 7;
    for(int i=0;i<1000;++i)v.move(1);if(v.page+1!=v.pages())return 8;
    v.category=library::Models;v.query="piedra";v.update(c);if(v.filtered.size()!=1||v.page||c.entries[v.selected].origin!="PERSONAL")return 9;
    v.query="zzzz-no-match";v.update(c);if(!v.filtered.empty()||v.selected!=size_t(-1)||v.pages()!=1)return 10;
    {std::ofstream f(tmp/"fx-manifest-00.tsv");f<<"source\tdestination\tbytes\tquality\tdimensions\tfamily\n"
     <<"p.png\tassets/library/particulas/FX-2026/p.png\t3\tready\t1x1\tfuego\n"
     <<"s.ogg\tassets/library/sonidos/FX-2026/s.ogg\t3\tready\t\tmagia\n"
     <<"r.png\tassets/fx-review/FX-2026/r.png\t3\treview_crop\t1x1\tmagia\n";}
    c.refresh(tmp,identity);if(c.fxReady||!c.filter(library::Particles,"p.png").empty()||c.filter(library::Items,"").size()!=items::CatalogCount+adventure::ItemCount-adventure::Pick||c.filter(library::Items,"HABILIDADES").size()!=1||c.filter(library::WorldAssets,"ESTRUCTURAS").size()!=3)return 11;
    auto p=c.folder(library::Particles)/"p.png";
    std::ofstream(p)<<"png";std::ofstream(tmp/"fx-v2.index")<<"particulas/p.png\n";
    c.refresh(tmp,identity);if(c.fxReady!=1||c.filter(library::Particles,"FX V2").size()!=1)return 12;
    auto e=c.entries[c.filter(library::Particles,"FX V2")[0]];fs::path dest;
    std::ofstream(p.parent_path()/"taken.png")<<"other";
    for(auto bad:{"","../evil","aux","a:b","taken","x."})if(c.renameFile(e,bad,dest))return 13;
    if(!c.renameFile(e,"Fuego Azul",dest)||fs::exists(p)||dest.filename()!="Fuego Azul.png")return 14;
    c.refresh(tmp,identity);if(c.fxReady!=1||c.filter(library::Particles,"Fuego Azul").size()!=1)return 15;
    auto dir=c.folder(library::Particles)/"sub";
    fs::create_directories(dir);
    fs::path copy;
    if(!c.paste(dest,dir,copy)||!fs::exists(copy)||!c.paste(dest,dir,copy)||copy.filename()!="Fuego Azul - copia 1.png")return 17;
    if(c.paste(dir,dir,copy)||!c.moveResource(dir,dir.parent_path()/"next"))return 18;
    if(!c.discard(dir.parent_path()/"next")||!fs::is_directory(c.trash()))return 19;
    auto item=c.entries[c.filter(library::Items,"").front()];
    fs::path unchanged;
    if(!c.renameFile(item,"My Item",unchanged)||unchanged!=item.path)return 20;
    c.refresh(tmp,identity);
    if(c.filter(library::Items,"My Item").size()!=1||!c.customizeCopy(item.id,c.folder(library::Models),copy))return 23;
    if(!c.customize(item.id,"",true))return 24;
    c.refresh(tmp,identity);
    if(!c.filter(library::Items,"My Item").empty()||c.filter(library::Models,"My Item").size()!=1)return 25;
    if(!c.customize("","",false,true))return 26;
    c.refresh(tmp,identity);if(c.filter(library::Items,"My Item").size()!=1)return 27;
    if(!c.discard(dest)||!c.package.empty())return 28;
    c.refresh(tmp,identity);if(c.fxReady||!c.filter(library::Particles,"Fuego Azul").empty())return 16;
    std::cout<<"Asset library categorization, 85 procedural entries, 27 sound entries, filesystem catalog, search and pagination passed\n";
}
