static std::string easNotice;
static float easNoticeEnd=0;
static void easTell(std::string s){easNotice=std::move(s);easNoticeEnd=identityClock+3;}
static void saveEasClip(){
    if(!eas::draft)return;
    auto path=easPath(),tmp=path;tmp+=L".tmp";
    std::ofstream out(tmp);eas::draft->write(out);out.close();
    if(!out||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        easTell("NO SE PUDO GUARDAR");return;
    }
    eas::draft->dirty=false;easTell("COPIA EAS GUARDADA");
}
static void restoreEasClip(HWND hwnd){
    if(!eas::draft||MessageBoxW(hwnd,L"Restaurar las claves y la jerarquia originales de este clip? Guarda para confirmar el cambio en disco.",L"EAS",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
    auto& a=eas::state;
    *eas::draft={};eas::draft->motion=identityCatalog->motions[a.clip];eas::draft->dirty=true;
    a.choose(a.clip,int(identityCatalog->motions.size()));a.folded.fill(false);a.tree();eas::camera.selected=false;
}
static void easTool(int index){
    eas::edit.tool=index;if(index)eas::camera.bones=true;
}
static void easSelect(int b,bool part=false){
    auto& a=eas::state;auto& e=eas::edit;
    if(!eas::draft||b<0||b>=eas::bones||eas::draft->rig.deleted[b])return;
    a.bone=b;e.clear();e.part=part?b:-1;eas::camera.selected=true;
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
static void easDropSound(int index,float time){
    auto& a=eas::state;
    if(index<0||index>=int(assetLibrary.entries.size())||!easMotion())return;
    auto& entry=assetLibrary.entries[index];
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
    track.sounds.push_back(std::move(sound));track.rebuild(easDuration());
    eas::edit.clear();eas::edit.sound=int(track.sounds.size())-1;
    studioAudio::message.clear();easTell(studioAudio::save()?"SONIDO AGREGADO":"ERROR AL GUARDAR AUDIO");
}
static void easDelete(){
    if(!eas::draft)return;
    auto& a=eas::state;auto& e=eas::edit;auto& d=*eas::draft;
    if(e.axis>=0||e.dragBone>=0||e.moving)return;
    a.playing=false;
    if(e.sound>=0){
        auto& track=studioAudio::track;
        if(e.sound<int(track.sounds.size())){
            track.sounds.erase(track.sounds.begin()+e.sound);track.rebuild(easDuration());
            if(!studioAudio::save())easTell("ERROR AL GUARDAR AUDIO");
        }
    }else if(e.key>=0)d.remove(a.bone,e.channel,e.key);
    else if(e.part>=0){d.rig.hidden[e.part]=true;d.dirty=true;eas::camera.selected=false;}
    else if(eas::camera.selected&&e.left==0){
        if(!a.bone){easTell("LA RAIZ ESTA PROTEGIDA");return;}
        d.rig.erase(a.bone);d.dirty=true;a.bone=0;eas::camera.selected=false;a.tree();
    }
    e.clear();
}
static bool easTimelineDown(HWND hwnd,float x,float y){
    auto& a=eas::state;auto& e=eas::edit;
    float duration=easDuration();
    if(!eas::draft||duration<=0)return false;
    e.clear();eas::camera.selected=false;
    int c=int((y-68)/29);
    if(y>=68&&y<155){
        auto& d=*eas::draft;int k=d.track(a.bone,c);
        if(k>=0){
            auto& keys=d.motion.tracks[k].keys;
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
        auto& sounds=studioAudio::track.sounds;float best=9;
        for(int j=0;j<int(sounds.size());++j){
            float delta=std::abs(112+624*e.position(sounds[j].start/duration)-x);
            if(delta<best){best=delta;e.sound=j;}
        }
        if(e.sound>=0){a.seek(sounds[e.sound].start,duration);return true;}
    }
    return false;
}
static void easViewportDown(HWND hwnd,float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    if(!eas::camera.bones||!eas::draft)return;
    if(e.tool&&eas::camera.selected){
        for(int i=0;i<3;++i){
            auto p=e.handles[i];
            if(p.z==1&&std::hypot(x-p.x,y-p.y)<13){
                e.axis=i;e.anchor=i==1?-y:x;a.playing=false;
                auto pose=eas::draft->sample(a.sampleTime(easDuration()));
                e.initial=eas::component(pose[a.bone],e.tool==1?1:e.tool==2?0:2);
                SetCapture(hwnd);return;
            }
        }
    }
    float best=12;int hit=-1;
    for(int b=0;b<eas::bones;++b){
        auto q=e.screen[b];if(q.z<0||q.z>1||eas::draft->rig.deleted[b])continue;
        int parent=eas::draft->rig.parent[b];
        float score=std::hypot(x-q.x,y-q.y);
        if(parent>=0){
            auto p=e.screen[parent];float dx=p.x-q.x,dy=p.y-q.y;
            float t=std::clamp(((x-q.x)*dx+(y-q.y)*dy)/std::max(1.f,dx*dx+dy*dy),0.f,1.f);
            if(p.z>=0&&p.z<=1)score=std::min(score,3+std::hypot(x-q.x-t*dx,y-q.y-t*dy));
        }
        if(score<best){best=score;hit=b;}
    }
    if(hit>=0)easSelect(hit);
    else{e.clear();eas::camera.selected=false;}
}
static bool easDrag(float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    if(!eas::draft)return false;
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
        e.key=eas::draft->put(a.bone,e.channel,a.time,value);return true;
    }
    return e.dragBone>=0||e.dragAsset>=0;
}
static bool easRelease(float x,float y){
    auto& e=eas::edit;auto& a=eas::state;
    int target=dock::layout.at(x,y);
    if(!eas::draft)return false;
    if(e.moving){
        auto& d=*eas::draft;
        int k=d.track(a.bone,e.channel);
        if(k>=0&&e.key>=0&&e.key<int(d.motion.tracks[k].keys.size())&&d.motion.tracks[k].keys[e.key].time!=e.keyTarget)
            e.key=d.retime(a.bone,e.channel,e.key,e.keyTarget);
    }else if(e.dragBone>=0){
        if(target==dock::Library){
            auto r=dock::layout.get(target);
            float local=(y-r.y-26)*666/(r.h-26);
            int row=int((local-40)/28)+a.scroll;
            int p=local>=578&&local<616?-1:local>=40&&local<572&&row>=0&&row<a.count?a.order[row]:-2;
            if(p>=-1&&p!=e.dragBone){
                if(eas::draft->rig.attach(e.dragBone,p)){
                    eas::draft->dirty=true;easSelect(e.dragBone);easTell(p<0?"DESEMPARENTADO":"VINCULO ACTUALIZADO");
                }else easTell("VINCULO NO VALIDO");
            }
        }
    }else if(e.dragAsset>=0){
        if(target==dock::Parts){
            auto r=dock::layout.get(target);
            if(y>=r.y+26)easDropSound(e.dragAsset,e.at(a.cursor(x,r))*easDuration());
        }
    }else if(e.axis<0)return false;
    e.release();return true;
}
