namespace gallery {
constexpr size_t columns=64;
static size_t focus=size_t(-1),revision=0;
static std::map<size_t,std::vector<Vertex>> samples;
static std::vector<size_t> nearby;
static Vec position(size_t i){
    return {.5f+(int(i%columns)-31)*3.f,5.f,4.f+float(i/columns)*3.5f};
}
static void visit(HWND hwnd){
    if(!selectedLibraryEntry()||!activeWorld)return;
    auto p=position(libraryView.selected);
    closeLibrary(hwnd);
    activeWorld->player={p.x,p.y,p.z-1.85f};
    activeWorld->resetJump();cameraRig.ready=false;yaw=0;pitch=.14f;
    cameraMode=fluid::CameraMode::First;cancelHands();
}
static void inspect(HWND hwnd){
    if(focus>=assetLibrary.entries.size()||revision!=libraryRevision)return;
    auto& e=assetLibrary.entries[focus];
    if(librarySound(e)){libraryAudio.stop();playLibrarySound(&e);return;}
    auto id=e.resourceId;
    cancelHands();openLibrary(hwnd);
    libraryView.category=library::All;libraryView.query=id;libraryView.update(assetLibrary);
}
static void thumbnail(std::vector<Vertex>& out,const std::filesystem::path& path){
    auto ext=library::lower(library::nameOf(path.extension()));
    if(ext!=".png"&&ext!=".bmp"&&ext!=".jpg"&&ext!=".jpeg"&&ext!=".webp"&&ext!=".gif"&&ext!=".tiff")return;
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    struct Guard{HRESULT h;~Guard(){if(SUCCEEDED(h))CoUninitialize();}} guard{hr};
    try{
        ComPtr<IWICImagingFactory> factory;ck(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        ComPtr<IWICBitmapDecoder> decoder;ck(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder));
        ComPtr<IWICBitmapFrameDecode> frame;ck(decoder->GetFrame(0,&frame));
        UINT w=0,h=0;ck(frame->GetSize(&w,&h));if(!w||!h||w>32768||h>32768)return;
        float ratio=24.f/std::max(w,h);w=std::max(1u,UINT(w*ratio));h=std::max(1u,UINT(h*ratio));
        ComPtr<IWICBitmapScaler> scale;ck(factory->CreateBitmapScaler(&scale));ck(scale->Initialize(frame.Get(),w,h,WICBitmapInterpolationModeFant));
        ComPtr<IWICFormatConverter> rgba;ck(factory->CreateFormatConverter(&rgba));ck(rgba->Initialize(scale.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        BYTE data[24*24*4];ck(rgba->CopyPixels(nullptr,4*w,sizeof data,data));
        for(UINT j=0;j<h;++j)for(UINT i=0;i<w;++i){
            auto pixel=data+4*(i+j*w);
            if(pixel[3]>80)rect(out,float(i),-float(j),1,1,{pixel[0]/255.f,pixel[1]/255.f,pixel[2]/255.f});
        }
    }catch(...){out.clear();}
}
static void build(std::vector<Vertex>& mesh,const library::Entry& e,const lowpoly::Catalog& catalog){
    using P=library::Preview;
    mesh.clear();
    if(e.preview==P::Item)itemIcon(mesh,int(e.index),0,1,1,1);
    else if(e.preview==P::Material)materialPreview(mesh,int(e.index),1.f,true);
    else if(e.category==library::WorldAssets&&e.slot==10&&e.index<building::Count){
        building::Plan plan;plan.type=int(e.index);plan.p={0,0,0};
        for(auto& part:building::templateParts(plan.type))drawBuildPart(mesh,plan,part,true,{});
    }else if(e.category==library::WorldAssets&&e.slot==11&&e.index<3)
        atelier::station(mesh,int(e.index),{0,0,0},false);
    else if(librarySound(e)){
        for(int i=-3;i<=3;++i)box(mesh,{i*.15f,0,0},{.09f,.25f+.65f*std::abs(std::cos(i*1.25f)),.12f},{.42f,.9f,.82f});
    }else if(e.preview!=P::None||e.path.extension()==".edmodel"||e.path.extension()==".edscene")
        libraryModel(mesh,e,catalog,1.f,true);
    else thumbnail(mesh,e.path);
    if(mesh.empty()){
        box(mesh,{0,0,0},{.68f,.94f,.12f},{.23f,.33f,.49f});
        for(int i=0;i<3;++i)box(mesh,{0,.29f+i*.16f,0},{.45f,.045f,.16f},{.92f,.77f,.45f});
    }
    Vec lo{1e8f,1e8f,1e8f},hi{-1e8f,-1e8f,-1e8f};
    for(auto& q:mesh){
        lo.x=std::min(lo.x,q.x);lo.y=std::min(lo.y,q.y);lo.z=std::min(lo.z,q.z);
        hi.x=std::max(hi.x,q.x);hi.y=std::max(hi.y,q.y);hi.z=std::max(hi.z,q.z);
    }
    float scale=1.42f/std::max({.01f,hi.x-lo.x,hi.y-lo.y,hi.z-lo.z});
    for(auto& q:mesh){
        q.x=(q.x-(lo.x+hi.x)*.5f)*scale;q.y=(q.y-lo.y)*scale+.28f;
        q.z=(q.z-(lo.z+hi.z)*.5f)*scale;q.ui=0;
    }
}
static void draw(std::vector<Vertex>& v,const World& world,const lowpoly::Catalog& catalog){
    if(revision!=libraryRevision){samples.clear();revision=libraryRevision;}
    nearby.clear();focus=size_t(-1);
    std::vector<std::pair<float,size_t>> visible;
    auto f=fluid::lookDirection(yaw,pitch);
    float best=4.5f;
    for(size_t i=0;i<assetLibrary.entries.size();++i){
        auto p=position(i);float dx=p.x-world.player.x,dz=p.z-world.player.z;
        float d=std::hypot(dx,dz);
        if(d>47)continue;
        auto& e=assetLibrary.entries[i];
        Color c{.19f+.05f*(e.category%5),.38f+.08f*(e.category%4),.65f-.06f*(e.category%6)};
        float along=dx*f.x+dz*f.z;
        float score=d+2*std::abs(dx*f.z-dz*f.x);
        if(along>0&&score<best){focus=i;best=score;}
        box(v,p,{1.85f,.16f,1.85f},{.065f,.085f,.125f});
        box(v,{p.x,5.16f,p.z},{1.76f,.045f,1.76f},c);
        if(d<13)visible.emplace_back(d,i);
    }
    std::sort(visible.begin(),visible.end());
    int budget=2;
    for(auto it=samples.begin();it!=samples.end();){
        auto p=position(it->first);
        if(std::hypot(p.x-world.player.x,p.z-world.player.z)>14)it=samples.erase(it);else ++it;
    }
    for(auto [d,i]:visible){
        auto p=position(i);auto& e=assetLibrary.entries[i];
        if(d<7)nearby.push_back(i);
        if(i==focus)box(v,{p.x,5.21f,p.z},{1.57f,.03f,1.57f},{1,.74f,.31f});
        if(!samples.contains(i)&&budget>0){build(samples[i],e,catalog);--budget;}
        else if(i==focus&&e.preview==library::Preview::Motion&&samples.contains(i))build(samples[i],e,catalog);
        auto it=samples.find(i);if(it==samples.end()||v.size()>650000)continue;
        for(auto q:it->second){q.x+=p.x;q.y+=p.y;q.z+=p.z;v.push_back(q);}
    }
}
static void labels(std::vector<Vertex>& v,float aspect,XMMATRIX vp){
    Color jade{.45f,.94f,.84f},gold{1,.79f,.43f},white{.94f,.97f,1};
    for(auto i:nearby){
        auto p=position(i);auto q=XMVector4Transform(XMVectorSet(p.x,7,p.z,1),vp);
        float w=XMVectorGetW(q);if(w<.1f)continue;
        float x=XMVectorGetX(q)/w,y=XMVectorGetY(q)/w;
        if(std::abs(x)>.91f||std::abs(y)>.85f)continue;
        auto& e=assetLibrary.entries[i];auto name=e.name.substr(0,22);
        rect(v,x-.12f,y,.24f,.063f,{.026f,.05f,.08f});
        text(v,name.c_str(),x-.112f,y-.013f,std::min(.005f,.218f*aspect/(6*std::max(size_t(1),name.size()))),aspect,i==focus?gold:white);
    }
    if(focus>=assetLibrary.entries.size()){
        centered(v,"DEBUG / F11 BUSCAR / F7 IR AL ASSET SELECCIONADO",.81f,.007f,aspect,jade);return;
    }
    auto& e=assetLibrary.entries[focus];
    rect(v,-.45f,.94f,.9f,.213f,{.025f,.043f,.073f});
    centered(v,e.name.substr(0,40).c_str(),.90f,.008f,aspect,gold);
    centered(v,(assetLibrary.title(e.category)+" / "+e.resourceId).c_str(),.826f,.0057f,aspect,jade);
    centered(v,(gameControls::label('E')+(librarySound(e)?" REPRODUCIR":" INSPECCIONAR")).c_str(),.769f,.0057f,aspect,white);
}
}
