// Draw in the same logical canvas as the ECC windows.
auto& studio=eas::state;
auto motion=easMotion();
float duration=easDuration();
auto boneName=[](int i){return std::string(blank::bones[i].name);};
if(id==dock::Library){
    studio.tree();
    label(10,4,170,26,"ESQUELETO",cyan);
    label(182,4,75,26,std::to_string(blank::boneCount),muted,true);
    for(int row=0;row<studio.rows&&row+studio.scroll<studio.count;++row){
        int b=studio.order[row+studio.scroll];
        float y=34.f+28*row,x=8.f+10*studio.depth[b];
        bool branch=false;
        for(int j=b+1;j<int(blank::boneCount);++j)if(blank::bones[j].parent==b){branch=true;break;}
        if(x>8){fill(x-6,y-2,1,16,head);fill(x-6,y+13,6,1,head);}
        if(branch)button(x,y,24,25,studio.folded[b]?"+":"-",[b](HWND){
            auto& s=eas::state;s.folded[b]=!s.folded[b];s.tree();
        });
        else fill(x+9,y+10,5,5,muted);
        button(x+26,y,230-x,25,boneName(b),[b](HWND){eas::state.bone=b;eas::camera.selected=true;},studio.bone==b);
    }
    button(9,629,54,29,"<",[](HWND){eas::state.scroll-=eas::Studio::rows;});
    label(65,629,136,29,std::to_string(studio.scroll+1)+" - "+std::to_string(std::min(studio.count,studio.scroll+studio.rows))+" / "+std::to_string(studio.count),muted,true);
    button(203,629,54,29,">",[](HWND){eas::state.scroll+=eas::Studio::rows;});
    return;
}
if(id==dock::Inspector){
    label(12,4,284,28,"ANIMACION",gold);
    int total=int(identityCatalog->motions.size()),pagesCount=std::max(1,(total+6)/7);
    studio.page=std::clamp(studio.page,0,pagesCount-1);
    for(int j=0;j<7&&studio.page*7+j<total;++j){
        int k=studio.page*7+j;
        button(10,36+30*j,292,27,identityCatalog->motions[k].name,[k,total](HWND){eas::state.choose(k,total);},studio.clip==k);
    }
    if(!total)label(12,55,288,28,"SIN ANIMACIONES",muted,true);
    button(10,250,80,28,"<",[](HWND){--eas::state.page;});
    label(92,250,128,28,std::to_string(studio.page+1)+" / "+std::to_string(pagesCount),white,true);
    button(222,250,80,28,">",[](HWND){++eas::state.page;});
    fill(10,290,292,1,head);
    label(12,299,284,27,"REPRODUCCION",cyan);
    label(12,332,117,29,"VELOCIDAD",white);
    button(132,332,36,29,"-",[](HWND){auto& r=eas::state.rate;r=std::max(0,r-1);});
    label(170,332,91,29,num(studio.speeds[studio.rate])+" X",gold,true);
    button(264,332,38,29,"+",[](HWND){auto& r=eas::state.rate;r=std::min(4,r+1);});
    button(10,370,292,30,studio.loop?"REPETIR  /  SI":"REPETIR  /  NO",[](HWND){eas::state.loop=!eas::state.loop;},studio.loop);
    fill(10,415,292,1,head);
    label(12,428,286,27,"HUESO SELECCIONADO",cyan);
    label(12,460,286,29,boneName(studio.bone),gold);
    int parent=blank::bones[studio.bone].parent;
    label(12,494,286,24,parent>=0?"PADRE / "+boneName(parent):"RAIZ",muted);
    if(motion){
        auto pose=motion->sample(studio.sampleTime(duration));
        auto& p=pose[studio.bone];
        label(12,529,286,24,"           X       Y       Z",muted,false,1.4f);
        auto values=[&](int y,const char* tag,Vec q){
            label(12,y,65,28,tag,cyan,false,1.5f);
            for(int k=0;k<3;++k)label(78+k*75,y,74,28,num(k==0?q.x:k==1?q.y:q.z),white,true,1.45f);
        };
        values(557,"ROT",p.rotation);values(590,"POS",p.position);values(623,"ESC",p.scale);
    }
    return;
}
if(id==dock::Parts){
    button(10,7,44,30,"|<",[](HWND){eas::state.seek(0,easDuration());});
    button(58,7,40,30,"<",[](HWND){auto& s=eas::state;s.seek(s.time-1.f/s.fps,easDuration());});
    button(102,7,104,30,studio.playing?"PAUSA":"PLAY",[](HWND){eas::state.toggle(easDuration());},studio.playing);
    button(210,7,40,30,">",[](HWND){auto& s=eas::state;s.seek(s.time+1.f/s.fps,easDuration());});
    label(261,7,246,30,motion?motion->name:"SIN CLIP",gold);
    label(511,7,232,30,num(studio.time)+" / "+num(duration)+" S",cyan,true);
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
        if(k%5==0)label(x-26,40,52,21,num(duration*k/20),muted,true,1.35f);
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
                float h=audio.peaks[i]*12;
                if(h>.1f)fill(112+i,170-h,1,2*h,green);
            }
            for(auto& event:audio.sounds){
                float x=112+624*event.start/duration;
                fill(x,156,2,29,green);fill(x,156,6,4,green);
            }
        }
        if(!studioAudio::message.empty()){
            fill(114,156,619,29,black);label(117,156,610,29,studioAudio::message,gold,true,1.4f);
        }
        for(auto& track:motion->tracks)if(int(track.bone)==studio.bone&&track.channel<3){
            float last=-10;
            for(auto& key:track.keys){
                float x=112+624*std::clamp(key.time/duration,0.f,1.f);
                if(x-last<3)continue;
                last=x;
                float y=81+29*track.channel;
                fill(x-4,y-2,8,4,inks[track.channel]);fill(x-2,y-4,4,8,inks[track.channel]);
            }
        }
        float x=112+624*studio.time/duration;
        fill(x-1,60,2,126,gold);fill(x-5,59,10,6,gold);
    }
    return;
}
