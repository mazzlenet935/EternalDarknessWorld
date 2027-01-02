static std::string easNotice;
static float easNoticeEnd=0;
static void easTell(std::string s){easNotice=std::move(s);easNoticeEnd=identityClock+3;}
static void easSelect(int b,bool part=false);
struct EasSnapshot {
    eas::Draft clip;
    int bone;
    std::vector<eas::Cue> events;
};
struct EasHistory {std::vector<EasSnapshot> past,future;};
static std::map<int,EasHistory> easHistory;
static EasSnapshot easCapture(){
    if(studioAudio::clip!=eas::state.clip)studioAudio::load();
    EasSnapshot snap{*eas::draft,eas::state.bone,{}};
    for(auto& sound:studioAudio::track.sounds)snap.events.push_back(sound);
    return snap;
}
static void labRecord();
static void labUndo(bool redo);
static void easRecord(){
    if(eal::active){labRecord();return;}
    if(!eas::draft)return;
    auto& h=easHistory[eas::state.clip];
    if(h.past.size()>=32)h.past.erase(h.past.begin());
    h.past.push_back(easCapture());h.future.clear();
}
static void easUndo(bool redo){
    if(eal::active){labUndo(redo);return;}
    auto& a=eas::state;auto& e=eas::edit;
    if(!eas::draft||e.dragSound||e.axis>=0||e.moving||e.dragBone>=0||e.dragAsset>=0)return;
    auto& h=easHistory[a.clip];
    auto& from=redo?h.future:h.past;
    auto& to=redo?h.past:h.future;
    if(from.empty()){easTell(redo?"NADA QUE REHACER":"NADA QUE DESHACER");return;}
    auto current=easCapture();
    auto& next=from.back();
    a.playing=false;studioAudio::stop();
    if(next.events!=current.events){
        eas::AudioTrack audio;
        for(auto& cue:next.events){
            eas::Sound s;static_cast<eas::Cue&>(s)=cue;
            if(!s.load()){easTell("AUDIO NO DISPONIBLE");return;}
            audio.sounds.push_back(std::move(s));
        }
        audio.rebuild(easDuration());std::swap(studioAudio::track,audio);
        if(!studioAudio::save()){std::swap(studioAudio::track,audio);easTell("ERROR DE AUDIO");return;}
    }
    to.push_back(std::move(current));
    *eas::draft=std::move(next.clip);a.bone=next.bone;from.pop_back();
    eas::draft->dirty=true;e.clear();e.release();a.tree();
    eas::camera.selected=false;
    if(e.left==0)easSelect(a.bone);
    easTell(redo?"REHECHO":"DESHECHO");
}
static void saveEasClip(HWND hwnd){
    if(!eas::draft)return;
    int i=eas::state.clip;
    auto choice=eternalDialog::selectRow(hwnd,L"EAS / Categoria de la animacion",
        {L"Movimiento",L"Combate  /  Solo en modo combate",L"Interaccion",L"Habilidad activa",L"Pasiva"});
    if(!choice)return;
    auto old=eas::draft->motion.kind;
    eas::draft->motion.kind=identity::MotionKind(choice-1);
    auto path=easPath(i),tmp=path;tmp+=L".tmp";
    std::ofstream out(tmp);eas::draft->write(out);out.close();
    if(!out||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        eas::draft->motion.kind=old;
        easTell("NO SE PUDO GUARDAR");return;
    }
    applySavedClip(i,eas::draft->motion);
    eas::draft->dirty=false;
    eas::state.filter=-1;eas::state.page=i/14;
    easTell(std::string("GUARDADA / ")+eas::draft->motion.category());
}
static void restoreEasClip(HWND hwnd){
    if(!eas::draft||gameNotice(hwnd,L"Restaurar las claves y la jerarquia originales de este clip? Guarda para confirmar el cambio en disco.",L"EAS",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
    auto& a=eas::state;
    easRecord();if(a.bone>=eas::base)a.bone=0;*eas::draft={};eas::draft->motion=originalClip(a.clip);eas::draft->dirty=true;
    a.choose(a.clip,int(identityCatalog->motions.size()));a.folded.fill(false);a.tree();eas::camera.selected=false;
}
static void easTool(int index){
    eas::edit.tool=index;if(index&&(!eal::active||eal::selected<0))eas::camera.bones=true;
}
static void easSelect(int b,bool part){
    int area=b;if(part)b=studioZones::driver(b);
    auto& a=eas::state;auto& e=eas::edit;
    if(!eas::draft||b<0||b>=eas::draft->rig.count||eas::draft->rig.deleted[b])return;
    if(eal::active)eal::selected=-1;
    a.bone=b;e.clear();e.part=part?area:-1;eas::camera.selected=true;
    if(!part){
        e.left=0;
        for(int p=eas::draft->rig.parent[b];p>=0;p=eas::draft->rig.parent[p])a.folded[p]=false;
        a.tree();
        for(int i=0;i<a.count;++i)if(a.order[i]==b){
            if(i<a.scroll)a.scroll=i;
            if(i>=a.scroll+a.rows)a.scroll=i-a.rows+1;
        }
    }
}
static void easDropSound(const library::Entry& entry,float time){
    auto& a=eas::state;
    if(!easMotion())return;
    if(studioAudio::clip!=a.clip)studioAudio::load();
    auto& track=studioAudio::track;
    if(track.sounds.size()>=16||easDuration()>120){easTell("LIMITE DE AUDIO");return;}
    a.seek(std::min(time,easDuration()-.00001f),easDuration());studioAudio::stop();
    eas::Sound sound;sound.start=a.time;sound.path=entry.path;
    if(entry.preview==library::Preview::Voice){
        auto& data=identityCatalog->voices[entry.index].sounds[entry.slot];
        if(!sound.decode(data)){easTell("VOZ NO COMPATIBLE");return;}
        auto folder=workshop::root/"eas-voices";
        std::error_code ec;std::filesystem::create_directories(folder,ec);
        sound.path=folder/(std::to_string(entry.index)+"-"+std::to_string(entry.slot)+".wav");
        std::ofstream out(sound.path,std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));out.close();
        if(!out){easTell("ERROR AL GUARDAR VOZ");return;}
    }else if(!sound.load()){easTell("AUDIO NO COMPATIBLE");return;}
    easRecord();track.sounds.push_back(std::move(sound));track.rebuild(easDuration());
    eas::camera.selected=false;eas::edit.clear();eas::edit.sound=int(track.sounds.size())-1;
    studioAudio::message.clear();easTell(studioAudio::save()?"SONIDO AGREGADO":"ERROR AL GUARDAR AUDIO");
}
static bool easImage(const std::filesystem::path& path){
    auto ext=library::lower(library::nameOf(path.extension()));
    for(auto type:{".png",".jpg",".jpeg",".jfif",".gif",".bmp",".tif",".tiff",".ico",".webp",".heic",".heif",".avif",".wdp",".jxr",".dds",".tga"})
        if(ext==type)return true;
    return false;
}
static void easChooseBackdrop(const std::filesystem::path& path,float x=0,float y=0){
    if(!eas::draft)return;
    if(!path.empty()&&!easBackdrop.load(path)){easTell("FORMATO DE IMAGEN NO DISPONIBLE");return;}
    if(path.empty())easBackdrop={};
    easRecord();eas::draft->background=library::nameOf(path);eas::draft->dirty=true;
    if(!path.empty()){
        auto& cam=eas::camera;auto& plane=eas::draft->plane;
        auto frame=dock::layout.get(dock::Viewport);
        auto forward=cam.forward();
        plane.right=cam.right();plane.up=lowpoly::unit(lowpoly::cross(forward,plane.right));
        float distance=std::clamp(lowpoly::dot(blank::sub(Vec{0,1,0},cam.eye),forward)+.4f,.5f,20.f);
        float scale=2*distance*std::tan(32.5f*eas::Camera::pi/180)/(frame.h-58);
        float dx=(x-frame.x-frame.w*.5f)*scale*(float(width)/height)*(744.f/1366);
        float dy=(frame.y+frame.h*.5f-3-y)*scale;
        plane.center=blank::add(blank::add(cam.eye,blank::mul(forward,distance)),
            blank::add(blank::mul(plane.right,dx),blank::mul(plane.up,dy)));
        plane.size=std::clamp(distance*.65f,.15f,4.f);
    }
    easTell(path.empty()?"IMAGEN RETIRADA":"IMAGEN 3D / POSICION Y TAMANO EN AJUSTES");
}
static void easDropMedia(const library::Entry& entry,float x,float y){
    int target=dock::layout.at(x,y);
    if(!eas::draft||target<0)return;
    auto r=dock::layout.get(target);
    if(r.folded||y<r.y+26)return;
    if(librarySound(entry)){
        if(target==dock::Parts)easDropSound(entry,eas::edit.at(eas::state.cursor(x,r))*easDuration());
        else easTell("SUELTA EL AUDIO EN LA LINEA DE TIEMPO");
    }else if(target==dock::Viewport)easChooseBackdrop(entry.path,x,y);
    else easTell("SUELTA LA IMAGEN EN LA VISTA 3D");
}
static void easFiles(HDROP files){
    struct Finish{HDROP files;~Finish(){DragFinish(files);}} finish{files};
    POINT pt{};
    if(!eas::state.active||!eas::draft||!DragQueryPoint(files,&pt))return;
    float x=1366.f*pt.x/std::max(1u,width),y=744.f*pt.y/std::max(1u,height);
    UINT count=DragQueryFileW(files,0xffffffff,nullptr,0);
    for(UINT i=0;i<std::min(count,16u);++i){
        wchar_t path[32768]{};
        if(!DragQueryFileW(files,i,path,32768))continue;
        library::Entry entry{};entry.path=path;
        easDropMedia(entry,x,y);
        if(dock::layout.at(x,y)==dock::Viewport)break;
    }
}
static void easDelete(){
    if(!eas::draft)return;
    auto& a=eas::state;auto& e=eas::edit;auto& d=*eas::draft;
    if(e.dragSound||e.axis>=0||e.dragBone>=0||e.moving)return;
    a.playing=false;
    if(e.sound>=0){
        auto& track=studioAudio::track;
        if(e.sound<int(track.sounds.size())){
            easRecord();track.sounds.erase(track.sounds.begin()+e.sound);track.rebuild(easDuration());
            if(!studioAudio::save())easTell("ERROR AL GUARDAR AUDIO");
        }
    }else if(!eal::active&&e.key>=0){easRecord();d.remove(a.bone,e.channel,e.key);}
    else if(e.part>=0){easRecord();if(gizmo::native(e.part)){
        int z=e.part-int(gizmo::HeadZone);d.hiddenAreas[z/64]|=uint64_t(1)<<(z%64);
    }else if(e.part<d.rig.count)d.rig.hidden[e.part]=true;d.dirty=true;eas::camera.selected=false;}
    else if(eas::camera.selected&&e.left==0){
        if(!a.bone){easTell("LA RAIZ ESTA PROTEGIDA");return;}
        easRecord();d.rig.erase(a.bone);d.dirty=true;a.bone=0;eas::camera.selected=false;a.tree();
    }
    e.clear();
}
static bool easTimelineDown(HWND hwnd,float x,float y){
    auto& a=eas::state;auto& e=eas::edit;
    float duration=easDuration();
    if(!eas::draft||duration<=0)return false;
    int previous=e.sound;
    e.clear();eas::camera.selected=false;
    int c=int((y-68)/29);
    if(y>=68&&y<155){
        auto& d=*eas::draft;int k=d.track(a.bone,c);
        if(k>=0){
            auto& keys=d.tracks(a.bone)[k].keys;
            float best=8;
            for(int i=0;i<int(keys.size());++i){
                float u=e.position(keys[i].time/duration),delta=std::abs(x-112-624*u);
                if(u>=0&&u<=1&&delta<best){best=delta;e.channel=c;e.key=i;}
            }
            if(e.key>=0){
                e.keyTarget=keys[e.key].time;a.seek(e.keyTarget,duration);
                e.moving=true;e.anchor=x;SetCapture(hwnd);return true;
            }
        }
    }else if(y>=156){
        if(studioAudio::clip!=a.clip)studioAudio::load();
        auto& sounds=studioAudio::track.sounds;
        std::vector<int> starts,interiors;
        for(int j=0;j<int(sounds.size());++j){
            auto& sound=sounds[j];
            float begin=112+624*e.position(sound.start/duration);
            float end=begin+624*e.zoom*sound.pcm.size()/(eas::hz*sound.speed*duration);
            if(std::abs(x-begin)<=5)starts.push_back(j);
            else if(x>begin&&x<=end)interiors.push_back(j);
        }
        auto& hits=starts.empty()?interiors:starts;
        if(!hits.empty()){
            auto it=std::find(hits.begin(),hits.end(),previous);
            e.sound=it==hits.end()?hits.back():*it;
            if(it!=hits.end()&&hits.size()>1&&y<162)e.sound=it==hits.begin()?hits.back():*(it-1);
            studioAudio::pending=sounds[e.sound];
            studioAudio::originX=x;studioAudio::originY=y;
            studioAudio::secondsPerPixel=duration/(624*e.zoom);
            studioAudio::moveCue=!starts.empty();
            studioAudio::stop();studioAudio::message.clear();easNotice.clear();
            a.seek(sounds[e.sound].start,duration);
            e.dragSound=true;SetCapture(hwnd);return true;
        }
    }
    return false;
}
static int easHitBone(float x,float y){
    auto& e=eas::edit;
    float best=12;int hit=-1;
    for(int b=0;b<eas::draft->rig.count;++b){
        if(eas::draft->rig.deleted[b])continue;
        auto q=e.screen[b];float score=q.z>=0&&q.z<=1?std::hypot(x-q.x,y-q.y):1e9f;
        if(eal::visible[b]){
            q=eal::lineA[b];auto p=eal::lineB[b];float dx=p.x-q.x,dy=p.y-q.y;
            float t=std::clamp(((x-q.x)*dx+(y-q.y)*dy)/std::max(1.f,dx*dx+dy*dy),0.f,1.f);
            score=std::min(score,3+std::hypot(x-q.x-t*dx,y-q.y-t*dy));
        }
        if(score<best){best=score;hit=b;}
    }
    return hit;
}
static void easViewportDown(HWND hwnd,float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    if(!eas::draft)return;
    if(eas::camera.bones&&e.tool&&eas::camera.selected){
        for(int i=0;i<3;++i){
            auto p=e.handles[i];
            if(p.z==1&&std::hypot(x-p.x,y-p.y)<13){
                e.axis=i;e.anchor=i==1?-y:x;a.playing=false;
                auto pose=eal::active?eal::rigEditor.current()[a.bone]:eas::draft->joint(a.bone,a.sampleTime(easDuration()));
                e.initial=eas::component(pose,e.tool==1?1:e.tool==2?0:2);
                SetCapture(hwnd);return;
            }
        }
    }
    int hit=eas::camera.bones?easHitBone(x,y):-1;
    if(hit<0&&e.hoverPart>=0){easSelect(e.hoverPart,true);e.left=1;return;}
    if(hit>=0)easSelect(hit);
    else{e.clear();eas::camera.selected=false;}
}
static bool easDrag(float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    if(!eas::draft)return false;
    if(e.dragSound){
        auto r=dock::layout.get(dock::Parts);
        float dx=(x-r.x)*756/r.w-studioAudio::originX;
        float dy=(y-r.y-26)*193/(r.h-26)-studioAudio::originY;
        auto& sound=studioAudio::track.sounds.at(e.sound);
        studioAudio::pending=std::hypot(dx,dy)<2?static_cast<const eas::Cue&>(sound):
            sound.drag(studioAudio::moveCue,dx,dy,studioAudio::secondsPerPixel,easDuration());
        a.seek(studioAudio::pending.start,easDuration());
        return true;
    }
    if(e.moving){
        auto r=dock::layout.get(dock::Parts);
        float local=(x-r.x)*756/r.w;
        if(std::abs(local-e.anchor)>1.f){
            e.keyTarget=e.at(a.cursor(x,r))*easDuration();a.seek(e.keyTarget,easDuration());
        }
        return true;
    }
    if(e.axis>=0&&e.tool){
        float delta=((e.axis==1?-y:x)-e.anchor)*(keys[VK_SHIFT]?.1f:1.f);
        Vec value=e.initial;
        auto& v=e.axis==0?value.x:e.axis==1?value.y:value.z;
        v+=delta*(e.tool==1?.025f:e.tool==2?.65f:.007f);
        v=e.tool==3?std::clamp(v,.05f,5.f):std::clamp(v,-720.f,720.f);
        e.channel=e.tool==1?1:e.tool==2?0:2;
        if(!e.axisChanged){if(delta==0)return true;easRecord();e.axisChanged=true;}
        if(eal::active){
            eal::rigEditor.change(eas::draft->rig,eal::origins,a.bone,e.channel,value);
            eas::draft->dirty=true;
        }else e.key=eas::draft->put(a.bone,e.channel,a.time,value);
        return true;
    }
    return e.dragBone>=0||e.dragAsset>=0;
}
static bool easRelease(float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    int target=dock::layout.at(x,y);
    if(!eas::draft)return false;
    if(e.dragSound){
        easDrag(x,y);
        auto& track=studioAudio::track;
        auto& cue=static_cast<eas::Cue&>(track.sounds.at(e.sound));
        if(cue!=studioAudio::pending){
            easRecord();cue=studioAudio::pending;
            track.rebuild(easDuration());
            if(!studioAudio::save())easTell("ERROR AL GUARDAR AUDIO");
        }
    }else if(e.moving){
        auto& d=*eas::draft;
        int k=d.track(a.bone,e.channel);
        if(k>=0&&e.key>=0&&e.key<int(d.tracks(a.bone)[k].keys.size())&&d.tracks(a.bone)[k].keys[e.key].time!=e.keyTarget)
            {easRecord();e.key=d.retime(a.bone,e.channel,e.key,e.keyTarget);}
    }else if(e.dragBone>=0){
        if(target==dock::Library){
            auto r=dock::layout.get(target);
            float local=(y-r.y-26)*666/(r.h-26);
            int row=int((local-40)/28)+a.scroll;
            int p=local>=578&&local<616?-1:local>=40&&local<572&&row>=0&&row<a.count?a.order[row]:-2;
            if(p>=-1&&p!=e.dragBone){
                auto trial=eas::draft->rig;
                if(trial.attach(e.dragBone,p)){
                    if(eas::draft->rig.parent[e.dragBone]!=p){easRecord();eas::draft->rig=std::move(trial);}
                    eas::draft->dirty=true;easSelect(e.dragBone);easTell(p<0?"DESEMPARENTADO":"VINCULO ACTUALIZADO");
                }else easTell("VINCULO NO VALIDO");
            }
        }
    }else if(e.dragAsset>=0){
        if(e.dragAsset<int(assetLibrary.entries.size()))easDropMedia(assetLibrary.entries[e.dragAsset],x,y);
    }else if(e.axis<0)return false;
    e.release();return true;
}

static void easRename(HWND hwnd,int b){
    if(!eas::draft)return;
    auto& rig=eas::draft->rig;
    auto name=rig.name(b);
    if(!libraryPrompt(hwnd,L"Renombrar hueso",name)||name==rig.name(b))return;
    if(name.size()>64||name.find_first_not_of(" \t")==std::string::npos){easTell("NOMBRE NO VALIDO");return;}
    easRecord();rig.aliases[b]=name;eas::draft->dirty=true;
}
static bool easContext(HWND hwnd,int mx,int my){
    if(!eas::draft)return false;
    auto& a=eas::state;auto& e=eas::edit;auto& rig=eas::draft->rig;
    float x=1366.f*mx/std::max(1u,width),y=744.f*my/std::max(1u,height);
    int panel=dock::layout.at(x,y);
    if(panel<0)return false;
    auto r=dock::layout.get(panel);
    if(r.folded||y<r.y+26)return false;
    float v=(y-r.y-26)/(r.h-26);
    if(panel==dock::Library){
        float local=v*666;
        if(e.left==0){
            a.tree();int row=int((local-40)/28);
            if(local<40||row>=a.rows||row+a.scroll>=a.count)return false;
            easSelect(a.order[row+a.scroll]);
        }else if(e.left==1){
            if(eal::active)return false;
            int j=int((local-44)/29);
            int z=studioZones::row(j);if(local<44||z<0||rig.deleted[studioZones::driver(z)])return false;
            easSelect(z,true);
        }else return false;
    }else if(panel==dock::Viewport&&eas::camera.bones){
        int hit=-1;float best=10;
        for(int i=0;i<rig.count;++i){
            auto q=e.screen[i];float d=std::hypot(q.x-x,q.y-y);
            if(!rig.deleted[i]&&q.z>=0&&q.z<=1&&d<best){best=d;hit=i;}
        }
        if(hit<0)return false;
        easSelect(hit);
    }else if(!eal::active&&panel==dock::Parts){
        if(v*193<68||!easTimelineDown(hwnd,(x-r.x)*756/r.w,v*193))return false;
        e.release();if(GetCapture()==hwnd)ReleaseCapture();
    }else return false;
    int b=a.bone;
    HMENU menu=CreatePopupMenu();
    if(!menu)return true;
    if(panel!=dock::Parts&&e.part<0){
        auto title=library::Catalog::utf(rig.name(b)).wstring();
        AppendMenuW(menu,MF_STRING|MF_GRAYED,0,title.c_str());
        AppendMenuW(menu,MF_STRING,1,L"Crear hueso hijo");
        AppendMenuW(menu,MF_STRING,2,L"Renombrar\tF2");
        AppendMenuW(menu,MF_STRING|(rig.parent[b]<0?MF_GRAYED:0),3,L"Desemparentar");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    }
    bool protect=panel!=dock::Parts&&e.part<0&&!b;
    if(panel!=dock::Parts||e.sound<0)AppendMenuW(menu,MF_STRING|(protect?MF_GRAYED:0),4,L"Eliminar\tDel");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,5,L"Deshacer\tCtrl+Z");
    AppendMenuW(menu,MF_STRING,6,L"Rehacer\tCtrl+X");
    POINT pt{mx,my};ClientToScreen(hwnd,&pt);
    UINT op=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);
    DestroyMenu(menu);
    if(op==1){
        if(rig.count>=eas::bones){easTell("LIMITE DE HUESOS");return true;}
        easRecord();int child=rig.create(b);eas::draft->dirty=true;
        easSelect(child);easTool(1);a.playing=false;
    }else if(op==2)easRename(hwnd,b);
    else if(op==3){easRecord();rig.attach(b,-1);eas::draft->dirty=true;easSelect(b);}
    else if(op==4)easDelete();
    else if(op==5||op==6)easUndo(op==6);
    return true;
}
