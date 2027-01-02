// The file contains the skeleton and bind adjustments only, never a test pose.
static void labRigFile(HWND hwnd,bool save){
    if(!eal::rigged||labAxis>=0||eas::edit.axis>=0)return;
    wchar_t path[4096]{};
    OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=hwnd;
    dialog.lpstrFilter=L"Esqueleto de EAL (*.edrig)\0*.edrig\0\0";
    dialog.lpstrDefExt=L"edrig";dialog.lpstrFile=path;dialog.nMaxFile=DWORD(std::size(path));
    dialog.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save?!GetSaveFileNameW(&dialog):!GetOpenFileNameW(&dialog))return;
    std::filesystem::path file(path);
    if(save){
        std::ofstream out(file);
        eal::rigEditor.write(out,labRig.rig,labSample.look.body);out.close();
        if(out){easTell("ESQUELETO GUARDADO");return;}
        gameNotice(hwnd,L"No se pudo guardar el esqueleto.",L"EAL",MB_ICONERROR);return;
    }
    std::ifstream in(file);auto next=eal::rigEditor;auto rig=labRig.rig;
    if(!next.read(in,rig,labSample.look)){
        gameNotice(hwnd,L"Archivo de esqueleto inválido o incompatible con el cuerpo actual.",L"EAL",MB_ICONERROR);return;
    }
    labRecord();labRig.rig=std::move(rig);eal::rigEditor=next;labPick(-1);
    eas::state.bone=0;eas::state.folded={};eas::state.tree();eas::edit.left=0;
    eas::camera.bones=true;eas::edit.tool=1;easTell("ESQUELETO CARGADO");
}
static void labMenu(HWND hwnd,int which){
    auto menu=CreatePopupMenu();if(!menu)return;
    auto& layout=dock::layout;auto& settings=eal::rigEditor;
    auto item=[&](int id,const wchar_t* label,bool checked=false,bool enabled=true){
        AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0)|(enabled?0:MF_GRAYED),id,label);
    };
    auto separator=[&]{AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
    if(which==0){
        eterUI::items(menu,eterUI::Asset);item(1,L"Cambiar modelo...");separator();
        item(2,L"Abrir esqueleto...\tCtrl+O",false,eal::rigged);
        item(3,L"Guardar esqueleto...\tCtrl+S",false,eal::rigged);
        separator();item(4,L"Cerrar EAL\tEsc");
    }else if(which==1){
        item(5,L"Editar esqueleto",!settings.posing,eal::rigged);
        item(6,L"Posar",settings.posing,eal::rigged);
        separator();
        item(7,L"Mantener hijos en su posición",settings.keepChildren,eal::rigged&&!settings.posing);
        item(8,L"Edición en espejo",settings.mirror,eal::rigged);
        separator();
        item(9,L"Restaurar Star Pose",false,eal::rigged);
        item(10,L"Restaurar esqueleto original",false,eal::rigged);
        separator();item(11,L"Deshacer\tCtrl+Z");item(12,L"Rehacer\tCtrl+X");
    }else{
        item(13,L"Huesos\tH",eas::camera.bones,eal::rigged);
        item(14,L"Cuadrícula\tG",eas::camera.grid);
        item(15,L"Centrar vista");
        auto windows=CreatePopupMenu();
        const wchar_t* names[]={L"Vista 3D",L"Biblioteca",L"",L"Jerarquía",L"Opciones"};
        for(int i=0;i<dock::Count;++i)if(i!=dock::Settings){
            auto r=layout.get(i);
            AppendMenuW(windows,MF_STRING|(!r.hidden&&!r.folded?MF_CHECKED:0),20+i,names[i]);
        }
        separator();AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(windows),L"Ventanas");
        item(16,L"Mostrar todas");item(17,L"Restaurar distribución");
    }
    POINT pt{LONG((which==0?7:which==1?124:298)*width/1366),LONG(37*height/744)};
    ClientToScreen(hwnd,&pt);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
    DestroyMenu(menu);
    if(!id||eterUI::action(hwnd,id,eterUI::Asset))return;
    if(id==1){labChoose(hwnd);return;}
    if(id==2||id==3){labRigFile(hwnd,id==3);return;}
    if(id==4){animationWorkspace(false);return;}
    if(id==11||id==12){labUndo(id==12);return;}
    if(id>=5&&id<=15)labRecord();
    switch(id){
        case 5:case 6:
            settings.posing=id==6;eas::camera.bones=true;eas::edit.tool=id==6?2:1;
            if(eal::selected>=0)labPick(-1);
            eas::edit.left=0;
            break;
        case 7:settings.keepChildren=!settings.keepChildren;break;
        case 8:settings.mirror=!settings.mirror;break;
        case 9:settings.pose={};labSample.identity.motion=0;easTell("STAR POSE");break;
        case 10:labSample.identity.motion=0;labResetRig();eas::camera.bones=true;eas::edit.tool=1;break;
        case 13:eas::camera.bones=!eas::camera.bones;break;
        case 14:eas::camera.grid=!eas::camera.grid;break;
        case 15:eas::camera.frame(eal::rigged?appearance::stature(labSample.look):1.f);break;
        case 16:
            layout.full=-1;
            for(int i=0;i<dock::Count;++i)if(i!=dock::Settings)layout.show(i);
            break;
        case 17:layout=eal::defaults();break;
        default:if(id>=20&&id<20+dock::Count){
            auto r=layout.get(id-20);layout.full=-1;
            if(r.hidden||r.folded)layout.show(id-20);else layout.panels[id-20].hidden=true;
        }
    }
    if(id>=16)dock::persist();
}
