// Instances own their library metadata. Refreshing or filtering cannot retarget them.
struct LabObject {
    library::Entry asset;
    eal::Placement pose;
    blank::Affine world;
    std::vector<Vertex> mesh;
    std::vector<BYTE> picture;
    float ratio=1;
    bool marker=false;
    particles::Emitter stream;
    bool emitter()const{return asset.preview==library::Preview::Emitter;}
    void faceCamera(){
        if(!emitter())return;
        auto& m=pose.local;
        m.x=eas::camera.right();
        Vec forward=eas::camera.forward(),up=lowpoly::cross(forward,m.x);
        // Tilt the stream up so its travel is visible even before orbiting.
        m.z=blank::sub(blank::mul(forward,.8f),blank::mul(up,.6f));
        m.y=lowpoly::cross(m.z,m.x);
    }
};
static library::View labView;
static std::vector<LabObject> labObjects;
static std::optional<LabObject> labPrimary,labGhost;
static creator::Snapshot labSample;
static eas::Studio labPrevious;
static eas::Editor labPreviousEdit;
static eas::Draft labRig;
static eas::Draft* labPreviousRig=nullptr;
static int labSuppress=-1,labHover=-1,labDrag=-1,labScroll=0,labAnimal=-1;
static std::string labName;
static bool labAtlasDirty=true;
static int labRow=-1,labFirst=0,labAxis=-1;
static float labStartX=0,labStartY=0;
static bool labChanged=false;
static blank::Affine labStart;
static int labCell=0,labCols=0;
static void labClearGhost(){
    if(labGhost&&!labGhost->picture.empty())labAtlasDirty=true;
    labGhost.reset();labHover=labDrag=-1;
}
// Only store scene references and transforms. Triangle and texture caches are rebuilt on demand.
struct LabState {
    creator::Snapshot sample;
    eas::Draft rig;
    eal::RigEditor settings;
    eas::Studio studio;
    eas::Editor editor;
    eas::Camera camera;
    std::string name;
    bool rigged;
    int animal,selected,scroll;
    std::optional<library::Entry> primary;
    eal::Placement primaryPose;
    std::vector<std::pair<library::Entry,eal::Placement>> objects;
};
static eal::History<LabState> labHistory;
static LabState labCapture(){
    LabState state{labSample,labRig,eal::rigEditor,eas::state,eas::edit,eas::camera,labName,eal::rigged,animalPreview,eal::selected,labScroll,{},{}};
    state.editor.release();state.editor.hoverPart=state.editor.hoverBone=-1;
    if(labPrimary){state.primary=labPrimary->asset;state.primaryPose=labPrimary->pose;}
    for(auto& o:labObjects)state.objects.emplace_back(o.asset,o.pose);
    return state;
}
static void labRecord(){
    if(eal::active)labHistory.record(labCapture());
}
static void labUndo(bool redo){
    if(labDrag>=0||labAxis>=0||labRow>=0||eas::edit.axis>=0||eas::edit.dragBone>=0||easLooking)return;
    auto state=labCapture();
    if(!labHistory.step(redo,state)){easTell(redo?"NADA QUE REHACER":"NADA QUE DESHACER");return;}
    labClearGhost();libraryAudio.stop();labSuppress=-1;
    labSample=std::move(state.sample);labRig=std::move(state.rig);eal::rigEditor=state.settings;
    eal::rigged=state.rigged;eas::draft=eal::rigged?&labRig:nullptr;
    eas::state=state.studio;eas::edit=state.editor;eas::camera=state.camera;
    labName=std::move(state.name);animalPreview=state.animal;
    eal::selected=state.selected;eal::hot=-1;labScroll=state.scroll;
    labPrimary.reset();labAtlasDirty=true;labObjects.clear();
    if(state.primary){labPrimary.emplace();labPrimary->asset=std::move(*state.primary);labPrimary->pose=state.primaryPose;}
    for(auto& [asset,pos]:state.objects){
        labObjects.emplace_back();labObjects.back().asset=std::move(asset);labObjects.back().pose=pos;
    }
    labView.selected=size_t(-1);
    if(eal::selected>=0)for(auto k:labView.filtered)
        if(assetLibrary.entries[k].id==labObjects[eal::selected].asset.id){labView.selected=k;break;}
    hits.clear();eas::state.tree();easTell(redo?"REHECHO":"DESHECHO");
}
static void stopLab(){
    labHistory={};labSuppress=-1;
    libraryAudio.stop();labClearGhost();labObjects.clear();labPrimary.reset();
    eas::state=labPrevious;eas::edit=labPreviousEdit;eas::draft=labPreviousRig;
    animalPreview=labAnimal;easHistory.erase(-1);eal::rigged=true;
}
static void filterLab(){
    labClearGhost();labView.update(assetLibrary);labView.selected=size_t(-1);
}
static void labPage(int step){
    if(labDrag>=0)return;
    auto old=labView.page;labView.move(step);
    if(old!=labView.page){labClearGhost();labView.selected=size_t(-1);}
}
static void labResetRig(){
    eal::rigEditor={};
    easHistory.erase(-1);labRig={};labRig.motion.length=1.f;eas::draft=eal::rigged?&labRig:nullptr;
    if(eal::rigged)character::install(labRig,labSample.look,!labSample.identity.motion);
    eas::state={};eas::state.clip=-1;eas::edit={};eas::camera.selected=false;
    eas::state.tree();eal::selected=eal::hot=-1;labView.selected=size_t(-1);
}
static void prepareLab(){
    labFirst=0;labPrevious=eas::state;labPreviousEdit=eas::edit;labPreviousRig=eas::draft;
    labAnimal=animalPreview;labScroll=0;labAtlasDirty=true;
    labSample={look,identityLook,modelExtra};labSample.identity.motion=0;
    labName=animalPreview<0?(modelPath.empty()?"PERSONAJE":library::nameOf(modelPath.stem())):animalPreview==0?"LOBO":"CERDO";
    eal::rigged=animalPreview<0;refreshLibrary();filterLab();labResetRig();
}
static bool labCharacter(const library::Entry& e,creator::Snapshot& sample){
    using library::Preview;
    if(e.path.extension()==".edmodel")return readTemplate(e.path,sample);
    sample={};sample.look.hair=sample.look.cloth=0;sample.look.eyes=false;
    switch(e.preview){
        case Preview::Body:sample.look.body=e.index;break;
        case Preview::Hair:sample.look.hair=e.index;break;
        case Preview::Cloth:sample.look.body=e.slot;sample.look.cloth=e.index;break;
        case Preview::Face:sample.identity.face[e.slot]=e.index+1;break;
        case Preview::Part:sample.identity.part[e.slot]=e.index+1;break;
        case Preview::Motion:sample.identity.motion=e.index+1;break;
        default:return false;
    }
    return true;
}
static void labChoose(HWND hwnd){
    // Separate picker. Library gestures never enter this path.
    auto menu=CreatePopupMenu();if(!menu)return;
    AppendMenuW(menu,MF_STRING,1,L"Modelo de ECC");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    for(size_t cat=1;cat<library::Count;++cat){
        auto list=assetLibrary.filter(library::Category(cat),"");
        if(list.empty())continue;
        auto section=CreatePopupMenu();
        AppendMenuW(menu,MF_POPUP,UINT_PTR(section),library::Catalog::utf(library::labels[cat]).c_str());
        auto group=section;
        for(size_t j=0;j<list.size();++j){
            if(list.size()>25&&j%25==0){
                group=CreatePopupMenu();
                auto title=std::to_wstring(j+1)+L" - "+std::to_wstring(std::min(j+25,list.size()))+L"   "+library::Catalog::utf(assetLibrary.entries[list[j]].name).wstring();
                AppendMenuW(section,MF_POPUP,UINT_PTR(group),title.c_str());
            }
            AppendMenuW(group,MF_STRING,list[j]+2,library::Catalog::utf(assetLibrary.entries[list[j]].name).c_str());
        }
    }
    POINT pt{};GetCursorPos(&pt);
    size_t op=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
    DestroyMenu(menu);if(!op)return;
    labRecord();
    for(auto& o:labObjects)if(o.pose.parent<-1)o.pose={-1,o.world};
    libraryAudio.stop();labPrimary.reset();labAtlasDirty=true;
    animalPreview=op==1?labAnimal:-1;
    if(op==1){
        labSample={look,identityLook,modelExtra};labSample.identity.motion=0;labName="MODELO DE ECC";eal::rigged=animalPreview<0;
    }else{
        auto& e=assetLibrary.entries[op-2];labName=e.name;
        eal::rigged=labCharacter(e,labSample);
        if(!eal::rigged){labPrimary.emplace();labPrimary->asset=e;labPrimary->pose.local.t={0,.9f,0};}
    }
    labResetRig();eas::camera.frame(eal::rigged?appearance::stature(labSample.look):1.f);
    if(labPrimary&&labPrimary->emitter()){labPrimary->faceCamera();eal::selected=-2;}
}
static void labPick(int i){
    libraryAudio.stop();eal::selected=i;eas::camera.selected=false;eas::edit.clear();
    labView.selected=size_t(-1);
    if(i<0)return;
    if(!eas::edit.tool)eas::edit.tool=1;
    labFirst=std::clamp(labFirst,std::max(0,i-6),i);
    labScroll=std::clamp(labScroll,std::max(0,i-5),i);
    for(auto k:labView.filtered)if(assetLibrary.entries[k].id==labObjects[i].asset.id){labView.selected=k;break;}
}
static LabObject* labEmitterSelected(){
    if(eal::selected==-2&&labPrimary&&labPrimary->emitter())return &*labPrimary;
    return eal::selected>=0&&eal::selected<int(labObjects.size())&&labObjects[eal::selected].emitter()?&labObjects[eal::selected]:nullptr;
}
struct ParticleImage {std::string key,name;std::filesystem::path path;};
static const std::vector<ParticleImage>& particleImages(){
    static size_t revision=size_t(-1);
    static std::vector<ParticleImage> images;
    if(revision!=libraryRevision){
        revision=libraryRevision;images.clear();
        for(auto& e:assetLibrary.entries)if(e.category==library::Particles&&library::lower(library::nameOf(e.path.extension()))==".png")
            images.push_back({library::Catalog::key(e.path.lexically_relative(assetLibrary.root)),library::nameOf(e.path.filename()),e.path});
    }
    return images;
}
static int particleIndex(const particles::Config& cfg){
    const auto& images=particleImages();
    for(int i=0;i<int(images.size());++i)if(images[i].key==cfg.texture)return i;
    return 0;
}
static void labSaveEmitter(HWND owner){
    if(!labEmitterSelected())return;
    auto cfg=labEmitterSelected()->asset.emitter;
    if(cfg.texture.empty()&&!particleImages().empty())cfg.texture=particleImages()[0].key;
    std::string name="Emisor";
    if(!libraryPrompt(owner,L"Guardar nuevo emisor en Particulas",name))return;
    if(!assetLibrary.validName(name)){easTell(assetLibrary.status);return;}
    auto path=assetLibrary.folder(library::Particles)/library::Catalog::utf(name+".edfx");
    std::error_code ec;
    if(std::filesystem::exists(path,ec)||ec){easTell("USA OTRO NOMBRE");return;}
    std::ofstream out(path);
    cfg.save(out);out.close();
    if(!out){easTell("ERROR AL GUARDAR EMISOR");return;}
    refreshLibrary();labView.category=library::Particles;labView.query.clear();filterLab();
    for(size_t i=0;i<labView.filtered.size();++i)if(assetLibrary.entries[labView.filtered[i]].path==path){
        labView.page=i/labView.pageSize;labView.selected=labView.filtered[i];break;
    }
    easTell("EMISOR GUARDADO");
}
static void labRemove(){
    if(eal::selected<0)return;
    labRecord();
    for(auto& o:labObjects){
        if(o.pose.parent==eal::selected)o.pose={-1,o.world};
        else if(o.pose.parent>eal::selected)--o.pose.parent;
    }
    labObjects.erase(labObjects.begin()+eal::selected);labPick(-1);eal::hot=-1;
    labScroll=std::min(labScroll,std::max(0,int(labObjects.size())-6));labAtlasDirty=true;
}
static int labCard(float x,float y){
    auto r=dock::layout.get(dock::Parts);
    if(r.folded||dock::layout.at(x,y)!=dock::Parts)return -1;
    int n=eal::card((x-r.x)*1350/r.w,(y-r.y-26)*193/(r.h-26));
    size_t k=labView.page*labView.pageSize+size_t(n);
    return n>=0&&k<labView.filtered.size()?int(labView.filtered[k]):-1;
}
static Vec labRay(float x,float y){
    auto inv=XMMatrixInverse(nullptr,XMLoadFloat4x4(&direct.vp));
    XMFLOAT3 p;XMStoreFloat3(&p,XMVector3TransformCoord(XMVectorSet(x/683-1,1-y/372,.5f,1),inv));
    return lowpoly::unit(blank::sub({p.x,p.y,p.z},eas::camera.eye));
}
static Vec labPosition(float x,float y){
    auto& c=eas::camera;
    return eal::drop(c.eye,labRay(x,y),c.forward(),{0,.9f,0});
}
static Vec labDefault(){
    auto r=dock::layout.get(dock::Viewport);
    return labPosition(r.x+r.w*(.73f-.115f*float(labObjects.size()%5)),r.y+r.h*.5f);
}
static Vec labPanelPoint(float x,float y){
    auto r=dock::layout.get(dock::Library);
    if(r.folded||dock::layout.at(x,y)!=dock::Library)return {-1,-1,0};
    return {(x-r.x)*266/r.w,(y-r.y-26)*666/(r.h-26),0};
}
static int labBodyRow(float x,float y){
    auto p=labPanelPoint(x,y);
    if(!eal::rigged||p.y<42||p.y>=252||p.x<6||p.x>=260)return -1;
    return studioZones::row(2*int((p.y-42)/30)+(p.x>=133));
}
static int labObjectRow(float x,float y){
    auto p=labPanelPoint(x,y);
    if(p.y<324||p.y>=576)return -1;
    int i=labFirst+int((p.y-324)/36);
    return i<int(labObjects.size())?i:-1;
}
static bool labHandleDown(HWND hwnd,float x,float y){
    if(eal::selected<0||!eas::edit.tool)return false;
    for(int i=0;i<3;++i){
        auto h=eas::edit.handles[i];if(h.z!=1||std::hypot(x-h.x,y-h.y)>14)continue;
        labStart=labObjects[eal::selected].world;labAxis=i;labStartX=x;labStartY=y;labChanged=false;
        SetCapture(hwnd);return true;
    }
    return false;
}
static bool labMove(float x,float y){
    if(labRow>=0)return true;
    if(labAxis<0||eal::selected<0)return false;
    float dx=x-labStartX,dy=y-labStartY;
    float delta=(labAxis==0?dx:labAxis==1?-dy:(dy-dx)*.7071f)*(keys[VK_SHIFT]?.1f:1.f);
    if(!labChanged){if(std::abs(delta)<.01f)return true;labRecord();labChanged=true;}
    auto& o=labObjects[eal::selected];
    auto m=labStart;
    auto axis=[&](Vec& v)->float&{return labAxis==0?v.x:labAxis==1?v.y:v.z;};
    if(eas::edit.tool==1){
        auto r=dock::layout.get(dock::Viewport);
        float depth=lowpoly::dot(blank::sub(m.t,eas::camera.eye),eas::camera.forward());
        axis(m.t)+=delta*1.27414f*std::max(.05f,depth)/(r.h-58);
    }else if(eas::edit.tool==2){
        Vec angle{};axis(angle)=delta*.65f;
        for(auto v:{&m.x,&m.y,&m.z})*v=blank::rotate(*v,angle);
    }else{
        auto& v=labAxis==0?m.x:labAxis==1?m.y:m.z;
        float len=std::max(.00001f,std::sqrt(lowpoly::dot(v,v)));
        v=blank::mul(v,std::clamp(len*std::exp(delta*.009f),.02f,40.f)/len);
    }
    o.pose.local=blank::compose(eas::Rig::inverse(eal::parentFrame(labObjects,o.pose.parent)),m);
    return true;
}
static void labParent(int i,int parent){
    if(!eal::accepts(labObjects,i,parent)){easTell("VINCULO NO VALIDO");return;}
    auto& o=labObjects[i];if(parent==o.pose.parent)return;
    labRecord();
    auto local=blank::compose(eas::Rig::inverse(eal::parentFrame(labObjects,parent)),o.world);
    if(parent<-1)local.t={};
    o.pose={parent,local};
    easTell(parent==-1?"DESEMPARENTADO":"VINCULO ACTUALIZADO");
}
static bool labRelease(float x,float y){
    if(labAxis>=0){labMove(x,y);labAxis=-1;return true;}
    if(labRow>=0){
        int i=labRow;labRow=-1;
        int b=labBodyRow(x,y),target=labObjectRow(x,y);auto p=labPanelPoint(x,y);
        if(b>=0)labParent(i,-2-studioZones::driver(b));
        else if(target>=0&&target!=i)labParent(i,target);
        else if(p.y>=582&&p.y<=630)labParent(i,-1);
        return true;
    }
    if(labDrag<0)return false;
    bool click=labCard(x,y)==labDrag;
    if(click||inECC(x/683-1,1-y/372)){
        labRecord();
        if(labHover==labDrag&&labGhost)labObjects.push_back(std::move(*labGhost));
        else{labObjects.emplace_back();labObjects.back().asset=assetLibrary.entries[labDrag];}
        labObjects.back().faceCamera();
        labObjects.back().stream=particles::Emitter{};
        labObjects.back().pose.local.t=click?labDefault():labPosition(x,y);
        eas::edit.left=1;if(click)labSuppress=labDrag;
        labPick(int(labObjects.size())-1);labAtlasDirty=true;
    }
    labClearGhost();return true;
}
