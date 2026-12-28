// Native world fixtures and pattern workspace, sharing one tailoring inventory.
namespace atelier {
using namespace edw::tailor;
static std::array<voxel::DynamicBox,3> stations{};
static bool placed=false,relocate=false,drag=false,spin=false;
static int aimed=-1,viewId=0,page=0,tool=0,dye=1,fabric=0,down=-1,hover=-1,join=-1,lastX=0,lastY=0;
static float angle=0,zoom=1,pan=0,panX=0;
static int sizeId=1;
static constexpr float sizes[]={.60f,1.f,1.52f};
static std::string notice;
static std::filesystem::path file;
static std::vector<Inventory> undo;
static const lowpoly::Catalog* models=nullptr;
static constexpr const char* views[]={"MESA","HOMBRE","MUJER"};
static constexpr Color gold{.96f,.76f,.4f},cyan{.45f,.92f,.84f},white{.87f,.91f,.94f},panel{.043f,.067f,.10f};
struct Hit {float x,y,w,h;int id;};
static std::vector<Hit> buttons;
struct Pick{Vec a,b,c;int id;};
static std::vector<Pick> picks;
static XMFLOAT4X4 matrix;
static bool save(){
    auto temp=file;temp+=L".tmp";
    std::ofstream out(temp);sewing.write(out);out.close();
    if(!out||!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        notice="ERROR AL GUARDAR";return false;
    }
    return true;
}
static void remember(){if(undo.size()>=24)undo.erase(undo.begin());undo.push_back(sewing);}
static void sync(voxel::Terrain& t){if(placed)for(auto b:stations)t.dynamicBoxes.push_back(b);}
static bool place(World& w){
    auto& t=*w.terrain;buildingSite.sync(t);
    auto p=w.player;auto next=stations;
    for(int attempt=0;attempt<8;++attempt){
        float a=yaw+attempt*original::pi*.25f;
        int dx=int(std::round(std::sin(a))),dz=int(std::round(std::cos(a)));
        bool flip=std::abs(std::sin(a))>std::abs(std::cos(a));
        bool ok=true;float y0=0;
        for(int i=0;i<3;++i){
            float offset=i==0?0:i==1?-1.65f:1.65f;
            float x=p.x+dx*3.f+(flip?0:offset),z=p.z+dz*3.f+(flip?offset:0);
            float y=t.surfaceField.floorBelow(x,p.y+1,z);
            if(!i)y0=y;
            auto& b=next[i];b={x,y,z,i?.56f:2.f,i?1.9f:.91f,i?.54f:1.18f,0};
            if(std::abs(y-p.y)>1.6f||std::abs(y-y0)>.35f)ok=false;
            for(float sx:{-.49f,0.f,.49f})for(float sz:{-.49f,0.f,.49f}){
                float px=x+sx*b.w,pz=z+sz*b.d;
                if(std::abs(t.surfaceField.floorBelow(px,y+.4f,pz)-y)>.12f||t.solidAt(px,y+.2f,pz)||t.solidAt(px,y+.8f,pz))ok=false;
            }
            for(auto q:t.dynamicBoxes)if(std::abs(x-q.x)<(q.w+b.w)*.5f&&std::abs(z-q.z)<(q.d+b.d)*.5f&&y+b.h>q.y&&q.y+q.h>y+.01f)ok=false;
        }
        if(ok){stations=next;placed=true;sync(t);return true;}
    }
    sync(t);return false;
}
static int target(const World& w){
    if(!placed||combatMode||spectator||selectedPlan>=0)return -1;
    auto p=aimOrigin(w),dir=fluid::lookDirection(yaw,pitch);
    surfaceworld::Point o{p.x,p.y,p.z},d{dir.x,dir.y,dir.z};
    float range=4.8f;auto hit=w.terrain->surfaceField.ray(o,d,range);
    if(hit.hit)range=building::distance(o,hit.p)+.03f;
    int result=-1;
    for(int i=0;i<3;++i){
        float k=building::rayBox(o,d,stations[i],range,.075f);
        if(k>=0&&k<range){range=k;result=i;}
    }
    return result;
}
static void changeView(int id){viewId=id;angle=0;pan=panX=0;zoom=1;hover=down=-1;drag=spin=false;picks.clear();}
static void enter(HWND hwnd){
    changeView(aimed);mode=Mode::Tailor;capture(hwnd,false);
    std::fill(std::begin(keys),std::end(keys),false);interactRequest=false;buildHoldTarget=-1;
    page=sewing.current/9;join=-1;buttons.clear();notice="INVENTARIO COMPARTIDO";
}
static void leave(HWND hwnd){
    drag=spin=false;ReleaseCapture();
    if(!save())return;
    mode=Mode::Playing;capture(hwnd,focused);
}
static void station(std::vector<Vertex>& v,int id,Vec base,bool editor){
    auto& cloth=sewing.active();
    auto pos=[&](float x,float y,float z){return blank::add(base,{x,y,z});};
    auto block=[&](float x,float y,float z,float w,float h,float d,Color c){box(v,pos(x,y,z),{w,h,d},c);};
    auto face=[&](Vec a,Vec b,Vec c,Color color,int cell){
        tri(v,a,b,c,color);if(editor)picks.push_back({a,b,c,cell});
    };
    if(!id){
        for(float x:{-.86f,.86f})for(float z:{-.46f,.46f})block(x,0,z,.1f,.83f,.1f,{.27f,.14f,.08f});
        block(0,.71f,0,1.92f,.12f,1.04f,{.32f,.16f,.085f});
        block(0,.81f,0,2,.09f,1.18f,{.53f,.31f,.16f});
        block(0,.902f,0,1.38f,.006f,1.15f,{.055f,.19f,.19f});
        for(int i=0;i<4;++i){
            float z=-.39f+.22f*i;
            block(-.84f,.90f,z,.14f,.17f,.14f,threadColor(1+i,true));
            block(-.84f,1.07f,z,.17f,.02f,.17f,gold);
        }
        block(.84f,.9f,0,.10f,.025f,1.04f,gold);
        for(int i=0;i<21;++i)block(.82f,.926f,-.5f+i*.05f,i%5?.03f:.07f,.003f,.006f,panel);
        for(int i=0;i<N;++i){
            float x=(i%W-W*.5f)*.056f,z=(H*.5f-i/W-1)*.056f;
            float gap=editor?.0012f:0.f;auto color=threadColor(cloth.cells[i],true);
            if(editor&&i==hover)color=gold;
            if(editor&&drag&&tool==0&&down>=0&&hover>=0&&i%W>=std::min(down%W,hover%W)&&i%W<=std::max(down%W,hover%W)&&i/W>=std::min(down/W,hover/W)&&i/W<=std::max(down/W,hover/W))color=shade(color,.53f);
            auto a=pos(x,.912f,z),b=pos(x+.056f-gap,.912f,z),c=pos(x+.056f-gap,.912f,z+.056f-gap),d=pos(x,.912f,z+.056f-gap);
            face(a,b,c,color,i);face(a,c,d,color,i);
        }
        return;
    }
    block(0,0,0,.65f,.05f,.56f,{.19f,.23f,.28f});block(0,.05f,0,.59f,.018f,.51f,gold);
    auto& body=models->bodies[id-1];
    float scale=blank::modelScale*(editor?sizes[sizeId]:1.f);
    auto at=[&](Vec p){return pos(p.x*scale,.07f+p.y*scale,p.z*scale);};
    for(auto& t:body){
        Vec p[3];
        for(int i=0;i<3;++i)p[i]=anatomy::rest(t.bone,t.points[i]);
        auto n=lowpoly::unit(lowpoly::cross(blank::sub(p[1],p[0]),blank::sub(p[2],p[0])));
        float light=.73f+.23f*std::abs(n.z)+.06f*std::abs(n.y);
        face(at(p[0]),at(p[1]),at(p[2]),shade({.98f,.97f,.94f},light),-1);
        auto line=[&](bool vertical,float h){
            Vec ends[2];int count=0;
            for(int i=0;i<3;++i){
                Vec a=p[i],b=p[(i+1)%3];float u=vertical?a.x:a.y,w=vertical?b.x:b.y;
                if((u<h)!=(w<h)&&count<2)ends[count++]=blank::mix(a,b,(h-u)/(w-u));
            }
            if(count!=2)return;
            Vec offset=blank::mul(lowpoly::unit(blank::add(t.normals[0],t.normals[1])),.034f);
            Vec a=blank::add(ends[0],offset),b=blank::add(ends[1],offset);
            Vec d=vertical?Vec{.049f,0,0}:Vec{0,.049f,0};
            quad(v,at(a),at(b),at(blank::add(b,d)),at(blank::add(a,d)),{.24f,.32f,.35f});
        };
        for(float y:{2.5f,6.f,10.f,15.6f,18.f,20.f,23.f,26.f,29.f,31.5f,34.5f})line(false,y);
        for(float x:{-4.6f,-1.8f,0.f,1.8f,4.6f})line(true,x);
    }
    for(auto& f:tailor::surface(body,cloth.shape)){
        auto code=cloth.cells[f.cell];if(!code)continue;
        auto q=[&](const tailor::Point& u){return at(blank::add(u.p,blank::mul(u.n,.20f)));};
        auto color=threadColor(code,true);
        if(editor&&hover==f.cell)color=gold;
        face(q(f.a),q(f.b),q(f.c),shade(color,.78f+.21f*std::abs(f.a.n.z)),f.cell);
    }
}
static void fixtures(std::vector<Vertex>& v,Vec eye){
    if(!placed)return;
    for(int i=0;i<3;++i){auto b=stations[i];if(std::hypot(eye.x-b.x,eye.z-b.z)<22.f)station(v,i,{b.x,b.y,b.z},false);}
}
static void camera(Vec& eye,Vec& focus){
    float size=sizes[sizeId];
    float d=(viewId?1.98f*std::max(1.f,size):1.50f)/zoom;
    focus=viewId?Vec{0,.07f+.89f*size+pan,0}:Vec{panX,.91f,pan};
    eye=viewId?Vec{d*std::sin(angle),focus.y,-d*std::cos(angle)}:Vec{panX,focus.y+d,pan-.001f};
}
static int pick(float x,float y){
    auto vp=XMLoadFloat4x4(&matrix);
    auto project=[&](Vec p){
        auto q=XMVector3TransformCoord(XMVectorSet(p.x,p.y,p.z,1),vp);
        return Vec{XMVectorGetX(q),XMVectorGetY(q),XMVectorGetZ(q)};
    };
    int answer=-1;float best=1;
    for(auto& f:picks){
        auto a=project(f.a),b=project(f.b),c=project(f.c);
        float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
        if(std::abs(den)<1.e-10f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/den,w=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/den;
        if(u<0||w<0||u+w>1)continue;
        float z=u*a.z+w*b.z+(1-u-w)*c.z;if(z>=0&&z<best){answer=f.id;best=z;}
    }
    return answer;
}
static void ui(std::vector<Vertex>& v,float aspect){
    buttons.clear();auto& p=sewing.active();
    auto label=[&](std::string s,float x,float y,float w,Color c,float size=.009f){
        size=std::min(size,(w-.012f)*aspect/(6*std::max(1.f,float(s.size()))));
        text(v,s.c_str(),x+(w-6*s.size()*size/aspect)*.5f,y+3.5f*size,size,aspect,c);
    };
    auto btn=[&](int id,std::string s,float x,float y,float w,bool on=false,float h=.083f){
        buttons.push_back({x,y+h*.5f,w,h,id});
        rect(v,x,y+h*.5f,w,h,on?Color{.14f,.33f,.35f}:Color{.085f,.131f,.18f});
        if(on)rect(v,x,y+h*.5f,.005f,h,gold);
        label(s,x,y,w,on?gold:white);
    };
    rect(v,-1,1,2,.16f,panel);rect(v,-1,.84f,2,.004f,cyan);
    rect(v,-1,.84f,.425f,1.68f,panel);rect(v,.575f,.84f,.425f,1.68f,panel);
    rect(v,-1,-.84f,2,.16f,panel);
    label("SASTRERIA",-.99f,.921f,.39f,gold,.016f);
    for(int i=0;i<3;++i)btn(10+i,views[i],-.42f+.285f*i,.922f,.27f,i==viewId);
    btn(1,"GUARDAR",.585f,.922f,.19f);btn(2,"SALIR",.79f,.922f,.19f);
    label("TELAS Y RECORTES",-.99f,.761f,.40f,cyan,.010f);
    page=std::clamp(page,0,(int(sewing.stock.size())-1)/9);
    for(int i=0;i<9;++i){
        int id=page*9+i;if(id>=int(sewing.stock.size()))break;
        auto& q=sewing.stock[id];float y=.644f-.121f*i;
        int code=*std::find_if(q.cells.begin(),q.cells.end(),[](auto x){return x!=0;});
        std::string title=std::to_string(id+1)+" "+names[(code-1)/8]+" "+std::to_string(q.area());
        if(sewing.worn[q.shape]==id)title+=" *";
        btn(100+id,title,-.942f,y,.349f,id==sewing.current||join==id,.105f);
        rect(v,-.976f,y+.048f,.026f,.096f,threadColor(code,true));
    }
    btn(3,"<",-.97f,-.46f,.093f);btn(4,">",-.7f,-.46f,.093f);
    label(std::to_string(page+1)+" / "+std::to_string((sewing.stock.size()+8)/9),-.87f,-.46f,.16f,white);
    btn(5,std::string("TELA / ")+names[fabric],-.977f,-.583f,.378f);
    btn(6,"+ NUEVA TELA",-.977f,-.714f,.378f,true);
    label("PATRON",.59f,.76f,.39f,cyan,.011f);
    for(int i=0;i<3;++i)btn(20+i,labels[i],.59f+i*.132f,.65f,.126f,i==p.shape);
    btn(30,"CORTAR",.59f,.53f,.188f,tool==0);btn(31,"PINTAR",.795f,.53f,.188f,tool==1);
    for(int i=0;i<8;++i){
        float x=.59f+i*.05f;
        buttons.push_back({x,.456f,.046f,.081f,40+i});
        rect(v,x,.456f,.046f,.081f,i==dye?white:panel);
        rect(v,x+.004f,.448f,.038f,.065f,threadColor(i+1,true));
    }
    btn(7,"TENIR TODO",.59f,.291f,.39f);
    label("MOVER RECORTE",.59f,.167f,.39f,cyan);
    const char* arrows[]={"IZQ","DER","SUBIR","BAJAR"};
    for(int i=0;i<4;++i)btn(50+i,arrows[i],.59f+i*.1f,.064f,.092f);
    btn(8,join<0?"COSER CON OTRA PIEZA":"ELIGE PIEZA / CANCELAR",.59f,-.066f,.39f,join>=0);
    btn(9,"DESHACER",.59f,-.185f,.39f);
    btn(13,"CENTRAR VISTA",.59f,-.304f,.39f);
    if(viewId){
        const char* scaleName[]={"TALLA / DUENDE","TALLA / HUMANO","TALLA / OGRO"};
        btn(15,scaleName[sizeId],.59f,-.437f,.39f,true);
    }else label("PRUEBA LIBRE",.59f,-.457f,.39f,gold);
    btn(14,sewing.worn[p.shape]==sewing.current?"QUITAR DEL JUGADOR":"VESTIR AL JUGADOR",.59f,-.58f,.39f,true);
    label(std::string(labels[p.shape])+" / "+std::to_string(p.area())+" CELDAS",.59f,-.721f,.39f,white);
    label(notice,-.99f,-.89f,1.98f,cyan);
    label("IZQ ARRASTRA PARA CORTAR O PINTAR  /  DER GIRA Y DESPLAZA  /  RUEDA ZOOM  /  ESC GUARDA Y SALE",-.99f,-.955f,1.98f,white,.0076f);
}
static void action(HWND hwnd,int id){
    notice.clear();
    if(id>=100){
        int index=id-100;
        if(index>=int(sewing.stock.size()))return;
        if(join>=0){
            remember();
            if(!sewing.sew(index)){undo.pop_back();notice="LOS BORDES DEBEN TOCARSE SIN SUPERPONERSE";}
            else notice="COSTURA COMPLETA";
            join=-1;page=sewing.current/9;
        }else sewing.current=index;
        return;
    }
    if(id==3||id==4){page+=id==3?-1:1;return;}
    if(id==8){join=join>=0?-1:sewing.current;notice=join>=0?"SELECCIONA EL RECORTE A COSER EN EL INVENTARIO":"";return;}
    join=-1;
    if(id==1){if(save())notice="INVENTARIO GUARDADO";}
    else if(id==2)leave(hwnd);
    else if(id==5)fabric=(fabric+1)%5;
    else if(id==6){
        remember();if(!sewing.add(fabric,dye)){undo.pop_back();notice="INVENTARIO LLENO";}
        page=sewing.current/9;
    }else if(id==7){remember();for(auto& c:sewing.active().cells)if(c)c=1+(c-1)/8*8+dye;}
    else if(id==9){
        if(undo.empty())notice="SIN CAMBIOS";
        else{sewing=std::move(undo.back());undo.pop_back();page=sewing.current/9;}
    }else if(id>=10&&id<=13)changeView(id==13?viewId:id-10);
    else if(id==15){sizeId=(sizeId+1)%3;changeView(viewId);}
    else if(id==14){
        remember();
        if(!sewing.equip(anatomyOf(models->bodies[look.body]))){notice="FALTA LA REGION CORPORAL";undo.pop_back();}
        else notice=sewing.worn[sewing.active().shape]>=0?"PRENDA EQUIPADA":"PRENDA RETIRADA";
    }else if(id>=20&&id<23&&sewing.active().shape!=id-20){remember();sewing.reshape(id-20);changeView(viewId);}
    else if(id==30||id==31)tool=id-30;
    else if(id>=40&&id<48){dye=id-40;tool=1;}
    else if(id>=50&&id<54){
        remember();if(!sewing.move((id==51)-(id==50),(id==53)-(id==52))){undo.pop_back();notice="LIMITE DEL PATRON";}
    }
}
static void paint(int i){
    if(i<0)return;
    auto& c=sewing.active().cells[i];if(c)c=1+(c-1)/8*8+dye;
}
static bool input(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_KEYDOWN){
        if(!(lp&(1LL<<30))){
            if(wp==VK_ESCAPE)leave(hwnd);
            else if(wp=='Z'&&GetKeyState(VK_CONTROL)<0&&!drag)action(hwnd,9);
            else if(wp=='S'&&GetKeyState(VK_CONTROL)<0)action(hwnd,1);
        }
        return true;
    }
    if(msg==WM_CHAR||msg==WM_KEYUP||(msg==WM_SYSKEYDOWN&&wp!=VK_F4))return true;
    if(msg==WM_CAPTURECHANGED||msg==WM_KILLFOCUS){drag=spin=false;return false;}
    if(msg<WM_MOUSEFIRST||msg>WM_MOUSELAST)return false;
    int mx=GET_X_LPARAM(lp),my=GET_Y_LPARAM(lp);
    float x=2.f*mx/std::max(width,1u)-1,y=1-2.f*my/std::max(height,1u);
    if(msg==WM_MOUSEWHEEL){zoom=std::clamp(zoom*(GET_WHEEL_DELTA_WPARAM(wp)>0?1.12f:.893f),.8f,viewId?4.f:2.4f);return true;}
    if(msg==WM_RBUTTONDOWN&&!drag){spin=true;lastX=mx;lastY=my;SetCapture(hwnd);}
    if(msg==WM_RBUTTONUP&&spin){spin=false;ReleaseCapture();}
    if(msg==WM_MOUSEMOVE&&spin){
        if(viewId)angle+=(mx-lastX)*.012f;else panX=std::clamp(panX-(mx-lastX)*.002f,-.68f,.68f);
        pan=std::clamp(pan+(my-lastY)*.002f,-.82f,.82f);
        lastX=mx;lastY=my;return true;
    }
    if(msg==WM_LBUTTONDOWN&&!spin){
        for(auto b:buttons)if(hitBox(x,y,b.x,b.y,b.w,b.h)){action(hwnd,b.id);return true;}
        down=hover=std::abs(x)<.575f&&std::abs(y)<.84f?pick(x,y):-1;
        if(down>=0){drag=true;SetCapture(hwnd);if(tool){remember();paint(down);}}
    }
    if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP){
        hover=std::abs(x)<.575f&&std::abs(y)<.84f?pick(x,y):-1;
        if(drag&&tool)paint(hover);
        if(drag&&msg==WM_LBUTTONUP){
            if(!tool&&hover>=0){
                remember();
                if(sewing.cut(down,hover)){page=(int(sewing.stock.size())-1)/9;notice="RECORTE GUARDADO / PIEZA "+std::to_string(sewing.stock.size());}
                else{undo.pop_back();notice="SELECCIONA UNA PARTE DE LA TELA";}
            }
            drag=false;ReleaseCapture();
        }
    }
    return true;
}
}
