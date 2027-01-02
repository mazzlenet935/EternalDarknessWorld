static void loadECC(HWND hwnd){
        wchar_t file[32768]{};auto dir=libraryGameDirectory/L"assets/library/modelos";
        OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=hwnd;of.lpstrFile=file;of.nMaxFile=32768;
        of.lpstrInitialDir=dir.c_str();of.lpstrFilter=L"Modelos EDW\0*.edmodel\0\0";of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&of))return;
        creator::Snapshot m;if(!readTemplate(file,m)){saveError="MODELO INVALIDO";return;}
        if(gameNotice(hwnd,L"Cargar este modelo y descartar los cambios actuales?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
        animalPreview=-1;modelPath=file;look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);importPrimary();
        history.clear();switchECC(EC::Skin);resetCamera();
    }
#include "EterStudio.inl"
#include "RigMenu.inl"
static void eccMenu(HWND hwnd,int which){
    auto menu=CreatePopupMenu();
    auto item=[&](int id,const wchar_t* s,bool checked=false){AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,s);};
    auto& layout=dock::layout;
    if(which==0){
        eterUI::items(menu,eterUI::Character);item(1,L"Nuevo");item(2,L"Cargar modelo...");item(3,L"Guardar\tEnter");item(4,L"Guardar variante...");item(5,L"Cerrar ECC\tEsc");
    }else if(which==1){
        item(6,L"Deshacer\tCtrl+Z");item(7,L"Rehacer\tCtrl+Y");item(8,L"Centrar vista");item(9,L"Transformar parte");item(10,L"Ajustar a bordes",layout.snap);
    }else{
        item(13,workshop::modern?L"Usar menu clasico":L"Usar taller RPG");
        const wchar_t* names[]={L"Vista 3D",L"Partes del cuerpo",L"Ajustes",L"Biblioteca",L"Personalizacion"};
        auto windows=CreatePopupMenu();
        for(int i=0;i<dock::Count;++i){auto r=layout.get(i);AppendMenuW(windows,MF_STRING|(!r.hidden&&!r.folded?MF_CHECKED:0),20+i,names[i]);}
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(windows),L"Ventanas");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);item(11,L"Mostrar todas");item(12,L"Restaurar distribucion");
    }
    POINT p{LONG((which==0?8:which==1?124:298)*width/1366),LONG(37*height/744)};ClientToScreen(hwnd,&p);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,p.x,p.y,0,hwnd,nullptr);DestroyMenu(menu);
    if(eterUI::action(hwnd,id,eterUI::Character))return;
    switch(id){
        case 1:if(gameNotice(hwnd,L"Descartar el borrador y crear otro modelo?",L"ECC",MB_YESNO|MB_DEFBUTTON2)==IDYES){
            animalPreview=-1;modelPath.clear();look={};identityLook={};modelExtra={};importPrimary();history.clear();switchECC(EC::Skin);resetCamera();}break;
        case 2:loadECC(hwnd);break;
        case 3:case 4:finishCreator(hwnd,true,id==4);break;
        case 5:finishCreator(hwnd,false);break;
        case 6:case 7:restoreHistory(id==7);break;
        case 8:resetCamera();layout.show(dock::Viewport);break;
        case 9:switchECC(EC::Rig);layout.show(dock::Inspector);break;
        case 10:layout.snap=!layout.snap;break;
        case 11:for(int i=0;i<dock::Count;++i)layout.show(i);break;
        case 13:workshop::toggle();hits.clear();break;
        case 12:layout=workshop::defaults();resetCamera();break;
        default:if(id>=20&&id<20+dock::Count){
            int i=id-20;auto r=layout.get(i);if(r.hidden||r.folded)layout.show(i);
            else{layout.panels[i].hidden=true;layout.full=-1;}
        }
    }
    dock::persist();
}
