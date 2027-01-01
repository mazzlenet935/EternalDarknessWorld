static void labBuild(LabObject& obj,const lowpoly::Catalog& catalog){
    auto& mesh=obj.mesh;
    if(obj.asset.preview==library::Preview::Motion)mesh.clear();
    if(!mesh.empty())return;
    if(obj.emitter()){
        const auto& cfg=obj.asset.emitter.value;
        Vec tint=particles::palette[cfg[particles::Tint]];
        Color ink{tint.x,tint.y,tint.z};
        auto edge=[&](int k,float scale){
            float a=k*.19634954f,r=scale*.01f*cfg[particles::Radius];
            return Vec{r*std::cos(a),r*std::sin(a),0};
        };
        for(int k=0;k<32;++k){
            tri(mesh,{},edge(k+1,.82f),edge(k,.82f),shade(ink,.38f));
            quad(mesh,edge(k,.82f),edge(k+1,.82f),edge(k+1,1),edge(k,1),ink);
        }
        return;
    }
    const auto& e=obj.asset;
    using library::Preview;
    auto path=e.previewPath.empty()?e.path:e.previewPath;
    creator::Snapshot sample;
    float size=.72f;
    if(labCharacter(e,sample)){
        static AvatarCache cache;static World mannequin;
        eal::capturing=true;eal::layerStart=0;
        renderAvatar(mesh,mannequin,false,catalog,sample.look,sample.identity,cache,true,nullptr,0,nullptr,adventure::Empty,adventure::Empty,true,&sample.extra);
        eal::capturing=false;
        if(e.preview==Preview::Hair||e.preview==Preview::Cloth||e.preview==Preview::Part||e.preview==Preview::Face)
            mesh.erase(mesh.begin(),mesh.begin()+std::min(mesh.size(),eal::layerStart));
        else size=1.45f;
        if(e.preview==Preview::Motion&&!mesh.empty()){
            for(auto& p:mesh){p.x*=.77f;p.y=p.y*.77f-.68f;p.z*=.77f;p.ui=0;}
            return;
        }
    }else if(e.path.extension()==".edscene"){
        architecture::Piece piece;
        if(loadScenePiece(e.path,piece))for(auto& q:piece.boxes)
            box(mesh,{(q.lo.x+q.hi.x)/32.f,(q.lo.y+q.hi.y)/32.f,(q.lo.z+q.hi.z)/32.f},
                {(q.hi.x-q.lo.x)/16.f,(q.hi.y-q.lo.y)/16.f,(q.hi.z-q.lo.z)/16.f},voxelColor(piece.material));
    }else if(e.preview==Preview::Item){
        itemIcon(mesh,int(e.index),-.5f,.5f,1,1);
        for(size_t i=0;i<mesh.size();++i)mesh[i].z=float(i/6)*.001f;
    }else if(e.preview==Preview::Material){
        materialPreview(mesh,int(e.index),1,true);
    }else if(easImage(path)){
        EasBackdrop image;
        if(image.load(path)&&!image.frames.empty()){
            obj.ratio=float(image.width)/image.height;
            obj.picture.resize(256*256*4);
            for(UINT y=0;y<256;++y)for(UINT x=0;x<256;++x)
                memcpy(&obj.picture[4*(y*256+x)],&image.frames[0][4*((y*image.height/256)*image.width+x*image.width/256)],4);
            labAtlasDirty=true;
            eas::Plane plane;plane.center={};plane.size=1;
            auto corners=plane.corners(obj.ratio);
            for(int k:{0,1,2,0,2,3}){
                auto p=corners[k];mesh.push_back({p.x,p.y,p.z,float(k==1||k==2),float(k>=2),1,0,-12});
            }
        }
    }
    if(mesh.empty()){
        obj.marker=true;
        if(librarySound(e)){
            for(int i=-6;i<=6;++i)box(mesh,{i*.05f,-.06f-.135f*std::abs(std::cos(i*1.1f)),0},{.031f,.12f+.27f*std::abs(std::cos(i*1.1f)),.04f},{.18f,.78f,.71f});
        }else{
            box(mesh,{0,-.16f,0},{1,.32f,.04f},{.08f,.17f,.23f});
            std::string name=e.name.substr(0,17);
            text(mesh,name.c_str(),.027f*name.size(),.035f,.009f,1,{.85f,.79f,.48f});
            for(size_t i=36;i<mesh.size();++i){mesh[i].x=-mesh[i].x;mesh[i].z=.022f;}
        }
    }
    Vec lo{1e8f,1e8f,1e8f},hi{-1e8f,-1e8f,-1e8f};
    for(auto& q:mesh){
        lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)};
        hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)};
    }
    float scale=size/std::max({.001f,hi.x-lo.x,hi.y-lo.y,hi.z-lo.z});
    for(auto& q:mesh){
        q.x=(q.x-(hi.x+lo.x)*.5f)*scale;q.y=(q.y-(hi.y+lo.y)*.5f)*scale;
        q.z=(q.z-(hi.z+lo.z)*.5f)*scale;q.ui=0;
    }
}
static void labDraw(Renderer& renderer,std::vector<Vertex>& v,const lowpoly::Catalog& catalog){
    float x=(mouseX+1)*683,y=(1-mouseY)*372;
    bool view=inECC(mouseX,mouseY)&&!easLooking;
    int card=labDrag>=0?labDrag:labCard(x,y);
    if(card!=labSuppress)labSuppress=-1;
    if(card==labSuppress&&labDrag<0)card=-1;
    if(card!=labHover){
        if(labGhost&&!labGhost->picture.empty())labAtlasDirty=true;
        labGhost.reset();labHover=card;
        if(card>=0){labGhost.emplace();labGhost->asset=assetLibrary.entries[card];}
    }
    if(labGhost){labGhost->faceCamera();labGhost->pose.local.t=view?labPosition(x,y):labDefault();}
    std::vector<LabObject*> objects;
    for(auto& o:labObjects)objects.push_back(&o);
    if(labPrimary)objects.push_back(&*labPrimary);
    if(labGhost)objects.push_back(&*labGhost);
    for(auto* o:objects)o->world=blank::compose(eal::parentFrame(labObjects,o->pose.parent),o->pose.local);
    int pictures=0;
    for(auto o:objects){labBuild(*o,catalog);if(!o->picture.empty())++pictures;}
    // Pool image planes into the existing library texture slot.
    if(labAtlasDirty&&pictures){
        labCols=int(std::ceil(std::sqrt(double(pictures))));
        labCell=std::clamp(2048/labCols,1,256);
        int side=labCell*labCols,slot=0;
        std::vector<BYTE> pixels(size_t(side)*side*4);
        for(auto o:objects)if(!o->picture.empty()){
            for(int j=0;j<labCell;++j)for(int i=0;i<labCell;++i){
                size_t index=(slot/labCols*labCell+j)*side+slot%labCols*labCell+i;
                memcpy(&pixels[4*index],&o->picture[4*((j*256/labCell)*256+i*256/labCell)],4);
            }
            ++slot;
        }
        try{renderer.uploadImage(pixels,side,side);easBackdrop.displayed=-1;++libraryRevision;labAtlasDirty=false;}
        catch(...){easTell("ERROR DE TEXTURA");return;}
    }
    eal::hot=-1;labDistance=1e9f;
    Vec ray=view?labRay(x,y):Vec{};
    if(!labEmitterSelected()&&dock::layout.at(x,y)==dock::Inspector){
        auto r=dock::layout.get(dock::Inspector);
        float row=(y-r.y-26)*440/(r.h-26)-109;
        if(!r.folded&&row>=0&&row<186&&std::fmod(row,31.f)<28)eal::hot=labScroll+int(row/31);
        if(eal::hot>=int(labObjects.size()))eal::hot=-1;
    }
    if(dock::layout.at(x,y)==dock::Library&&eas::edit.left==1){
        int row=labObjectRow(x,y);if(row>=0)eal::hot=row;
    }
    if(view)for(int i=0;i<int(objects.size());++i){
        auto& o=*objects[i];if(labGhost&& &o==&*labGhost)continue;
        if(o.emitter()&&!particles::visible(o.world,eas::camera.eye))continue;
        auto point=[&](size_t j){auto& p=o.mesh[j];return blank::point(o.world,{p.x,p.y,p.z});};
        for(size_t k=0;k+2<o.mesh.size();k+=3){
            float d=eas::rayFace(eas::camera.eye,ray,point(k),point(k+1),point(k+2));
            if(d>0&&d<labDistance){labDistance=d;eal::hot=i<int(labObjects.size())?i:-2;}
        }
    }
    size_t sparkBudget=2048;
    int slot=0;
    for(int i=0;i<int(objects.size());++i){
        auto& o=*objects[i];bool ghost=labGhost&& &o==&*labGhost;
        bool selected=(i<int(labObjects.size())&&i==eal::selected)||(labPrimary&& &o==&*labPrimary&&eal::selected==-2);
        float glow=selected?.14f+.24f*eas::pulse(identityClock):ghost||i==eal::hot||(eal::hot==-2&&labPrimary&& &o==&*labPrimary)?.24f:0;
        if(o.emitter()){
            const auto& cfg=o.asset.emitter;
            o.stream.tick(cfg,o.world,identityClock,sparkBudget);
            Vec color=particles::palette[cfg.value[particles::Tint]];
            Vec right=eas::camera.right(),up=lowpoly::cross(eas::camera.forward(),right);
            for(auto& spark:o.stream.live){
                float fade=1-spark.age/(.1f*cfg.value[particles::Lifetime]);
                float halfSize=.005f*cfg.value[particles::Size]*fade;
                Vec a=blank::mul(right,halfSize),b=blank::mul(up,halfSize);
                quad(v,blank::add(spark.p,a),blank::add(spark.p,b),blank::sub(spark.p,a),blank::sub(spark.p,b),
                    shade({color.x,color.y,color.z},.55f+.45f*fade));
            }
            if(!particles::visible(o.world,eas::camera.eye))continue;
        }
        for(auto p:o.mesh){
            Vec q=blank::point(o.world,{p.x,p.y,p.z});p.x=q.x;p.y=q.y;p.z=q.z;
            if(p.material==-12){
                p.r=(slot%labCols*labCell+.5f+p.r*(labCell-1))/(labCell*labCols);
                p.g=(slot/labCols*labCell+.5f+p.g*(labCell-1))/(labCell*labCols);
                p.b=1+glow;
            }else if(p.material>=0||p.material==-14){p.r+=glow*.42f;p.g+=glow;p.b+=glow;}
            else p.fabricU=glow;
            v.push_back(p);
        }
        if(!o.picture.empty())++slot;
    }
}
