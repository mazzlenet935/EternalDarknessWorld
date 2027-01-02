// Typed, portable authoring documents. Runtime saves keep their own lifecycle.
namespace eterUI {
using eter::Document;
using eter::require;
namespace fs=std::filesystem;
enum Kind {Character,Asset,Animation,WorldFile,Profile};
struct Type {const char* kind;const char* folder;const wchar_t* ext;};
constexpr Type types[]={{"ECC","Characters",L"EterCharachet"},{"EAL","Assets",L"EterAsset"},{"EAS","Animations",L"EterAnim"},{"EW","Worlds",L"EterWorld"},{"USER","Profiles",L"EterUserConfig"}};
static std::function<void(Document&)> captureWorld;
static std::wstring worldInfo;
static void modelOut(Document& d,const creator::Snapshot& m){
    std::ostringstream out;require(creator::writeModel(out,m));eter::character(d,out.str());
}
static creator::Snapshot modelIn(const Document& d){
    std::istringstream in(eter::character(d));creator::Snapshot m;
    require(creator::readModel(in,m,*identityCatalog));in>>std::ws;require(in.eof());return m;
}
static void characterOut(Document& d){
    require(animalPreview<0);modelOut(d,editorSnapshot());
    auto clothes=sewing;
    // Only include worn pieces, not the entire player's stock.
    clothes.stock.clear();
    for(auto& id:clothes.worn)if(id>=0){
        clothes.stock.push_back(sewing.stock.at(id));id=int(clothes.stock.size())-1;
    }
    clothes.current=0;
    std::ostringstream out;if(!clothes.stock.empty())clothes.write(out);
    d.add("tailoring",out.str());
}
static void characterIn(const Document& d){
    auto m=modelIn(d);auto next=sewing;next.worn.fill(-1);
    if(!d.at("tailoring").empty()){
        tailor::Inventory clothes;std::istringstream in(d.at("tailoring"));require(clothes.read(in));
        for(size_t i=0;i<clothes.worn.size();++i)if(clothes.worn[i]>=0){
            auto& p=clothes.stock.at(clothes.worn[i]);require(size_t(p.shape)==i);
            size_t k=0;for(;k<next.stock.size();++k){
                auto& q=next.stock[k];if(q.shape==p.shape&&q.easeCm==p.easeCm&&q.cells==p.cells)break;
            }
            if(k==next.stock.size()){require(k<tailor::limit);next.stock.push_back(p);}
            next.worn[i]=int(k);
        }
    }
    remember();animalPreview=-1;modelPath.clear();look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);
    sewing=std::move(next);direct.clear();layerPanel=false;layerIndex=0;layerPage=0;
    importPrimary();switchECC(EC::Skin);resetCamera();
}
static void objectOut(Document& d,std::string key,const LabObject& obj){
    auto& a=obj.asset;auto& p=obj.pose;
    d.set(key+".reference",std::quoted(a.id),std::quoted(a.resourceId),int(a.preview),a.slot,a.index);
    d.set(key+".family",int(a.category),std::quoted(a.group),std::quoted(a.name));
    d.set(key+".parent",p.parent);
    std::ostringstream out;out<<std::setprecision(9);
    for(auto v:{p.local.x,p.local.y,p.local.z,p.local.t})out<<v.x<<' '<<v.y<<' '<<v.z<<' ';
    d.add(key+".axes_xyz_position",out.str());
    if(obj.emitter()){std::ostringstream cfg;require(a.emitter.save(cfg));d.add(key+".emitter",cfg.str());}
}
static LabObject objectIn(const Document& d,std::string key){
    std::string id,rid,name,group;int preview,category;size_t slot,index;
    d.get(key+".reference",std::quoted(id),std::quoted(rid),preview,slot,index);
    d.get(key+".family",category,std::quoted(group),std::quoted(name));
    require(category>=0&&category<int(library::Count));
    auto& entries=assetLibrary.entries;
    auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& a){
        return int(a.preview)==preview&&a.slot==slot&&a.index==index&&
            ((!id.empty()&&a.id==id)||(!rid.empty()&&a.resourceId==rid));
    });
    require(it!=entries.end());
    LabObject obj;obj.asset=*it;obj.asset.name=name;obj.asset.group=group;obj.asset.category=library::Category(category);
    auto& p=obj.pose;d.get(key+".parent",p.parent);
    std::istringstream in(d.at(key+".axes_xyz_position"));
    for(auto v:{&p.local.x,&p.local.y,&p.local.z,&p.local.t})
        require(bool(in>>v->x>>v->y>>v->z)&&lowpoly::dot(*v,*v)<1e9f);
    if(obj.emitter()){std::istringstream cfg(d.at(key+".emitter"));require(obj.asset.emitter.load(cfg));}
    return obj;
}
static void sceneOut(Document& d){
    modelOut(d,labSample);d.set("hidden.zones",labRig.hiddenAreas[0],labRig.hiddenAreas[1]);d.set("scene.name",std::quoted(labName));d.set("scene.rigged",eal::rigged);
    d.set("scene.animal",animalPreview);d.set("scene.primary",bool(labPrimary));d.set("objects",labObjects.size());
    if(labPrimary)objectOut(d,"primary",*labPrimary);
    for(size_t i=0;i<labObjects.size();++i)objectOut(d,"object."+std::to_string(i),labObjects[i]);
    if(eal::rigged){
        auto& e=eal::rigEditor;std::ostringstream out;require(e.write(out,labRig.rig,labSample.look.body));
        d.add("skeleton",out.str());d.set("editor",e.posing,e.mirror,e.keepChildren);
        for(int i=0;i<labRig.rig.count;++i){
            auto p=e.pose[i];auto t=p.position,r=p.rotation,s=p.scale;
            d.set("pose."+std::to_string(i),t.x,t.y,t.z,r.x,r.y,r.z,s.x,s.y,s.z);
        }
    }
}
static void sceneIn(const Document& d){
    auto sample=modelIn(d);std::string name;bool rigged,primary;int animal;size_t n;
    d.get("scene.name",std::quoted(name));d.get("scene.rigged",rigged);d.get("scene.animal",animal);
    d.get("scene.primary",primary);d.get("objects",n);require(n<=1024&&animal>=-1&&animal<=1);
    std::optional<LabObject> mainObject;std::vector<LabObject> objects;
    if(primary){mainObject=objectIn(d,"primary");require(mainObject->pose.parent==-1);}
    for(size_t i=0;i<n;++i)objects.push_back(objectIn(d,"object."+std::to_string(i)));
    for(int i=0;i<int(n);++i)require(eal::accepts(objects,i,objects[i].pose.parent));
    eal::RigEditor editor;eas::Draft draft;draft.motion.length=1;
    if(rigged){
        character::install(draft,sample.look,!sample.identity.motion);
        std::istringstream in(d.at("skeleton"));require(editor.read(in,draft.rig,sample.look));
        d.get("editor",editor.posing,editor.mirror,editor.keepChildren);
        for(int i=0;i<draft.rig.count;++i){
            auto& p=editor.pose[i];auto& t=p.position;auto& r=p.rotation;auto& s=p.scale;
            d.get("pose."+std::to_string(i),t.x,t.y,t.z,r.x,r.y,r.z,s.x,s.y,s.z);
            for(auto v:{t,r,s})require(lowpoly::dot(v,v)<1e8f);
        }
    }
    d.get("hidden.zones",draft.hiddenAreas[0],draft.hiddenAreas[1]);
    labRecord();labClearGhost();labSample=std::move(sample);labName=name;animalPreview=animal;
    eal::rigged=rigged;labResetRig();labRig=std::move(draft);eal::rigEditor=editor;
    labPrimary=std::move(mainObject);labObjects=std::move(objects);labAtlasDirty=true;
    eas::state.tree();eas::camera.frame(rigged?appearance::stature(labSample.look):1.f);hits.clear();
}
static void animationOut(Document& d){
    require(eas::draft!=nullptr);auto snap=easCapture();auto& clip=snap.clip;
    d.set("hidden.zones",clip.hiddenAreas[0],clip.hiddenAreas[1]);d.set("animation.slot",eas::state.clip);d.set("playback.loop",eas::state.loop);d.set("playback.rate",eas::state.rate);
    if(!clip.background.empty()){
        auto path=library::Catalog::utf(clip.background);d.embed("image.data",path);
        clip.background=library::nameOf(path.filename());
    }
    for(int i=0;i<clip.rig.count;++i){
        auto p=clip.rig.rest[i];d.set("pivot."+std::to_string(i),clip.rig.bound[i],p.x,p.y,p.z);
        for(int c=0;c<3;++c)clip.changed[3*i+c]=true;
    }
    std::ostringstream out;clip.write(out);std::istringstream src(out.str());
    eter::split(d,src,"format.clip animation.name animation.seconds animation.category");
    eter::split(d,src,"image.name");eter::split(d,src,"image.center_right_up_size*");eter::split(d,src,"bones.count");
    for(int i=0;i<clip.rig.count;++i)eter::split(d,src,"bone."+std::to_string(i)+"*");
    d.add("tracks.channel_count_time_xyz",std::string(std::istreambuf_iterator<char>(src),{}));
    d.set("sounds.count",snap.events.size());int i=0;
    for(auto& e:snap.events){
        auto key="sound."+std::to_string(i++);std::ostringstream cue;e.write(cue,library::nameOf(e.path.filename()));
        d.add(key+".start_file_speed_gain_bass",eter::trim(cue.str()));d.embed(key+".data",e.path);
    }
}
static void animationIn(const Document& d){
    int slot,rate,n;bool loop;size_t count;
    d.get("animation.slot",slot);d.get("playback.loop",loop);d.get("playback.rate",rate);
    d.get("bones.count",n);d.get("sounds.count",count);
    require(slot>=0&&size_t(slot)<identityCatalog->motions.size()&&n>=eas::base&&n<=eas::bones&&rate>=0&&rate<5&&count<=16);
    eas::Draft clip;clip.motion=originalClip(slot);d.get("hidden.zones",clip.hiddenAreas[0],clip.hiddenAreas[1]);
    std::string text=eter::join(d,"format.clip animation.name animation.seconds animation.category")+
        d.at("image.name")+"\n"+d.at("image.center_right_up_size")+"\n"+std::to_string(n)+"\n";
    for(int i=0;i<n;++i){
        auto& v=clip.rig.rest[i];d.get("pivot."+std::to_string(i),clip.rig.bound[i],v.x,v.y,v.z);
        require(lowpoly::dot(v,v)<1e8f);text+=d.at("bone."+std::to_string(i))+"\n";
    }
    std::istringstream in(text+d.at("tracks.channel_count_time_xyz"));require(clip.read(in));in>>std::ws;require(in.eof());
    for(int i=0;i<n*3;++i)require(clip.changed[i]);
    auto cache=saves::fresh(libraryGameDirectory/"Documents"/"Media","clip-");
    eas::AudioTrack audio;
    try{
        if(count||!clip.background.empty())require(fs::create_directory(cache));
        if(!clip.background.empty()){
            auto file=cache/"backdrop.img";eter::put(file,d.decode("image.data"));
            EasBackdrop image;require(image.load(file));clip.background=library::nameOf(file);
        }
        for(size_t i=0;i<count;++i){
            auto key="sound."+std::to_string(i);auto& sound=audio.sounds.emplace_back();std::string name;
            require(sound.read(d.at(key+".start_file_speed_gain_bass"),name,clip.motion.length));
            auto ext=library::lower(library::nameOf(library::Catalog::utf(name).extension()));
            require(ext==".wav"||ext==".ogg");sound.path=cache/(key+ext);
            eter::put(sound.path,d.decode(key+".data"));require(sound.load());
        }
        audio.rebuild(clip.motion.length);
    }catch(...){std::error_code ec;if(fs::exists(cache))fs::remove_all(cache,ec);throw;}
    studioAudio::stop();selectEasClip(slot);easRecord();
    *eas::draft=std::move(clip);eas::draft->dirty=true;
    eas::state.loop=loop;eas::state.rate=rate;eas::state.bone=0;eas::state.folded={};eas::state.tree();
    studioAudio::track=std::move(audio);studioAudio::clip=slot;
}
static void profileOut(Document& d){
    d.add("graphics",clientConfig::save(renderOptions));d.set("hud.visible",showHud);
    for(auto& b:gameControls::list)d.set("controls."+std::to_string(b.action),b.key);
    dock::persist();
    for(auto name:{"ecc-workshop.ini","ecc-layout.ini","eal-layout.ini","eas-layout.ini"}){
        auto p=workshop::root/name;if(fs::exists(p))d.add(std::string("ui.")+name,eter::bytes(p,8192));
    }
    int style=1;std::ifstream(workshop::root/"ecc-interface.ini")>>style;d.set("menus.modern",style!=0);
}
static void profileIn(const Document& d){
    bool hud,modern;d.get("hud.visible",hud);d.get("menus.modern",modern);
    std::array<int,gameControls::total> keys{};std::array<bool,258> used{};
    int i=0;for(auto& b:gameControls::list){
        int k;d.get("controls."+std::to_string(b.action),k);
        require(gameControls::valid(k)&&!used[k]);used[k]=true;keys[i++]=k;
    }
    std::map<std::string,dock::Layout> panels;
    for(auto name:{"ecc-workshop.ini","ecc-layout.ini","eal-layout.ini","eas-layout.ini"}){
        auto key=std::string("ui.")+name;if(!d.fields.count(key))continue;
        std::istringstream in(d.at(key));require(panels[name].read(in));
    }
    std::istringstream in(d.at("graphics"));require(d.at("graphics").starts_with("[client]"));
    if(eal::studio())animationWorkspace(false);
    for(auto& [name,l]:panels){std::ostringstream out;l.write(out);accounts::replace(workshop::root/name,out.str());}
    accounts::replace(workshop::root/"ecc-interface.ini",modern?"1":"0");
    workshop::modern=modern;workshop::loadLayout();hits.clear();
    clientConfig::load(in,renderOptions);persistRenderOptions();showHud=hud;
    i=0;for(auto& b:gameControls::list)b.key=keys[i++];gameControls::save();
}
#include "EterWorld.inl"
static void file(HWND h,Kind kind,bool save)try{
    auto t=types[kind];auto root=libraryGameDirectory/L"Documents"/t.folder;
    fs::create_directories(root);
    std::wstring pattern=L"*."+std::wstring(t.ext),filter=pattern;
    filter+=L'\0';filter+=pattern;filter+=L'\0';
    wchar_t name[32768]{};OPENFILENAMEW box{};box.lStructSize=sizeof(box);box.hwndOwner=h;
    box.lpstrFile=name;box.nMaxFile=32768;box.lpstrInitialDir=root.c_str();box.lpstrFilter=filter.c_str();
    box.lpstrDefExt=t.ext;box.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save?!GetSaveFileNameW(&box):!GetOpenFileNameW(&box))return;
    fs::path path(name);require(_wcsicmp(path.extension().c_str(),pattern.c_str()+1)==0);
    if(save){
        Document d;
        switch(kind){
            case Character:characterOut(d);break;
            case Animation:animationOut(d);break;
            case Asset:sceneOut(d);break;
            case Profile:profileOut(d);break;
            case WorldFile:require(bool(captureWorld));captureWorld(d);break;
        }
        auto data=d.encode(t.kind);Document::parse(data,t.kind);
        auto tmp=saves::fresh(path.parent_path(),".eter-stage-");
        eter::put(tmp,data);
        if(!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            fs::remove(tmp);require(false);
        }
    }else{
        auto d=Document::parse(eter::bytes(path),t.kind);
        switch(kind){
            case Character:characterIn(d);break;
            case Animation:animationIn(d);break;
            case Asset:sceneIn(d);break;
            case Profile:profileIn(d);break;
            case WorldFile:worldIn(d,path);break;
        }
    }
    gameNotice(h,save?L"Documento guardado.":kind==WorldFile?L"Copia creada en Un jugador. El mundo activo sigue intacto.":L"Documento cargado.",t.ext,MB_OK);
}catch(...){gameNotice(h,L"Revisa el formato, los recursos requeridos y el acceso al archivo.",L"Error de documento",MB_ICONERROR);}
static void items(HMENU menu,Kind kind){
    std::wstring ext=types[kind].ext;
    AppendMenuW(menu,MF_STRING,101,(L"Abrir ."+ext+L"...").c_str());
    AppendMenuW(menu,MF_STRING,102,(L"Guardar como ."+ext+L"...").c_str());
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,103,L"Abrir .EterUserConfig...");
    AppendMenuW(menu,MF_STRING,104,L"Guardar .EterUserConfig...");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
}
static bool action(HWND h,int id,Kind kind){
    if(id<101||id>104)return false;
    file(h,id>=103?Profile:kind,id%2==0);return true;
}
static int popup(HWND h,HMENU menu){
    POINT pt{};GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,h,nullptr);
    DestroyMenu(menu);return id;
}
static void worldMenu(HWND h){
    auto m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING,1,L"Eternal World / Datos y ajustes");
    AppendMenuW(m,captureWorld?MF_STRING:MF_GRAYED,2,L"Guardar mundo .EterWorld...");
    AppendMenuW(m,MF_STRING,3,L"Importar copia en Un jugador...");
    AppendMenuW(m,MF_STRING,4,L"Abrir carpeta de documentos");
    int id=popup(h,m);
    if(id==1)gameNotice(h,captureWorld?worldInfo.c_str():L"La exportacion requiere un mundo local.",L"EW / Eternal World",MB_OK);
    if(id==2||id==3)file(h,WorldFile,id==2);
    if(id==4){
        auto folder=libraryGameDirectory/L"Documents";std::error_code ec;fs::create_directories(folder,ec);
        if(!ec)ShellExecuteW(h,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    }
}
static void animationMenu(HWND h,int which){
    auto m=CreatePopupMenu();
    if(!which){
        items(m,Animation);AppendMenuW(m,MF_STRING,1,L"Guardar en biblioteca...");
        AppendMenuW(m,MF_STRING,2,L"Restaurar original");AppendMenuW(m,MF_STRING,3,L"Cerrar EAS");
    }else{
        AppendMenuW(m,MF_STRING,4,L"Deshacer");AppendMenuW(m,MF_STRING,5,L"Rehacer");
        AppendMenuW(m,MF_STRING,6,L"Seleccionar");AppendMenuW(m,MF_STRING,7,L"Mover");
        AppendMenuW(m,MF_STRING,8,L"Rotar");AppendMenuW(m,MF_STRING,9,L"Escalar");
    }
    int id=popup(h,m);if(action(h,id,Animation))return;
    if(id==1)saveEasClip(h);if(id==2)restoreEasClip(h);if(id==3)animationWorkspace(false);
    if(id==4||id==5)easUndo(id==5);if(id>=6&&id<=9)easTool(id-6);
}
}
