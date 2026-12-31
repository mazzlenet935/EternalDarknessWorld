namespace gameControls {
struct Binding { int action; const char* label; int key=action; };
constexpr int zoomIn=256,zoomOut=257,rows=9;
static Binding list[]={
 {'W',"AVANZAR"},{'S',"RETROCEDER"},{'A',"IZQUIERDA"},{'D',"DERECHA"},
 {VK_SHIFT,"CORRER"},{VK_CONTROL,"AGACHARSE"},{VK_SPACE,"SALTAR / ASCENDER"},{'X',"RODAR"},{'C',"ESQUIVAR / DESLIZAR"},
 {VK_LBUTTON,"MANO IZQ / LANZAR"},{VK_RBUTTON,"MANO DER / LANZAR"},{'F',"TELEQUINESIS"},{VK_TAB,"MODO COMBATE"},
 {'R',"BLOQUEAR / GIRAR PLANO"},{'K',"MEDITAR"},{'H',"CONSUMIR"},{'E',"INTERACTUAR"},{'U',"SOLTAR OBJETO"},
 {'I',"INVENTARIO"},{'T',"CAMBIAR HERRAMIENTA"},{VK_PRIOR,"SIGUIENTE RANURA"},{VK_NEXT,"RANURA ANTERIOR"},
 {'M',"MAPA"},{VK_F5,"CAMARA"},{zoomIn,"ACERCAR"},{zoomOut,"ALEJAR"},{VK_F1,"MOSTRAR HUD"},
 {VK_RMENU,"LIBERAR CURSOR"},{'J',"SASTRERIA"},{'Q',"RETIRAR PLANO / COLOCAR"},{VK_DELETE,"RETIRAR / BORRAR"},
 {VK_INSERT,"EDITOR DE PERSONAJE"},{VK_F11,"BIBLIOTECA"},{VK_RETURN,"CHAT"},{VK_F2,"CONEXION"},
 {'1',"RANURA 1"},{'2',"RANURA 2"},{'3',"RANURA 3"},{'4',"RANURA 4"},{'5',"RANURA 5"},
 {'6',"RANURA 6"},{'7',"RANURA 7"},{'8',"RANURA 8"},{'9',"RANURA 9"},
 {VK_F3,"DEPURACION"},{VK_ESCAPE,"PAUSA"},{'P',"CAMPAMENTO"},{'V',"MENU RADIAL"},
 {VK_F4,"SALIR DE CONSTRUCCION"},{'Z',"DESHACER CON CTRL"},{'Y',"REHACER CON CTRL"},
 {VK_OEM_PLUS,"AUMENTAR PRECISION"},{VK_OEM_MINUS,"REDUCIR PRECISION"}
};
constexpr int total=int(sizeof(list)/sizeof(list[0]));
static int waiting=-1,page=0,held[258]{};
static bool open=false,writeError=false;
static Binding* findAction(int code){for(auto& b:list)if(b.action==code)return &b;return nullptr;}
static Binding* findKey(int code){for(auto& b:list)if(b.key==code)return &b;return nullptr;}
static std::string name(int k){
 switch(k){
 case VK_LBUTTON:return "CLIC IZQ";case VK_RBUTTON:return "CLIC DER";case VK_MBUTTON:return "CLIC CENTRAL";
 case VK_XBUTTON1:return "MOUSE 4";case VK_XBUTTON2:return "MOUSE 5";
 case zoomIn:return "RUEDA ARRIBA";case zoomOut:return "RUEDA ABAJO";
 case VK_LMENU:return "ALT IZQ";case VK_RMENU:return "ALT DER";case VK_SPACE:return "ESPACIO";
 case VK_SHIFT:return "SHIFT";case VK_CONTROL:return "CTRL";case VK_RETURN:return "ENTER";
 case VK_PRIOR:return "RE PAG";case VK_NEXT:return "AV PAG";case VK_DELETE:return "SUPR";
 case VK_ESCAPE:return "ESC";case VK_INSERT:return "INSERT";case VK_TAB:return "TAB";
 case VK_LEFT:return "IZQUIERDA";case VK_RIGHT:return "DERECHA";case VK_UP:return "ARRIBA";case VK_DOWN:return "ABAJO";
 }
 if((k>='A'&&k<='Z')||(k>='0'&&k<='9'))return std::string(1,char(k));
 if(k>=VK_F1&&k<=VK_F24)return "F"+std::to_string(k-VK_F1+1);
 char buf[48]{};
 if(GetKeyNameTextA(LONG(MapVirtualKeyW(k,MAPVK_VK_TO_VSC)<<16),buf,48)>0)return std::string(buf).substr(0,16);
 return "VK "+std::to_string(k);
}
static std::string label(int action){auto b=findAction(action);return name(b?b->key:action);}
static void defaults(){for(auto& b:list)b.key=b.action;}
static auto path(){return renderOptionsFile.parent_path()/L"controls.edw";}
static void save()try{
 std::ostringstream out;out<<"EDW_CONTROLS_2\n";
 for(auto& b:list)out<<b.action<<' '<<b.key<<'\n';
 std::filesystem::create_directories(path().parent_path());accounts::replace(path(),out.str());writeError=false;
}catch(...){writeError=true;}
static bool valid(int key){return key>0&&key<=zoomOut&&key!=255&&key!=VK_LWIN&&key!=VK_RWIN;}
static void load()try{
 std::ifstream in(path());std::string tag;
 if(!in){save();return;}
 if(!(in>>tag)||(tag!="EDW_CONTROLS_1"&&tag!="EDW_CONTROLS_2"))return;
 bool used[258]{};
 int oldRadial=VK_LMENU;
 for(auto& b:list){
    int a,k;
    if(tag=="EDW_CONTROLS_1"&&b.action==VK_RMENU){
        if(!(in>>a>>oldRadial)||a!=VK_LMENU||!valid(oldRadial)){defaults();return;}
    }
    if(!(in>>a>>k)||a!=b.action||!valid(k)||used[k]){defaults();return;}
    b.key=k;used[k]=true;
 }
 if(tag=="EDW_CONTROLS_1"){
    if(oldRadial!=VK_LMENU&&!used[oldRadial])findAction('V')->key=oldRadial;
    in.close();save();
 }
}catch(...){defaults();}
static void draw(std::vector<Vertex>& v,float aspect){
 Color ink{.035f,.049f,.08f},edge{.11f,.21f,.26f},mint{.51f,.91f,.82f},gold{1.f,.79f,.43f},white{.9f,.94f,1.f};
 rect(v,-.76f,.88f,1.52f,1.76f,ink);rect(v,-.76f,.88f,1.52f,.005f,gold);
 centered(v,("CONTROLES   "+std::to_string(page+1)+" / "+std::to_string((total+rows-1)/rows)).c_str(),.805f,.013f,aspect,gold);
 centered(v,waiting>=0?"PULSA TECLA O BOTON / ESC CANCELA":writeError?"ERROR AL GUARDAR":"CLIC PARA CAMBIAR / TECLAS REPETIDAS SE INTERCAMBIAN",.675f,.0068f,aspect,mint);
 for(int r=0;r<rows;++r){
    int i=page*rows+r;if(i>=total)break;
    float y=.58f-.13f*r;
    rect(v,-.69f,y,1.38f,.115f,menuLight(edge,-.69f,y,1.38f,.115f,waiting==i));
    text(v,list[i].label,-.65f,y-.036f,.0082f,aspect,white);
    text(v,waiting==i?"...":name(list[i].key).c_str(),.18f,y-.036f,.0082f,aspect,waiting==i?gold:mint);
 }
 const char* nav[]={"ANTERIOR","SIGUIENTE","RESTABLECER","VOLVER"};
 for(int i=0;i<4;++i){float x=-.69f+.35f*i;rect(v,x,-.645f,.33f,.13f,menuLight(edge,x,-.645f,.33f,.13f));text(v,nav[i],x+.028f,-.689f,.0073f,aspect,mint);}
}
static void click(float x,float y){
 for(int i=0;i<rows&&page*rows+i<total;++i)if(hitBox(x,y,-.69f,.58f-.13f*i,1.38f,.115f))waiting=page*rows+i;
 for(int i=0;i<4;++i)if(hitBox(x,y,-.69f+.35f*i,-.645f,.33f,.13f)){
    if(i==0)page=std::max(0,page-1);
    if(i==1)page=std::min((total-1)/rows,page+1);
    if(i==2){defaults();save();}
    if(i==3)open=false;
 }
}
// Avoid translating a rebound shortcut into the first letter of a chat or search.
static bool translate(const MSG& msg){
 if(msg.message!=WM_KEYDOWN&&msg.message!=WM_SYSKEYDOWN)return true;
 if(renderPanel&&open)return false;
 if((mode!=Mode::Playing&&mode!=Mode::Build)||commandOpen||onlinePanel)return true;
 auto b=findKey(int(msg.wParam));
 return !b||b->key==b->action;
}
static bool route(UINT& msg,WPARAM& wp,LPARAM& lp){
 if(msg==WM_KILLFOCUS){waiting=-1;std::fill(std::begin(held),std::end(held),0);return false;}
 bool keyboard=msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN||msg==WM_KEYUP||msg==WM_SYSKEYUP;
 bool down=msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN||msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MBUTTONDOWN||msg==WM_XBUTTONDOWN;
 bool wheel=msg==WM_MOUSEWHEEL;
 if(!down&&!keyboard&&!wheel&&msg!=WM_LBUTTONUP&&msg!=WM_RBUTTONUP&&msg!=WM_MBUTTONUP&&msg!=WM_XBUTTONUP)return false;
 if(keyboard&&wp==VK_F4&&(lp&(1LL<<29)))return false;
 int key=keyboard?int(wp):wheel?(GET_WHEEL_DELTA_WPARAM(wp)>0?zoomIn:zoomOut):
    (msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP)?VK_LBUTTON:(msg==WM_RBUTTONDOWN||msg==WM_RBUTTONUP)?VK_RBUTTON:
    (msg==WM_MBUTTONDOWN||msg==WM_MBUTTONUP)?VK_MBUTTON:GET_XBUTTON_WPARAM(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2;
 if(key==VK_MENU)key=lp&(1LL<<24)?VK_RMENU:VK_LMENU;
 if(!valid(key))return false;
 bool repeat=keyboard&&down&&(lp&(1LL<<30));
 if(renderPanel&&open){
    if(repeat)return true;
    if(down||wheel){
        if(waiting>=0){
            if(key!=VK_ESCAPE){
                auto& b=list[waiting];auto other=findKey(key);
                // Wheel ticks cannot sustain a held action.
                if((wheel&&b.action<zoomIn)||(b.key>=zoomIn&&other&&other->action<zoomIn))return true;
                if(other)std::swap(other->key,b.key);else b.key=key;
                save();
            }
            waiting=-1;
        }else if(key==VK_ESCAPE)open=false;
        else if(key==VK_LBUTTON)click(2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f,1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height));
        else if(wheel)page=std::clamp(page+(key==zoomIn?-1:1),0,(total-1)/rows);
        return true;
    }
 }
 bool playing=(mode==Mode::Playing||mode==Mode::Build)&&!commandOpen&&!onlinePanel;
 int action=held[key];
 if(!down&&!wheel){
    if(!action)return false;
    held[key]=0;
    if(action<=VK_RBUTTON&&(!playing||inventoryOpen||campMenu||radialPage))return true;
 }else{
    if(!playing||(!keyboard&&(inventoryOpen||campMenu||radialPage||(!captured&&mode==Mode::Playing))))return false;
    if(key==VK_ESCAPE&&(inventoryOpen||campMenu||radialPage||mode==Mode::Build))return false;
    auto binding=findKey(key);
    if(!binding)return findAction(key)!=nullptr;
    action=binding->action;
    if(!keyboard&&mode==Mode::Build)return false;
    if(repeat&&held[key]!=action)return true;
    if(keyboard&&action<=VK_RBUTTON&&(inventoryOpen||campMenu||radialPage||mode==Mode::Build))return true;
    if(!wheel)held[key]=action;
 }
 if(action>=zoomIn){
    if(wheel&&action==key)return false;
    if(down||wheel){msg=WM_MOUSEWHEEL;wp=MAKEWPARAM(0,action==zoomIn?WHEEL_DELTA:-WHEEL_DELTA);return false;}
    return true;
 }
 if(action==VK_LBUTTON||action==VK_RBUTTON){
    if(repeat)return true;
    msg=action==VK_LBUTTON?(down?WM_LBUTTONDOWN:WM_LBUTTONUP):(down?WM_RBUTTONDOWN:WM_RBUTTONUP);
    return false;
 }
 if(!keyboard){msg=down?WM_KEYDOWN:WM_KEYUP;lp=0;}
 wp=WPARAM(action);
 return false;
}
}
