auto& studio=eas::state;
auto& editor=eas::edit;
auto motion=easMotion();
float duration=easDuration(),shine=eas::pulse(identityClock);
auto tabs=[&](bool left,float width,const char* one,const char* two,const char* three){
    for(int k=0;k<3;++k)button(5+k*width,4,width-3,29,k==0?one:k==1?two:three,[k,left](HWND){
        auto& e=eas::edit;
        if(left){e.left=k;e.clear();eas::camera.selected=false;}
        else{e.right=k;if(k==1){refreshLibrary();e.libraryPage=0;e.folder=-1;}}
    },(left?editor.left:editor.right)==k);
};
if(id==dock::Library){
    tabs(true,86,"HUESOS","PARTES","MALLAS");
    if(editor.left==1){
        for(int j=0;j<int(std::size(eas::parts));++j){
            int b=eas::parts[j];
            bool hidden=eas::draft&&eas::draft->rig.hidden[b];
            button(10,44+j*38,245,34,std::string(hidden?"+  ":"")+eas::partNames[j],[b](HWND){
                if(eas::draft&&eas::draft->rig.hidden[b]){
                    eas::draft->rig.hidden[b]=false;eas::draft->dirty=true;
                }
                easSelect(b,true);
            },editor.part==b);
        }
        label(10,520,245,25,"DEL  /  QUITAR PARTE",muted,true);
        label(10,550,245,25,"+  /  RESTAURAR",muted,true);
        return;
    }
    if(editor.left==2){
        label(10,40,245,26,"MAPAS UV / SASTRERIA",cyan,true);
        for(int k=0;k<tailor::Shapes;++k)
            button(9,72+34*k,248,30,std::string("UV  /  ")+tailor::labels[k],[k](HWND){eas::edit.uv=k;},editor.uv==k);
        fill(12,300,240,200,black);
        std::array<bool,tailor::N> cells{};
        for(auto& f:tailor::surface(easCatalog.bodies[look.body],editor.uv))
            if(f.cell>=0&&f.cell<tailor::N)cells[f.cell]=true;
        for(int j=0;j<tailor::N;++j)if(cells[j]){
            float x=12+2.5f*(j%tailor::W),y=300+2.5f*(j/tailor::W);
            fill(x,y,2.5f,2.5f,shade(cyan,((j%tailor::W/6+j/tailor::W/6)%2)?.68f:.46f));
        }
        label(10,510,245,26,"96 X 80  /  ISLAS UV",muted,true);
        return;
    }
    studio.tree();
    for(int row=0;row<studio.rows&&row+studio.scroll<studio.count;++row){
        int b=studio.order[row+studio.scroll];
        float y=40.f+28*row,x=8.f+8*std::min(10,studio.depth[b]);
        bool branch=false;
        if(eas::draft)for(int j=0;j<eas::bones;++j)
            if(!eas::draft->rig.deleted[j]&&eas::draft->rig.parent[j]==b)branch=true;
        if(x>8){fill(x-6,y-2,1,16,head);fill(x-6,y+13,6,1,head);}
        if(branch)button(x,y,24,25,studio.folded[b]?"+":"-",[b](HWND){
            auto& s=eas::state;s.folded[b]=!s.folded[b];s.tree();
        });
        else fill(x+9,y+10,5,5,muted);
        button(x+26,y,230-x,25,blank::bones[b].name,[b](HWND hwnd){
            easSelect(b);if(b){eas::edit.dragBone=b;SetCapture(hwnd);}
        },studio.bone==b&&eas::camera.selected);
    }
    fill(9,578,248,38,editor.dragBone>=0?Color{.12f,.31f,.31f}:black);
    label(10,578,246,38,"SOLTAR / DESEMPARENTAR",cyan,true,1.48f);
    button(9,629,54,29,"<",[](HWND){eas::state.scroll-=eas::Studio::rows;});
    label(65,629,136,29,std::to_string(studio.scroll+1)+" - "+std::to_string(std::min(studio.count,studio.scroll+studio.rows))+" / "+std::to_string(studio.count),muted,true);
    button(203,629,54,29,">",[](HWND){eas::state.scroll+=eas::Studio::rows;});
    return;
}
if(id==dock::Inspector){
    tabs(false,101,"AJUSTES","BIBLIOTECA","ANIMACIONES");
    if(editor.right==0){
        button(10,51,292,36,"EN BUCLE",[](HWND){eas::state.loop=!eas::state.loop;},studio.loop);
        fill(24,59,19,19,black);if(studio.loop)label(24,59,19,19,"X",cyan,true);
        return;
    }
    bool libraryMode=editor.right==1;
    if(libraryMode&&editor.folder<0){
        std::array<int,library::Count> totals{};
        for(auto& entry:assetLibrary.entries)++totals[entry.category];
        for(int i=1;i<int(library::Count);++i)
            button(8,40+(i-1)*34,295,31,std::string(library::labels[i])+"  /  "+std::to_string(totals[i]),[i](HWND){
                eas::edit.folder=i;eas::edit.libraryPage=0;
            },i==library::Sounds);
        return;
    }
    std::vector<int> indices;
    if(libraryMode){
        button(8,42,294,30,std::string("<  ")+library::labels[editor.folder],[](HWND){eas::edit.folder=-1;});
        for(int i=0;i<int(assetLibrary.entries.size());++i)if(int(assetLibrary.entries[i].category)==editor.folder)indices.push_back(i);
    }else label(10,40,290,28,"ANIMACIONES",gold);
    int total=libraryMode?int(indices.size()):int(identityCatalog->motions.size());
    int& page=libraryMode?editor.libraryPage:studio.page;
    int pagesCount=std::max(1,(total+13)/14);
    page=std::clamp(page,0,pagesCount-1);
    for(int j=0;j<14&&page*14+j<total;++j){
        int k=page*14+j;
        if(libraryMode){
            int index=indices[k];auto& entry=assetLibrary.entries[index];
            button(8,79+34*j,295,31,entry.name,[index](HWND hwnd){
                auto& asset=assetLibrary.entries[index];
                if(librarySound(asset)){eas::edit.dragAsset=index;SetCapture(hwnd);}
                else if(asset.preview==library::Preview::Motion)selectEasClip(int(asset.index));
                else easTell(asset.name);
            },editor.dragAsset==index);
        }else button(8,79+34*j,295,31,identityCatalog->motions[k].name,[k](HWND){selectEasClip(k);},studio.clip==k);
    }
    if(!total)label(10,90,292,32,"CARPETA VACIA",muted,true);
    button(9,562,80,29,"<",[libraryMode](HWND){--(libraryMode?eas::edit.libraryPage:eas::state.page);});
    label(90,562,132,29,std::to_string(page+1)+" / "+std::to_string(pagesCount),white,true);
    button(223,562,80,29,">",[libraryMode](HWND){++(libraryMode?eas::edit.libraryPage:eas::state.page);});
    if(libraryMode)label(10,608,291,35,editor.folder==library::Sounds?"ARRASTRA AL TIMELINE":"BIBLIOTECA ETERNAL",cyan,true);
    else{
        label(10,604,292,24,blank::bones[studio.bone].name,cyan,true);
        if(motion){
            auto pose=eas::draft->sample(studio.sampleTime(duration));
            int c=editor.tool==1?1:editor.tool==3?2:0;
            Vec q=eas::component(pose[studio.bone],c);
            label(8,634,295,24,"X "+num(q.x)+"  Y "+num(q.y)+"  Z "+num(q.z),muted,true,1.4f);
        }
    }
    return;
}
if(id==dock::Parts){
    button(10,7,44,30,"|<",[](HWND){eas::state.seek(0,easDuration());});
    button(58,7,40,30,"<",[](HWND){auto& s=eas::state;s.seek(s.time-1.f/s.fps,easDuration());});
    button(102,7,104,30,studio.playing?"PAUSA":"PLAY",[](HWND){eas::state.toggle(easDuration());},studio.playing);
    button(210,7,40,30,">",[](HWND){auto& s=eas::state;s.seek(s.time+1.f/s.fps,easDuration());});
    button(255,7,73,30,num(studio.speeds[studio.rate])+"X",[](HWND){auto& r=eas::state.rate;r=(r+1)%5;});
    label(333,7,178,30,num(studio.time)+" / "+num(duration),cyan,true);
    button(515,7,58,30,"Z -",[](HWND){auto& e=eas::edit;e.magnify(.5f,.5f);});
    button(577,7,97,30,"TODO",[](HWND){auto& e=eas::edit;e.zoom=1;e.offset=0;});
    button(678,7,66,30,"Z +",[](HWND){auto& e=eas::edit;e.magnify(2.f,std::clamp(e.position(eas::state.time/std::max(.001f,easDuration())),0.f,1.f));});
    label(10,43,98,23,"30 FPS",muted,false,1.4f);
    constexpr Color inks[]={{.36f,.9f,.82f},{.98f,.74f,.35f},{.59f,.67f,1.f}};
    constexpr const char* names[]={"ROTACION","POSICION","ESCALA"};
    for(int k=0;k<3;++k){
        label(10,68+29*k,98,26,names[k],inks[k],false,1.55f);
        fill(112,68+29*k,624,26,black);
    }
    for(int k=0;k<=20;++k){
        float x=112+31.2f*k;
        fill(x,k%5?66:61,1,k%5?115:120,k%5?head:Color{.22f,.30f,.36f});
        if(k%5==0)label(x-26,40,52,21,num(duration*editor.at(k/20.f)),muted,true,1.35f);
    }
    button(8,156,75,29,"+ FX",[](HWND h){studioAudio::edit(h,false);});
    button(85,156,25,29,"-",[](HWND h){studioAudio::edit(h,true);});
    fill(112,156,624,29,black);
    if(motion&&duration>0){
        auto& audio=studioAudio::track;
        Color green{.30f,.90f,.63f};
        if(audio.sounds.empty())label(120,156,600,29,"SONIDO   /   + FX PARA AGREGAR WAV U OGG",muted,false,1.45f);
        else{
            fill(112,170,624,1,head);
            for(int i=0;i<624;++i){
                float h=audio.peaks[std::clamp(int(editor.at(i/624.f)*624),0,623)]*12;
                if(h>.1f)fill(112+i,170-h,1,2*h,green);
            }
            for(auto& event:audio.sounds){
                float x=112+624*editor.position(event.start/duration);
                if(x<112||x>736)continue;
                if(editor.sound==int(&event-audio.sounds.data()))fill(x-2,156,6,29,shade(gold,.68f+.32f*shine));
                fill(x,156,2,29,green);fill(x,156,6,4,green);
            }
        }
        if(!studioAudio::message.empty()){
            fill(114,156,619,29,black);label(117,156,610,29,studioAudio::message,gold,true,1.4f);
        }
        for(auto& track:motion->tracks)if(int(track.bone)==studio.bone&&track.channel<3){
            float last=-10;
            for(auto& key:track.keys){
                float x=112+624*editor.position(key.time/duration);
                if(x<112||x>736)continue;
                if(x-last<3)continue;
                last=x;
                float y=81+29*track.channel;
                fill(x-4,y-2,8,4,inks[track.channel]);fill(x-2,y-4,4,8,inks[track.channel]);
            }
        }
        if(editor.key>=0&&editor.channel>=0){
            int k=eas::draft->track(studio.bone,editor.channel);
            if(k>=0&&editor.key<int(motion->tracks[k].keys.size())){
                float t=editor.moving?editor.keyTarget:motion->tracks[k].keys[editor.key].time;
                float u=editor.position(t/duration);
                if(u>=0&&u<=1)fill(106+624*u,75+29*editor.channel,12,12,shade(gold,.65f+.35f*shine));
            }
        }
        float x=112+624*editor.position(studio.time/duration);if(x<112||x>736)return;
        fill(x-1,60,2,126,gold);fill(x-5,59,10,6,gold);
    }
    return;
}
