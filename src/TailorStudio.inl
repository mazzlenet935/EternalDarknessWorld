// Native world fixtures and pattern workspace, sharing one tailoring inventory.
namespace atelier {
using namespace edw::tailor;
static edw::fixtures::Layout layout;
static std::filesystem::path layoutPath;
static int choice=-1;
static uint64_t targetId=0,liftId=0;
static edw::fixtures::Unit ghost;
static bool previewOn=false,validSpot=false,confirmPlace=false,removeRequest=false,drag=false,spin=false;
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
struct Pick{Vec a,b,c;int id;int bone=0;Vec panel[3]{};};
static std::string hotPanel;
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
static void resetFixtures(){
    layout={};choice=aimed=-1;previewOn=confirmPlace=removeRequest=false;targetId=0;
}
static void sync(voxel::Terrain& t){layout.append(t);}
static void rebuild(voxel::Terrain& t){buildingSite.sync(t);sync(t);}
static bool commit(voxel::Terrain& t,edw::fixtures::Layout next)try{
    accounts::replace(layoutPath,next.encode(true));
    layout=std::move(next);rebuild(t);return true;
}catch(...){return false;}
static void previewSpot(const World& w){
    auto& t=*w.terrain;auto p=w.player;
    float range=std::clamp(2.9f-pitch*1.6f,1.7f,4.1f);
    float x=std::round((p.x+std::sin(yaw)*range)*4)*.25f,z=std::round((p.z+std::cos(yaw)*range)*4)*.25f;
    ghost={0,choice,x,t.surfaceField.floorBelow(x,p.y+1,z),z};
    auto b=ghost.box();
    previewOn=true;
    validSpot=std::abs(p.y-ghost.y)<=1.6f&&layout.space(ghost)&&ghost.supported(t);
    for(auto& q:t.dynamicBoxes)if(std::abs(b.x-q.x)<(q.w+b.w)*.5f&&std::abs(b.z-q.z)<(q.d+b.d)*.5f&&b.y+b.h>q.y&&q.y+q.h>b.y+.01f)validSpot=false;
}
static int target(const World& w){
    targetId=0;
    if(layout.items.empty()||choice>=0||combatMode||spectator||selectedPlan>=0)return -1;
    auto p=aimOrigin(w),dir=fluid::lookDirection(yaw,pitch);
    surfaceworld::Point o{p.x,p.y,p.z},d{dir.x,dir.y,dir.z};
    float range=4.8f;auto hit=w.terrain->surfaceField.ray(o,d,range);
    if(hit.hit)range=building::distance(o,hit.p)+.03f;
    int result=-1;
    for(auto& item:layout.items){
        auto bounds=item.box();
        float k=building::rayBox(o,d,bounds,range,.075f);
        if(k>=0&&k<range){range=k;result=item.kind;targetId=item.id;}
    }
    return result;
}
static Trace mark;
static int atlasBody=0,pose=0;
static bool atlasOn=true,gridOn=true,panning=false;
static int sleeves=0;
static int form=Oval,threadKind=1;
static bool guides=true,inside=false;
static float tilt=0,mxN=0,myN=0;
static constexpr const char* instruments[]={"TIJERAS","TIZA","AGUJA","HILO","CUERDA"};
// Shared silhouettes for the tray, tool buttons and pointer.
template<class Stroke> static void glyph(int t,Stroke line){
    auto ring=[&](float x,float y,float r,Color c){
        for(int i=0;i<16;++i){
            float a=i*original::pi/8,b=(i+1)*original::pi/8;
            line(x+r*std::cos(a),y+r*std::sin(a),x+r*std::cos(b),y+r*std::sin(b),.14f,c);
        }
    };
    if(t==0){
        for(float s:{-1.f,1.f}){
            line(-.88f,s*.8f,.37f,-s*.3f,.16f,white);
            ring(.57f,s*.4f,.29f,gold);
        }
    }else if(t==1){
        line(-.68f,.58f,.55f,-.65f,.68f,white);
        line(-.54f,.68f,.69f,-.55f,.12f,cyan);
    }else if(t==2){
        line(-.88f,.8f,.43f,-.51f,.115f,white);ring(.52f,-.60f,.15f,white);
        line(.52f,-.6f,.86f,.32f,.10f,gold);line(.86f,.32f,.46f,.62f,.1f,gold);
    }else if(t==3){
        for(int j=-3;j<=3;++j)line(-.5f,.18f*j-.12f,.5f,.18f*j+.12f,.165f,cyan);
        for(float s:{-1.f,1.f})line(-.73f,s*.76f,.73f,s*.76f,.22f,gold);
    }else{
        for(float r:{.26f,.49f,.72f})ring(0,0,r,gold);
        line(-.22f,.68f,-.94f,.83f,.16f,gold);
    }
}
static void changeView(int id){viewId=id;sleeves=0;if(id)atlasBody=id-1;angle=tilt=0;pan=panX=0;zoom=1;hover=down=-1;drag=spin=false;hotPanel.clear();picks.clear();}
static void enter(HWND hwnd){
    mark.clear();inside=false;changeView(aimed);mode=Mode::Tailor;capture(hwnd,false);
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
    int blink=int((GetTickCount64()/350)%2);
    auto preview=[&](int i,Color c){
        if(!editor)return c;

        if(mark.area[i])return shade(c,.57f);
        return drag&&i==hover?gold:c;
    };
    if(!id){
        for(float x:{-.86f,.86f})for(float z:{-.46f,.46f})block(x,0,z,.1f,.83f,.1f,{.27f,.14f,.08f});
        block(0,.71f,0,1.92f,.12f,1.04f,{.32f,.16f,.085f});
        block(0,.81f,0,2,.09f,1.18f,{.53f,.31f,.16f});
        block(0,.902f,0,1.38f,.006f,1.15f,{.055f,.19f,.19f});
        for(int i=0;i<5;++i){
            float z=.44f-.22f*i;
            auto a=pos(-.963f,.922f,z-.10f),b=pos(-.716f,.922f,z-.10f);
            auto c=pos(-.716f,.922f,z+.10f),d=pos(-.963f,.922f,z+.10f);
            Color tile=editor&&tool==i?Color{.13f,.35f,.34f}:panel;
            face(a,b,c,tile,N+i);face(a,c,d,tile,N+i);
            glyph(i,[&](float x,float y,float u,float w,float thick,Color col){
                float k=.5f*thick/std::hypot(u-x,w-y),dx=(y-w)*k,dy=(u-x)*k;
                auto pt=[&](float l,float h){return pos(-.839f+.098f*l,.925f,z+.098f*h);};
                quad(v,pt(x+dx,y+dy),pt(u+dx,w+dy),pt(u-dx,w-dy),pt(x-dx,y-dy),col);
            });
        }
        block(.84f,.9f,0,.15f,.025f,1.05f,gold);
        for(int i=0;i<=30;++i)block(.792f,.926f,.45f-i*.03f,i%5?.035f:.066f,.003f,.006f,panel);
        if(!editor)return;
        block(.793f,.93f,.45f-.15f*cloth.easeCm,.085f,.005f,.022f,{.77f,.05f,.14f});
        if(editor)for(int i=0;i<=6;++i){
            float z=.45f-.15f*i;
            auto a=pos(.756f,.938f,z-.075f),b=pos(.924f,.938f,z-.075f);
            auto c=pos(.924f,.938f,z+.075f),d=pos(.756f,.938f,z+.075f);
            picks.push_back({a,b,c,N+10+i});picks.push_back({a,c,d,N+10+i});
        }
        for(int i=0;i<N;++i){
            float x=(i%W-W*.5f)*.014f,z=(H*.5f-i/W-1)*.014f;
            auto color=preview(i,threadColor(cloth.cells[i],true));
            auto a=pos(x,.912f,z),b=pos(x+.014f,.912f,z),c=pos(x+.014f,.912f,z+.014f),d=pos(x,.912f,z+.014f);
            face(a,b,c,color,i);face(a,c,d,color,i);
            ClothFilter filter(cloth,i,editor?&mark.area:nullptr);
            if(filter.key)for(int j=0;j<6;++j){
                auto& vt=v[v.size()-6+j];
                filter.put(vt,(vt.x-base.x-x)/.014f,1-(vt.z-base.z-z)/.014f,1,editor?float(2+blink):4.f);
            }
        }
        if(editor&&gridOn){
            // One major square covers eight pattern samples on either axis.
            for(int axis=0;axis<2;++axis)for(int line=0;line<=(axis?H:W);line+=8){
                for(int j=0;j<(axis?W:H);++j){
                    int index=axis?std::min(H-1,line)*W+j:j*W+std::min(W-1,line);
                    auto c=threadColor(cloth.cells[index],true);
                    float k=line%16?.24f:.36f;
                    float target=c.r+c.g+c.b>1.65f?.05f:1.f;
                    Color ink{c.r+(target-c.r)*k,c.g+(target-c.g)*k,c.b+(target-c.b)*k};
                    auto pt=[&](float u,float w){
                        return pos(((axis?w:u)-W*.5f)*.014f,.9135f,(H*.5f-(axis?u:w))*.014f);
                    };
                    quad(v,pt(line-.105f,j),pt(line+.105f,j),pt(line+.105f,j+1),pt(line-.105f,j+1),ink);
                }
            }
        }
        if(editor&&atlasOn){
            static std::array<std::array<std::vector<Guide>,Shapes>,2> cache;
            auto& lines=cache[atlasBody][cloth.shape];
            if(lines.empty())lines=patternGuides(models->sections[atlasBody],cloth.shape);
            for(auto g:lines){
                float x=g.u-g.x,y=g.v-g.y,len=std::hypot(x,y);
                if(len<.0001f)continue;
                float k=(g.rim?.145f:.072f)/len,dx=-y*k,dy=x*k;
                auto pt=[&](float u,float w){return pos((u-W*.5f)*.014f,.915f,(H*.5f-w)*.014f);};
                int cell=std::clamp(int(g.y),0,H-1)*W+std::clamp(int(g.x),0,W-1);
                auto col=threadColor(cloth.cells[cell],true);
                bool light=col.r+2*col.g+col.b>2;
                Color ink=light?panel:Color{1.f,.94f,.73f};
                if(!g.rim)continue;
                if(cloth.shape==Shirt&&g.y>56)ink=cyan;
                quad(v,pt(g.x+dx,g.y+dy),pt(g.u+dx,g.v+dy),pt(g.u-dx,g.v-dy),pt(g.x-dx,g.y-dy),ink);
            }
        }
        return;
    }
    if(!editor||tilt>-.2f){block(0,0,0,.65f,.05f,.56f,{.19f,.23f,.28f});block(0,.05f,0,.59f,.018f,.51f,gold);}
    auto& body=models->sections[id-1];
    float scale=blank::modelScale*(editor?sizes[sizeId]:1.f);
    DressForm form(id-1,editor?pose:0);
    auto at=[&](Vec p,int bone){p=form.point(p,bone);return pos(p.x*scale,.07f+p.y*scale,p.z*scale);};
    for(auto& t:body){
        Vec p[3];
        for(int i=0;i<3;++i)p[i]=anatomy::rest(t.bone,t.points[i]);
        Vec posed[3];
        for(int i=0;i<3;++i){
            int joint=lowpoly::vertexBone(t.bone,t.joints[i]);
            posed[i]=at(p[i],joint);
        }
        int panelKey=lowpoly::panelKey(t.bone,blank::mul(blank::add(p[0],blank::add(p[1],p[2])),1.f/3),id-1);
        for(int i=0;i<3;++i){
            p[i]=lowpoly::panelCoords(p[i],panelKey,id-1);
        }
        auto n=lowpoly::unit(lowpoly::cross(blank::sub(posed[1],posed[0]),blank::sub(posed[2],posed[0])));
        float light=.73f+.23f*std::abs(n.z)+.06f*std::abs(n.y);
        face(posed[0],posed[1],posed[2],shade({.98f,.97f,.94f},light),-1);
        if(!editor||guides)for(int k=0;k<3;++k){
            auto& vertex=v[v.size()-3+k];
            if(editor){picks.back().bone=panelKey;picks.back().panel[k]=p[k];}
            auto bind=anatomy::rest(t.bone,t.points[k]);
            vertex.g=bind.y>=24.99f?std::abs(bind.x)-lowpoly::collars[id-1].socket:(t.bone==4?-1.f:1.f);
            vertex.material=1100.f+lowpoly::panelIndex(panelKey);vertex.fabricU=p[k].x;vertex.fabricV=p[k].y;vertex.b=p[k].z;
        }
    }
    if(!editor)return;
    for(auto& f:tailor::surface(body,cloth.shape)){
        auto code=cloth.cells[f.cell];
        ClothFilter filter(cloth,f.cell,editor?&mark.area:nullptr);
        if(!code&&!filter.key)continue;
        auto q=[&](const tailor::Point& u){return at(blank::add(u.p,fitting(u,cloth)),u.joint);};
        auto color=threadColor(code,true);
        color=preview(f.cell,color);
        face(q(f.a),q(f.b),q(f.c),shade(color,.78f+.21f*std::abs(f.a.n.z)),code?f.cell:-1);
        if(filter.key){
            int j=3;
            for(auto p:{f.a,f.b,f.c})
                filter.put(v[v.size()-j--],p.u-f.cell%W,p.v-f.cell/W,.78f+.21f*std::abs(f.a.n.z),editor?float(blink):-1.f);
        }
    }
}
static void fixtures(std::vector<Vertex>& v,Vec eye,Vec forward,float aspect){
    // The two display forms share their neutral pose across all instances.
    static std::array<std::vector<Vertex>,2> forms;
    auto draw=[&](const edw::fixtures::Unit& u){
        if(v.size()>=620000||!visibleSphere({u.x,u.y+1,u.z},eye,forward,2.f,aspect,22.f))return;
        if(!u.kind){station(v,0,{u.x,u.y,u.z},false);return;}
        auto& mesh=forms.at(u.kind-1);
        if(mesh.empty())station(mesh,u.kind,{},false);
        size_t start=v.size();
        v.insert(v.end(),mesh.begin(),mesh.end());
        for(size_t i=start;i<v.size();++i){v[i].x+=u.x;v[i].y+=u.y;v[i].z+=u.z;}
    };
    if(previewOn){
        draw(ghost);auto b=ghost.box();
        auto ink=validSpot?cyan:Color{1,.2f,.18f};
        for(float side:{-1.f,1.f}){
            box(v,{b.x,b.y+.01f,b.z+side*b.d*.5f},{b.w,.022f,.04f},ink);
            box(v,{b.x+side*b.w*.5f,b.y+.01f,b.z},{.04f,.022f,b.d},ink);
        }
    }
    for(auto& u:layout.items)if(!previewOn||u.id!=liftId)draw(u);
}
static void camera(Vec& eye,Vec& focus){
    float size=sizes[sizeId];
    float d=(viewId?std::max(1.98f,pose==0?3.15f*height/std::max(1u,width):0.f)*std::max(1.f,size):std::max(1.55f,2.82f*height/std::max(1u,width)))/zoom;
    focus=viewId?Vec{panX*std::cos(angle)-pan*std::sin(angle)*std::sin(tilt),
        .07f+.89f*size+pan*std::cos(tilt),panX*std::sin(angle)+pan*std::cos(angle)*std::sin(tilt)}:Vec{panX,.91f,pan};
    eye=viewId?Vec{focus.x+d*std::sin(angle)*std::cos(tilt),focus.y+d*std::sin(tilt),focus.z-d*std::cos(angle)*std::cos(tilt)}:Vec{panX,focus.y+d,pan-.001f};
}
static int pick(float x,float y){
    auto vp=XMLoadFloat4x4(&matrix);
    auto project=[&](Vec p){
        auto q=XMVector3TransformCoord(XMVectorSet(p.x,p.y,p.z,1),vp);
        return Vec{XMVectorGetX(q),XMVectorGetY(q),XMVectorGetZ(q)};
    };
    int answer=-1;float best=1;hotPanel.clear();
    for(auto& f:picks){
        auto a=project(f.a),b=project(f.b),c=project(f.c);
        float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
        if(std::abs(den)<1.e-10f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/den,w=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/den;
        if(u<0||w<0||u+w>1)continue;
        float z=u*a.z+w*b.z+(1-u-w)*c.z;if(z>=0&&z<best){
            answer=f.id;best=z;
            if(f.bone){
                auto q=blank::add(blank::mul(f.panel[0],u),blank::add(blank::mul(f.panel[1],w),blank::mul(f.panel[2],1-u-w)));
                hotPanel=lowpoly::panelId(f.bone,q)+" / "+lowpoly::panelNames[lowpoly::panelIndex(f.bone)];
            }
        }
    }
    return answer;
}
// Hit the horizontal cutting mat directly; no full mesh search on mouse move.
static int matCell(float x,float y){
    auto inverse=XMMatrixInverse(nullptr,XMLoadFloat4x4(&matrix));
    auto a=XMVector3TransformCoord(XMVectorSet(x,y,0,1),inverse);
    auto b=XMVector3TransformCoord(XMVectorSet(x,y,1,1),inverse);
    float d=XMVectorGetY(b)-XMVectorGetY(a);
    if(std::abs(d)<.00001f)return -1;
    auto p=XMVectorLerp(a,b,(.912f-XMVectorGetY(a))/d);
    float u=W*.5f+XMVectorGetX(p)/.014f,w=H*.5f-XMVectorGetZ(p)/.014f;
    return u>=0&&w>=0&&u<W&&w<H?int(w)*W+int(u):-1;
}
static std::string sector(int shape,int i){
    static std::array<std::array<Mask,Shapes>,2> zones{},quadrants{};
    static bool ready[2][Shapes]{};
    auto& zone=zones[atlasBody][shape];
    if(!ready[atlasBody][shape]){
        for(auto& f:tailor::surface(models->sections[atlasBody],shape)){

            Vec mid=blank::mul(blank::add(f.a.p,blank::add(f.b.p,f.c.p)),1.f/3);
            int key=lowpoly::panelKey(f.bone,mid,atlasBody);
            zone[f.cell]=static_cast<unsigned char>(key);
            auto code=lowpoly::panelId(key,lowpoly::panelCoords(mid,key,atlasBody));
            if(!code.empty())quadrants[atlasBody][shape][f.cell]=code.back();
        }
        ready[atlasBody][shape]=true;
    }
    int b=zone[i];
    if(!b)return "MARGEN DE TELA";
    int index=lowpoly::panelIndex(b);
    if(shape==Skirt||index<0)return i%W<W/4||i%W>=3*W/4?"FALDA / ATRAS":"FALDA / FRENTE";
    return lowpoly::panelLabel(index)+char(quadrants[atlasBody][shape][i])+" / "+lowpoly::panelNames[index];
}
static void ui(std::vector<Vertex>& v,float aspect){
    buttons.clear();auto& p=sewing.active();
    auto label=[&](std::string s,float x,float y,float w,Color c,float size=.009f){
        size=std::min(size,(w-.012f)*aspect/(6*std::max(1.f,float(s.size()))));
        text(v,s.c_str(),x+(w-6*s.size()*size/aspect)*.5f,y+3.5f*size,size,aspect,c);
    };
    auto btn=[&](int id,std::string s,float x,float y,float w,bool on=false,float h=.083f){
        buttons.push_back({x,y+h*.5f,w,h,id});
        rect(v,x,y+h*.5f,w,h,menuLight({.085f,.131f,.18f},x,y+h*.5f,w,h,on));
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
        std::string title=std::to_string(id+1)+" "+names[((code-1)%40)/8];
        if(sewing.worn[q.shape]==id)title+=" / USO";
        btn(100+id,title,-.906f,y,.313f,id==sewing.current||join==id,.105f);
        buttons.push_back({-.986f,y+.05f,.08f,.10f,100+id});
        for(int row=0;row<10;++row)for(int col=0;col<12;++col){
            int sample=q.cells[(row*8+4)*W+col*8+4];
            if(sample)rect(v,-.982f+col*.006f,y+.048f-row*.0096f,.0061f,.0097f,threadColor(sample,true));
        }
    }
    btn(3,"<",-.97f,-.46f,.093f);btn(4,">",-.7f,-.46f,.093f);
    label(std::to_string(page+1)+" / "+std::to_string((sewing.stock.size()+8)/9),-.87f,-.46f,.16f,white);
    btn(5,std::string("TELA / ")+names[fabric],-.977f,-.583f,.378f);
    btn(6,"+ NUEVA TELA",-.977f,-.714f,.378f,true);
    auto icon=[&](int t,float cx,float cy,float r){
        glyph(t,[&](float x,float y,float u,float w,float thick,Color col){
            float k=.5f*thick/std::hypot(u-x,w-y),dx=(y-w)*k,dy=(u-x)*k;
            auto pt=[&](float l,float h){return Vec{cx+l*r/aspect,cy+h*r,0};};
            quad(v,pt(x+dx,y+dy),pt(u+dx,w+dy),pt(u-dx,w-dy),pt(x-dx,y-dy),col,1);
        });
    };
    label("1 / HERRAMIENTA",.59f,.78f,.39f,cyan);
    for(int i=0;i<5;++i){
        float x=.59f+(i%3)*.133f,y=.672f-.111f*(i/3);
        btn(30+i,"",x,y,.126f,tool==i,.104f);
        icon(i,x+.063f,y+.020f,.028f);
        label(instruments[i],x,y-.027f,.126f,i==tool?gold:white,.0058f);
    }
    btn(8,join<0?"UNIR":"CANCELAR",.856f,.561f,.126f,join>=0,.104f);
    label("2 / TRAZADO",.59f,.444f,.39f,cyan);
    const char* shapes[]={"RECTA","CIRCULO","OVALO","CUADRO","LIBRE"};
    for(int i=0;i<5;++i)btn(60+i,shapes[i],.59f+(i%3)*.133f,.354f-.087f*(i/3),.126f,form==i,.075f);
    btn(65,"BORRAR",.856f,.267f,.126f,false,.075f);
    for(int i=0;i<8;++i){
        float x=.59f+i*.05f;
        buttons.push_back({x,.202f,.046f,.081f,40+i});
        rect(v,x,.202f,.046f,.081f,menuLight(i==dye?gold:panel,x,.202f,.046f,.081f,i==dye));
        rect(v,x+.004f,.194f,.038f,.065f,threadColor(i+1,true));
    }
    label("3 / APLICAR",.59f,.059f,.39f,cyan);
    const char* apply[]={"CORTAR","PINTAR","COSER"};
    for(int i=0;i<3;++i)btn(70+i,apply[i],.59f+i*.133f,-.033f,.126f,mark.pending()&&std::min(tool,2)==i);
    btn(7,"TENIR TODO",.59f,-.138f,.19f);btn(9,"DESHACER",.79f,-.138f,.19f);
    label("PRENDA / AJUSTAR",.59f,-.235f,.39f,cyan);
    btn(18,"<",.59f,-.326f,.065f);
    btn(19,labels[p.shape],.664f,-.326f,.24f,true);
    btn(19,">",.913f,-.326f,.067f);
    if(!viewId){
        const char* parts[]={"PECHO","FALDA","CABEZA","PIERNAS","PIES","MANOS"};
        for(int i=0;i<Shapes;++i)btn(20+i,parts[i],-.55f+i*.184f,.767f,.176f,i==p.shape);
        btn(28,"CUADRICULA",-.55f,.667f,.241f,gridOn,.072f);
        if(p.shape==Shirt)btn(29,sleeves==0?"MANGAS":sleeves==1?"VER DORSO":"VER TODO",-.30f,.667f,.216f,sleeves!=0,.072f);
        auto tag=[&](float x,float y,std::string title,float w,Color ink){
            auto pt=XMVector3TransformCoord(XMVectorSet(x,.931f,y,1),XMLoadFloat4x4(&matrix));
            float u=XMVectorGetX(pt),h=XMVectorGetY(pt);
            if(std::abs(u)+w*.5f>.57f||std::abs(h)>.597f)return;
            rect(v,u-w*.5f,h+.022f,w,.044f,panel);
            label(title,u-w*.5f,h,w,ink,.005f);
        };
        for(int i=0;i<=6;++i)tag(.866f,.45f-.15f*i,std::to_string(i),.031f,p.easeCm==i?gold:white);
        if(atlasOn&&p.shape==Shirt){
            const char* namesUV[]={"MANGA DER","MANGA IZQ","DORSO DER","DORSO IZQ"};
            for(int i=0;i<4;++i)tag((i*24-36)*.014f,-.222f,namesUV[i],.165f,cyan);
        }
        btn(26,atlasOn?"MAPA UV / SI":"MAPA UV / NO",-.55f,-.755f,.29f,atlasOn);
        btn(27,views[atlasBody+1],.34f,-.755f,.20f);
        if(atlasOn){
            const char* legend[]={"FRENTE / ESPALDA  -  MANGAS ABAJO","ESPALDA / FRENTE / ESPALDA","FRENTE / NUCA","FRENTE / ESPALDA","INTERIOR / EXTERIOR","PALMA / DORSO"};
            int cell=inside&&!spin?matCell(mxN,myN):-1;
            label(cell>=0?sector(p.shape,cell):std::string(legend[p.shape]),-.255f,-.755f,.59f,cyan,.007f);
        }
    }else{
        if(guides&&inside&&!spin)label(hotPanel,-.255f,-.755f,.59f,cyan,.008f);
        btn(83,"CARA",.384f,.756f,.165f);
        btn(84,"CUERPO",.384f,.656f,.165f);
        btn(85,"PIES",.384f,.556f,.165f);
        const char* poses[]={"POSE T","POSE A","REPOSO"};
        for(int i=0;i<3;++i)btn(80+i,poses[i],-.55f,.756f-.10f*i,.175f,pose==i);
    }
    float fitY=viewId?-.758f:.667f;
    btn(86,"-",-.068f,fitY,.066f,false,.072f);
    std::string fit=p.easeCm==0?"AJUSTADA":p.easeCm<3?"NORMAL":"SUELTA";
    btn(87,"REGLA / "+fit+" / "+std::to_string(p.easeCm)+" CM",.007f,fitY,.462f,true,.072f);
    btn(88,"+",.477f,fitY,.068f,false,.072f);
    const char* arrows[]={"IZQ","DER","SUBIR","BAJAR"};
    for(int i=0;i<4;++i)btn(50+i,arrows[i],.59f+i*.1f,-.425f,.092f);
    btn(13,"CENTRAR",.59f,-.524f,.19f);
    if(viewId){
        const char* scaleName[]={"DUENDE","HUMANO","OGRO"};
        btn(15,scaleName[sizeId],.79f,-.524f,.19f,true);
        btn(16,guides?"OCULTAR GUIAS":"MOSTRAR GUIAS",.59f,-.625f,.39f);
    }else btn(17,"PROBAR EN MANIQUI",.59f,-.625f,.39f);
    btn(14,sewing.worn[p.shape]==sewing.current?"QUITAR DEL JUGADOR":"VESTIR AL JUGADOR",.59f,-.738f,.39f,true);
    std::string help=form==Straight?"ARRASTRA UNA RECTA / INVIERTE EL SENTIDO PARA CAMBIAR DE LADO":
        form==Freehand?"DIBUJA EL CONTORNO / SE CIERRA AL SOLTAR":"ARRASTRA SOBRE LA TELA PARA MARCAR LA FORMA";
    if(mark.pending())help="VISTA PREVIA / CORTAR AL INVENTARIO / PINTAR AREA / COSER BORDE / ESC CANCELA";
    label(notice.empty()?help:notice,-.99f,-.888f,1.98f,cyan);
    label(viewId?"DERECHO GIRA / BOTON CENTRAL DESPLAZA / RUEDA ZOOM / ESC SALIR":
        "ELIGE UNA HERRAMIENTA / DERECHO DESPLAZA / RUEDA ZOOM / ESC SALIR",-.99f,-.957f,1.98f,white,.0075f);
    if(inside&&!spin){
        rect(v,mxN-.012f/aspect,myN+.012f,.024f/aspect,.024f,panel);
        rect(v,mxN-.007f/aspect,myN+.007f,.014f/aspect,.014f,gold);
        icon(tool,mxN+.054f/aspect,myN-.049f,.047f);
    }
}
static void applyTrace(int id){
    if(!mark.pending()){notice="PRIMERO TRAZA SOBRE LA TELA";return;}
    remember();
    if(id==70){
        if(!sewing.cut(mark.area)){
            undo.pop_back();notice=sewing.stock.size()>=limit?"INVENTARIO LLENO":"MARCA SOLO UNA PARTE DE LA TELA";return;
        }
        page=(int(sewing.stock.size())-1)/9;
        notice="RECORTE GUARDADO / PIEZA "+std::to_string(sewing.stock.size());
    }else{
        Mask selection=id==71?mark.area:mark.edge;
        if(id==72&&threadKind==2)for(int i=0;i<N;++i)if(mark.edge[i]){
            if(i%W)selection[i-1]=1;
            if(i%W<W-1)selection[i+1]=1;
            if(i>=W)selection[i-W]=1;
            if(i<N-W)selection[i+W]=1;
        }
        if(!sewing.decorate(selection,dye,id==71?0:threadKind)){
            undo.pop_back();notice="SIN CAMBIOS / REVISA EL COLOR Y EL TRAZO";return;
        }
        notice=id==71?"PATRON PINTADO":threadKind==2?"CORDON APLICADO":"BORDE COSIDO";
    }
    mark.clear();
}
static void action(HWND hwnd,int id){
    notice.clear();
    if(id==28){gridOn=!gridOn;return;}
    if(id==29){
        int next=(sleeves+1)%3;changeView(0);sleeves=next;atlasOn=true;
        if(next){zoom=2.14f;pan=-.375f;panX=next==1?-.336f:.336f;}
        return;
    }
    if(id>=83&&id<=85){
        changeView(viewId);
        if(id!=84){pan=(id==83?.72f:-.76f)*sizes[sizeId];zoom=3.4f;}
        return;
    }
    if((id>=86&&id<=88)||(id>=90&&id<=96)){
        auto& piece=sewing.active();
        int cm=id>=90?id-90:id==87?(piece.easeCm+1)%7:std::clamp(piece.easeCm+id-87,0,6);
        if(cm!=piece.easeCm){remember();piece.easeCm=cm;}
        notice="HOLGURA EXTRA / "+std::to_string(cm)+" CM / TALLA HUMANA";
        return;
    }
    if(id>=80&&id<=82){pose=id-80;picks.clear();return;}
    if(id==26){atlasOn=!atlasOn;return;}
    if(id==27){atlasBody=1-atlasBody;return;}
    if(id==18||id==19)id=20+(sewing.active().shape+Shapes+(id==18?-1:1))%Shapes;
    if(id==65){mark.clear();join=-1;return;}
    if(id>=70&&id<=72){applyTrace(id);return;}
    if(id>=60&&id<=64){form=id-60;mark.clear();return;}
    if(id>=30&&id<=34){
        tool=id-30;join=-1;
        if(tool==3||tool==4)threadKind=tool==4?2:1;
        notice=tool==0?"TRAZA Y CONFIRMA CON CORTAR":tool==1?"DIBUJA Y ELIGE CORTAR / PINTAR / COSER":
            threadKind==2?"TRAZA Y PULSA COSER PARA UN CORDON GRUESO":"TRAZA Y PULSA COSER PARA UNA COSTURA FINA";
        return;
    }
    if(id==16){guides=!guides;return;}
    if(id==17){changeView(atlasBody+1);return;}
    if(id==9&&mark.pending()){mark.clear();return;}
    if(mark.pending()&&(id>=100||id==6||id==7||id==8||(id>=50&&id<=53))){
        notice="APLICA EL TRAZO O PULSA ESC PARA BORRARLO";return;
    }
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
        if(!sewing.equip(anatomyOf(models->sections[look.body]))){notice="FALTA LA REGION CORPORAL";undo.pop_back();}
        else notice=sewing.worn[sewing.active().shape]>=0?"PRENDA EQUIPADA":"PRENDA RETIRADA";
    }else if(id>=20&&id<20+Shapes&&sewing.active().shape!=id-20){remember();sewing.reshape(id-20);changeView(viewId);}

    else if(id>=40&&id<48){dye=id-40;}
    else if(id>=50&&id<54){
        remember();if(!sewing.move((id==51)-(id==50),(id==53)-(id==52))){undo.pop_back();notice="LIMITE DEL PATRON";}
    }
}
static bool input(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_SETCURSOR&&LOWORD(lp)==HTCLIENT&&inside){SetCursor(nullptr);return true;}
    if(msg==WM_KEYDOWN){
        if(!(lp&(1LL<<30))){
            if(wp==VK_ESCAPE){
                if(mark.pending()||join>=0){drag=false;ReleaseCapture();action(hwnd,65);}
                else leave(hwnd);
            }
            else if(wp=='Z'&&GetKeyState(VK_CONTROL)<0&&!drag)action(hwnd,9);
            else if(wp=='S'&&GetKeyState(VK_CONTROL)<0)action(hwnd,1);
        }
        return true;
    }
    if(msg==WM_CHAR||msg==WM_KEYUP||(msg==WM_SYSKEYDOWN&&wp!=VK_F4))return true;
    if(msg==WM_CAPTURECHANGED||msg==WM_KILLFOCUS){drag=spin=false;if(msg==WM_KILLFOCUS)inside=false;return false;}
    if(msg<WM_MOUSEFIRST||msg>WM_MOUSELAST)return false;
    int mx=GET_X_LPARAM(lp),my=GET_Y_LPARAM(lp);
    float x=2.f*mx/std::max(width,1u)-1,y=1-2.f*my/std::max(height,1u);
    if(msg==WM_MOUSEWHEEL){zoom=std::clamp(zoom*(GET_WHEEL_DELTA_WPARAM(wp)>0?1.12f:.893f),.8f,viewId?4.f:2.4f);return true;}
    mxN=x;myN=y;inside=std::abs(x)<.575f&&std::abs(y)<.84f;
    for(auto b:buttons)if(hitBox(x,y,b.x,b.y,b.w,b.h))inside=false;
    SetCursor(inside?nullptr:LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
    if((msg==WM_RBUTTONDOWN||msg==WM_MBUTTONDOWN)&&!drag&&inside){
        panning=msg==WM_MBUTTONDOWN||(wp&MK_SHIFT);spin=true;lastX=mx;lastY=my;SetCapture(hwnd);}
    if((msg==WM_RBUTTONUP||msg==WM_MBUTTONUP)&&spin){spin=false;ReleaseCapture();}
    if(msg==WM_MOUSEMOVE&&spin){
        if(viewId&&!panning&&!(wp&MK_SHIFT)){
            angle+=(mx-lastX)*.012f;
            tilt=std::clamp(tilt+(my-lastY)*.012f,-1.565f,1.565f);
        }else{
            Vec eye,focus;camera(eye,focus);
            float gain=1.27414f*std::hypot(eye.x-focus.x,eye.y-focus.y,eye.z-focus.z)/std::max(1u,height);
            panX=std::clamp(panX-(mx-lastX)*gain,-1.6f,1.6f);
            pan=std::clamp(pan+(my-lastY)*gain,-1.6f,1.6f);
        }
        lastX=mx;lastY=my;return true;
    }
    if(msg==WM_LBUTTONDOWN&&!spin){
        for(auto b:buttons)if(hitBox(x,y,b.x,b.y,b.w,b.h)){action(hwnd,b.id);return true;}
        down=hover=inside?pick(x,y):-1;
        if(down>=N+10){action(hwnd,90+down-N-10);return true;}
        if(down>=N){action(hwnd,30+down-N);return true;}
        if(down>=0){
            notice.clear();join=-1;drag=true;SetCapture(hwnd);
            mark.clear();mark.update(down,form);
        }
    }
    if(drag&&(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP)){
        hover=inside?(viewId?pick(x,y):matCell(x,y)):-1;
        mark.update(hover,form);
        if(msg==WM_LBUTTONUP){drag=false;ReleaseCapture();}
    }
    return true;
}
}

