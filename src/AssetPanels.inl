// Included inside creatorUI's panel renderer. All positions are panel-local.
if(id==dock::Parts){
    auto& view=labView;
    button(10,7,240,32,std::string(library::labels[view.category])+"  /  "+std::to_string(view.filtered.size()),[](HWND hwnd){
        auto menu=CreatePopupMenu();
        for(size_t n=0;n<library::Count;++n){
            auto name=library::Catalog::utf(library::labels[n]).wstring();
            AppendMenuW(menu,MF_STRING|(n==labView.category?MF_CHECKED:0),n+1,name.c_str());
        }
        POINT pt{};GetCursorPos(&pt);
        int item=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
        DestroyMenu(menu);
        if(item>0){labView.category=library::Category(item-1);filterLab();}
    });
    button(256,7,482,32,view.query.empty()?"BUSCAR EN BIBLIOTECA...":view.query,[](HWND hwnd){
        auto query=labView.query;
        if(libraryPrompt(hwnd,L"Buscar en la biblioteca",query)){labView.query=query;filterLab();}
    },!view.query.empty());
    button(744,7,38,32,"X",[](HWND){labView.query.clear();filterLab();});
    button(788,7,166,32,"ACTUALIZAR",[](HWND){refreshLibrary();filterLab();});
    button(970,7,58,32,"<",[](HWND){labPage(-1);});
    label(1034,7,242,32,"PAG  "+std::to_string(view.page+1)+" / "+std::to_string(view.pages()),cyan,true);
    button(1282,7,58,32,">",[](HWND){labPage(1);});
    if(view.filtered.empty())label(10,62,1330,75,"SIN RESULTADOS",muted,true);
    for(size_t i=0;i<view.pageSize;++i){
        size_t index=view.page*view.pageSize+i;
        if(index>=view.filtered.size())break;
        auto key=view.filtered[index];
        auto& asset=assetLibrary.entries[key];
        float x=10+267*int(i%5),y=47+70*int(i/5);
        fill(x,y,261,64,head);
        label(x+8,y,245,24,library::labels[asset.category],cyan,false,1.45f);
        button(x,y+24,261,40,asset.name,[](HWND){},key==view.selected);
        if(labHover==int(key))fill(x,y,261,2,cyan);
    }
 }else if(id==dock::Inspector){
    if(labEmitterSelected()){
        const auto& cfg=labEmitterSelected()->asset.emitter;
        button(12,6,68,30,"ATRAS",[](HWND){labPick(-1);});
        label(82,6,216,30,"EMISOR / DISCO",gold,true);
        const auto& images=particleImages();
        int currentImage=particleIndex(cfg);
        label(43,38,222,25,images.empty()?"SIN PNG":images[currentImage].name,cyan,true,1.35f);
        for(int dir:{-1,1})button(dir<0?12:269,38,30,25,dir<0?"<":">",[dir](HWND){
            auto* obj=labEmitterSelected();const auto& png=particleImages();int count=int(png.size());
            if(!obj||!count)return;
            labRecord();auto& fx=obj->asset.emitter;
            fx.texture=png[(particleIndex(fx)+count+dir)%count].key;
            obj->picture.clear();obj->mesh.clear();labAtlasDirty=true;
        });
        for(int i=0;i<particles::Fields;++i){
            float row=65.f+23*i;
            int n=cfg.value[i];
            std::string val=i==particles::Pattern?std::string(particles::patterns[n]):i==particles::Tint?std::string(particles::colors[n]):
                (i==particles::Lifetime||i==particles::Speed?num(n*.1f):std::to_string(n));
            label(10,row,128,22,particles::names[i],white,false,1.45f);
            label(169,row,98,22,val,cyan,true,1.55f);
            for(int dir:{-1,1})button(dir<0?137:269,row,30,22,dir<0?"-":"+",[i,dir](HWND){
                if(!labEmitterSelected())return;
                labRecord();auto& obj=*labEmitterSelected();
                obj.asset.emitter.adjust(i,dir);obj.mesh.clear();
            });
        }
        button(12,321,140,32,cfg.enabled?"DETENER":"EMITIR",[](HWND){
            if(!labEmitterSelected())return;
            labRecord();auto& enabled=labEmitterSelected()->asset.emitter.enabled;enabled=!enabled;
        },cfg.enabled);
        button(157,321,143,32,"GUARDAR COMO",[](HWND h){labSaveEmitter(h);});
        button(12,359,140,32,"INVERTIR",[](HWND){
            if(!labEmitterSelected())return;
            labRecord();auto& m=labEmitterSelected()->pose.local;
            m.x=blank::mul(m.x,-1);m.z=blank::mul(m.z,-1);
        });
        if(eal::selected==-2)button(157,359,143,32,"CAMBIAR",[](HWND h){labChoose(h);});
        else button(157,359,143,32,"QUITAR",[](HWND){if(labEmitterSelected())labRemove();});
        label(12,399,288,30,identityClock<easNoticeEnd?easNotice:"CARA VISIBLE / SALIDA",cyan,true,1.45f);
        return;
    }
    button(12,7,288,34,"CAMBIAR MODELO",[](HWND h){labChoose(h);});
    label(12,44,288,26,labName,cyan,true,1.6f);
    label(12,78,288,26,"ESCENA / "+std::to_string(labObjects.size()),gold);
    int first=std::clamp(labScroll,0,std::max(0,int(labObjects.size())-6));
    for(int i=first;i<std::min(first+6,int(labObjects.size()));++i){
        float y=109+31*(i-first);
        button(12,y,288,28,labObjects[i].asset.name,[i](HWND){labPick(i);},eal::selected==i);
    }
    if(labObjects.empty())label(12,134,288,30,"CLIC O ARRASTRA UN RECURSO",muted,true,1.5f);
    if(labObjects.size()>6){
        button(12,298,60,27,"<",[](HWND){labScroll=std::max(0,labScroll-6);});
        label(75,298,162,27,std::to_string(first+1)+" / "+std::to_string(labObjects.size()),muted,true);
        button(240,298,60,27,">",[](HWND){labScroll=std::min(int(labObjects.size())-6,labScroll+6);});
    }
    const library::Entry* entry=eal::selected>=0?&labObjects[eal::selected].asset:labPrimary?&labPrimary->asset:nullptr;
    if(eas::camera.selected&&eas::draft)label(12,334,288,30,eas::draft->rig.name(eas::state.bone),cyan,true);
    else if(entry)label(12,334,288,30,entry->name,cyan,true);
    if(entry&&librarySound(*entry)){
        button(12,370,142,32,"REPRODUCIR",[](HWND){
            if(eal::selected>=0)playLibrarySound(&labObjects[eal::selected].asset);
            else if(labPrimary)playLibrarySound(&labPrimary->asset);
        });
        button(159,370,141,32,"DETENER",[](HWND){libraryAudio.stop();});
    }else if(eal::selected>=0)button(12,370,288,32,"QUITAR DE ESCENA  DEL",[](HWND){labRemove();});
    label(12,405,288,25,identityClock<easNoticeEnd?easNotice:"RUEDA / DESPLAZAR",muted,true,1.4f);
}
