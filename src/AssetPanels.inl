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
        button(x,y+24,261,40,asset.name,[index](HWND){labSelect(index);},key==view.selected);
    }
}else if(id==dock::Library){
    auto& tree=eal::tree;
    button(10,7,246,32,animalPreview<0?"PERSONAJE":animalPreview==0?"LOBO":"CERDO",[](HWND){eal::tree.selected=-1;},tree.selected<0);
    if(animalPreview<0){
        for(int row=0;row<tree.rows&&row+tree.scroll<tree.count;++row){
            int b=tree.order[row+tree.scroll];
            float x=12+std::min(10,tree.depth[b])*9,y=45+29*row;
            bool children=false;
            for(auto& bone:blank::bones)if(bone.parent==b){children=true;break;}
            if(children)button(x,y,24,26,tree.folded[b]?"+":"-",[b](HWND){
                eal::tree.folded[b]=!eal::tree.folded[b];eal::tree.update();
            });
            button(x+26,y,230-x,26,blank::bones[b].name,[b](HWND){eal::tree.selected=b;},tree.selected==b);
        }
        button(10,398,54,31,"<",[](HWND){eal::tree.scroll-=eal::Tree::rows;eal::tree.update();});
        label(66,398,134,31,std::to_string(tree.scroll+1)+" / "+std::to_string(tree.count),muted,true,1.6f);
        button(202,398,54,31,">",[](HWND){eal::tree.scroll+=eal::Tree::rows;eal::tree.update();});
    }
}else if(id==dock::Inspector){
    int b=eal::tree.selected;
    label(14,6,284,29,"SELECCION",gold);
    label(14,36,284,31,b<0?(animalPreview<0?"PERSONAJE":animalPreview==0?"LOBO":"CERDO"):blank::bones[b].name,cyan);
    int parent=b<0?-1:blank::bones[b].parent;
    if(b>=0)label(14,68,284,24,std::string("PADRE / ")+(parent<0?"PERSONAJE":blank::bones[parent].name),muted,false,1.6f);
    fill(14,99,284,1,head);
    label(14,107,284,29,"VISTA 3D",gold);
    button(14,142,284,34,"CUADRICULA  16 X 16   G",[](HWND){eas::camera.grid=!eas::camera.grid;},eas::camera.grid);
    button(14,182,139,34,"ORBITA  F",[](HWND){eas::camera.focus(appearance::stature(look));},eas::camera.orbit);
    button(159,182,139,34,"CENTRAR",[](HWND){eas::camera.frame(appearance::stature(look));});
    fill(14,232,284,1,head);
    label(14,240,284,29,"RECURSO",gold);
    if(auto asset=labAsset()){
        label(14,275,284,29,asset->name,cyan);
        label(14,307,284,25,library::labels[asset->category],white,false,1.7f);
        label(14,335,284,25,asset->group,muted,false,1.6f);
        if(librarySound(*asset)){
            button(14,382,158,35,"REPRODUCIR",[](HWND){playLibrarySound(labAsset());});
            button(178,382,120,35,"DETENER",[](HWND){libraryAudio.stop();});
        }else if(labSample)button(14,382,284,35,"QUITAR VISTA PREVIA",[](HWND){stopLab();labView.selected=size_t(-1);});
    }else label(14,276,284,28,"ELIGE UN RECURSO ABAJO",muted,false,1.6f);
}
