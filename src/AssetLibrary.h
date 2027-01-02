#pragma once
#include "BuildingMaterials.h"
#include "ParticleEmitter.h"
#include "Identity.h"
#include "HairCatalog.h"
#include "GarmentMaterials.h"
#include "Adventure.h"
#include "Blueprints.h"
#include <cctype>
#include <system_error>
#include <set>
#include <map>
#include <iomanip>
#include <chrono>
#include <sstream>
#include <fstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace edw::library {
namespace fs=std::filesystem;
enum Category : size_t { All, Bodies, Hair, Face, Clothes, Accessories, Equipment, Animations, Sounds, Textures, Materials, Particles, WorldAssets, Models, Other, Items, Review, Armor, Fabrics, Count };
inline constexpr const char* labels[]={"TODO","CUERPOS","CABELLO","ROSTRO","VESTIMENTA","ACCESORIOS","EQUIPO","ANIMACIONES","SONIDOS","TEXTURAS","MATERIALES","PARTICULAS","MUNDO","MODELOS","OTROS","ITEMS","REVISION","ARMADURA","TELAS Y MATERIALES"};
inline constexpr const char* folders[]={"","cuerpos","cabello","rostro","vestimenta","accesorios","equipo","animaciones","sonidos","texturas","materiales","particulas","mundo","modelos","otros","items","revision","armadura","telas y materiales"};
inline std::string lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
inline std::string nameOf(const fs::path& p){auto s=p.u8string();return {s.begin(),s.end()};}
inline Category classify(const fs::path& relative){
    auto first=relative.begin();if(first!=relative.end()&&std::next(first)!=relative.end()){
        auto folder=lower(nameOf(*first));for(size_t i=1;i<Count;++i)if(folder==folders[i])return Category(i);
    }
    auto e=lower(nameOf(relative.extension()));
    if(e==".png"||e==".jpg"||e==".jpeg"||e==".webp"||e==".dds"||e==".tga"||e==".bmp"||e==".gif"||e==".tif"||e==".tiff"||e==".ico"||e==".avif"||e==".heic"||e==".jfif")return Textures;
    if(e==".wav"||e==".mp3"||e==".ogg"||e==".flac")return Sounds;
    if(e==".edmodel"||e==".edscene")return Models;
    if(e==".obj"||e==".fbx"||e==".gltf"||e==".glb"||e==".bin"||e==".dae"||e==".eal")return Models;
    if(e==".eas"||e==".anim"||e==".bvh")return Animations;
    if(e==".mtl"||e==".mat")return Materials;
    return Other;
}
enum class Preview { None, Body, Hair, Cloth, Face, Part, Motion, Voice, Item, Material, Emitter };
struct Entry {
    Category category;
    std::string name,group,origin;
    fs::path path;
    uintmax_t bytes=0;
    bool file=false;
    Preview preview=Preview::None;size_t slot=0,index=0;std::string id;fs::path previewPath;std::string resourceId;
    particles::Config emitter{};
};
class Catalog {
public:
    fs::path root,game;
    std::vector<Entry> entries;
    std::string status;
    size_t fxReady=0;
    std::set<std::string> package;
    std::map<std::string,std::string> names;
    std::set<std::string> hidden;
    std::string title(size_t cat)const{
        auto it=names.find("category-"+std::to_string(cat));
        return it==names.end()?labels[cat]:it->second;
    }
    bool customize(std::string id,std::string value,bool hide=false,bool restore=false){
        if(value.find_first_of("\t\n\r")!=std::string::npos)return false;
        auto aliases=names;auto removed=hidden;
        if(restore)removed.clear();
        else if(hide)removed.insert(id);
        else if(!value.empty())aliases[id]=value;
        auto tmp=game/"library-names.tmp";
        std::ofstream out(tmp,std::ios::binary);
        for(auto& [k,v]:aliases)out<<k<<'\t'<<v<<'\n';
        for(auto& k:removed)out<<"-"<<k<<'\n';
        out.close();std::error_code ec;
        if(out)fs::rename(tmp,game/"library-names.tsv",ec);
        if(!out||ec){status="ERROR AL GUARDAR NOMBRE";return false;}
        names.swap(aliases);hidden.swap(removed);return true;
    }
    static bool editable(const Entry& e){return e.file&&(e.origin=="FX V2"||e.origin=="PERSONAL");}
    static std::string key(const fs::path& rel){
        auto u=rel.generic_u8string();return {u.begin(),u.end()};
    }
    bool validName(const std::string& stem){
        status.clear();
        auto fail=[&](std::string msg){status=msg;return false;};

        if(stem.empty()||stem.size()>180||stem.front()==' '||stem.back()==' '||stem.back()=='.'||
           stem.find_first_of("<>:\"/\\|?*")!=std::string::npos||
           std::any_of(stem.begin(),stem.end(),[](unsigned char c){return c<32||c==127;}))return fail("NOMBRE INVALIDO");
        auto base=lower(stem.substr(0,stem.find('.')));
        while(!base.empty()&&base.back()==' ')base.pop_back();
        if(base=="con"||base=="nul"||base=="prn"||base=="aux"||base=="conin$"||base=="conout$"||
           (base.size()==4&&(base.starts_with("com")||base.starts_with("lpt"))&&base[3]>='0'&&base[3]<='9'))return fail("NOMBRE RESERVADO");
        return true;
    }
    static fs::path utf(const std::string& s){return fs::path(std::u8string(s.begin(),s.end()));}
    bool renameFile(const Entry& e,const std::string& stem,fs::path& result){
        if(!editable(e)){
            if(e.id.empty()||stem.empty()||stem.find_first_not_of(' ')==std::string::npos){status="NOMBRE INVALIDO";return false;}
            result=e.path;return customize(e.id,stem);
        }
        if(!validName(stem))return false;
        auto dest=e.path.parent_path()/utf(stem);dest+=e.path.extension();
        if(!moveResource(e.path,dest))return false;
        result=dest;return true;
    }
    bool local(const fs::path& p)const{
        std::error_code ec;
        auto rel=p.lexically_relative(root);
        if(rel.empty()||rel.is_absolute())return false;
        auto part=root;
        for(auto& component:rel){
            if(component==".."||component==".")return false;
            part/=component;
#ifdef _WIN32
            auto attr=GetFileAttributesW(part.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
#else
            if(fs::is_symlink(part,ec)||ec)return false;
#endif
        }
        return true;
    }
    fs::path trash()const{return game/"library-trash";}
    bool discard(const fs::path& p){
        std::error_code ec;
        auto dir=trash()/std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        if(!fs::create_directories(dir,ec)){status="ERROR DE PAPELERA";return false;}
        return moveResource(p,dir/p.filename(),true);
    }
    bool moveResource(const fs::path& source,const fs::path& dest,bool removing=false){
        auto fail=[&](std::string msg){status=msg;return false;};
        if(!local(source)||(!removing&&dest.parent_path()!=source.parent_path()))return fail("RUTA INVALIDA");
        if(dest==source)return true;
        std::error_code ec;
        if(fs::exists(dest,ec)||ec)return fail("EL NOMBRE YA EXISTE");
        auto updated=package;
        auto index=game/"fx-v2.index",temp=game/"fx-v2.index.tmp";
        auto old=key(source.lexically_relative(root)),next=key(dest.lexically_relative(root));
        bool fx=false;
        for(auto& path:package)if(path==old||path.starts_with(old+"/")){
            fx=true;updated.erase(path);
            if(!removing)updated.insert(next+path.substr(old.size()));
        }
        if(fx){

            std::ofstream out(temp,std::ios::binary);
            for(auto& path:updated)out<<path<<'\n';
            out.close();if(!out)return fail("ERROR AL GUARDAR INDICE");
        }
#ifdef _WIN32
        if(!MoveFileW(source.c_str(),dest.c_str()))ec=std::make_error_code(std::errc::io_error);
#else
        fs::rename(source,dest,ec);
#endif
        if(ec){if(fx)fs::remove(temp,ec);return fail("NO SE PUDO RENOMBRAR");}
        if(fx){
            fs::rename(temp,index,ec);
            if(ec){
                fs::rename(dest,source,ec);
                return fail(ec?"REVISA LA CARPETA DEL ARCHIVO":"ERROR AL ACTUALIZAR INDICE");
            }
            package.swap(updated);
        }
        return true;
    }
    bool customizeCopy(const std::string& id,const fs::path& dir,fs::path& result){
        status="NO SE PUDO COPIAR LA REFERENCIA";
        if(dir!=root&&!local(dir))return false;
        for(auto& e:entries)if(e.id==id&&!editable(e)){
            auto name=e.name;
            for(auto& ch:name)if(std::string("<>:\"/\\|?*").find(ch)!=std::string::npos)ch='_';
            auto dest=dir/utf(name+".edwlink");
            std::error_code ec;
            for(int i=1;fs::exists(dest,ec)&&!ec;++i)dest=dir/utf(name+" - copia "+std::to_string(i)+".edwlink");
            if(ec)return false;
            std::ofstream out(dest);out<<id<<'\n';out.close();if(!out)return false;
            result=dest;status.clear();return true;
        }
        return false;
    }
    bool paste(const fs::path& src,const fs::path& dir,fs::path& result){
        status="NO SE PUDO PEGAR";
        if(!local(src)||(dir!=root&&!local(dir)))return false;
        std::error_code ec;bool folderCopy=fs::is_directory(src,ec);
        auto relative=dir.lexically_relative(src);
        if(folderCopy&&(relative.empty()||*relative.begin()!="..")){status="DESTINO DENTRO DEL ORIGEN";return false;}
        auto dest=dir/src.filename();
        for(int i=1;fs::exists(dest,ec)&&!ec;++i){
            auto name=folderCopy?src.filename():src.stem();name+=" - copia "+std::to_string(i);
            if(!folderCopy)name+=src.extension();dest=dir/name;
        }
        if(ec)return false;
        if(folderCopy){
            for(fs::recursive_directory_iterator it(src,ec),end;!ec&&it!=end;it.increment(ec))
                if(!local(it->path()))return false;
            if(ec)return false;
            fs::copy(src,dest,fs::copy_options::recursive,ec);
        }else fs::copy_file(src,dest,ec);
        if(ec)return false;
        status.clear();result=dest;return true;
    }
    void refresh(const fs::path& base,const identity::Catalog& c){
        game=base;root=game/"assets"/"library";entries.clear();status.clear();fxReady=0;package.clear();
        names.clear();hidden.clear();
        std::ifstream custom(game/"library-names.tsv");
        for(std::string line;std::getline(custom,line);){
            auto sep=line.find('\t');
            if(line.starts_with("-"))hidden.insert(line.substr(1));
            else if(sep!=std::string::npos)names[line.substr(0,sep)]=line.substr(sep+1);
        }
        std::ifstream indexFile(game/"fx-v2.index");
        for(std::string row;std::getline(indexFile,row);)if(!row.empty())package.insert(row);
        std::error_code ec;fs::create_directories(root,ec);if(ec)status="NO SE PUDO CREAR LA BIBLIOTECA";
        for(size_t i=1;i<Count;++i){ec.clear();fs::create_directories(root/folders[i],ec);if(ec)status="ALGUNAS CARPETAS NO DISPONIBLES";}
        auto add=[&](Category cat,std::string n,std::string g,std::string origin,fs::path p,bool file=false,Preview preview=Preview::None,size_t slot=0,size_t index=0){
            uintmax_t size=0;if(file){std::error_code err;size=fs::file_size(p,err);if(err)return;}
            entries.push_back({cat,std::move(n),std::move(g),std::move(origin),std::move(p),size,file,preview,slot,index});
        };
        add(Particles,"EMISOR DE DISCO","01 / EMISORES","NATIVO",{},false,Preview::Emitter);
        auto low=game/"assets"/"lowpoly",bank=game/"assets"/"identity";
        for(size_t i=0;i<lowpoly::familyCount;++i)add(Bodies,lowpoly::bodyLabels[i],"BASE BLANK","ARCHIVO",low/(std::string(lowpoly::bodyFiles[i])+".bin"),true,Preview::Body,0,i);
        for(size_t i=8;i<lowpoly::hairCount;++i)
            add(Hair,lowpoly::hairLabels[i],hairCatalog::source(i+1),"NATIVO",{},false,Preview::Hair,0,i+1);
        for(int i=1;i<=8;++i)add(Hair,"PEINADO "+std::to_string(i),"BASE BLANK","ARCHIVO",low/("hair"+std::to_string(i)+".bin"),true,Preview::Hair,0,size_t(i));
        for(auto sex:{"male","female"})for(int i=1;i<=3;++i){
            auto n=std::string("cloth_")+sex+std::to_string(i);add(Clothes,n,"CONJUNTO BASE","ARCHIVO",low/(n+".bin"),true,Preview::Cloth,std::string(sex)=="female"?1u:0u,size_t(i));
        }
        for(size_t i=0;i<c.faces.size();++i)for(const auto& f:c.faces[i])add(Face,f.name,identity::faceLabels[i],"BANCO",bank/"faces.edb",false,Preview::Face,i,size_t(&f-c.faces[i].data()));
        for(size_t i=0;i<c.parts.size();++i)for(const auto& p:c.parts[i]){
            Category cat=identity::armor(p)?Armor:i<4?Clothes:i==4?Hair:i<11?Accessories:Equipment;
            // Original procedural items occupy a suffix of each slot, with no external mesh file.
            bool generated=(i<4&&p.fittedSlot>=0);
            // Caller supplies the original bank counts captured before procedural augmentation below.
            const auto index=size_t(&p-c.parts[i].data());
            if(p.ysmTail){
                add(Accessories,p.name,"COLA","YSM",bank/(p.ysmTail==2?"ysm-tails-local.edb":"ysm-tails.edb"),false,Preview::Part,i,index);
                continue;
            }
            if(p.mpm){
                add(p.replacesLegs?Accessories:cat,p.name,p.replacesLegs?"PIERNAS":identity::partLabels[i],"MPM",bank/"mpm.edb",false,Preview::Part,i,index);
                continue;
            }
            if(i==4){
                bool native=!c.originalYsm&&index>=2;
                add(Hair,p.name,hairCatalog::source(hairCatalog::position(0,index+1)),native?"NATIVO":"BANCO",native?fs::path{}:bank/(c.originalYsm?"ysm-hair.edb":"parts.edb"),false,Preview::Part,i,index);
                continue;
            }
            generated=generated||index>=bankCounts[i];
            add(cat,p.name,identity::armor(p)&&identity::armorSocket(i,p)<identity::ArmorSocketCount?identity::armorLabels[identity::armorSocket(i,p)]:identity::partLabels[i],generated?"GENERADO C++":"BANCO",generated?fs::path{}:bank/"parts.edb",false,Preview::Part,i,index);
        }
        for(size_t i=0;i<c.motions.size();++i)
            add(Animations,c.motions[i].name,c.motions[i].category(),"BANCO",bank/(i<c.extendedStart?"motions.edb":i<c.localStart?"extended.edb":"ysm-local.edb"),false,Preview::Motion,0,i);
        for(size_t i=0;i<c.voices.size();++i)for(size_t j=0;j<3;++j){const char* types[]={"MAGIA","ATAQUE","VISTA PREVIA"};add(Sounds,c.voices[i].name+" / "+types[j],"VOZ","BANCO",bank/"voices.edb",false,Preview::Voice,j,i);}
        for(int i=0;i<craft::count;++i){auto& m=craft::catalog[i];add(Materials,m.name,m.group,"CONSTRUCCION",{},false,Preview::Material,0,size_t(craft::first+i));}
        for(int i=1;i<materials::count;++i){
            // All profiles selectable by the wardrobe share one category and one stable ID.
            const auto& profile=materials::get(i);
            add(Fabrics,profile.name,materials::shapeName(profile.shape),
                materials::surfaceIndex[i]>=0?"PBR":"MATERIAL NATIVO",{},false,Preview::Material,0,size_t(i));
        }
        for(int i=0;i<items::CatalogCount;++i)add(Items,items::catalog[i].name,adventure::classify(items::Base+i).label(),items::rarityName(items::catalog[i].rarity),game/"assets"/"rpg"/"items.jpg",false,Preview::Item,0,size_t(items::Base+i));
        for(int i=adventure::Pick;i<adventure::ItemCount;++i){
            auto cls=adventure::classify(i);
            add(Items,adventure::name(i),cls.label(),cls.transferable()?"BASE":"INTRANSFERIBLE",{},false,Preview::Item,0,size_t(i));
        }
        for(int i=0;i<building::Count;++i){
            auto type=i<=building::Floor?"BASES":(i<=building::Frame||i==building::Trim)?"MUROS Y MARCOS":"TECHOS Y ESCALERAS";
            add(WorldAssets,building::recipes[i].name,adventure::Classification{adventure::Construction,type}.label(),"PLANO",{},false,Preview::None,10,i);
        }
        const char* fixtures[]={"MESA DE SASTRERIA","MANIQUI HOMBRE","MANIQUI MUJER"};
        for(int i=0;i<3;++i)add(WorldAssets,fixtures[i],adventure::fixtureClass(i).label(),"COLOCABLE",{},false,Preview::None,11,i);
        for(const auto* n:{"character.jpg","backpack.jpg","physical.jpg","chi.jpg","resources.jpg","elemental.jpg","advanced.jpg","items.jpg","status-icons.png"})add(Textures,n,"HUD RPG","ARCHIVO",game/"assets"/"rpg"/n,true);
        for(const auto* f:{"faces.edb","parts.edb","motions.edb","extended.edb","voices.edb","credits.json"})add(Other,f,"BANCO DEL JUEGO","ARCHIVO",bank/f,true);
        add(WorldAssets,"WORLD.EDW","MUNDO GUARDADO","ARCHIVO",game/"world.edw",true);
        add(Other,"CHARACTER.EDW","PERSONAJE GUARDADO","ARCHIVO",game/"character.edw",true);
        std::map<std::string,Entry> originals;
        for(auto& e:entries){
            e.id=std::to_string(int(e.preview))+"-"+std::to_string(e.slot)+"-"+std::to_string(e.index)+"-"+key(e.path.lexically_relative(game));
            originals[e.id]=e;
            if(names.contains(e.id))e.name=names.at(e.id);
        }
        std::erase_if(entries,[&](auto& e){return hidden.contains(e.id);});
        ec.clear();fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
        while(!ec&&it!=end){
            std::error_code err;auto st=it->symlink_status(err);
            if(!err&&fs::is_symlink(st)){it.disable_recursion_pending();}
            else if(!err&&fs::is_regular_file(st)){
                auto rel=it->path().lexically_relative(root);
                bool fx=package.contains(key(rel));
                auto before=entries.size();
                add(classify(rel),nameOf(rel.filename()),nameOf(rel.parent_path()),fx?"FX V2":key(rel).starts_with("sonidos/Nuevos/")?"EDW AUDIO":"PERSONAL",it->path(),true);
                if(fx&&entries.size()>before)++fxReady;
                if(entries.size()>before&&rel.extension()==".edfx"&&entries.back().bytes<4096){
                    std::ifstream preset(it->path());
                    auto& item=entries.back();
                    if(item.emitter.load(preset)){
                        item.category=Particles;item.preview=Preview::Emitter;
                        item.group="02 / EMISORES";item.name=nameOf(rel.stem());
                    }
                }
                if(entries.size()>before&&rel.extension()==".edmodel"){
                    std::ifstream model(it->path());char header[1024]{};
                    model.getline(header,sizeof header);
                    std::istringstream info(header);std::string tag,race;
                    auto& group=entries.back().group;group="PERSONAJE / MODELO";
                    if(info>>tag>>std::quoted(race)&&(tag=="EDW_MODEL_1"||tag=="EDW_MODEL_2"||tag=="EDW_MODEL_3"||tag=="EDW_MODEL_4"||tag=="EDW_MODEL_5"||tag=="EDW_MODEL_6"||tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8"||tag=="EDW_MODEL_9"||tag=="EDW_MODEL_10")&&!race.empty())group="RAZA / "+race;
                }
                if(entries.size()>before&&rel.extension()==".edscene")entries.back().group="ESCENARIO";
                if(entries.size()>before&&rel.extension()==".edwlink"&&entries.back().bytes<2048){
                    std::ifstream in(it->path());std::string id;
                    if(std::getline(in,id)&&originals.contains(id)){
                        auto& link=entries.back();auto& orig=originals.at(id);
                        link.previewPath=orig.path;link.preview=orig.preview;link.slot=orig.slot;link.index=orig.index;link.id=id;
                        link.name=nameOf(rel.stem());link.group="ACCESO DIRECTO";
                    }
                }
            }
            it.increment(ec);
        }
        if(ec)status="ESCANEO PARCIAL";
        // Public identifiers are independent of display aliases and page order.
        std::set<std::string> used;
        for(auto& e:entries){
            std::string source=e.id.empty()?key(e.path.lexically_relative(game)):e.id;
            if(e.group=="ACCESO DIRECTO")source+=":"+key(e.path.lexically_relative(game));
            uint64_t code=14695981039346656037ULL;
            for(unsigned char c:source){code^=c;code*=1099511628211ULL;}
            std::string group=folders[e.category];
            std::replace(group.begin(),group.end(),' ','_');
            std::ostringstream id;id<<"edw:"<<group<<'/'<<std::hex<<code;
            e.resourceId=id.str();
            for(int suffix=2;!used.insert(e.resourceId).second;++suffix)e.resourceId=id.str()+"_"+std::to_string(suffix);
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
            if(q.empty()||lower(e.name+" "+e.group+" "+e.origin+" "+labels[e.category]+" "+e.resourceId).find(q)!=std::string::npos)indices.push_back(i);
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

