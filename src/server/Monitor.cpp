#include "EDWRelay.hpp"
#include "Database.h"
#include "LowPolyMesh.h"
static std::vector<edw::lowpoly::Mesh> models;
static ene::EDWRelay stability;
#include <windows.h>
#include <commctrl.h>
#include <fstream>
#include <sstream>
#include <regex>
#include <memory>
#include <algorithm>
#include <vector>
#include <string>
static HWND consoleBox,intervalBox,worldBox,window,portBox,capacityBox,nameBox,statusBox,players,logBox,startBtn,stopBtn;
static HFONT font;
static HBRUSH bg,field;
static ENetHost* host=nullptr;
static unsigned capacity=8,port=27015;
static std::string worldKey="world";
static std::string name="Eternal Server";
static unsigned lastRx=0,lastTx=0;
static ULONGLONG lastSample=0;
static std::vector<unsigned> ids;
static std::string configPath;
static std::string get(HWND h){int n=GetWindowTextLengthA(h);std::string s(n+1,'\0');GetWindowTextA(h,s.data(),n+1);s.resize(n);return s;}
static std::wstring wide(const std::string& s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    std::wstring w(n,0);MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),n);return w;
}
static std::string utf(HWND input){
    wchar_t w[512]{};int n=GetWindowTextW(input,w,512);
    char s[2048]{};int k=WideCharToMultiByte(CP_UTF8,0,w,n,s,sizeof s,nullptr,nullptr);
    return std::string(s,k);
}
static void consoleLog(const std::string& s){if(GetWindowTextLengthA(logBox)>24000)SetWindowTextA(logBox,"");SendMessageA(logBox,EM_SETSEL,-1,-1);SendMessageW(logBox,EM_REPLACESEL,FALSE,(LPARAM)wide(s+"\r\n").c_str());}
static bool advanced(const std::string& field,const std::string& value){
    if(field=="pvp"){if(value!="true"&&value!="false")return false;stability.pvp=value=="true";return true;}
    if(field=="spawnNpcs"){if(value!="true"&&value!="false")return false;stability.spawnNpcs=value=="true";return true;}
    if(field=="spawnMonsters"){if(value!="true"&&value!="false")return false;stability.spawnMonsters=value=="true";return true;}
    if(field=="chatEnabled"){if(value!="true"&&value!="false")return false;stability.chatEnabled=value=="true";return true;}
    if(value.empty()||value.size()>5||value.find_first_not_of("0123456789")!=value.npos)return false;
    int n=std::stoi(value);
    if(field=="attackCooldownMs"&&n>=100&&n<=3000){stability.attackCooldownMs=n;return true;}
    if(field=="pvpDamagePercent"&&n>=1&&n<=500){stability.pvpDamagePercent=n;return true;}
    if(field=="npcDamagePercent"&&n>=1&&n<=500){stability.npcDamagePercent=n;return true;}
    if(field=="chatCooldownMs"&&n>=100&&n<=5000){stability.chatCooldownMs=n;return true;}
    return false;
}
static void save(){std::ostringstream f;f<<"{\n  \"name\": \""<<name<<"\",\n  \"autosaveSeconds\": "<<stability.interval<<",\n  \"world\": \""<<worldKey<<"\",\n  \"port\": "<<port<<",\n  \"capacity\": "<<capacity<<std::boolalpha<<",\n  \"pvp\": "<<stability.pvp<<",\n  \"spawnNpcs\": "<<stability.spawnNpcs<<",\n  \"spawnMonsters\": "<<stability.spawnMonsters<<",\n  \"chatEnabled\": "<<stability.chatEnabled<<",\n  \"attackCooldownMs\": "<<stability.attackCooldownMs<<",\n  \"pvpDamagePercent\": "<<stability.pvpDamagePercent<<",\n  \"npcDamagePercent\": "<<stability.npcDamagePercent<<",\n  \"chatCooldownMs\": "<<stability.chatCooldownMs<<"\n}\n";try{edw::accounts::replace(configPath,f.str());}catch(...){consoleLog("Could not save Config.json");}}
static void load(){std::ifstream f(configPath);std::string s((std::istreambuf_iterator<char>(f)),{});std::regex opt(R"opt("([A-Za-z]+)"\s*:\s*(true|false|[0-9]+))opt");
for(std::sregex_iterator i(s.begin(),s.end(),opt),end;i!=end;++i)advanced((*i)[1].str(),(*i)[2].str());
std::smatch m;try{if(std::regex_search(s,m,std::regex(R"key("autosaveSeconds"\s*:\s*([0-9]+))key")))stability.interval=std::clamp(std::stoi(m[1]),1,600);if(std::regex_search(s,m,std::regex(R"key("world"\s*:\s*"([a-zA-Z0-9_-]{1,32})")key")))worldKey=m[1];if(std::regex_search(s,m,std::regex("\"port\"\\s*:\\s*([0-9]+)")))port=std::clamp(std::stoi(m[1]),1,65535);if(std::regex_search(s,m,std::regex("\"capacity\"\\s*:\\s*([0-9]+)")))capacity=std::clamp(std::stoi(m[1]),1,128);if(std::regex_search(s,m,std::regex("\"name\"\\s*:\\s*\"([^\"]*)\"")))name=m[1];}catch(...){}}
static void stop(){if(host){if(!stability.flush())consoleLog("Error al guardar");for(size_t i=0;i<host->peerCount;++i)if(host->peers[i].state==ENET_PEER_STATE_CONNECTED)enet_peer_disconnect_now(&host->peers[i],0);enet_host_destroy(host);host=nullptr;stability.world.close();consoleLog("Server stopped");}EnableWindow(startBtn,TRUE);EnableWindow(stopBtn,FALSE);for(HWND h:{portBox,capacityBox,nameBox,worldBox,intervalBox})EnableWindow(h,TRUE);SetWindowTextA(statusBox,"OFFLINE");SendMessageA(players,LB_RESETCONTENT,0,0);ids.clear();}
static void start(){if(host)return;try{int t=std::stoi(get(intervalBox));if(t<1||t>600)throw 1;stability.interval=t;int p=std::stoi(get(portBox)),c=std::stoi(get(capacityBox));if(p<1||p>65535||c<1||c>128)throw 1;port=p;capacity=c;worldKey=get(worldBox);if(!std::regex_match(worldKey,std::regex("[a-zA-Z0-9_-]{1,32}")))throw 1;name=utf(nameBox);if(name.empty()||name.find_first_of("\"\\\r\n")!=std::string::npos)throw 1;}catch(...){consoleLog("Invalid configuration");return;}ENetAddress a{};enet_address_set_host_ip(&a,"127.0.0.1");a.port=(enet_uint16)port;host=enet_host_create(&a,capacity,2,0,0);if(!host){consoleLog("Cannot bind UDP port; close other server instances");return;}host->intercept=ene::statusQuery;host->maximumPacketSize=65536;host->maximumWaitingData=262144;stability.reset(host->peerCount);
 stability.access=std::filesystem::path(configPath).parent_path()/"Permissions"/worldKey;
 bool opened=false;
 try{
     stability.accounts=edw::database::accounts()/"Accounts";
     std::filesystem::create_directories(stability.accounts);
     auto dir=edw::database::world(std::filesystem::path(configPath).parent_path(),worldKey);
     consoleLog("Cuentas: "+stability.accounts.string());consoleLog("Mundo: "+dir.string());
     consoleLog(std::filesystem::exists(dir/"terrain.edw")?"Cargando terreno":"Generando mundo nuevo");
     namespace packs=edw::packs;
     auto base=std::filesystem::path(configPath).parent_path();
     packs::setup(base,true);
     packs::defaults(base/"server.properties",
        "# EDW - restart to apply. Config.json controls port, players and combat.\n"
        "motd=Eternal Darkness World\nwhite-list=false\nplayer-idle-timeout=0\nallow-external-shaders=false\nallow-external-textures=false\n");
     packs::defaults(dir/"world.properties","# Seed applies only on creation. 0 = random\nlevel-seed=0\nspawn-protection=8\n");
     for(auto role:{"Allowed","Banned","Admins","Builders","Players"})std::filesystem::create_directories(stability.access/role);
     packs::defaults(stability.access/"README.txt","Use the UUID from Players. Create empty files named by UUID without extension in Allowed, Banned or Builders. Banned overrides Admins. Reconnect to apply.\n");
     auto props=packs::read(base/"server.properties"),rules=packs::read(dir/"world.properties");
     auto plugins=packs::collect(base/"Plugins");
     stability.content=packs::resolve(base);
     stability.content.externalShaders=props["allow-external-shaders"]=="true";
     stability.content.externalTextures=props["allow-external-textures"]=="true";
     stability.whitelist=props.contains("white-list")&&props["white-list"]!="false";
     stability.idleMinutes=packs::number(props["player-idle-timeout"],0,0,1440);
     stability.protection=packs::number(rules["spawn-protection"],8,0,96);
     stability.welcome=plugins.contains("welcome")?plugins["welcome"]:props["motd"];
     stability.pluginMute=plugins["blockChat"]=="true";
     opened=stability.world.open(dir,name,packs::number(rules["level-seed"],0,0,999999999));
     if(opened){
         auto marker=dir/"world.id";std::ifstream in(marker);std::string id;in>>id;in.close();
         if(id.size()!=36||id.find_first_not_of("0123456789abcdef-")!=id.npos){
             id=edw::accounts::newId();edw::accounts::replace(marker,id);
         }
         stability.worldId=id;
         consoleLog("Server profiles / whitelist "+std::string(stability.whitelist?"ON":"OFF")+" / Chi "+std::to_string(stability.content.chi)+"%");
     }
     if(opened){
         consoleLog("Cargando modelos base y simulacion");
         models.clear();
         auto assets=std::filesystem::path(configPath).parent_path().parent_path()/"assets"/"lowpoly";
         for(auto file:edw::lowpoly::bodyFiles){
             auto path=assets/(std::string(file)+".bin");
             if(std::filesystem::exists(path))models.push_back(edw::lowpoly::load(path));
         }
         stability.warmup();
         consoleLog("Mundo listo / modelos: "+std::to_string(models.size())+" / NPC: 6");
         consoleLog("/config pvp false | /config spawnMonsters true | /config npcDamagePercent 100");
     }
 }catch(...){opened=false;consoleLog("No se pudo cargar el mundo o los modelos");}
 if(!opened){
    consoleLog("World locked, damaged or unavailable");stop();return;
 }
 consoleLog("World: "+worldKey);save();lastSample=GetTickCount64();lastRx=lastTx=0;EnableWindow(startBtn,FALSE);EnableWindow(stopBtn,TRUE);for(HWND h:{portBox,capacityBox,nameBox,worldBox,intervalBox})EnableWindow(h,FALSE);consoleLog("Server started on 127.0.0.1:"+std::to_string(port));}
