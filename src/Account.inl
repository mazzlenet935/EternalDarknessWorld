static std::string user;
static void switchProfile(const std::string& login){
    user=login;
    auto dir=user.empty()?root:database::profile(user);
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
static void authenticate(HWND hwnd,bool create)try{
    if(!user.empty()){onlineGame.logout();switchProfile("");return;}
    LibraryPrompt id{L"Usuario | 3-24 letras A-Z, numeros, _ o -",L""};
    if(!promptDialog(hwnd,id))return;
    auto login=commands::lower(library::nameOf(std::filesystem::path(id.value)));
    if(login.size()<3||login.size()>24||login.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")!=login.npos){
        MessageBoxW(hwnd,L"Usuario no valido.",L"Cuenta",MB_ICONWARNING);return;
    }
    auto dir=database::profile(login),binding=database::accounts()/"Accounts"/("user-"+login+".txt");
    if(create&&std::filesystem::exists(binding)){
        MessageBoxW(hwnd,L"Esta cuenta ya existe. Usa Iniciar sesion.",L"Cuenta",MB_ICONWARNING);return;
    }
    LibraryPrompt pass{L"Clave | 8 caracteres como minimo",L"",false,true};
    if(!promptDialog(hwnd,pass))return;
    if(pass.value.size()<8){MessageBoxW(hwnd,L"Clave demasiado corta.",L"Cuenta",MB_ICONWARNING);return;}
    if(create){
        LibraryPrompt confirm{L"Repite la clave",L"",false,true};
        if(!promptDialog(hwnd,confirm))return;
        if(pass.value!=confirm.value){MessageBoxW(hwnd,L"Las claves no coinciden.",L"Cuenta",MB_ICONWARNING);return;}
        SecureZeroMemory(confirm.value.data(),confirm.value.size()*sizeof(wchar_t));
    }
    char buf[1024]{};
    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,pass.value.data(),int(pass.value.size()),buf,sizeof buf,nullptr,nullptr);
    SecureZeroMemory(pass.value.data(),pass.value.size()*sizeof(wchar_t));
    std::string password(buf,size);
    SecureZeroMemory(buf,sizeof buf);
    auto key=onlineGame.login(login,password);
    SecureZeroMemory(password.data(),password.size());
    if(key.empty())throw std::runtime_error("Login");
    if(std::filesystem::exists(binding)){
        std::ifstream in(binding);std::string expected;
        if(!(in>>expected)||expected!=key){onlineGame.logout();MessageBoxW(hwnd,L"Clave incorrecta.",L"Cuenta",MB_ICONWARNING);return;}
    }else if(create){
        std::filesystem::create_directories(binding.parent_path());
        auto tmp=binding;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        std::ofstream out(tmp);out<<key;out.close();
        if(!out||!MoveFileExW(tmp.c_str(),binding.c_str(),MOVEFILE_WRITE_THROUGH)){
            DeleteFileW(tmp.c_str());throw std::runtime_error("Account");
        }
    }else{
        onlineGame.logout();MessageBoxW(hwnd,L"Cuenta no registrada en este equipo. Usa Crear cuenta con las mismas credenciales.",L"Cuenta",MB_ICONINFORMATION);return;
    }
    std::filesystem::create_directories(dir);switchProfile(login);
}catch(...){onlineGame.logout();MessageBoxW(hwnd,L"No se pudo abrir la cuenta.",L"EDW",MB_ICONERROR);}
static bool signedIn(HWND hwnd){
    if(!user.empty())return true;
    page=Account;draft=tag;body=look.body;selected=5;hover=-1;
    MessageBoxW(hwnd,L"Inicia sesion o crea una cuenta para jugar online.",L"Cuenta",MB_ICONINFORMATION);
    return false;
}
