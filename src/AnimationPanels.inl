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
    if(editor.left==1&&eas::draft){
        for(int j=0;j<studioZones::pageSize;++j){
            int z=studioZones::row(j);if(z<0)break;
            int b=studioZones::driver(z);
            bool hidden=eas::draft->areaHidden(z)||eas::draft->rig.hidden[b];
            button(eal::active?6+127*(j%2):10,eal::active?42+30*(j/2):44+j*29,eal::active?124:245,27,
                std::string(hidden?"+ ":"")+studioZones::label(studioZones::page*studioZones::pageSize+j),[z,b](HWND){
                if(eal::active)labPick(-1);
                if(eas::draft->areaHidden(z)||eas::draft->rig.hidden[b]){
                    easRecord();int k=z-int(gizmo::HeadZone);
                    eas::draft->hiddenAreas[k/64]&=~(uint64_t(1)<<(k%64));
                    eas::draft->rig.hidden[b]=false;eas::draft->dirty=true;
                }
                easSelect(z,true);
            },editor.part==z);
        }
        int py=eal::active?253:456;
        button(6,py,40,27,"<",[](HWND){studioZones::page=(studioZones::page+studioZones::pages-1)%studioZones::pages;});
        label(47,py,172,27,"ZONAS "+std::to_string(studioZones::page+1)+" / "+std::to_string(studioZones::pages),cyan,true,1.5f);
        button(220,py,40,27,">",[](HWND){studioZones::page=(studioZones::page+1)%studioZones::pages;});
    }
    if(eal::active&&editor.left==1){
        if(!eal::rigged)label(6,58,254,40,"SIN ESQUELETO",muted,true);
        labFirst=std::clamp(labFirst,0,std::max(0,int(labObjects.size())-7));
        button(6,284,40,35,"<",[](HWND){labFirst-=7;});
        label(47,284,172,35,"OBJETOS / "+std::to_string(labObjects.size()),cyan,true,1.55f);
        button(220,284,40,35,">",[](HWND){labFirst+=7;});
        for(int i=labFirst;i<std::min(labFirst+7,int(labObjects.size()));++i){
            auto& obj=labObjects[i];int p=obj.pose.parent;
            std::string title=obj.asset.name;
            if(p!=-1)title=(p>=0?labObjects[p].asset.name:labRig.rig.name(-2-p)).substr(0,10)+" > "+title;
            button(6,324+36*(i-labFirst),254,33,title,[i](HWND hwnd){
                labPick(i);labRow=i;SetCapture(hwnd);
            },eal::selected==i);
        }
        fill(6,582,254,48,labRow>=0?head:black);
        label(6,582,254,48,"SOLTAR / DESEMPARENTAR",cyan,true,1.55f);
        label(6,630,254,31,"ARRASTRA A UNA PARTE",muted,true,1.4f);
        return;
    }
    if(eal::active&&!eal::rigged){
        label(8,55,250,32,"RECURSO SIN ESQUELETO",muted,true);
        return;
    }
    if(editor.left==1){
        label(10,520,245,25,"DEL  /  QUITAR PARTE",muted,true);
        label(10,550,245,25,"+  /  RESTAURAR",muted,true);
        return;
    }
    if(editor.left==2){
        const auto& look=eal::active?labSample.look : ::look;
        const auto& identityLook=eal::active?labSample.identity : ::identityLook;
        const auto& modelExtra=eal::active?labSample.extra : ::modelExtra;
        std::vector<eas::MaterialView> maps;
        auto& body=easCatalog.sections[look.body];
        auto skin=creator::skinColor(modelExtra,look);
        maps.push_back({"CUERPO",&body,skin});
        if(look.hair&&look.hair<=lowpoly::hairCount){
            auto color=modelExtra.hairRGB>=0?creator::rgb(modelExtra.hairRGB):modelExtra.hairTone>=0?creator::rgb(creator::hairColors[modelExtra.hairTone]):appearance::hairPalette[look.hairColor];
            maps.push_back({"CABELLO",&easCatalog.hairstyle(look.body,look.hair-1),color});
        }
        if(look.cloth&&look.cloth<=3){
            auto& meshes=lowpoly::femaleBody(look.body)?easCatalog.femaleClothes:easCatalog.maleClothes;
            maps.push_back({"ROPA",&meshes[look.cloth-1],modelExtra.clothRGB>=0?creator::rgb(modelExtra.clothRGB):appearance::clothPalette[look.clothColor]});
        }
        auto layer=[&](bool face,size_t slot,size_t choice){
            if(!choice)return;
            if(face&&slot<identity::faceSlots&&choice<=identityCatalog->faces[slot].size()){
                auto& f=identityCatalog->faces[slot][choice-1];int i=0;
                for(auto& image:f.layers)maps.push_back({f.name+" "+std::to_string(++i),nullptr,{},nullptr,&image});
            }
            if(!face&&slot<identity::partSlots&&choice<=identityCatalog->parts[slot].size()){
                auto& item=identityCatalog->parts[slot][choice-1];
                maps.push_back({item.name,nullptr,{},&item});
            }
        };
        for(auto& l:modelExtra.layers)layer(l.face,l.slot,l.choice);
        for(size_t i=0;i<identity::faceSlots;++i)layer(true,i,identityLook.face[i]);
        for(size_t i=0;i<identity::partSlots;++i)layer(false,i,identityLook.part[i]);
        for(int i=0;i<int(std::size(eas::parts));++i)maps.push_back({eas::partNames[i],&body,skin,nullptr,nullptr,eas::parts[i]});
        int count=int(maps.size());editor.mesh=std::clamp(editor.mesh,0,count-1);
        auto& map=maps[editor.mesh];
        label(10,40,246,27,"MALLA  /  "+std::to_string(editor.mesh+1)+" DE "+std::to_string(count),cyan,true);
        button(8,72,35,32,"<",[count](HWND){labRecord();auto& m=eas::edit.mesh;m=(m+count-1)%count;});
        button(46,72,174,32,map.name,[maps](HWND h){
            HMENU menu=CreatePopupMenu();if(!menu)return;
            for(int j=0;j<int(maps.size());++j)AppendMenuW(menu,MF_STRING|(j==eas::edit.mesh?MF_CHECKED:0),j+1,library::Catalog::utf(maps[j].name).c_str());
            POINT pt;GetCursorPos(&pt);
            int k=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,h,nullptr);
            DestroyMenu(menu);if(k&&k-1!=eas::edit.mesh){labRecord();eas::edit.mesh=k-1;}
        });
        button(223,72,35,32,">",[count](HWND){labRecord();auto& m=eas::edit.mesh;m=(m+1)%count;});
        label(10,117,246,25,"CAPAS DEL MATERIAL",gold,true);
        button(9,150,248,32,"TEXTURA / COLOR",[](HWND){if(eas::edit.uv!=0)labRecord();eas::edit.uv=0;},editor.uv==0);
        button(9,186,248,32,map.image?"ALFA":"NORMALES",[](HWND){if(eas::edit.uv!=1)labRecord();eas::edit.uv=1;},editor.uv==1);
        if(!map.image)button(9,222,248,32,"VER TRIANGULOS",[](HWND){labRecord();eas::edit.wire=!eas::edit.wire;},editor.wire);
        static eas::Atlas atlas;atlas.build(map);
        eas::wireMesh=map.mesh;eas::wirePart=map.part;eas::wireGroup=map.group;
        fill(10,268,246,246,black);
        auto panelBox=dock::layout.get(dock::Library);
        float ratio=(panelBox.w/266)/((panelBox.h-26)/666)*aspect*(744.f/1366);
        float imageRatio=map.image&&map.image->rows?float(map.image->cols)/map.image->rows:1.f;
        float w=240*std::min(1.f,imageRatio/ratio),h=240*std::min(1.f,ratio/imageRatio);
        float ox=133-w*.5f,oy=391-h*.5f;
        if(map.image){
            for(int y=0;y<150;++y)for(int x=0;x<150;++x){
                auto& px=atlas.pixels[y*150+x];if(px.depth<=-1e9f)continue;
                float g=((x/10+y/10)%2)?.18f:.1f;
                Vec rgb=editor.uv?Vec{px.depth,px.depth,px.depth}:blank::mix({g,g,g},px.color,px.depth);
                fill(ox+x*w/150,oy+y*h/150,w/150,h/150,{rgb.x,rgb.y,rgb.z});
            }
        }else{
            for(auto& tile:atlas.tiles)for(int j=0;j<3;++j){
                Vec p=tile.uv[j],rgb=editor.uv?tile.normal[j]:tile.color[j];
                v.push_back({X(ox+w*p.x),Y(oy+h*p.y),0,rgb.x,rgb.y,rgb.z,1,editor.wire?-14.f:0.f,float(j==0),float(j==1)});
            }
        }
        button(8,520,250,36,"ATLAS  /  LIENZO",[](HWND hwnd){lienzo::open(hwnd,atlas,eas::edit.uv,eas::edit.wire);});
        hits.push_back({X(ox),Y(oy),w/683.f,h/372.f,[](HWND hwnd){lienzo::open(hwnd,atlas,eas::edit.uv,eas::edit.wire);},current});
        label(8,559,250,26,map.image?std::to_string(map.image->cols)+" X "+std::to_string(map.image->rows):
            std::to_string(atlas.islands)+" ISLAS / "+std::to_string(atlas.tiles.size())+" TRI",muted,true,1.45f);
        label(8,606,250,26,"CLIC EN NOMBRE / ELEGIR",muted,true,1.45f);
        return;
    }
    studio.tree();
    for(int row=0;row<studio.rows&&row+studio.scroll<studio.count;++row){
        int b=studio.order[row+studio.scroll];
        float y=40.f+28*row,x=8.f+8*std::min(10,studio.depth[b]);
        bool branch=false;
        if(eas::draft)for(int j=0;j<eas::draft->rig.count;++j)
            if(!eas::draft->rig.deleted[j]&&eas::draft->rig.parent[j]==b)branch=true;
        if(x>8){fill(x-6,y-2,1,16,head);fill(x-6,y+13,6,1,head);}
        if(branch)button(x,y,24,25,studio.folded[b]?"+":"-",[b](HWND){
            auto& s=eas::state;s.folded[b]=!s.folded[b];s.tree();
        });
        else fill(x+9,y+10,5,5,muted);
        button(x+26,y,230-x,25,eas::draft?eas::draft->rig.name(b):"",[b](HWND hwnd){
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
        if(eas::draft&&!eas::draft->background.empty()){
            label(10,104,292,30,library::nameOf(library::Catalog::utf(eas::draft->background).filename()),cyan,true);
            label(10,140,292,26,"IMAGEN EN ESCENA",gold,true);
            auto& plane=eas::draft->plane;
            for(int i=0;i<4;++i){
                const char* names[]={"X","Y","Z","TAMANO"};
                float y=175+i*38;
                float value=i==0?plane.center.x:i==1?plane.center.y:i==2?plane.center.z:plane.size;
                label(56,y,200,32,std::string(names[i])+"  "+num(value)+" M",white,true);
                for(int sign:{-1,1})button(sign<0?10:258,y,44,32,sign<0?"-":"+",[i,sign](HWND){
                    easRecord();auto& p=eas::draft->plane;
                    float& q=i==0?p.center.x:i==1?p.center.y:i==2?p.center.z:p.size;
                    q+=sign*(keys[VK_SHIFT]?.01f:.1f);
                    if(i==3)q=std::clamp(q,.05f,32.f);
                    eas::draft->dirty=true;
                });
            }
            button(10,338,292,33,"QUITAR IMAGEN",[](HWND){easChooseBackdrop({});});
        }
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
    }else{
        button(8,42,294,30,studio.filter<0?"TODAS / FILTRAR":identity::motionLabels[studio.filter],[](HWND hwnd){
            int pick=eternalDialog::selectRow(hwnd,L"EAS / Filtrar animaciones",
                {L"Todas",L"Movimiento",L"Combate",L"Interaccion",L"Habilidad activa",L"Pasiva"});
            if(pick){eas::state.filter=pick-2;eas::state.page=0;}
        },studio.filter>=0);
        for(int i=0;i<int(identityCatalog->motions.size());++i)
            if(studio.filter<0||int(identityCatalog->motions[i].kind)==studio.filter)indices.push_back(i);
    }
    int total=int(indices.size());
    int& page=libraryMode?editor.libraryPage:studio.page;
    int pagesCount=std::max(1,(total+13)/14);
    page=std::clamp(page,0,pagesCount-1);
    for(int j=0;j<14&&page*14+j<total;++j){
        int k=page*14+j;
        if(libraryMode){
            int index=indices[k];auto& entry=assetLibrary.entries[index];
            button(8,79+34*j,295,31,entry.name,[index](HWND hwnd){
                auto& asset=assetLibrary.entries[index];
                if(librarySound(asset)||easImage(asset.path)){eas::edit.dragAsset=index;SetCapture(hwnd);}
                else if(asset.preview==library::Preview::Motion)selectEasClip(int(asset.index));
                else easTell(asset.name);
            },editor.dragAsset==index);
        }else{
            int clip=indices[k];
            button(8,79+34*j,295,31,identityCatalog->motions[clip].name,[clip](HWND){
                int page=eas::state.page;selectEasClip(clip);eas::state.page=page;
            },studio.clip==clip);
        }
    }
    if(!total)label(10,90,292,32,"CARPETA VACIA",muted,true);
    button(9,562,80,29,"<",[libraryMode](HWND){--(libraryMode?eas::edit.libraryPage:eas::state.page);});
    label(90,562,132,29,std::to_string(page+1)+" / "+std::to_string(pagesCount),white,true);
    button(223,562,80,29,">",[libraryMode](HWND){++(libraryMode?eas::edit.libraryPage:eas::state.page);});
    if(libraryMode)label(10,608,291,35,editor.folder==library::Sounds?"ARRASTRA AL TIMELINE":"IMAGEN A VISTA 3D",cyan,true);
    else{
        label(10,604,292,24,eas::draft?std::string(identityCatalog->motions[studio.clip].category())+" / "+eas::draft->rig.name(studio.bone):"",cyan,true);
        if(motion){
            auto pose=eas::draft->joint(studio.bone,studio.sampleTime(duration));
            int c=editor.tool==1?1:editor.tool==3?2:0;
            Vec q=eas::component(pose,c);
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
    button(8,156,43,29,"+ FX",[](HWND h){studioAudio::edit(h);});
    fill(112,156,624,29,black);
    if(motion&&duration>0){
        auto& audio=studioAudio::track;
        Color green{.30f,.90f,.79f};
        float px=(mouseX+1)*683,py=(1-mouseY)*372;
        bool overTrack=dock::layout.at(px,py)==dock::Parts;
        auto box=dock::layout.get(dock::Parts);
        px=(px-box.x)*756/box.w;py=(py-box.y-26)*193/(box.h-26);
        for(int bar=0;bar<13;++bar){
            float h=3+24*audio.meter(studio.time,bar);
            fill(55+4*bar,170-h*.5f,2.7f,h,studio.playing?green:muted);
        }
        if(audio.sounds.empty())label(120,156,600,29,"SONIDO   /   + FX PARA AGREGAR WAV U OGG",muted,false,1.45f);
        else{
            fill(112,170,624,1,head);
            for(int j=0;j<int(audio.sounds.size());++j){
                auto& event=studioAudio::settings(j);
                auto& src=audio.sounds[j];
                float x=112+624*editor.position(event.start/duration);
                float widthPx=624*editor.zoom*src.pcm.size()/(eas::hz*event.speed*duration);
                float left=std::max(112.f,x),right=std::min(736.f,x+widthPx);
                if(right<left)continue;
                bool selected=editor.sound==j;
                bool hot=overTrack&&px>=left-3&&px<=right&&py>=156&&py<=185;
                Color ink=selected?shade(gold,.72f+.48f*shine):hot?Color{.8f,1,1}:green;
                fill(left,156+j%5,right-left,1,ink);
                if(selected)fill(left,183,right-left,2,ink);
                if(widthPx>0){
                    float gain=std::pow(10.f,(event.gainDb-src.gainDb)/20.f);
                    for(float i=left;i<right;i+=5){
                        int bin=std::clamp(int(624*(i-x)/widthPx),0,623);
                        int last=std::clamp(int(624*(i+5-x)/widthPx),bin,623);
                        float peak=*std::max_element(src.envelope.begin()+bin,src.envelope.begin()+last+1);
                        float h=1+10*std::sqrt(std::min(1.f,peak*gain));
                        fill(i,171-h,std::min(3.f,right-i),2*h,ink);
                    }
                }
                if(x>=112&&x<=736){fill(x-1,156,3,29,ink);fill(x-2,156,7,5,ink);}
            }
        }
        if(!studioAudio::message.empty()){
            fill(114,156,619,29,black);label(117,156,610,29,studioAudio::message,gold,true,1.4f);
        }
        for(auto& track:eas::draft->tracks(studio.bone))if(int(track.bone)==studio.bone&&track.channel<3){
            float last=-10;
            for(auto& key:track.keys){
                float x=112+624*editor.position(key.time/duration);
                if(x<112||x>736)continue;
                if(x-last<3)continue;
                last=x;
                float y=81+29*track.channel;
                bool hot=overTrack&&std::abs(px-x)<8&&std::abs(py-y)<14;
                auto ink=hot?white:inks[track.channel];
                float size=hot?6.f:4.f;
                fill(x-size,y-2,2*size,4,ink);fill(x-2,y-size,4,2*size,ink);
            }
        }
        if(editor.key>=0&&editor.channel>=0){
            int k=eas::draft->track(studio.bone,editor.channel);
            if(k>=0&&editor.key<int(eas::draft->tracks(studio.bone)[k].keys.size())){
                float t=editor.moving?editor.keyTarget:eas::draft->tracks(studio.bone)[k].keys[editor.key].time;
                float u=editor.position(t/duration);
                if(u>=0&&u<=1)fill(106+624*u,75+29*editor.channel,12,12,shade(gold,.65f+.35f*shine));
            }
        }
        float x=112+624*editor.position(studio.time/duration);if(x<112||x>736)return;
        fill(x-1,60,2,126,gold);fill(x-5,59,10,6,gold);
    }
    return;
}
