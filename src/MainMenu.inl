namespace titleScreen {
enum Page {Home,Account,StoryList,ServerList};
static Page page=Home;
static std::wstring tag=L"Jugador",draft;
static std::filesystem::path file;
static size_t body=0;
static int selected=0,hover=-1;
static constexpr Color ink{.032f,.06f,.10f},gold{1,.81f,.46f},jade{.46f,.91f,.82f},paper{.91f,.95f,1};
struct Button {float x,y,w;const char* label;};
constexpr Button home[]={
    {-.34f,.18f,.68f,"MODO HISTORIA"},{-.34f,.01f,.68f,"MULTIJUGADOR"},
    {-.34f,-.16f,.33f,"AJUSTES"},{.01f,-.16f,.33f,"CUENTA"},{-.34f,-.33f,.68f,"SALIR"}
};
constexpr Button account[]={
    {.01f,.24f,.31f,"HOMBRE"},{.34f,.24f,.31f,"MUJER"},
    {.01f,-.04f,.64f,""},{.01f,-.32f,.31f,"GUARDAR"},{.34f,-.32f,.31f,"VOLVER"},
    {-.66f,-.51f,.58f,"INICIAR SESION"},{.01f,-.51f,.64f,"CREAR CUENTA"},
    {-.66f,-.67f,.42f,"CAMBIAR CUENTA"},{-.22f,-.67f,.42f,"OLVIDAR SESION"},{.22f,-.67f,.43f,"USUARIO Y CLAVE"}
};
static auto buttons(){return page==Home?home:account;}
static int listHit(float,float);
static int options();
static int hit(float x,float y){
    if(page==StoryList||page==ServerList)return listHit(x,y);
    for(int i=0;i<options();++i){auto b=buttons()[i];if(hitBox(x,y,b.x,b.y,b.w,.135f))return i;}
    return -1;
}
static void load(const std::filesystem::path& path){
    file=path/L"gamertag.edw";
    std::ifstream in(file,std::ios::binary);
    wchar_t buf[51]{};
    if(!in)return;
    in.read(reinterpret_cast<char*>(buf),sizeof buf);
    if(in.gcount()%sizeof(wchar_t))return;
    std::wstring_view value(buf,size_t(in.gcount())/sizeof(wchar_t));
    if(profile::validTag(value))tag.assign(value);
}
static bool save(){
    if(!profile::validTag(std::wstring_view(draft)))return false;
    auto tmp=file;tmp+=L".tmp";
    std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(draft.data()),draft.size()*sizeof(wchar_t));
    out.close();if(!out)return false;
    auto old=look.body;look.body=body;
    if(old!=body&&!saveLook()){look.body=old;return false;}
    if(!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        look.body=old;if(old!=body)saveLook();return false;
    }
    tag=draft;return true;
}
static void edit(HWND hwnd){
    LibraryPrompt data{L"Gamertag  |  1 - 25 caracteres",draft,true};
    if(promptDialog(hwnd,data))draft=data.value;
}
// Rasterize only after a name changes. The game's pixel alphabet is ASCII-only.
static void name(std::vector<Vertex>& v,const std::wstring& value,float x,float y,float w,float aspect){
    struct Run{int x,y,n;};
    struct Cached{std::vector<Run> runs;int length=1;};
    static std::map<std::wstring,Cached> cache;
    if(cache.size()>32)cache.clear();
    auto& [runs,length]=cache[value];
    if(runs.empty()){
        constexpr int W=2048,H=60;
        HDC dc=CreateCompatibleDC(nullptr);if(!dc)return;
        BITMAPINFO info{};auto& h=info.bmiHeader;
        h.biSize=sizeof h;h.biWidth=W;h.biHeight=-H;h.biPlanes=1;h.biBitCount=32;
        void* bits=nullptr;
        HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        HFONT font=CreateFontW(-34,0,0,0,FW_MEDIUM,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
        if(bmp&&font&&bits){
            auto prior=SelectObject(dc,bmp),oldFont=SelectObject(dc,font);
            PatBlt(dc,0,0,W,H,BLACKNESS);SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
            RECT r{4,0,W,H};
            DrawTextW(dc,value.c_str(),int(value.size()),&r,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER);
            GdiFlush();runs.clear();length=1;
            auto pixels=static_cast<const unsigned*>(bits);
            for(int row=0;row<H;++row)for(int col=0;col<W;){
                int start=col;
                while(col<W&&(pixels[row*W+col]&255)>85)++col;
                if(col>start){runs.push_back({start,row,col-start});length=std::max(length,col);}
                else ++col;
            }
            SelectObject(dc,oldFont);SelectObject(dc,prior);
        }
        if(font)DeleteObject(font);if(bmp)DeleteObject(bmp);DeleteDC(dc);
    }
    float step=std::min(.0021f,w*aspect/length);
    for(auto a:runs)rect(v,x+(a.x-length*.5f)*step/aspect,y+(30-a.y)*step,a.n*step/aspect,step,paper);
}
static void landscape(std::vector<Vertex>& v,float aspect){
    for(int i=0;i<80;++i){
        float t=i/79.f;
        rect(v,-1,1-i*.025f,2,.026f,{.025f+.25f*t*t,.05f+.32f*t,.12f+.33f*t});
    }
    for(int i=1;i<94;++i){
        float x=(i*283%997)/499.f-1,y=.98f-(i*97%379)/380.f;
        float d=.003f+.002f*std::sin(identityClock+i);
        rect(v,x,y,d/aspect,d,{.65f,.82f,.86f});
    }
    for(int j=-54;j<=54;++j){
        float r=std::sqrt(float(54*54-j*j))*.0037f/aspect;
        rect(v,.65f-r,.44f+j*.0037f,2*r,.0039f,{1,.84f,.57f});
    }
    for(int k=0;k<3;++k){
        constexpr Color ridge[]={{.105f,.23f,.32f},{.056f,.14f,.21f},{.024f,.063f,.11f}};
        for(int i=0;i<500;++i){
            float x=i*.004f-1;
            float y=.44f*std::abs(x)-.30f-.23f*k+.115f*std::sin(12*x+4*k)+.04f*std::sin(39*x+k)+.013f*std::sin(138*x);
            y=std::floor(y*125)/125;
            rect(v,x,y,.0041f,1+y,ridge[k]);
        }
    }
    // A stepped shrine on the foreground ridge.
    auto beam=[&](float x,float y,float w,float h,Color c){rect(v,.65f+x/aspect,y,w/aspect,h,c);};
    beam(-.018f,.25f,.036f,.90f,ink);
    for(int k=0;k<4;++k){
        float top=.14f-k*.16f,r=.13f+.028f*k;
        beam(-r*.55f,top-.06f,1.1f*r,.17f,ink);
        for(int i=0;i<9;++i){
            float w=r*(.22f+i*.1f);
            beam(-w,top-i*.011f,w*2,.013f,ink);
        }
        for(int j=-2;j<=2;++j)beam(.036f*j-.007f,top-.115f,.014f,.032f,gold);
        for(int side:{-1,1})beam(side*r-.012f,top-.064f,.024f,.04f,ink);
    }
}
static void reset();
#include "Lists.inl"
#include "Account.inl"
static int options(){return page==Account?(user.empty()?9:10):5;}
static void draw(std::vector<Vertex>& v,float aspect,const lowpoly::Catalog& catalog){
    landscape(v,aspect);
    if(onlinePanel){overlayHud(v,aspect);return;}
    if(renderPanel){drawRenderPanel(v,aspect);return;}
    if(browsing()){drawList(v,aspect);return;}
    if(page==Home){
        float size=std::min(.025f,aspect*.012f);
        centered(v,"E T E R N A L",.77f,.014f,aspect,gold);
        centered(v,"DARKNESS WORLD",.615f,size,aspect,paper);
        rect(v,-.23f,.345f,.46f,.004f,gold);
        for(int i=-4;i<=4;++i){float r=(5-std::abs(i))*.004f/aspect;rect(v,-r,.347f+i*.004f,2*r,.004f,gold);}
        centered(v,"0.1.1",-.88f,.007f,aspect,jade);
    }else{
        rect(v,-.74f,.68f,1.48f,1.55f,ink);
        rect(v,-.74f,.68f,1.48f,.007f,gold);
        centered(v,(user.empty()?std::string("CUENTA"):"CUENTA / "+user).c_str(),.58f,.011f,aspect,gold);
        rect(v,-.66f,.39f,.58f,.90f,{.065f,.14f,.18f});
        rpgPortrait(v,catalog,true,body,aspect);
        text(v,"AVATAR",.01f,.36f,.009f,aspect,jade);
        text(v,"GAMERTAG",.01f,.064f,.009f,aspect,jade);
        text(v,"CLIC PARA EDITAR  /  MAX 25",.01f,-.202f,.006f,aspect,paper);
    }
    for(int i=0;i<options();++i){
        auto b=buttons()[i];if(i==5&&!user.empty())b.label="CERRAR SESION";bool focus=i==(hover>=0?hover:selected);
        bool chosen=page==Account&&i<2&&int(lowpoly::femaleBody(body))==i;
        rect(v,b.x,b.y,b.w,.135f,focus?gold:chosen?jade:Color{.18f,.31f,.35f});
        rect(v,b.x+.003f,b.y-.005f,b.w-.006f,.125f,focus?Color{.14f,.30f,.32f}:chosen?Color{.09f,.23f,.26f}:ink);
        if(page==Account&&i==2){name(v,draft,b.x+b.w*.5f,b.y-.067f,b.w-.05f,aspect);continue;}
        float size=std::min(.010f,b.w*aspect/(6.f*float(strlen(b.label))+10.f));
        text(v,b.label,b.x+b.w*.5f-3*float(strlen(b.label))*size/aspect,b.y-.067f+3.5f*size,size,aspect,focus?gold:chosen?jade:paper);
    }
}
static void reset(){page=Home;selected=0;hover=-1;renderPanel=false;}
static void activate(HWND hwnd,int i){
    if(i<0)return;
    hover=-1;
    if(browsing()){listAction(hwnd,i);return;}
    if(page==Account){
        if(i>=5){accountAction(hwnd,i);return;}
        if(i<2)body=size_t(i);
        else if(i==2)edit(hwnd);
        else if(i==3&&!save())MessageBoxW(hwnd,L"No se pudo guardar el perfil.",L"Cuenta",MB_ICONERROR);
        else reset();
        return;
    }
    if(i==0)browse(hwnd,StoryList);
    if(i==1&&signedIn(hwnd))browse(hwnd,ServerList);
    if(i==2)renderPanel=true;
    if(i==3){page=Account;draft=tag;body=look.body;selected=int(lowpoly::femaleBody(body));}
    if(i==4)DestroyWindow(hwnd);
}
static void key(HWND hwnd,WPARAM wp){
    if(renderPanel){if(wp==VK_ESCAPE||wp==VK_RETURN)reset();return;}
    if(wp==VK_ESCAPE){if(page!=Home)reset();else DestroyWindow(hwnd);}
    else if(wp==VK_RETURN)activate(hwnd,browsing()&&selected<4?7:selected);
    else if(wp==VK_F2&&(page==Home||page==ServerList)&&signedIn(hwnd))onlinePanel=commandOpen=replaceAddress=true;
    else if(wp==VK_UP||wp==VK_LEFT||wp==VK_DOWN||wp==VK_RIGHT||wp==VK_TAB){
        hover=-1;int count=browsing()?(page==ServerList?12:11):options();
        do{selected=(selected+((wp==VK_UP||wp==VK_LEFT)?count-1:1))%count;}
        while(browsing()&&((selected<4&&first+selected>=int(entries.size()))||(page==StoryList&&selected==6)));
        if(browsing()&&selected<4)current=first+selected;
    }
}
}
