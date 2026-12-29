static std::filesystem::path root,chosen;
static std::string endpoint;
static std::vector<saves::Entry> entries;
static int first=0,current=-1;
static bool browsing(){return page==StoryList||page==ServerList;}
static std::filesystem::path directory(){return root/(page==StoryList?"Worlds":"Servers");}
static void refresh(std::filesystem::path prefer={}){
    entries=saves::list(directory(),page==ServerList);
    current=entries.empty()?-1:0;
    for(int i=0;i<int(entries.size());++i)if(entries[i].dir==prefer)current=i;
    first=current<0?0:current/4*4;hover=-1;selected=current<0?4:current-first;
}
static void browse(HWND hwnd,Page target){
    try{
        page=target;
        if(page==StoryList)saves::migrate(root);
        refresh();
    }catch(...){reset();MessageBoxW(hwnd,L"No se pudo abrir la carpeta de datos.",L"EDW",MB_ICONERROR);}
}
constexpr Button listButtons[]={
    {-.68f,.54f,1.36f,""},{-.68f,.37f,1.36f,""},{-.68f,.20f,1.36f,""},{-.68f,.03f,1.36f,""},
    {-.68f,-.26f,.43f,""},{.25f,-.26f,.43f,"ELIMINAR"},{-.215f,-.26f,.43f,""},
    {-.68f,-.46f,.665f,""},{.015f,-.46f,.665f,"VOLVER"},
    {-.68f,.765f,.13f,"<"},{.55f,.765f,.13f,">"}
};
static int listHit(float x,float y){
    for(int i=0;i<11;++i){auto b=listButtons[i];if(hitBox(x,y,b.x,b.y,b.w,.135f))return i;}
    return -1;
}
static std::wstring wide(const std::string& value){
    try{return library::Catalog::utf(value).wstring();}catch(...){return L"?";}
}
static void drawList(std::vector<Vertex>& v,float aspect){
    bool online=page==ServerList;
    rect(v,-.76f,.84f,1.52f,1.56f,ink);
    rect(v,-.76f,.84f,1.52f,.008f,gold);
    centered(v,online?"MULTIJUGADOR":"MODO HISTORIA",.745f,.013f,aspect,gold);
    if(entries.empty())centered(v,online?"AGREGA TU PRIMER SERVIDOR":"CREA TU PRIMER MUNDO",.26f,.009f,aspect,jade);
    auto status=std::to_string(first/4+1)+" / "+std::to_string(std::max(1,(int(entries.size())+3)/4));
    centered(v,status.c_str(),-.146f,.007f,aspect,jade);
    for(int i=0;i<11;++i){
        auto b=listButtons[i];
        if(i<4&&first+i>=int(entries.size()))continue;
        if(i==6&&!online)continue;
        bool enabled=!((i==9&&!first)||(i==10&&first+4>=int(entries.size()))||((i==5||i==7)&&current<0));
        bool focus=enabled&&i==(hover>=0?hover:selected);
        bool active=i<4&&first+i==current;
        rect(v,b.x,b.y,b.w,.135f,focus?gold:active?jade:Color{.13f,.25f,.30f});
        rect(v,b.x+.003f,b.y-.005f,b.w-.006f,.125f,active||focus?Color{.10f,.24f,.27f}:ink);
        if(i<4){
            auto& e=entries[first+i];
            name(v,wide(e.label),online?-.32f:0,b.y-.066f,online?.47f:1.23f,aspect);
            if(online){
                if(e.favorite)text(v,"FAV",-.656f,b.y-.044f,.006f,aspect,gold);
                auto addr=e.address.size()>31?e.address.substr(0,28)+"...":e.address;
                text(v,addr.c_str(),.01f,b.y-.047f,std::min(.006f,.64f*aspect/(6*addr.size())),aspect,jade);
            }
            continue;
        }
        const char* label=b.label;
        if(i==4)label=online?"AGREGAR SERVIDOR":"CREAR MUNDO";
        if(i==6)label=current<0?"DIRECTO":entries[current].favorite?"QUITAR FAVORITO":"FAVORITO";
        if(i==7)label=online?"CONECTAR":"JUGAR";
        float size=std::min(.009f,b.w*aspect/(float(strlen(label))*6+12));
        text(v,label,b.x+b.w*.5f-float(strlen(label))*3*size/aspect,b.y-.067f+size*3.5f,size,aspect,
             !enabled?Color{.3f,.4f,.44f}:focus?gold:i==5?Color{1,.6f,.52f}:paper);
    }
    if(online)centered(v,"F2  /  CONEXION DIRECTA",-.636f,.0065f,aspect,jade);
}
static void listAction(HWND hwnd,int i)try{
    if(i<0)return;
    bool online=page==ServerList;
    if(i<4){if(first+i<int(entries.size())){current=first+i;selected=i;}return;}
    if(i==8){reset();return;}
    if(i==9||i==10){
        int next=first+(i==9?-4:4);
        if(next>=0&&next<int(entries.size())){first=current=next;selected=0;}
        return;
    }
    if(i==4){
        LibraryPrompt label{online?L"Nombre del servidor":L"Nombre del mundo",L""};
        if(!promptDialog(hwnd,label))return;
        auto title=library::nameOf(std::filesystem::path(label.value));
        std::string addr;
        if(online){
            LibraryPrompt input{L"Servidor  |  IP o dominio:puerto",L"127.0.0.1:27015"};
            if(!promptDialog(hwnd,input))return;
            addr=library::nameOf(std::filesystem::path(input.value));
            if(!saves::validAddress(addr)){MessageBoxW(hwnd,L"Direccion o puerto no valido.",L"EDW",MB_ICONWARNING);return;}
        }
        for(auto& e:entries)if(e.label==title){
            MessageBoxW(hwnd,L"Ya existe ese nombre.",L"EDW",MB_ICONWARNING);return;
        }
        refresh(saves::add(directory(),title,addr));return;
    }
    if(i==6&&online&&current<0){onlinePanel=commandOpen=replaceAddress=true;return;}
    if(current<0||current>=int(entries.size()))return;
    auto e=entries[current];
    if(i==5){
        auto msg=(online?L"Quitar de la lista el servidor ":L"Eliminar el mundo y sus datos de la lista: ")+wide(e.label)+L"?";
        if(MessageBoxW(hwnd,msg.c_str(),L"EDW",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){saves::discard(e);refresh();}
    }
    if(i==6&&online){saves::toggle(e);refresh(e.dir);}
    if(i==7){
        chosen=online?std::filesystem::path{}:e.dir;endpoint=e.address;
        if(online)serverAddress=endpoint;
        mode=Mode::Playing;
    }
}catch(...){MessageBoxW(hwnd,L"No se pudo guardar el cambio.",L"EDW",MB_ICONERROR);}
static void loading(Renderer& renderer,std::vector<Vertex>& v,float progress,const char* task){
    if(!width||!height||minimized)return;
    renderer.resize(width,height);float aspect=float(width)/height;
    v.clear();landscape(v,aspect);
    rect(v,-.58f,.27f,1.16f,.55f,ink);
    centered(v,"ETERNAL DARKNESS WORLD",.18f,.011f,aspect,gold);
    centered(v,task,.012f,.008f,aspect,paper);
    rect(v,-.46f,-.115f,.92f,.024f,{.12f,.22f,.27f});
    rect(v,-.46f,-.115f,.92f*progress,.024f,jade);
    renderer.draw(v,0,XMMatrixIdentity(),{},false);
}
