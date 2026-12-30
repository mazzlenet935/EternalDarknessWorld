static std::string user;
static accounts::Identity activeIdentity;
static auto registryPath(){return database::accounts()/"Accounts";}
static auto sessionsPath(){return database::profile("sessions-v1.local");}

static void switchProfile(const std::string& login){
    user=login;
    auto dir=user.empty()?root:database::profile(activeIdentity.uuid);
    tag=user.empty()?L"Jugador":wide(user);
    load(dir);
    appearanceFile=dir/L"character.edw";
    std::ifstream in(appearanceFile);
    creator::Snapshot active;
    if(creator::readModel(in,active,*identityCatalog)){
        look=active.look;identityLook=active.identity;playerExtra=std::move(active.extra);
    }else{look={};identityLook={};playerExtra={};}
    draft=tag;body=look.body;selected=int(lowpoly::femaleBody(body));
}
static void startSession(const accounts::Identity& r,const proof::Key& key){
    auto dir=database::profile(r.uuid);
    if(!std::filesystem::exists(dir)&&r.legacyLogin!="-"){
        auto old=database::profile(r.legacyLogin);
        if(std::filesystem::exists(old))std::filesystem::rename(old,dir);
    }
    std::filesystem::create_directories(dir);
    if(!onlineGame.useKey(key))throw std::runtime_error("Busy");
    activeIdentity=r;switchProfile(r.login);
    try{packs::setup(root/L"Profiles"/r.uuid,false);}catch(...){OutputDebugStringA("EDW: profile packs unavailable");}
}
static void resumeLast()try{
    proof::Key key;
    if(auto r=accounts::latest(sessionsPath(),registryPath(),key))startSession(r,key);
}catch(...){onlineGame.logout();activeIdentity={};user.clear();}
static bool askKey(HWND hwnd,const std::string& login,proof::Key& key,bool confirm){
    LibraryPrompt pass{confirm?L"Nueva clave | 8 caracteres como minimo":L"Clave actual",L"",false,true};
    if(!promptDialog(hwnd,pass))return false;
    bool valid=pass.value.size()>=8;
    if(valid&&confirm){
        LibraryPrompt again{L"Repite la clave",L"",false,true};
        valid=promptDialog(hwnd,again)&&pass.value==again.value;
        SecureZeroMemory(again.value.data(),again.value.size()*sizeof(wchar_t));
    }
    char buf[1024]{};
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,pass.value.data(),int(pass.value.size()),buf,sizeof buf,nullptr,nullptr);
    SecureZeroMemory(pass.value.data(),pass.value.size()*sizeof(wchar_t));
    std::string password(buf,n);SecureZeroMemory(buf,sizeof buf);
    bool ok=valid&&key.open(login,password);
    SecureZeroMemory(password.data(),password.size());
    if(!ok)MessageBoxW(hwnd,L"Verifica la clave y su confirmacion. Minimo 8 caracteres.",L"Cuenta",MB_ICONWARNING);
    return ok;
}
static void authenticate(HWND hwnd,bool create,bool change=false){
    if(change){
        proof::Key old;
        if(!askKey(hwnd,user,old,false))return;
        if(proof::hex(old.pub)!=activeIdentity.key){
            MessageBoxW(hwnd,L"Clave incorrecta.",L"Cuenta",MB_ICONWARNING);return;
        }
    }
    LibraryPrompt id{L"Usuario | 3-24 letras A-Z, numeros, _ o -",change?wide(user):L""};
    if(!promptDialog(hwnd,id))return;
    std::string login;
    for(auto c:id.value)login+=c<128?char(c):'?';
    login=commands::lower(login);
    if(!proof::valid(login)){MessageBoxW(hwnd,L"Usuario no valido.",L"Cuenta",MB_ICONWARNING);return;}
    proof::Key key;
    if(!askKey(hwnd,login,key,create||change))return;
    auto pub=proof::hex(key.pub);
    auto r=create||change?accounts::Registry(registryPath()).update(change?activeIdentity:accounts::Identity{},login,pub)
                         :accounts::Registry(registryPath()).find(login,pub);
    if(!r){
        MessageBoxW(hwnd,create||change?L"Usuario ocupado o cuenta modificada.":L"Usuario o clave incorrectos.",L"Cuenta",MB_ICONWARNING);return;
    }
    startSession(r,key);
    accounts::remember(sessionsPath(),r,key);
}
static void chooseSession(HWND hwnd,bool forget){
    std::vector<accounts::Identity> saved;
    auto dir=sessionsPath();
    if(std::filesystem::exists(dir))for(auto& entry:std::filesystem::directory_iterator(dir)){
        if(entry.path().extension()!=".session")continue;
        proof::Key key;auto r=accounts::restore(entry.path(),registryPath(),key);
        if(r)saved.push_back(r);
    }
    auto menu=CreatePopupMenu();
    if(!menu)return;
    for(size_t i=0;i<saved.size();i++)
        AppendMenuW(menu,MF_STRING|(activeIdentity.uuid==saved[i].uuid?MF_CHECKED:0),i+1,wide(saved[i].login).c_str());
    if(!forget)AppendMenuW(menu,MF_STRING,saved.size()+1,L"Iniciar con otra cuenta...");
    if(forget&&saved.empty())AppendMenuW(menu,MF_GRAYED,0,L"Sin sesiones guardadas");
    POINT pt{};GetCursorPos(&pt);
    int pick=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
    DestroyMenu(menu);
    if(!pick)return;
    if(size_t(pick)>saved.size()){authenticate(hwnd,false);return;}
    auto path=dir/(saved[pick-1].uuid+".session");
    if(forget){std::filesystem::remove(path);return;}
    proof::Key key;auto r=accounts::restore(path,registryPath(),key);
    if(r){startSession(r,key);accounts::remember(dir,r,key);}
}
static void accountAction(HWND hwnd,int i)try{
    if(i==5&&activeIdentity){
        std::filesystem::remove(sessionsPath()/(activeIdentity.uuid+".session"));
        onlineGame.logout();activeIdentity={};switchProfile("");
    }else if(i==5||i==6)authenticate(hwnd,i==6);
    else if(i==7||i==8)chooseSession(hwnd,i==8);
    else if(i==9&&activeIdentity)authenticate(hwnd,false,true);
}catch(...){MessageBoxW(hwnd,L"No se pudo completar la operacion de cuenta.",L"EDW",MB_ICONERROR);}
static bool signedIn(HWND hwnd){
    if(!user.empty())return true;
    page=Account;draft=tag;body=look.body;selected=5;hover=-1;
    MessageBoxW(hwnd,L"Inicia sesion o crea una cuenta para jugar online.",L"Cuenta",MB_ICONINFORMATION);
    return false;
}
