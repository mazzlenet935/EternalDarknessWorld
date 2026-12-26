#include "AssetLibrary.h"
#include "OriginalParts.h"
#include <chrono>
#include <iostream>
using namespace edw;
int main(int argc,char** argv){
    if(argc!=2&&argc!=3)return 1;
    namespace fs=std::filesystem;
    const fs::path base=argv[1];
    identity::Catalog identity(base/"assets"/"identity");
    library::Catalog c;c.rememberBank(identity);original::append(identity);
    c.refresh(base,identity);
    if(argc==3){
        auto count=[&](library::Category cat){return std::count_if(c.entries.begin(),c.entries.end(),[&](const auto& e){return e.category==cat&&e.origin=="FX V2";});};
        std::cout<<"Installed FX V2: "<<c.fxReady<<" / "<<c.package.size()<<" files, "<<count(library::Particles)<<" particles, "<<count(library::Sounds)<<" sounds, "<<count(library::Textures)<<" textures\n";
        return c.fxReady==979&&c.package.size()==979&&count(library::Particles)==331&&count(library::Sounds)==592&&count(library::Textures)==56?0:21;
    }
    if(c.filter(library::Bodies,"").size()!=10||c.filter(library::Sounds,"").size()!=27)return 2;
    size_t original=0;for(const auto& e:c.entries)if(e.origin=="GENERADO C++")++original;
    if(original!=44)return 3;
    if(c.filter(library::All,"mochila").empty()||c.filter(library::Bodies,"MASCULINO").size()!=4)return 4;
    auto tmp=fs::temp_directory_path()/("edw-library-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup{fs::path path;~Cleanup(){std::error_code ec;fs::remove_all(path,ec);}} cleanup{tmp};
    c.refresh(tmp,identity);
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
    c.refresh(tmp,identity);if(c.fxReady||!c.filter(library::Particles,"p.png").empty()||c.filter(library::Items,"").size()!=50)return 11;
    auto p=c.folder(library::Particles)/"p.png";
    std::ofstream(p)<<"png";std::ofstream(tmp/"fx-v2.index")<<"particulas/p.png\n";
    c.refresh(tmp,identity);if(c.fxReady!=1||c.filter(library::Particles,"FX V2").size()!=1)return 12;
    auto e=c.entries[c.filter(library::Particles,"FX V2")[0]];fs::path dest;
    std::ofstream(p.parent_path()/"taken.png")<<"other";
    for(auto bad:{"","../evil","aux","a:b","taken","x."})if(c.renameFile(e,bad,dest))return 13;
    if(!c.renameFile(e,"Fuego Azul",dest)||fs::exists(p)||dest.filename()!="Fuego Azul.png")return 14;
    c.refresh(tmp,identity);if(c.fxReady!=1||c.filter(library::Particles,"Fuego Azul").size()!=1)return 15;
    fs::remove(dest);c.refresh(tmp,identity);if(c.fxReady||!c.filter(library::Particles,"Fuego Azul").empty())return 16;
    std::cout<<"Asset library categorization, 44 procedural entries, 27 sound entries, filesystem catalog, search and pagination passed\n";
}
