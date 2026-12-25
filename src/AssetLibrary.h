#pragma once
#include "Identity.h"
#include "ItemArchitecture.h"
#include <cctype>
#include <system_error>
#include <sstream>
namespace edw::library {
namespace fs=std::filesystem;
enum Category : size_t { All, Bodies, Hair, Face, Clothes, Accessories, Equipment, Animations, Sounds, Textures, Materials, Particles, WorldAssets, Models, Other, Items, Review, Count };
inline constexpr const char* labels[]={"TODO","CUERPOS","CABELLO","ROSTRO","VESTIMENTA","ACCESORIOS","EQUIPO","ANIMACIONES","SONIDOS","TEXTURAS","MATERIALES","PARTICULAS","MUNDO","MODELOS","OTROS","ITEMS","REVISION"};
inline constexpr const char* folders[]={"","cuerpos","cabello","rostro","vestimenta","accesorios","equipo","animaciones","sonidos","texturas","materiales","particulas","mundo","modelos","otros","items","revision"};
inline std::string lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
inline std::string nameOf(const fs::path& p){auto s=p.u8string();return {s.begin(),s.end()};}
inline Category classify(const fs::path& relative){
    auto first=relative.begin();if(first!=relative.end()&&std::next(first)!=relative.end()){
        auto folder=lower(nameOf(*first));for(size_t i=1;i<Count;++i)if(folder==folders[i])return Category(i);
    }
    auto e=lower(nameOf(relative.extension()));
    if(e==".png"||e==".jpg"||e==".jpeg"||e==".webp"||e==".dds"||e==".tga"||e==".bmp")return Textures;
    if(e==".wav"||e==".mp3"||e==".ogg"||e==".flac")return Sounds;
    if(e==".obj"||e==".fbx"||e==".gltf"||e==".glb"||e==".bin"||e==".dae"||e==".eal")return Models;
    if(e==".eas"||e==".anim"||e==".bvh")return Animations;
    if(e==".mtl"||e==".mat")return Materials;
    return Other;
}
enum class Preview { None, Body, Hair, Cloth, Face, Part, Motion, Voice, Item };
struct Entry {
    Category category;
    std::string name,group,origin;
    fs::path path;
    uintmax_t bytes=0;
    bool file=false;
    Preview preview=Preview::None;size_t slot=0,index=0;bool pending=false;
};
class Catalog {
public:
    fs::path root,game;
    std::vector<Entry> entries;
    std::string status;
    size_t fxReady=0,fxPending=0;
    void refresh(const fs::path& base,const identity::Catalog& c){
        game=base;root=game/"assets"/"library";entries.clear();status.clear();fxReady=fxPending=0;
        std::error_code ec;fs::create_directories(root,ec);if(ec)status="NO SE PUDO CREAR LA BIBLIOTECA";
        for(size_t i=1;i<Count;++i){ec.clear();fs::create_directories(root/folders[i],ec);if(ec)status="ALGUNAS CARPETAS NO DISPONIBLES";}
        auto add=[&](Category cat,std::string n,std::string g,std::string origin,fs::path p,bool file=false,Preview preview=Preview::None,size_t slot=0,size_t index=0,bool pending=false){
            uintmax_t size=0;if(file&&!pending){std::error_code err;size=fs::file_size(p,err);if(err)return;}
            entries.push_back({cat,std::move(n),std::move(g),std::move(origin),std::move(p),size,file,preview,slot,index,pending});
        };
        auto low=game/"assets"/"lowpoly",bank=game/"assets"/"identity";
        for(size_t i=0;i<lowpoly::bodyCount;++i)add(Bodies,lowpoly::bodyLabels[i],"BASE BLANK","ARCHIVO",low/(std::string(lowpoly::bodyFiles[i])+".bin"),true,Preview::Body,0,i);
        for(int i=1;i<=8;++i)add(Hair,"PEINADO "+std::to_string(i),"BASE BLANK","ARCHIVO",low/("hair"+std::to_string(i)+".bin"),true,Preview::Hair,0,size_t(i));
        for(auto sex:{"male","female"})for(int i=1;i<=3;++i){
            auto n=std::string("cloth_")+sex+std::to_string(i);add(Clothes,n,"CONJUNTO BASE","ARCHIVO",low/(n+".bin"),true,Preview::Cloth,std::string(sex)=="female"?1u:0u,size_t(i));
        }
        for(size_t i=0;i<c.faces.size();++i)for(const auto& f:c.faces[i])add(Face,f.name,identity::faceLabels[i],"BANCO",bank/"faces.edb",false,Preview::Face,i,size_t(&f-c.faces[i].data()));
        for(size_t i=0;i<c.parts.size();++i)for(const auto& p:c.parts[i]){
            Category cat=i<4?Clothes:i==4?Hair:i<11?Accessories:Equipment;
            // Original procedural items occupy a suffix of each slot, with no external mesh file.
            bool generated=(i<4&&p.fittedSlot>=0);
            // Caller supplies the original bank counts captured before procedural augmentation below.
            const auto index=size_t(&p-c.parts[i].data());
            generated=generated||index>=bankCounts[i];
            add(cat,p.name,identity::partLabels[i],generated?"GENERADO C++":"BANCO",generated?fs::path{}:bank/"parts.edb",false,Preview::Part,i,index);
        }
        for(const auto& m:c.motions)add(Animations,m.name,"CLIP DE ANIMACION","BANCO",bank/"motions.edb",false,Preview::Motion,0,size_t(&m-c.motions.data()));
        for(size_t i=0;i<c.voices.size();++i)for(size_t j=0;j<3;++j){const char* types[]={"MAGIA","ATAQUE","VISTA PREVIA"};add(Sounds,c.voices[i].name+" / "+types[j],"VOZ","BANCO",bank/"voices.edb",false,Preview::Voice,j,i);}
        for(int i=0;i<items::Count;++i)add(Items,items::catalog[i].name,items::rarityName(items::catalog[i].rarity),"RPG",game/"assets"/"rpg"/"items.jpg",false,Preview::Item,0,size_t(items::Base+i));
        for(const auto* n:{"character.jpg","backpack.jpg","physical.jpg","chi.jpg","resources.jpg","elemental.jpg","advanced.jpg","items.jpg","status-icons.png"})add(Textures,n,"HUD RPG","ARCHIVO",game/"assets"/"rpg"/n,true);
        for(const auto* f:{"faces.edb","parts.edb","motions.edb","voices.edb","credits.json"})add(Other,f,"BANCO DEL JUEGO","ARCHIVO",bank/f,true);
        add(WorldAssets,"WORLD.EDW","MUNDO GUARDADO","ARCHIVO",game/"world.edw",true);
        add(Other,"CHARACTER.EDW","PERSONAJE GUARDADO","ARCHIVO",game/"character.edw",true);
        ec.clear();fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
        while(!ec&&it!=end){
            std::error_code err;auto st=it->symlink_status(err);
            if(!err&&fs::is_symlink(st)){it.disable_recursion_pending();}
            else if(!err&&fs::is_regular_file(st)){
                auto rel=it->path().lexically_relative(root);
                bool fx=nameOf(rel).find("/FX-2026/")!=std::string::npos||nameOf(rel).find("\\FX-2026\\")!=std::string::npos;
                add(classify(rel),nameOf(rel.filename()),nameOf(rel.parent_path()),fx?"PAQUETE FX":"PERSONAL",it->path(),true);
            }
            it.increment(ec);
        }
        if(ec)status="ESCANEO PARCIAL";
        for(int i=0;i<7;++i){
            std::ifstream manifest(game/("fx-manifest-0"+std::to_string(i)+".tsv"));std::string row;std::getline(manifest,row);
            while(std::getline(manifest,row)){
                if(!row.empty()&&row.back()=='\r')row.pop_back();
                std::array<std::string,6> fields;std::istringstream ss(row);bool valid=true;for(auto& f:fields)if(!std::getline(ss,f,'\t')){valid=false;break;}
                if(!valid)continue;auto rel=fs::path(std::u8string(fields[1].begin(),fields[1].end())); if(rel.is_absolute())continue;
                bool safe=true;for(auto& p:rel)if(p=="..")safe=false;if(!safe)continue;
                bool review=fields[1].rfind("assets/fx-review/",0)==0;
                if(!review&&fields[1].rfind("assets/library/",0)!=0)continue;
                auto dest=game/rel;std::error_code err;bool exists=fs::is_regular_file(dest,err);
                auto cat=review?Review:classify(dest.lexically_relative(root));
                if(exists){++fxReady;if(review)add(Review,nameOf(dest.filename()),fields[5],"REVISION FX",dest,true);}
                else{++fxPending;add(cat,nameOf(dest.filename()),fields[5],"PENDIENTE FX",dest,false,Preview::None,0,0,true);}
            }
        }
        std::stable_sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){
            if(a.category!=b.category)return a.category<b.category;
            if(a.group!=b.group)return a.group<b.group;return lower(a.name)<lower(b.name);
        });
    }
    std::array<size_t,identity::partSlots> bankCounts{};
    void rememberBank(const identity::Catalog& c){for(size_t i=0;i<c.parts.size();++i)bankCounts[i]=c.parts[i].size();}
    std::vector<size_t> filter(Category category,const std::string& query)const{
        std::vector<size_t> indices;auto q=lower(query);
        for(size_t i=0;i<entries.size();++i){const auto& e=entries[i];if(category!=All&&e.category!=category)continue;
            if(q.empty()||lower(e.name+" "+e.group+" "+e.origin+" "+labels[e.category]).find(q)!=std::string::npos)indices.push_back(i);
        }return indices;
    }
    fs::path folder(Category c)const{return c==All?root:root/folders[c];}
};
struct View {
    static constexpr size_t pageSize=10;
    Category category=All;std::string query;size_t page=0,selected=size_t(-1);std::vector<size_t> filtered;
    void update(const Catalog& c){filtered=c.filter(category,query);page=0;selected=filtered.empty()?size_t(-1):filtered.front();}
    size_t pages()const{return std::max(size_t(1),(filtered.size()+pageSize-1)/pageSize);}
    void move(int n){size_t old=page;if(n<0){if(page)--page;}else if(page+1<pages())++page;if(page!=old&&!filtered.empty())selected=filtered[page*pageSize];}
    void select(size_t i){if(i<filtered.size())selected=filtered[i];}
};
}