static void tick(){if(!host)return;ENetEvent e{};for(int i=0;i<256;++i){int rc=enet_host_service(host,&e,0);if(rc<0){consoleLog("Network error");stop();return;}if(!rc)break;stability.event(host,e,consoleLog);}stability.tick(host,consoleLog);auto now=GetTickCount64();if(now-lastSample<1000)return;double dt=(now-lastSample)/1000.0;unsigned rx=host->totalReceivedData,tx=host->totalSentData;std::ostringstream s;s<<"ONLINE   |   "<<host->connectedPeers<<" / "<<capacity<<" players   |   RX "<<(unsigned)((rx-lastRx)/dt)<<" B/s   TX "<<(unsigned)((tx-lastTx)/dt)<<" B/s";SetWindowTextA(statusBox,s.str().c_str());lastSample=now;lastRx=rx;lastTx=tx;int selected=(int)SendMessageA(players,LB_GETCURSEL,0,0);unsigned old=selected>=0&&selected<(int)ids.size()?ids[selected]:~0u;ids.clear();SendMessageA(players,LB_RESETCONTENT,0,0);for(unsigned i=0;i<host->peerCount;++i){auto& p=host->peers[i];if(p.state!=ENET_PEER_STATE_CONNECTED)continue;std::ostringstream row;row<<stability.display(i)<<"  #"<<i<<"  S"<<stability.at(i).id<<(stability.at(i).ready?"":" HANDSHAKE")<<(stability.at(i).warned?" WARNING":"")<<"     RTT "<<p.roundTripTime<<" ms     Loss "<<(100.0*p.packetLoss/ENET_PEER_PACKET_LOSS_SCALE)<<"%";SendMessageW(players,LB_ADDSTRING,0,(LPARAM)wide(row.str()).c_str());if(i==old)SendMessageA(players,LB_SETCURSEL,ids.size(),0);ids.push_back(i);}}
static HWND control(const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id=0){HWND v=CreateWindowExW(0,wide(cls).c_str(),wide(text).c_str(),WS_CHILD|WS_VISIBLE|style,x,y,w,h,window,(HMENU)(INT_PTR)id,GetModuleHandleA(nullptr),nullptr);SendMessageA(v,WM_SETFONT,(WPARAM)font,TRUE);return v;}
static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){switch(msg){case WM_CREATE:window=h;font=CreateFontA(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");bg=CreateSolidBrush(RGB(17,23,33));field=CreateSolidBrush(RGB(30,41,56));control("STATIC","ETERNAL NETWORK ENGINE FOR EDW  |  0.1.12",0,20,15,720,30);control("STATIC","Server name",0,20,58,230,22);control("STATIC","UDP port",0,300,58,100,22);control("STATIC","Capacity",0,430,58,100,22);nameBox=control("EDIT",name.c_str(),WS_BORDER|ES_AUTOHSCROLL,20,82,260,30);portBox=control("EDIT",std::to_string(port).c_str(),WS_BORDER|ES_NUMBER,300,82,110,30);capacityBox=control("EDIT",std::to_string(capacity).c_str(),WS_BORDER|ES_NUMBER,430,82,100,30);control("STATIC","World ID",0,550,58,180,22);worldBox=control("EDIT",worldKey.c_str(),WS_BORDER|ES_AUTOHSCROLL,550,82,185,30);startBtn=control("BUTTON","Start",0,20,125,110,32,1);stopBtn=control("BUTTON","Stop",0,140,125,110,32,2);control("BUTTON","Restart",0,260,125,110,32,3);control("BUTTON","Kick selected",0,380,125,150,32,4);statusBox=control("STATIC","OFFLINE",0,20,175,720,28);control("STATIC","Connected players",0,20,215,720,25);players=control("LISTBOX","",WS_BORDER|WS_VSCROLL|LBS_NOTIFY,20,245,720,104);control("STATIC","Consola   /help",0,20,355,720,25);logBox=control("EDIT","",WS_BORDER|WS_VSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL,20,380,720,166);control("STATIC","Autosave (s)",0,550,132,100,22);
intervalBox=control("EDIT",std::to_string(stability.interval).c_str(),WS_BORDER|ES_NUMBER,650,125,85,30);
consoleBox=control("EDIT","",WS_BORDER|ES_AUTOHSCROLL,20,556,575,32,9);
control("BUTTON","Ejecutar",0,605,556,135,32,5);
consoleLog("Start para iniciar. /help para comandos. Ajustes guardados al iniciar.");
EnableWindow(stopBtn,FALSE);SetTimer(h,1,33,nullptr);return 0;case WM_TIMER:tick();return 0;case WM_COMMAND:switch(LOWORD(wp)){case 5:if(host){auto cmd=utf(consoleBox);
if(cmd.starts_with("/config ")){
    std::istringstream args(cmd.substr(8));std::string option,value;args>>option>>value;
    if(advanced(option,value)){save();consoleLog(option+" = "+value);}
    else consoleLog("Config no valida. Consulta Config.json");
}else stability.console(host,cmd,consoleLog);SetWindowTextW(consoleBox,L"");}else consoleLog("Server offline");break;case 1:start();break;case 2:stop();break;case 3:stop();start();break;case 4:{int i=(int)SendMessageA(players,LB_GETCURSEL,0,0);if(host&&i>=0&&i<(int)ids.size()&&host->peers[ids[i]].state==ENET_PEER_STATE_CONNECTED){enet_peer_disconnect_now(&host->peers[ids[i]],ene::Kick);consoleLog("KICK "+std::to_string(ids[i]));}break;}}return 0;case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:SetTextColor((HDC)wp,RGB(225,235,245));SetBkColor((HDC)wp,msg==WM_CTLCOLORSTATIC?RGB(17,23,33):RGB(30,41,56));return (LRESULT)(msg==WM_CTLCOLORSTATIC?bg:field);case WM_DESTROY:KillTimer(h,1);stop();PostQuitMessage(0);return 0;}return DefWindowProcA(h,msg,wp,lp);}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show){try{ene::Runtime runtime;char path[MAX_PATH]{};GetModuleFileNameA(nullptr,path,MAX_PATH);configPath=std::string(path);configPath=configPath.substr(0,configPath.find_last_of("\\/")+1)+"Config.json";load();if(!std::filesystem::exists(configPath))save();WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.hIcon=LoadIconA(inst,MAKEINTRESOURCEA(101));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=CreateSolidBrush(RGB(17,23,33));wc.lpszClassName="ENE Monitor";RegisterClassA(&wc);HWND h=CreateWindowA(wc.lpszClassName,"Eternal Network Engine for EDW",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,780,660,nullptr,nullptr,inst,nullptr);if(!h)return 1;ShowWindow(h,show);MSG m;while(GetMessageW(&m,nullptr,0,0)>0){
 if(m.hwnd==consoleBox&&m.message==WM_KEYDOWN&&m.wParam==VK_RETURN){SendMessageW(h,WM_COMMAND,5,0);continue;}
 TranslateMessage(&m);DispatchMessageW(&m);}DeleteObject(font);DeleteObject(bg);DeleteObject(field);DeleteObject(wc.hbrBackground);return 0;}catch(...){MessageBoxA(nullptr,"Network initialization failed","ENE",MB_ICONERROR);return 1;}}
