// Instances own their library metadata. Refreshing or filtering cannot retarget them.
struct LabObject {
    library::Entry asset;
    Vec center{};
    std::vector<Vertex> mesh;
    std::vector<BYTE> picture;
    float ratio=1;
    bool marker=false;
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
static int labCell=0,labCols=0;
static void labClearGhost(){
    if(labGhost&&!labGhost->picture.empty())labAtlasDirty=true;
    labGhost.reset();labHover=labDrag=-1;
}
// Only store scene references and transforms. Triangle and texture caches are rebuilt on demand.
struct LabState {
    creator::Snapshot sample;
    eas::Draft rig;
    eas::Studio studio;
    eas::Editor editor;
    eas::Camera camera;
    std::string name;
    bool rigged;
    int animal,selected,scroll;
    std::optional<library::Entry> primary;
    std::vector<std::pair<library::Entry,Vec>> objects;
};
static eal::History<LabState> labHistory;
static LabState labCapture(){
    LabState state{labSample,labRig,eas::state,eas::edit,eas::camera,labName,eal::rigged,animalPreview,eal::selected,labScroll,{},{}};
    state.editor.release();state.editor.hoverPart=state.editor.hoverBone=-1;
    if(labPrimary)state.primary=labPrimary->asset;
    for(auto& o:labObjects)state.objects.emplace_back(o.asset,o.center);
    return state;
}
static void labRecord(){
    if(eal::active)labHistory.record(labCapture());
}
static void labUndo(bool redo){
    if(labDrag>=0||eas::edit.axis>=0||eas::edit.dragBone>=0||easLooking)return;
    auto state=labCapture();
    if(!labHistory.step(redo,state)){easTell(redo?"NADA QUE REHACER":"NADA QUE DESHACER");return;}
    labClearGhost();libraryAudio.stop();labSuppress=-1;
    labSample=std::move(state.sample);labRig=std::move(state.rig);
    eal::rigged=state.rigged;eas::draft=eal::rigged?&labRig:nullptr;
    eas::state=state.studio;eas::edit=state.editor;eas::camera=state.camera;
    labName=std::move(state.name);animalPreview=state.animal;
    eal::selected=state.selected;eal::hot=-1;labScroll=state.scroll;
    labPrimary.reset();labAtlasDirty=true;labObjects.clear();
    if(state.primary){labPrimary.emplace();labPrimary->asset=std::move(*state.primary);labPrimary->center={0,.9f,0};}
    for(auto& [asset,pos]:state.objects){
        labObjects.emplace_back();labObjects.back().asset=std::move(asset);labObjects.back().center=pos;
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
    easHistory.erase(-1);labRig={};labRig.motion.length=1.f;eas::draft=eal::rigged?&labRig:nullptr;
    eas::state={};eas::state.clip=-1;eas::edit={};eas::camera.selected=false;
    eas::state.tree();eal::selected=eal::hot=-1;labView.selected=size_t(-1);
}
static void prepareLab(){
    labPrevious=eas::state;labPreviousEdit=eas::edit;labPreviousRig=eas::draft;
    labAnimal=animalPreview;labScroll=0;labAtlasDirty=true;
    labSample={look,identityLook,modelExtra};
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
    labRecord();libraryAudio.stop();labPrimary.reset();labAtlasDirty=true;
    animalPreview=op==1?labAnimal:-1;
    if(op==1){
        labSample={look,identityLook,modelExtra};labName="MODELO DE ECC";eal::rigged=animalPreview<0;
    }else{
        auto& e=assetLibrary.entries[op-2];labName=e.name;
        eal::rigged=labCharacter(e,labSample);
        if(!eal::rigged){labPrimary.emplace();labPrimary->asset=e;labPrimary->center={0,.9f,0};}
    }
    labResetRig();eas::camera.frame(eal::rigged?appearance::stature(labSample.look):1.f);
}
static void labPick(int i){
    libraryAudio.stop();eal::selected=i;eas::camera.selected=false;eas::edit.clear();
    labView.selected=size_t(-1);
    if(i<0)return;
    labScroll=std::clamp(labScroll,std::max(0,i-5),i);
    for(auto k:labView.filtered)if(assetLibrary.entries[k].id==labObjects[i].asset.id){labView.selected=k;break;}
}
static void labRemove(){
    if(eal::selected<0)return;
    labRecord();labObjects.erase(labObjects.begin()+eal::selected);labPick(-1);eal::hot=-1;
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
static bool labRelease(float x,float y){
    if(labDrag<0)return false;
    bool click=labCard(x,y)==labDrag;
    if(click||inECC(x/683-1,1-y/372)){
        labRecord();
        if(labHover==labDrag&&labGhost)labObjects.push_back(std::move(*labGhost));
        else{labObjects.emplace_back();labObjects.back().asset=assetLibrary.entries[labDrag];}
        labObjects.back().center=click?labDefault():labPosition(x,y);
        if(click)labSuppress=labDrag;
        labPick(int(labObjects.size())-1);labAtlasDirty=true;
    }
    labClearGhost();return true;
}
