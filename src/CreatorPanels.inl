static void creatorUI(std::vector<Vertex>& v,float aspect,const lowpoly::Catalog& easCatalog){
    hits.clear();catalogCount=0;direct.handles.clear();
    if(!layerPanel){direct.selected=gizmo::none;direct.handles.clear();}
    Color panel{.123f,.133f,.17f},head{.195f,.211f,.255f},black{.045f,.05f,.065f},white{.96f,.97f,.99f},muted{.68f,.71f,.76f},cyan{.31f,.94f,.94f},gold{.98f,.84f,.54f};
    if(workshop::modern){
        panel={.048f,.072f,.106f};head={.097f,.151f,.19f};
        gold={.99f,.80f,.46f};cyan={.40f,.91f,.86f};muted={.62f,.72f,.78f};
    }
    auto X=[](float x){return x/683.f-1;};auto Y=[](float y){return 1-y/372.f;};
    auto fill=[&](float x,float y,float w,float h,Color c){rect(v,X(x),Y(y),w/683.f,h/372.f,c);};
    auto label=[&](float x,float y,float w,float h,std::string s,Color c,bool mid=false,float size=2.f){
        if(s.empty())return;
        size_t cap=size_t(std::max(2.f,w/683.f*aspect*372.f/7.2f));
        if(s.size()>cap)s=s.substr(0,cap-2)+"..";
        float sc=std::min({size/372.f,h/2976.f,w/683.f*aspect/(6.f*s.size())});
        text(v,s.c_str(),X(x)+(mid?(w/683.f-sc*6*s.size()/aspect)*.5f:0),Y(y)-(h/372.f-sc*7)*.5f,sc,aspect,c);
    };
    int current=-1;
    auto button=[&](float x,float y,float w,float h,std::string title,ECCCommand run,bool active=false){
        float a=X(x),b=Y(y),cw=w/683.f,ch=h/372.f;
        float px=(mouseX+1)*683,py=(1-mouseY)*372;
        bool top=current<0||dock::layout.at(px,py)==current;
        if(current>=0){auto dest=dock::layout.get(current);auto src=eal::active?eal::canvas(current):eas::state.active?eas::canvas(current):workshop::canvas(current);px=src.x+(px-dest.x)*src.w/dest.w;py=src.y+25+(py-dest.y-26)*(src.h-25)/(dest.h-26);}
        bool over=top&&px>=x&&px<x+w&&py>=y&&py<y+h;
        if(workshop::modern){
            fill(x,y,w,h,uiLight({.085f,.124f,.171f},over,active));
            fill(x,y+h-1,w,1,active?gold:over?cyan:head);
            if(active)fill(x,y,3,h,gold);
            label(x+6,y,w-12,h,title,active?gold:over?cyan:white,true,1.75f);
            hits.push_back({a,b,cw,ch,std::move(run),current});return;
        }
        fill(x,y,w,h,active?cyan:black);
        fill(x+2,y+2,w-4,h-4,over?Color{.61f,.67f,.71f}:Color{.48f,.49f,.51f});
        fill(x+3,y+4,w-6,h-7,uiLight({.265f,.273f,.30f},over,active));
        fill(x+3,y+h-4,w-6,2,black);
        label(x+5,y,w-10,h,title,active?cyan:white,true,1.85f);
        hits.push_back({a,b,cw,ch,std::move(run),current});
    };
    auto num=[](float f){char b[32];std::snprintf(b,sizeof b,"%.2f",f);return std::string(b);};
    auto step=[&](float y,std::string title,std::string value,std::function<void(int)> change){
        label(1008,y,135,25,title,white);
        button(1146,y,34,25,"-",[change](HWND){remember();change(-1);});
        if(workshop::modern&&(section==EC::Portrait||section==EC::Shape||section==EC::Sex||section==EC::Eyes||section==EC::Rig||section==EC::Head||section==EC::Body||section==EC::Legs||layerPanel)
           &&value.find_first_not_of("0123456789.-")==std::string::npos&&title!="COLOR"){
            fill(1184,y,122,25,black);fill(1184,y+24,122,1,cyan);
            label(1188,y,12,25,"<",muted,true);label(1290,y,12,25,">",muted,true);
            hits.push_back({X(1184),Y(y),122/683.f,25/372.f,{},current,{},change});
        }
        label(1183,y,121,25,value,cyan,true);
        button(1312,y,34,25,"+",[change](HWND){remember();change(1);});
    };
    auto reset=[](HWND){resetCamera();};
    auto wheel=[&](float cx,float cy,float rad,std::function<void(int)> apply){
        for(float y=-rad;y<rad;y+=5)for(float x=-rad;x<rad;x+=5){
            float u=(x+2.5f)/rad,w=(y+2.5f)/rad;if(u*u+w*w>1)continue;
            auto c=colorwheel::sample(u,-w);fill(cx+x,cy+y,5.1f,5.1f,{c.r,c.g,c.b});
        }
        hits.push_back({X(cx-rad),Y(cy-rad),2*rad/683.f,2*rad/372.f,{},current,std::move(apply)});
    };
    auto drawContent=[&](int id){
    if(eal::active&&(id==dock::Parts||id==dock::Inspector)){
#include "AssetPanels.inl"
        return;
    }
    if(eal::studio()&&id!=dock::Viewport){
#include "AnimationPanels.inl"
    }
    if(!eal::studio()&&id==dock::Viewport&&animalPreview<0){
        if(direct.trial){
            fill(390,69,410,29,panel);label(390,69,410,29,"VISTA PREVIA / CLIC PARA APLICAR",gold,true);
        }else if(gizmo::native(direct.nativeSelection)||(layerPanel&&direct.selected<modelExtra.layers.size())){
            const char* tools[]={"W  MOVER","E  ROTAR","R  ESCALAR"};
            for(int i=0;i<3;++i)button(222+143*i,68,139,27,tools[i],[i](HWND){direct.tool=gizmo::Tool(i);direct.handles.clear();},int(direct.tool)==i);
            button(651,68,141,27,"DEL BORRAR",[](HWND){eraseSelected();});
            button(796,68,166,27,"Q SELECCIONAR",[](HWND){direct.tool=gizmo::Select;direct.handles.clear();},direct.tool==gizmo::Select);
        }
    }
    if(workshop::modern&&id==dock::Library){
        int active=chapterOf(section);
        label(21,76,223,24,modelExtra.race.empty()?"SIN RAZA":modelExtra.race,gold,true,2.3f);
        float y=106;
        for(int group=0;group<int(std::size(chapters));++group){
            bool expanded=active==group;
            button(18,y,230,28,std::string(expanded?"- ":"+ ")+chapterNames[group],[group](HWND){
                switchECC(chapters[group][0]);dock::layout.show(dock::Inspector);
            },expanded);
            y+=31;
            if(expanded){
                int rows=chapterRows[group];
                if(rows==1)continue;
                fill(24,y,2,144,gold);
                for(int j=0;j<rows;++j){
                    EC page=chapters[group][j];
                    button(33,y,214,rows==8?17:27,page==EC::Portrait?portraitPages[j]:sections[int(page)],[page,j](HWND){
                        if(page==EC::Portrait){portraitPage=j;portraitChannel=0;}
                        if(page==EC::Base)refreshLibrary();
                        switchECC(page);dock::layout.show(dock::Inspector);
                    },section==page&&(page!=EC::Portrait||portraitPage==j));
                    y+=145/rows;
                }
                y+=4;
            }
        }
        label(18,450,230,25,std::to_string(modelExtra.layers.size()+(animalPreview<0?sewing.installedIds().size():0))+" PIEZAS INSTALADAS",muted,true);
        return;
    }
    if(workshop::modern&&id==dock::Settings){
        button(18,529,230,34,"APLICAR AL JUGADOR",applyCharacter);
        button(18,569,112,30,"CARGAR",loadECC);
        button(136,569,112,30,"GUARDAR",[](HWND h){finishCreator(h,true);});
        button(18,605,112,30,"VARIANTE",[](HWND h){finishCreator(h,true,true);});
        button(136,605,112,30,"MODELOS",[](HWND){refreshLibrary();switchECC(EC::Base);dock::layout.show(dock::Inspector);});
        button(18,641,112,30,"ALEATORIO",[](HWND){remember();modelExtra={};identityLook={};appearance::randomize(look,creatorRng);randomIdentity(creatorRng);importPrimary();switchECC(EC::Race);resetCamera();});
        button(136,641,112,30,"REINICIAR",[](HWND){remember();look={};modelExtra={};identityLook={};importPrimary();resetCamera();switchECC(EC::Race);});
        fill(20,683,226,1,head);
        button(18,694,230,30,"MENU CLASICO",[](HWND){workshop::toggle();hits.clear();});
        return;
    }
    if(workshop::modern&&id==dock::Parts){
        button(276,625,120,29,"MIS PIEZAS",[](HWND){showLayers=true;},showLayers);
        button(402,625,120,29,"ESQUELETO",[](HWND){showLayers=false;},!showLayers);
        if(showLayers){
            auto garments=animalPreview<0?sewing.installedIds():std::vector<size_t>{};
            size_t total=modelExtra.layers.size()+garments.size(),pages=std::max(size_t(1),(total+5)/6);
            layerPage=std::min(layerPage,pages-1);
            if(!total)label(282,669,636,38,"ELIGE UN DISENO PARA EMPEZAR",muted,true);
            else{
                label(526,625,231,29,"CLIC PARA EDITAR",muted,true);
                button(762,625,37,29,"<",[pages](HWND){layerPage=(layerPage+pages-1)%pages;});
                label(803,625,82,29,std::to_string(layerPage+1)+" / "+std::to_string(pages),gold,true);
                button(890,625,37,29,">",[pages](HWND){layerPage=(layerPage+1)%pages;});
            }
            for(size_t i=layerPage*6;i<std::min(layerPage*6+6,total);++i){
                if(i>=modelExtra.layers.size()){
                    size_t pick=garments[i-modelExtra.layers.size()];
                    button(276+218*(i%3),661+34*((i%6)/3),213,30,std::string("SASTRE / ")+tailor::labels[pick-tailor::Inventory::pickBase],
                        [pick](HWND){selectInstalled(pick);},direct.selected==pick);
                    continue;
                }
                auto& p=modelExtra.layers[i];
                auto name=p.face?identityCatalog->faces[p.slot][p.choice-1].name:identityCatalog->parts[p.slot][p.choice-1].name;
                if(p.eyePart)name=std::string(p.eyePart==2?"PESTANAS":p.eyePart==3?"IRIS":"ESCLEROTICA")+(p.side<0?" A":p.side>0?" B":" PAR");
                button(276+218*(i%3),661+34*((i%6)/3),213,30,std::to_string(i+1)+"  "+name,[i](HWND){selectInstalled(i);});
            }
        }else{
            label(530,625,390,29,creator::anatomy[regionIndex],gold,true);
            for(size_t k=0;k<7;++k)button(276+164*(k%4),661+34*(k/4),158,30,creator::anatomy[k],[k](HWND){regionIndex=k;switchECC(EC::Rig);dock::layout.show(dock::Inspector);},regionIndex==k);
        }
        return;
    }
    if(eal::studio()&&id==dock::Viewport){
        for(int i=0;i<3;++i)button(218+i*118,550,113,29,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",
            [i](HWND){labRecord();eas::camera.frame((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)),i);});
        button(572,550,138,29,"CUADRICULA",[](HWND){labRecord();eas::camera.grid=!eas::camera.grid;},eas::camera.grid);
        button(715,550,133,29,"ORBITA  F",[](HWND){labRecord();eas::camera.focus((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)));},eas::camera.orbit);
        button(853,550,115,29,"CENTRAR",[](HWND){labRecord();eas::camera.selected=false;eas::camera.frame((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)));});
        if(eal::active&&!eal::rigged&&eal::selected<0)return;
        button(214,66,122,30,"HUESOS H",[](HWND){labRecord();eas::camera.bones=!eas::camera.bones;},eas::camera.bones);
        constexpr const char* tools[]={"SELECCIONAR R","MOVER T","ROTAR Y","ESCALAR U"};
        for(int i=0;i<4;++i)button(341+i*157,66,152,30,tools[i],[i](HWND){labRecord();easTool(i);},eas::edit.tool==i);
        if(eal::active){
            if(eas::camera.selected&&eas::camera.bones&&eas::edit.tool&&eal::selected<0){
                int tool=eas::edit.tool;
                auto q=eas::component(eal::rigEditor.current()[eas::state.bone],tool==1?1:tool==2?0:2);
                fill(343,510,506,28,panel);
                label(345,510,502,28,std::string(eal::rigEditor.mirror?"ESPEJO   ":"")+"X "+num(q.x)+"   Y "+num(q.y)+"   Z "+num(q.z),cyan,true,1.5f);
            }
            return;
        }
        if(!studioAudio::track.sounds.empty()&&eas::state.playing){
            fill(228,110,116,50,panel);
            for(int i=0;i<13;++i){
                float h=4+39*studioAudio::track.meter(eas::state.time,i);
                fill(235+8*i,135-h*.5f,5,h,cyan);
            }
        }
        if(!easNotice.empty()&&identityClock<easNoticeEnd){fill(225,510,735,30,panel);label(225,510,735,30,easNotice,gold,true);}
        else if(eas::edit.sound>=0&&eas::edit.sound<int(studioAudio::track.sounds.size())){
            auto& event=studioAudio::settings(eas::edit.sound);
            fill(225,480,735,60,panel);
            auto title=library::nameOf(event.path.stem()).substr(0,32);
            label(225,480,735,28,"FX "+std::to_string(eas::edit.sound+1)+"  /  "+title+"  /  "+num(event.start)+" S",gold,true);
            label(225,508,735,30,"VEL "+num(event.speed)+"X   VOL "+num(event.gainDb)+" DB   GRAVES "+num(event.bassDb)+" DB",cyan,true);
        }
        else if(eas::edit.axis>=0||eas::edit.dragBone>=0||eas::edit.dragAsset>=0){
            fill(225,510,735,30,panel);label(225,510,735,30,eas::edit.dragAsset>=0?(librarySound(assetLibrary.entries[eas::edit.dragAsset])?"SUELTA EN LA PISTA DE SONIDO":"SUELTA EN LA VISTA 3D"):eas::edit.dragBone>=0?"SUELTA SOBRE EL PADRE O EN DESEMPARENTAR":"ARRASTRA PARA AJUSTAR / SHIFT PRECISION",cyan,true);
        }
        return;
    }
    if(workshop::modern&&id==dock::Viewport){
        for(int i=0;i<3;++i)button(224+i*131,550,126,29,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",[i](HWND){previewYaw=i*XM_PIDIV2;previewPitch=0;});
        button(617,550,163,29,faceFocus?"VER CUERPO":"VER ROSTRO",[](HWND){bool next=!faceFocus;resetCamera();faceFocus=next;},faceFocus);
        button(786,550,175,29,"CENTRAR",reset);
        if(playerAvatarCache.overBudget&&animalPreview<0){fill(260,504,661,32,panel);label(265,504,650,32,"LIMITE DE GEOMETRIA / REDUCE LAS CAPAS",gold,true);}
        else if(!saveError.empty()){fill(260,504,661,32,panel);label(265,504,650,32,saveError,gold,true);}
        else{fill(261,518,660,24,panel);label(266,518,650,24,layerPanel&&gizmo::transforms(direct.tool)?"ARRASTRA UN EJE   /   SHIFT PRECISION   /   ESC VOLVER":"CLIC SELECCIONA   /   ARRASTRA MUEVE   /   DERECHO GIRA",muted,true,1.5f);}
        return;
    }
    if(id==dock::Parts){
    label(14,192,173,22,"PARTE SELECCIONADA",muted);
    label(14,214,173,24,creator::anatomy[regionIndex],cyan);
    for(size_t i=0;i<7;++i){
        size_t k=i==1?2:i==2?1:i;
        button(13,244+i*33,176,28,creator::anatomy[k],[k](HWND){regionIndex=k;switchECC(EC::Rig);},regionIndex==k);
    }
        return;
    }
    if(id==dock::Settings){
        button(21,524,164,26,"APLICAR MODELO",applyCharacter);
        button(21,554,164,26,"CARGAR",loadECC);
    button(21,584,164,26,"GUARDAR",[](HWND hwnd){finishCreator(hwnd,true);});
    button(21,614,164,26,"CAMBIAR MODELO",[](HWND){refreshLibrary();switchECC(EC::Base);});
    button(21,644,164,26,"VARIANTE",[](HWND hwnd){finishCreator(hwnd,true,true);});
    button(21,674,164,26,"ALEATORIO",[](HWND){remember();modelExtra={};identityLook={};appearance::randomize(look,creatorRng);randomIdentity(creatorRng);importPrimary();switchECC(EC::Skin);});
    button(21,704,164,26,"REINICIAR",[](HWND){remember();look={};modelExtra={};identityLook={};importPrimary();resetCamera();switchECC(EC::Skin);});
        return;
    }
    if(id==dock::Viewport){
    for(int i=0;i<3;++i)button(271+i*164,555,157,27,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",[i](HWND){previewYaw=i*XM_PIDIV2;previewPitch=0;});
    button(763,555,157,27,"CENTRAR VISTA",reset);
    if(!saveError.empty()){fill(270,514,649,30,panel);label(280,514,630,30,saveError,gold,true);}
        return;
    }
    if(id==dock::Library){
    for(int i=0;i<int(std::size(sections));++i)button(220+(i%7)*148,622+(i/7)*28,143,25,sections[i],[i](HWND){switchECC(EC(i));},section==EC(i));
        return;
    }
    if(id==dock::Inspector&&layerPanel&&sewing.installed(direct.selected)){
        size_t slot=direct.selected-tailor::Inventory::pickBase;
        int which=sewing.worn[slot];
        label(1010,55,330,30,"SASTRERIA",gold,true);
        label(1010,105,330,30,std::string(tailor::labels[slot])+" / "+std::to_string(which+1),cyan,true);
        button(1010,163,330,35,"QUITAR Y CONSERVAR",[](HWND){eraseSelected();});
        button(1010,220,330,35,"ELIMINAR DEL INVENTARIO",[](HWND hwnd){
            if(!sewing.installed(direct.selected))return;
            if(gameNotice(hwnd,L"Eliminar esta prenda del inventario de sastreria? No se puede deshacer.",L"Sastreria",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
            auto previous=sewing;
            sewing.remove(sewing.worn[direct.selected-tailor::Inventory::pickBase]);
            if(sewing.stock.empty())sewing.add(0,0);
            if(!atelier::save()){sewing=std::move(previous);saveError="ERROR AL GUARDAR";return;}
            atelier::resetUndo();history.clear();layerPanel=false;direct.clear();hits.clear();saveError="PRENDA ELIMINADA";
        });
        return;
    }
    if(workshop::modern){
        fill(1007,51,3,19,gold);
        label(1016,48,330,26,layerPanel?"EDITAR  /  "+std::string(sections[int(section)]):std::string(sections[int(section)]),gold,false,2.2f);
    }else label(1006,48,338,26,sections[int(section)],cyan,false,2.2f);
    auto pick=[&](float y,size_t i,std::string title,ECCCommand fn,bool active=false){
        button(1006+(i%2)*172,y+(i/2)*31,168,28,title,std::move(fn),active);
    };
    auto pages=[&](size_t count,float y){
        catalogCount=count;size_t n=std::max(size_t(1),(count+7)/8);eccPage=std::min(eccPage,n-1);
        if(n>1){
            button(1006,y,110,25,"< ANTERIOR",[](HWND){pageECC(-1);});
            label(1117,y,118,25,std::to_string(eccPage+1)+" / "+std::to_string(n),muted,true);
            button(1236,y,110,25,"SIGUIENTE >",[](HWND){pageECC(1);});
        }
    };
    if(section==EC::Portrait||section==EC::Makeup){

        int page=section==EC::Makeup?6+makeupTab:portraitPage;
        if(section==EC::Makeup){
            static const char* tabs[]={"DELINEADO","LABIAL","RUBOR","PECAS"};
            for(int j=0;j<4;++j)button(1006+85*j,76,84,26,tabs[j],[j](HWND){makeupTab=j;portraitChannel=0;direct.clear();},j==makeupTab);
        }else label(1006,78,340,24,portraitPages[page],gold,true);
        if(modelExtra.chibi||!lowpoly::femaleBody(look.body)){
            label(1006,123,340,25,"REQUIERE CABEZA PORTRAIT",muted,true);
            button(1006,161,340,29,"MODELO BASE",[](HWND){switchECC(EC::Base);});
            return;
        }
        if(modelExtra.portraitMode==2){
            label(1006,127,340,24,"ACTIVA EL MODELO ORIGINAL",muted,true);
            button(1006,156,340,28,"MODELO BASE",[](HWND){refreshLibrary();switchECC(EC::Base);});
            return;
        }
        using namespace portrait;
        if(page>=8||(shadowEdit&&(page==1||page==3))){
            int paint=page==1?Style::LidInk:page==3?Style::EarInk:page==8?Style::Blush:Style::Freckles;
            auto& face=modelExtra.facial;
            bool ear=paint==Style::EarInk;
            if(page<6)label(1006,110,340,25,ear?"SOMBRA DE OREJA":"SOMBRA DE PARPADO",cyan,true);
            step(151,"OPACIDAD",std::to_string(ear&&!face.earLines?0:face.opacity[paint]*10)+"%",[paint,ear](int d){
                auto& f=modelExtra.facial;int& a=f.opacity[paint];
                if(ear&&!f.earLines){f.earLines=true;a=0;}
                a=std::clamp(a+d,0,10);
            });
            fill(1006,204,160,27,material(creator::rgb(face.tint[paint])));
            wheel(1260,274,77,[paint,ear](int color){
                auto& f=modelExtra.facial;f.tint[paint]=color;
                if(ear)f.earLines=true;
                if(!f.opacity[paint])f.opacity[paint]=7;
            });
            button(1006,253,160,27,"QUITAR",[paint](HWND){remember();modelExtra.facial.opacity[paint]=0;});
            button(1006,385,340,28,"RESTABLECER",[paint,ear](HWND){
                remember();auto& f=modelExtra.facial;f.tint[paint]=Style{}.tint[paint];f.opacity[paint]=Style{}.opacity[paint];
                if(ear)f.earLines=true;
            });
            if(page<6)button(1006,436,340,28,"< VOLVER",[](HWND){shadowEdit=false;direct.clear();});
            return;
        }
        static constexpr int controls[8][6]={
            {BrowHeight,BrowTilt,BrowGap,BrowThickness,LashLength,LashGap},
            {EyeWidth,EyeHeight,EyeGap,EyeTilt,IrisSize,IrisAspect},
            {NoseWidth,NoseLength,NoseTip,NoseHeight,NoseBridge,-1},
            {EarWidth,EarHeight,EarPoint,EarGap,EarTilt,EarLift},
            {LipWidth,LipHeight,Smile,MouthHeight,LipDepth,-1},
            {JawWidth,ChinLength,ChinWidth,JawDepth,ChinTip,-1},
            {-1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1}
        };
        static constexpr const char* fields[]={"ALTURA CEJA","GIRO CEJA","PESTANAS","ANCHO OJO","ALTO OJO","TAMANO IRIS","FORMA IRIS",
            "ANCHO","LARGO","PUNTA","ANCHO","ALTURA","PUNTA","ANCHO","GROSOR","SONRISA","MANDIBULA","LARGO","ANCHO",
            "SEP. CEJAS","GROSOR","SEP. PEST.","SEPARACION","INCLINAR","ALTURA","PUENTE","SEPARACION","INCLINAR","SUBIR",
            "SUBIR","VOLUMEN","PERFIL","MENTON"};
        static constexpr int kinds[8][2]={{BrowKind,LashKind},{EyeKind,-1},{NoseKind,-1},{EarKind,-1},{MouthKind,-1},{JawKind,-1},{-1,-1},{PaintKind,-1}};
        static constexpr const char* titles[]={"CEJA","PESTANA","OJO","NARIZ","OREJA","BOCA","LABIAL","MANDIBULA"};
        static constexpr const char* names[][9]={
            {"NATURAL","RECTA","ARCO","ANGULAR"},
            {"NATURAL","CORTA","LARGA","FELINA"},
            {"NATURAL","ALMENDRA","REDONDO","FELINO"},
            {"NATURAL","RESPINGADA","REDONDA","RECTA"},
            {"NATURAL","ELFO","ELFO LARGO","REDONDA","SIN OREJAS","DUENDE","PUNTIAGUDA","CAIDA","HADA"},
            {"NATURAL","ANCHA","PEQUENA","SONRIENTE"},
            {"CLASICO","CUPIDO","REDONDO","CORAZON","FINO"},
            {"NATURAL","CUADRADA","EN V","REDONDA"}
        };
        auto& style=modelExtra.facial;
        int row=106;
        for(int family:kinds[page])if(family>=0){
            step(row,titles[family],names[family][style.type[family]],[family](int d){
                auto& n=modelExtra.facial.type[family];
                int count=portrait::options[family];n=(n+(d<0?count-1:1))%count;
            });
            row+=29;
        }
        for(int j:controls[page])if(j>=0){
            step(row,fields[j],std::to_string(style.shape[j]),[j](int d){
                auto& value=modelExtra.facial.shape[j];value=std::clamp(value+d,-10,10);
            });
            row+=29;
        }
        if(page==1){
            int slot=style.texture;
            std::string name=slot==0?"ORIGINAL":slot>48?"PNG "+std::to_string(slot-48):"IRIS "+std::to_string(slot);
            step(row,"TEXTURA",irisAvailable[slot]?name:"NO LOCAL",[](int d){
                auto& n=modelExtra.facial.texture;
                do{n=(n+(d<0?64:1))%65;}while(!irisAvailable[n]);
            });
            label(1006,450,179,22,"ARRASTRA PNG",cyan,true);
            button(1006,480,174,28,"SOMBRA PARPADO",[](HWND){selectViewportPiece(gizmo::LidZone);});
        }
        if(page==3){
            button(1006,327,340,29,style.earLines?"LINEAS DE SOMBRA / SI":"LINEAS DE SOMBRA / NO",[](HWND){
                remember();auto& lines=modelExtra.facial.earLines;lines=!lines;
            },style.earLines);
            button(1006,366,340,29,"EDITAR SOMBRA",[](HWND){selectViewportPiece(gizmo::EarInkZone);});
        }
        static constexpr int channels[][3]={{Brows,Lashes,-1},{Whites,Irises,-1},{-1,-1,-1},{-1,-1,-1},
                                              {-1,-1,-1},{-1,-1,-1},{-1,-1,-1},{Lips,LowerLip,LipEdge}};
        static constexpr const char* colors[]={"CEJAS","PESTANAS","ESCLEROTICA","IRIS","SUPERIOR","","INFERIOR","BORDE"};
        if(page==6){
            step(119,"OPACIDAD",std::to_string(style.linerStrength*10)+"%",[](int d){
                auto& n=modelExtra.facial.linerStrength;n=std::clamp(n+d,0,10);
            });
            button(1006,175,176,28,"COLOR ORIGINAL",[](HWND){remember();modelExtra.facial.liner=-1;});
            fill(1006,211,176,23,material(creator::rgb(style.liner<0?0x6a2313:style.liner)));
            wheel(1265,243,68,[](int color){modelExtra.facial.liner=color;});
        }
        if(page==7)step(147,"OPACIDAD",std::to_string(style.opacity[Style::LipAlpha]*10)+"%",[](int d){
            int& a=modelExtra.facial.opacity[Style::LipAlpha];a=std::clamp(a+d,0,10);
        });
        if(channels[page][0]>=0){
            int count=page==7?3:2;
            portraitChannel=std::clamp(portraitChannel,0,count-1);
            int dye=channels[page][portraitChannel];
            for(int j=0;j<count;++j)
                button(1006+j*(342/count),343,342/count-3,26,colors[channels[page][j]],[j](HWND){portraitChannel=j;},j==portraitChannel);
            button(1006,379,176,28,"COLOR ORIGINAL",[dye](HWND){remember();modelExtra.facial.color[dye]=-1;});
            if(style.color[dye]>=0)fill(1006,414,176,23,material(creator::rgb(style.color[dye])));
            wheel(1265,446,68,[dye](int color){modelExtra.facial.color[dye]=color;});
        }
        button(1006,526,340,29,"RESTABLECER ZONA",[page](HWND){
            remember();auto& face=modelExtra.facial;
            for(int i:controls[page])if(i>=0)face.shape[i]=0;
            for(int i:kinds[page])if(i>=0)face.type[i]=0;
            for(int i:channels[page])if(i>=0)face.color[i]=-1;
            if(page==1)face.texture=0;
            if(page==3)face.earLines=true;
            if(page==7)face.opacity[Style::LipAlpha]=10;
            if(page==6){face.liner=-1;face.linerStrength=10;}
        });
        button(1006,563,340,29,"TONO DE PIEL",[](HWND){switchECC(EC::Skin);});
        return;
    }
    if(modelExtra.chibi&&section!=EC::Skin&&section!=EC::Base&&section!=EC::Sex&&
       section!=EC::Race&&section!=EC::Motion&&section!=EC::Voice){
        label(1006,90,340,24,"CHIBI / 9 ANOS",gold,true);
        label(1006,123,340,24,"VESTUARIO BASE INTEGRADO",muted,true);
        button(1006,165,340,26,"TONO DE PIEL",[](HWND){switchECC(EC::Skin);});
        button(1006,199,340,26,"MODELO BASE",[](HWND){switchECC(EC::Base);});
        return;
    }
    if(section==EC::Skin){
        auto skin=creator::skinColor(modelExtra,look);
        int rgb=(int(skin.x*255+.5f)<<16)|(int(skin.y*255+.5f)<<8)|int(skin.z*255+.5f);
        button(1006,79,340,26,"RESTAURAR BLANCO",[](HWND){remember();modelExtra.rgb=0xffffff;});
        char hex[24];std::snprintf(hex,sizeof hex,"COLOR #%06X",unsigned(rgb));
        label(1008,109,230,22,hex,white);fill(1258,111,85,19,material(skin));
        for(int i=0;i<3;++i){int shift=16-i*8,c=(rgb>>shift)&255;
            step(136+29*i,i==0?"ROJO":i==1?"VERDE":"AZUL",std::to_string(c),[=](int d){modelExtra.rgb=(rgb&~(255<<shift))|(std::clamp(c+d*5,0,255)<<shift);});
        }
        step(224,"MATERIAL",materials::get(modelExtra.skinMaterial).name,[](int d){
            modelExtra.skinMaterial=(modelExtra.skinMaterial+materials::count+d)%materials::count;
        });
        static const int tones[]={0xffeee5,0xf3d7bb,0xe7be9b,0xe0b895,0xd69d66,0xc98c57,0xbc7f58,0xab6947,0x925735,0x72442f,0x582f25,0x38221c,0xffffff,0xb92b25,0x438634,0x858b92,0x548cca,0x7638a6};
        static const char* toneNames[]={"PORCELANA","CLARO","ARENA","BEIGE","DORADO","MIEL","CANELA","COBRE","CASTANO","MARRON","CAOBA","EBANO","BLANCO","DEMONIO","ORCO","GRIS","AZUL","VIOLETA"};
        for(int i=0;i<18;++i){
            int col=i%6,row=i/6;
            float x=1008+col*56.f,y=251+row*25.f;
            auto c=creator::rgb(tones[i]);fill(x,y,51,21,material(c));
            hits.push_back({X(x),Y(y),51/683.f,21/372.f,[i](HWND){remember();modelExtra.rgb=tones[i];},current});
            hits.back().tryOn=[i](creator::Snapshot& sample){sample.extra.rgb=tones[i];};
        }
        wheel(1176,447,112,[](int c){modelExtra.rgb=c;});
        button(1008,562,164,26,"PIEL",[](HWND){remember();modelExtra.skinMaterial=creator::naturalSkin;},modelExtra.skinMaterial==creator::naturalSkin);
        button(1180,562,164,26,"ORIGINAL",[](HWND){remember();modelExtra.skinMaterial=0;},!modelExtra.skinMaterial);return;
    }
    if(section==EC::Rig||section==EC::Head||section==EC::Body||(section==EC::Legs&&legAdjust)){
        size_t k=section==EC::Head?1:section==EC::Body?2:section==EC::Legs?(regionIndex==6?6:5):regionIndex;
        size_t zone=direct.nativeSelection;
        if(!gizmo::native(zone)&&k==1)zone=gizmo::HeadZone;
        int panelIndex=gizmo::panel(zone);
        if(panelIndex>=0){
            step(79,"ZONA",lowpoly::panelNames[panelIndex],[panelIndex](int d){
                constexpr int count=int(std::size(gizmo::byPanel));
                if(section==EC::Head){
                    constexpr size_t keys[]={gizmo::HeadZone,gizmo::FaceZone,gizmo::ScalpZone};
                    int j=gizmo::byPanel[panelIndex]==keys[1]?1:gizmo::byPanel[panelIndex]==keys[2]?2:0;
                    selectViewportPiece(keys[(j+(d<0?2:1))%3]);return;
                }
                int next=(panelIndex+count+(d<0?-1:1))%count;selectViewportPiece(gizmo::byPanel[next]);
            });
            auto edit=modelExtra.zones.count(zone)?modelExtra.zones.at(zone):creator::Transform{};
            static const char* axes[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ANCHO X","ALTO Y","PROF. Z"};
            for(int j=0;j<9;++j)step(114+j*35,axes[j],num(edit.values[j]),[j,zone](int d){
                auto& a=modelExtra.zones[zone].values[j];
                a=std::clamp(a+d*(j<3?.005f:j<6?3.f:.025f),j<3?-2.f:j<6?-360.f:.15f,j<3?2.f:j<6?360.f:4.f);
            });
            button(1006,439,340,28,"RESTABLECER ZONA",[zone](HWND){
                remember();modelExtra.zones.erase(zone);gizmo::setHidden(modelExtra,zone,false);
            });
            button(1006,479,340,28,"MOSTRAR ZONAS OCULTAS",[](HWND){remember();modelExtra.hiddenZones=modelExtra.hiddenDigits=0;});
            return;
        }
        if(section==EC::Legs)button(1006,79,340,27,"< TIPOS DE PIERNAS",[](HWND){legAdjust=false;});
        else label(1007,79,330,28,creator::anatomy[k],white);
        const char* fields[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ANCHO X","ALTO Y","PROF. Z"};
        for(int j=0;j<9;++j)step(114+j*35,fields[j],num(modelExtra.body[k].values[j]),[k,j](int d){
            auto& val=modelExtra.body[k].values[j];val=std::clamp(val+d*(j<3?.01f:j<6?15.f:.05f),j<3?-4.f:j<6?-360.f:.1f,j<3?4.f:j<6?360.f:4.f);
        });
        button(1006,439,340,28,"RESTABLECER AJUSTE",[k](HWND){remember();modelExtra.body[k]={};});
        if(section==EC::Legs){
            static const char* legs[]={"AMBAS","IZQUIERDA","DERECHA","NINGUNA"};
            step(551,"PIERNAS",legs[modelExtra.legs],[](int d){modelExtra.legs=(modelExtra.legs+4+d)%4;});
            for(int i=0;i<2;++i)pick(478,i,i?"IZQUIERDA":"DERECHA",[i](HWND){regionIndex=5+i;},k==5+i);
            button(1006,517,340,28,"COPIAR A OTRA PIERNA",[k](HWND){remember();modelExtra.body[11-k]=modelExtra.body[k];});
        }else button(1006,478,340,28,"PROPORCIONES",[](HWND){switchECC(EC::Shape);});
        return;
    }
    if(section==EC::Shape){
        button(1006,551,340,26,"FORMA Y SEPARACION DEL PECHO >",[](HWND){switchECC(EC::Sex);});
        for(size_t j=0;j<appearance::EyeSize;++j)step(84+j*36,appearance::morphLabels[j],num(look.morph[j]),[j](int d){
            look.morph[j]=std::clamp(look.morph[j]+d*.05f,appearance::low[j],appearance::high[j]);
        });
        step(372,"MUSCULATURA",std::to_string(modelExtra.muscle),[](int d){modelExtra.muscle=std::clamp(modelExtra.muscle+d,-10,10);});
        step(408,"GRASA",std::to_string(modelExtra.fat),[](int d){modelExtra.fat=std::clamp(modelExtra.fat+d,-10,10);});
        step(448,"NARIZ",num(identityLook.nose),[](int d){identityLook.nose=std::clamp(identityLook.nose+d*.05f,.7f,1.3f);});
        if(look.body==lowpoly::age16)return;
        step(484,"PECHOS",std::to_string(modelExtra.chest),[](int d){modelExtra.chest=std::clamp(modelExtra.chest+d,0,6);});
        step(520,"GLUTEOS",std::to_string(modelExtra.glutes),[](int d){modelExtra.glutes=std::clamp(modelExtra.glutes+d,0,6);});
        return;
    }
    if(section==EC::Race){
        label(1006,496,340,24,"EDITA EL MODELO EN LA BIBLIOTECA",muted,true);
        label(1006,523,340,24,"VUELVE A RAZA PARA GUARDAR",cyan,true);
        if(raceReadOnly)label(1006,460,338,26,"ERROR AL LEER RACES.EDW",gold);
        pages(raceList.size(),222);
        for(size_t i=eccPage*8;i<std::min(raceList.size(),eccPage*8+8);++i){
            auto& entry=raceList[i];
            pick(90,i%8,entry.model.extra.race,[i](HWND){
                remember();auto& r=raceList[i];animalPreview=-1;
                if(r.preset){
                    look=r.model.look;identityLook=r.model.identity;modelExtra=r.model.extra;
                    importPrimary();modelPath.clear();resetCamera();
                }else modelExtra.race=r.model.extra.race;
            },entry.model.extra.race==modelExtra.race);
        }
        label(1008,260,332,28,"ACTUAL / "+modelExtra.race,cyan);
        button(1006,297,340,28,"GUARDAR COMO NUEVA RAZA",[](HWND h){changeRace(h,0);});
        if(races::find(raceList,modelExtra.race)<raceList.size()){
            pick(335,0,"EDITAR FORMA",[](HWND){switchECC(EC::Shape);});
            pick(335,1,"RENOMBRAR",[](HWND h){changeRace(h,1);});
            button(1006,373,340,28,"GUARDAR CAMBIOS DE RAZA",[](HWND h){changeRace(h,2);});
            button(1006,410,340,28,"ELIMINAR RAZA",[](HWND h){changeRace(h,3);});
        }
        return;
    }
    auto chooseBody=[](size_t id,bool child){
        remember();
        if(child!=modelExtra.chibi){
            int rgb=modelExtra.rgb,skin=modelExtra.skin,finish=modelExtra.skinMaterial;
            size_t tone=look.skin;
            modelExtra={};identityLook={};look={};modelPath.clear();
            modelExtra.rgb=rgb;modelExtra.skin=skin;modelExtra.skinMaterial=finish;look.skin=tone;
            modelExtra.chibi=child;modelExtra.eyesConfigured=child;
            animalPreview=-1;direct.clear();layerIndex=0;layerPanel=false;resetCamera();
        }
        look.body=id;
        if(!child)importPrimary();
    };
    if(section==EC::Base){
        if(lowpoly::femaleBody(look.body)&&!modelExtra.chibi){
            label(1006,264,340,23,"ROSTRO",gold,true);
        static constexpr const char* modes[]={"AMBOS","ORIGINAL","CAPAS"};
        for(int j=0;j<3;++j)button(1006+j*115,294,110,27,modes[j],[j](HWND){
            remember();modelExtra.portraitMode=j;direct.clear();
        },modelExtra.portraitMode==j);
        }
        std::vector<std::filesystem::path> models;
        for(const auto& e:assetLibrary.entries)if(e.path.extension()==".edmodel"&&std::find(models.begin(),models.end(),e.path)==models.end())models.push_back(e.path);
        const size_t count=lowpoly::familyCount+3+models.size();
        pages(count,219);
        for(size_t i=eccPage*8;i<std::min(count,eccPage*8+8);++i){
            if(i<lowpoly::familyCount){
                pick(89,i%8,lowpoly::bodyLabels[i],[i](HWND hwnd){
                    if(gameNotice(hwnd,L"Cambiar a un modelo base nuevo?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=-1;modelPath.clear();look={};identityLook={};modelExtra={};look.body=i;importPrimary();history.clear();saveError.clear();resetCamera();
                },!modelExtra.chibi&&animalPreview<0&&modelPath.empty()&&size_t(lowpoly::femaleBody(look.body))==i);
            }else if(i<lowpoly::familyCount+2){
                int animal=int(i-lowpoly::familyCount);
                pick(89,i%8,animal==0?"LOBO":"CERDO",[animal](HWND hwnd){
                    if(gameNotice(hwnd,L"Ver modelo animal y descartar el borrador?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=animal;modelPath.clear();history.clear();saveError.clear();resetCamera();
                },animalPreview==animal);
            }else if(i==lowpoly::familyCount+2){
                pick(89,i%8,"CHIBI 9 ANOS",[chooseBody](HWND){
                    chooseBody(lowpoly::age25,true);modelExtra.rgb=0xffffff;
                },animalPreview<0&&modelExtra.chibi);
            }else{
                auto path=models[i-lowpoly::familyCount-3];
                pick(89,i%8,library::nameOf(path.stem()),[path](HWND hwnd){
                    creator::Snapshot m;if(!readTemplate(path,m)){saveError="MODELO INVALIDO";return;}
                    if(gameNotice(hwnd,L"Cargar este modelo y descartar los cambios actuales?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=-1;modelPath=path;look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);importPrimary();history.clear();saveError.clear();resetCamera();
                },modelPath==path);
            }
        }
        return;
    }
    if(section==EC::Sex){
        bool female=lowpoly::femaleBody(look.body);
        pick(80,0,"HOMBRE",[chooseBody](HWND){chooseBody(0,false);},!female);
        pick(80,1,"MUJER",[chooseBody](HWND){if(!look.body)chooseBody(lowpoly::age25,false);},female);
        if(female){
            constexpr size_t ages[]={lowpoly::age25,lowpoly::age16,lowpoly::age25,lowpoly::age35};
            for(int i=0;i<4;++i){
                size_t id=ages[i];
                button(1006+i*86,111,83,25,i==0?"9 ANOS":i==1?"16 ANOS":i==2?"25 ANOS":"35 ANOS",
                    [chooseBody,id,i](HWND){chooseBody(id,i==0);},i==0?modelExtra.chibi:!modelExtra.chibi&&look.body==id);
            }
        }
        if(modelExtra.chibi||look.body==lowpoly::age16)return;
        label(1006,140,340,24,"FORMA DEL PECHO",gold);
        for(int i=0;i<morphology::count;++i){
            pick(171,i,morphology::profiles[i].name,[i](HWND){remember();modelExtra.chestType=i;},modelExtra.chestType==i);
            if(modelExtra.chestType!=i)hits.back().tryOn=[i](creator::Snapshot& sample){sample.extra.chestType=i;};
        }
        step(315,"SEPARACION",std::to_string(modelExtra.chestGap),[](int d){modelExtra.chestGap=std::clamp(modelExtra.chestGap+d,-8,8);});
        step(351,"TAMANO",std::to_string(modelExtra.chest),[](int d){modelExtra.chest=std::clamp(modelExtra.chest+d,0,6);});
        label(1006,390,340,25,"MISMO TAMANO QUE EN FORMA",muted,true);
        button(1006,427,340,28,"RESTABLECER PERFIL Y SEPARACION",[](HWND){remember();modelExtra.chestType=modelExtra.chestGap=0;});
        button(1006,466,340,28,"QUITAR VOLUMEN",[](HWND){remember();modelExtra.chest=0;});
        button(1006,521,340,29,"< FORMA CORPORAL",[](HWND){switchECC(EC::Shape);});
        return;
    }
    if(section==EC::Motion||section==EC::Voice){
        bool voice=section==EC::Voice;
        size_t count=1+(voice?identityCatalog->voices.size():identityCatalog->motions.size());
        pages(count,219);
        for(size_t i=eccPage*8;i<std::min(count,eccPage*8+8);++i){
            std::string name=i?(voice?identityCatalog->voices[i-1].name:identityCatalog->motions[i-1].name):(voice?"NINGUNO":"POR DEFECTO");
            if(!voice&&i){
                auto split=name.find(' ');
                if(split!=std::string::npos)name.erase(0,split+1);
                name=std::to_string(i)+" "+name;
            }
            pick(86,i%8,name,[i,voice](HWND){
                remember();if(voice){identityLook.voice=i;if(i)voiceSound(2);}else identityLook.motion=i;
            },i==(voice?identityLook.voice:std::max<size_t>(1,identityLook.motion)));
        }
        if(!voice){
            const auto& motions=identityCatalog->motions;
            if(!motions.empty()&&identityLook.motion<=motions.size()){
                const auto& selected=motions[identityLook.motion?identityLook.motion-1:0];
                label(1006,255,340,25,selected.name,cyan);
                label(1006,282,340,25,num(selected.length)+" S / "+selected.category(),white);
            }
            step(313,"ESTADO",states::labels[actionChoice],[](int d){
                actionChoice=(actionChoice+states::Count+d)%states::Count;
                identityLook.motion=modelExtra.actions[actionChoice];eccPage=identityLook.motion/8;
            });
            auto chosen=modelExtra.actions[actionChoice];
            label(1007,344,339,24,chosen?"USO / "+motions[chosen-1].name:actionChoice==states::Idle?"USO / GIRL IDLE":"USO / POR DEFECTO",cyan);
            pick(375,0,"ASIGNAR",[](HWND){
                if(!identityLook.motion)identityLook.motion=1;
                remember();modelExtra.actions[actionChoice]=identityLook.motion;saveError="ASIGNADA";
            });
            pick(375,1,"POR DEFECTO",[](HWND){remember();modelExtra.actions[actionChoice]=0;identityLook.motion=0;});
            label(1006,406,340,21,"BIBLIOTECAS",muted);
            pick(428,0,"INICIO",[](HWND){eccPage=0;});
            const char* groups[]={"Studio2","base_blank","default_girl","MPM","kimetsu","epicfight","parcool","YSM"};
            for(size_t k=0;k<std::size(groups);++k){
                auto it=std::find_if(motions.begin(),motions.end(),[&](const auto& m){return m.name.starts_with(groups[k]);});
                if(it==motions.end())continue;
                size_t page=(size_t(it-motions.begin())+1)/8;
                pick(428,k+1,groups[k],[page](HWND){eccPage=page;});
            }
        }
        if(voice&&identityLook.voice)for(size_t i=0;i<3;++i)pick(260,i,i==0?"MAGIA":i==1?"ATAQUE":"PROBAR VOZ",[i](HWND){voiceSound(i);});
        return;
    }
    bool irisTab=section==EC::Iris;
    bool lashes=section==EC::Lashes;
    bool eyes=section==EC::Eyes||irisTab||lashes;
    bool face=eyes||section==EC::Face||section==EC::Tattoo||section==EC::Marks;
    std::vector<size_t> slots;
    switch(section){
        case EC::Eyes:case EC::Iris:case EC::Lashes:
            slots={0};
            if(!lashes&&!creator::instances(modelExtra,true,1).empty())slots.push_back(1);
            break;
        case EC::Face:slots={2,3,6};break;
        case EC::Tattoo:slots={4};break;
        case EC::Marks:slots={5,6};break;
        case EC::Hair:slots={4};break;
        case EC::Legs:slots={1};break;
        case EC::Ears:slots={5};break;
        case EC::Tail:slots={6};break;
        case EC::Wings:slots={7};break;
        case EC::Horns:slots={9};break;
        case EC::Back:slots={11};break;
        case EC::Clothes:slots={0,1,2,3};break;
        case EC::Armor:slots.assign(std::begin(identity::armorBanks),std::end(identity::armorBanks));break;
        default:slots={8,9,10,12,13,14,15};break;
    }
    subIndex=std::min(subIndex,slots.size()-1);
    size_t slot=slots[subIndex];
    bool linked=irisTab&&slot==0;
    size_t resource=linked?1:slot;
    auto ids=creator::instances(modelExtra,face,slot);
    auto eligible=[&](size_t choice){
        if(!face&&identity::armor(identityCatalog->parts[slot][choice-1])!=(section==EC::Armor))return false;
        if(section==EC::Armor)return identity::armorSocket(slot,identityCatalog->parts[slot][choice-1])==subIndex;
        if(!face&&slot==1)return mpm::alternative(*identityCatalog,choice)==(section==EC::Legs);
        if(face||slot!=9)return true;
        auto name=library::lower(identityCatalog->parts[slot][choice-1].name);
        bool horn=name.find("cuern")!=std::string::npos||name.find("horn")!=std::string::npos||name.find("asta ")!=std::string::npos;
        return horn==(section==EC::Horns);
    };
    std::erase_if(ids,[&](size_t i){auto& part=modelExtra.layers[i];return (eyes&&!slot&&((part.eyePart==2)!=lashes))||!eligible(part.choice);});
    layerIndex=ids.empty()?0:std::min(layerIndex,ids.size()-1);
    bool equipped=!ids.empty();size_t index=equipped?ids[layerIndex]:0;
    auto labelAt=[&](size_t i){return std::string(face?identity::faceLabels[i]:identity::partLabels[i]);};
    auto nameAt=[&](size_t i){return face?identityCatalog->faces[resource][i-1].name:identityCatalog->parts[slot][i-1].name;};
    bool dual=!face&&equipped&&identity::dualColor(slot,identityCatalog->parts[slot][modelExtra.layers[index].choice-1]);
    if(layerPanel&&equipped){
        auto& l=modelExtra.layers[index];
        direct.selected=index;
        bool irisOnly=linked&&l.iris;
        step(77,irisOnly?"IRIS "+std::to_string(index+1):workshop::modern?"ID "+std::to_string(index+1):"PIEZA",std::to_string(layerIndex+1)+" / "+std::to_string(ids.size()),[n=ids.size()](int d){layerIndex=(layerIndex+n+d)%n;});
        const char* names[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ESCALA"};
        if(l.face){names[2]="CONTORNO Z";names[3]="INCLINAR";names[4]="GIRO PIEL";}
        auto pose=creator::poseOf(l,irisOnly);
        float val[]={pose.x,pose.y,pose.z,pose.rx,pose.ry,pose.angle,pose.scale};
        for(int j=0;j<7;++j)step(108+j*30,names[j],num(val[j]),[index,j,irisOnly](int d){
            auto p=creator::poseOf(modelExtra.layers[index],irisOnly);float* fields[]={&p.x,&p.y,&p.z,&p.rx,&p.ry,&p.angle,&p.scale};
            float& f=*fields[j];float speed=j<3?(p.face?.005f:.025f):j<6?15.f:.1f;
            f=std::clamp(f+d*speed*(keys[VK_SHIFT]?5.f:1.f),j<3?-4.f:j<6?-360.f:.05f,j<3?4.f:j<6?360.f:5.f);
            setEyePose(index,p,irisOnly);
        });
        if(eyes){
            if(lashes)label(1006,318,340,25,"PESTANAS",gold,true);
            else {
            pick(318,0,"ESCLEROTICA",[index](HWND){section=EC::Eyes;},!irisTab);
            pick(318,1,"IRIS",[](HWND){section=EC::Iris;},irisTab);
            }
            pick(349,0,eyeMirror?"ESPEJO SI":"ESPEJO NO",[](HWND){eyeMirror=!eyeMirror;},eyeMirror);
            pick(349,1,"RESTABLECER",[index,irisOnly](HWND){
                remember();auto p=modelExtra.layers[index];p.reset();setEyePose(index,p,irisOnly);
            });
            pick(381,0,irisOnly?"QUITAR IRIS":"QUITAR PIEZA",[index,irisOnly](HWND){
                remember();removeFeature(index,irisOnly);
                layerPanel=false;
            });
            pick(381,1,"< VOLVER",[](HWND){layerPanel=false;});
            button(1006,416,180,28,"COLOR ORIGINAL",[index,irisOnly](HWND){
                remember();auto& p=modelExtra.layers[index];if(irisOnly)p.irisRGB=-1;else{p.customRGB=-1;p.tint=0;}
            });
            wheel(1268,509,62,[index,irisOnly](int c){auto paint=[&](size_t i){auto& p=modelExtra.layers[i];if(irisOnly)p.irisRGB=c;else{p.customRGB=c;p.skin=false;}};
                paint(index);auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)paint(other);});
            return;
        }
        if(dual){
            pick(318,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
            pick(318,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
        }else step(318,"COLOR",l.customRGB>=0?"RGB":l.tint?std::to_string(l.tint):"ORIGINAL",[index](int d){auto& p=modelExtra.layers[index];p.customRGB=-1;p.skin=false;p.tint=(p.tint+9+d)%9;});
        auto changeAnchor=[index](int d){
            remember();auto& p=modelExtra.layers[index];p.anchor=(p.anchor+7+d)%7;
            if(p.face){p.x=p.side&&p.slot<=2?-p.side*.0558f:0.f;p.y=p.z=p.rx=p.ry=0;}
        };
        button(1006,349,34,27,"<",[changeAnchor](HWND){changeAnchor(-1);});
        label(1043,349,266,27,std::string("ANCLA / ")+(l.anchor?creator::anatomy[l.anchor]:"ORIGINAL"),cyan,true);
        button(1312,349,34,27,">",[changeAnchor](HWND){changeAnchor(1);});
        pick(381,0,l.skin?"COLOR PIEL / SI":"COLOR PIEL / NO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.skin=!p.skin;},l.skin);
        if(l.face)label(1006,445,190,17,"AJUSTE AUTOMATICO",cyan,true);
        pick(381,1,"RESTABLECER",[index](HWND){remember();modelExtra.layers[index].reset();});
        pick(413,0,eyes?"QUITAR OJO":"QUITAR",[index](HWND){remember();modelExtra.layers.erase(modelExtra.layers.begin()+index);layerPanel=false;});
        pick(413,1,"< VOLVER",[](HWND){layerPanel=false;});
        if(dual){
            int selected=secondaryColor?l.secondaryMaterial:l.primaryMaterial;
            const auto& garment=identityCatalog->parts[slot][l.choice-1];
            identity::Triangle sample{};sample.channel=secondaryColor?1:0;sample.color=garment.garmentColor;
            auto preset=original::fabric(garment,sample);
            int actual=selected?selected:(preset==original::Plain?0:int(preset)-1000);
            step(447,"MATERIAL",original::fabricNames[actual],[index](int d){
                auto& p=modelExtra.layers[index];int& value=secondaryColor?p.secondaryMaterial:p.primaryMaterial;
                value=(value+original::fabricCount+d)%original::fabricCount;
            });
            if(selected==0)label(1008,476,340,18,"MATERIAL DE LA PRENDA",muted,true,1.3f);
        }
        static constexpr int colors[]={0xffffff,0x202028,0xb92b38,0xff9536,0xffd452,0x42cd84,0x409bff,0x9856d8};
        for(int k=0;k<8;++k){
            float x=1008+(k%4)*45.f,y=(dual?498:464)+(k/4)*32.f;fill(x,y,41,27,material(creator::rgb(colors[k])));
            hits.push_back({X(x),Y(y),41/683.f,27/372.f,[index,k,dual](HWND){
                remember();auto& part=modelExtra.layers[index];if(dual&&secondaryColor)part.secondaryRGB=colors[k];else part.customRGB=colors[k];part.skin=false;
            },current});
        }
        if(dual)button(1008,563,180,24,"COLOR ORIGINAL",[index](HWND){
            remember();auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=-1;else{p.customRGB=-1;p.tint=0;}p.skin=false;
        });
        int swatch=dual&&secondaryColor?l.secondaryRGB:l.customRGB;
        if(swatch>=0){
            char code[12];std::snprintf(code,sizeof code,"#%06X",unsigned(swatch));
            fill(1008,dual?593:536,40,24,material(creator::rgb(swatch)));
            label(1054,dual?593:536,133,24,code,white);
        }
        wheel(1268,dual?544:510,62,[index,dual](int c){auto& part=modelExtra.layers[index];if(dual&&secondaryColor)part.secondaryRGB=c;else part.customRGB=c;part.skin=false;});
        return;
    }
    layerPanel=false;
    if(section==EC::Legs){
        button(1006,77,340,27,"AJUSTAR PIERNAS Y VISIBILIDAD",[](HWND){legAdjust=true;});
    }else if(section==EC::Hair){
        label(1006,77,340,25,"TODOS LOS PEINADOS",gold,true);
    }else if(section==EC::Tail){
        const auto& list=identityCatalog->parts[6];
        auto first=std::find_if(list.begin(),list.end(),[](const auto& p){return p.ysmTail!=0;});
        if(first!=list.end()){
            const size_t page=size_t(first-list.begin())/8;
            button(1006,77,340,26,"IR A COLAS YSM",[page](HWND){eccPage=page;});
        }
    }else if(lashes)label(1006,77,340,26,"PESTANAS",gold,true);
    else if(eyes&&slots.size()==1){
        pick(77,0,"ESCLEROTICA",[](HWND){section=EC::Eyes;eccPage=0;},!irisTab);
        pick(77,1,"IRIS",[](HWND){section=EC::Iris;eccPage=0;},irisTab);
    }else if(slots.size()>1)step(79,"SECCION",section==EC::Armor?identity::armorLabels[subIndex]:eyes?(slot?"IRIS SUELTO":"VINCULADO"):labelAt(slot),[n=slots.size()](int d){subIndex=(subIndex+n+d)%n;eccPage=layerIndex=0;});
    size_t count=face?identityCatalog->faces[resource].size():identityCatalog->parts[slot].size();
    std::vector<size_t> options;
    for(size_t choice=1;choice<=count;++choice)if(eligible(choice))options.push_back(choice);
    const size_t prefix=section==EC::Hair?hairCatalog::layeredStart:section==EC::Legs?1:0;
    count=prefix+options.size();pages(count,236);
    size_t selected=equipped?(linked?modelExtra.layers[index].iris:modelExtra.layers[index].choice):0;
    for(size_t j=eccPage*8;j<std::min(count,eccPage*8+8);++j){
        if(j<prefix){
            bool hair=section==EC::Hair;
            auto applyBase=[hair,j](auto& app,auto& identity,auto& extra){
                if(hair){hairCatalog::select(app,identity,j);}
                else if(mpm::alternative(*identityCatalog,identity.part[1]))identity.part[1]=0;
                std::erase_if(extra.layers,[hair](const auto& p){
                    return !p.face&&(hair?p.slot==4:p.slot==1&&mpm::alternative(*identityCatalog,p.choice));
                });
            };
            bool currentBase=!equipped&&(!hair||j==look.hair);
            pick(110,j%8,hair?(j?lowpoly::hairLabels[j-1]:"NINGUNO"):"BASE BLANK",[applyBase](HWND){
                remember();applyBase(look,identityLook,modelExtra);layerIndex=0;direct.clear();
            },currentBase);
            if(!currentBase)hits.back().tryOn=[applyBase](creator::Snapshot& sample){applyBase(sample.look,sample.identity,sample.extra);};
            continue;
        }
        size_t choice=options[j-prefix];
        bool armorSection=section==EC::Armor;
        auto apply=[face,slot,linked,choice,eyes,equipped,index,armorSection,lashes](auto& app,auto& identity,auto& extra){
            if(!face&&slot==4){hairCatalog::select(app,identity,hairCatalog::position(0,choice));}
            if(!equipped){
                creator::Layer piece{face,slot,linked?size_t(1):choice};
                if(eyes){
                    piece.side=-1;
                    if(!slot)piece.eyePart=lashes?2:1;
                }
                extra.layers.push_back(piece);
            }
            if(equipped&&index>=extra.layers.size())return;
            auto& target=equipped?extra.layers[index]:extra.layers.back();
            if(linked){
                if(!target.iris)target.irisPose=creator::Layer{}.irisPose;
                target.iris=choice;
            }
            else{
                if(!face&&slot==10){
                    auto& parts=identityCatalog->parts[slot];
                    if(parts[choice-1].useSkin||parts[target.choice-1].useSkin)target.skin=parts[choice-1].useSkin;
                }
                if(target.eyePart==3)target.eyePart=1;
                creator::replacePiece(target,choice);
                if(armorSection)creator::exclusiveArmor(extra,*identityCatalog,equipped?index:extra.layers.size()-1);
            }
            if(eyes&&!equipped&&extra.layers.size()<256){
                auto right=target;right.side=1;extra.layers.push_back(right);
            }else if(eyes&&equipped&&eyeMirror){
                size_t other=otherEye(index);
                if(other<extra.layers.size()){
                    if(linked)extra.layers[other].iris=choice;
                    else{extra.layers[other].choice=choice;if(extra.layers[other].eyePart==3)extra.layers[other].eyePart=1;}
                }
            }
        };
        pick(110,j%8,lashes?"PESTANAS "+std::to_string(choice):section==EC::Eyes&&!slot?"ESCLERA "+std::to_string(choice):nameAt(choice),[apply,equipped](HWND){
            if(!equipped&&modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();apply(look,identityLook,modelExtra);
            if(!equipped){showLayers=true;layerPage=(modelExtra.layers.size()-1)/6;}
        },selected==choice);
        if(selected!=choice)hits.back().tryOn=[apply](creator::Snapshot& sample){apply(sample.look,sample.identity,sample.extra);};
    }
    if(!count)label(1008,148,334,26,"SIN MODELOS DISPONIBLES",muted);
    if(section==EC::Hair&&!equipped){
        static const char* colors[]={"NEGRO","CAFE OSCURO","CASTANO","CAFE CLARO","RUBIO","RUBIO CLARO","ROJO","COBRIZO","BLANCO","GRIS","MORADO","AZUL"};
        step(265,"COLOR",modelExtra.hairRGB>=0?"RGB":modelExtra.hairTone<0?"BASE":colors[modelExtra.hairTone],[](int d){modelExtra.hairRGB=-1;auto& t=modelExtra.hairTone;t=t<0?(d<0?11:0):(t+12+d)%12;});
        fill(1008,301,335,25,material(modelExtra.hairRGB>=0?creator::rgb(modelExtra.hairRGB):modelExtra.hairTone<0?appearance::hairPalette[look.hairColor]:creator::rgb(creator::hairColors[modelExtra.hairTone])));
        button(1006,344,340,27,"QUITAR PEINADO",[](HWND){remember();look.hair=0;identityLook.part[4]=0;std::erase_if(modelExtra.layers,[](const auto& l){return !l.face&&l.slot==4;});});
        wheel(1176,470,88,[](int c){modelExtra.hairRGB=c;});
        if(modelExtra.hairRGB>=0){
            char hex[16];std::snprintf(hex,sizeof hex,"#%06X",unsigned(modelExtra.hairRGB));
            label(1006,563,340,23,hex,cyan,true);
        }
        return;
    }
    bool pair=section!=EC::Armor&&creator::pairedSlot(face,slot)&&(face||slot!=9||section==EC::Horns);
    if(pair&&count){
        size_t choice=options[std::min(eccPage*8,options.size()-1)];
        auto makePiece=[=](bool single){
            creator::Layer part=equipped?modelExtra.layers[index]:creator::Layer{face,slot,linked?size_t(1):choice};
            if(!equipped&&eyes&&!slot){part.eyePart=lashes?2:1;if(linked)part.iris=choice;}
            if(linked&&!part.iris)part.iris=choice;
            size_t occupied=ids.size();
            auto added=single?workshop::nextIndividual(part,modelExtra,ids):workshop::place(part,occupied,false);
            if(!face&&occupied){
                added.y=std::clamp(part.y+.045f,-4.f,4.f);
                added.x=part.x;added.z=part.z;
            }
            return added;
        };
        auto add=[makePiece,n=ids.size()](bool single){
            if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();modelExtra.layers.push_back(makePiece(single));layerIndex=n;
            layerPage=(modelExtra.layers.size()-1)/6;showLayers=true;
        };
        button(1006,264,207,26,"AGREGAR INDIVIDUAL",[add](HWND){add(true);});
        hits.back().tryOn=[makePiece](creator::Snapshot& sample){sample.extra.layers.push_back(makePiece(true));};
        button(1217,264,129,26,"AGREGAR PAR",[add](HWND){add(false);});
        hits.back().tryOn=[makePiece](creator::Snapshot& sample){sample.extra.layers.push_back(makePiece(false));};
    }else label(1008,264,338,24,selected?"ACTUAL / "+nameAt(selected):equipped?"SIN IRIS":linked?"ELIGE IRIS PARA CREAR UN OJO":"ELIGE UNA PIEZA",cyan);
    if(equipped){
        auto& layer=modelExtra.layers[index];
        step(292,workshop::modern?"ID "+std::to_string(index+1):eyes?"OJO":"PIEZA",std::to_string(layerIndex+1)+" / "+std::to_string(ids.size()),[n=ids.size()](int d){layerIndex=(layerIndex+n+d)%n;});
        auto duplicate=[index,n=ids.size()](bool reflect){
            if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();auto copy=modelExtra.layers[index];
            if(reflect)copy.mirror=!copy.mirror;
            else copy.y=std::clamp(copy.y+(copy.face?.03f:.05f),-4.f,4.f);
            modelExtra.layers.push_back(copy);layerIndex=n;
        };
        if(section==EC::Legs)pick(321,0,"AJUSTAR",[](HWND){legAdjust=true;});
        else if(section==EC::Armor)label(1006,321,164,27,"1 POR ESPACIO",muted,true);
        else pick(321,0,"DUPLICAR",[duplicate](HWND){duplicate(false);});
        pick(321,1,linked?"QUITAR IRIS":"QUITAR",[index,linked](HWND){
            remember();
            removeFeature(index,linked);layerIndex=0;
        });
        if(eyes)pick(351,0,eyeMirror?"ESPEJO SI":"ESPEJO NO",[](HWND){eyeMirror=!eyeMirror;},eyeMirror);
        else pick(351,0,"ESPEJO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.mirror=!p.mirror;},layer.mirror);
        if(section==EC::Legs)pick(351,1,"BASE BLANK",[index](HWND){remember();modelExtra.layers.erase(modelExtra.layers.begin()+index);layerIndex=0;});
        else if(pair&&!layer.side){
            pick(351,1,"SEPARAR PAR",[index,n=ids.size()](HWND){
                if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
                remember();auto& p=modelExtra.layers[index];
                if(!p.face||p.slot>1){
                    p.side=-1;auto other=p;other.side=1;modelExtra.layers.push_back(other);layerIndex=n;return;
                }
                splitEyes(index);layerIndex=n;

            });
        }else if(section!=EC::Armor)pick(351,1,"COPIA ESPEJO",[duplicate](HWND){duplicate(true);});
        pick(381,0,"RESTABLECER",[index](HWND){remember();modelExtra.layers[index].reset();});
        pick(381,1,eyes?"EDITAR OJO":"TRANSFORMAR",[](HWND){layerPanel=true;});
        if(section==EC::Hair||section==EC::Tail){
            button(1006,415,340,26,section==EC::Tail?"COLOR ORIGINAL":"BLANCO / SIN TINTE",[index](HWND){
                remember();auto& piece=modelExtra.layers[index];piece.customRGB=-1;piece.tint=0;piece.skin=false;
            });
            wheel(1176,501,55,[index](int c){auto& piece=modelExtra.layers[index];piece.customRGB=c;piece.skin=false;});
            label(1007,558,338,23,layer.customRGB>=0?"COLOR RGB":layer.tint?"PALETA":"SIN TINTE",cyan,true);
        }else if(lashes||(section==EC::Eyes&&!slot)){
            button(1006,416,180,28,"COLOR ORIGINAL",[index](HWND){
                remember();auto& part=modelExtra.layers[index];part.customRGB=-1;part.tint=0;part.skin=false;
            });
            wheel(1268,441,46,[index](int c){
                auto& part=modelExtra.layers[index];part.customRGB=c;part.skin=false;
                auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)modelExtra.layers[other].customRGB=c;
            });
            button(1006,451,180,28,"PARPADEO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.blink=!p.blink;},layer.blink);
            if(!lashes&&layer.eyePart!=3){
                step(491,"TAMANO OJO",num(layer.scale),[index](int d){
                    auto& p=modelExtra.layers[index];p.scale=std::clamp(p.scale+.05f*d,.05f,5.f);setEyePose(index,p,false);
                });
                step(522,"SEPARACION",std::to_string(layer.eyeDistance),[index](int d){
                    auto& p=modelExtra.layers[index];p.eyeDistance=std::clamp(p.eyeDistance+d,-10,10);setEyePose(index,p,false);
                });
            }
            if(layer.eyePart==3)button(1006,486,180,28,"RESTAURAR",[index](HWND){remember();modelExtra.layers[index].eyePart=1;});
        }else if(eyes&&!slot){
            if(layer.side){
                button(1006,414,162,26,layer.side<0?"MITAD 1 / 2":"MITAD 2 / 2",[index](HWND){
                    remember();auto& p=modelExtra.layers[index];p.side=-p.side;
                });
            }else label(1006,414,162,26,"PAR ORIGINAL",muted,true);
            button(1173,414,173,26,linked?"< VOLVER A OJOS":"ELEGIR IRIS >",[linked](HWND){section=linked?EC::Eyes:EC::Iris;eccPage=0;});
            if(layer.iris){
                bool closed=identity::closedLid(layer.choice,layer.side);
                label(1006,447,190,25,closed?"PARPADO CERRADO":identityCatalog->faces[1][layer.iris-1].name,closed?gold:cyan);
                button(1006,477,190,26,"COLOR ORIGINAL",[index](HWND){remember();modelExtra.layers[index].irisRGB=-1;});
                wheel(1274,510,62,[index](int c){
                    modelExtra.layers[index].irisRGB=c;
                    auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)modelExtra.layers[other].irisRGB=c;
                });
            }
            button(1006,508,190,26,"PARPADEO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.blink=!p.blink;},layer.blink);
            button(1006,539,190,26,"BRILLO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.glint=!p.glint;},layer.glint);
        }else if(dual){
            pick(414,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
            pick(414,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
            int selected=secondaryColor?layer.secondaryMaterial:layer.primaryMaterial;
            const auto& garment=identityCatalog->parts[slot][layer.choice-1];
            identity::Triangle sample{};sample.channel=secondaryColor?1:0;sample.color=garment.garmentColor;
            auto preset=original::fabric(garment,sample);
            int actual=selected?selected:(preset==original::Plain?0:int(preset)-1000);
            step(447,"MATERIAL",original::fabricNames[actual],[index](int d){
                auto& p=modelExtra.layers[index];int& value=secondaryColor?p.secondaryMaterial:p.primaryMaterial;
                value=(value+original::fabricCount+d)%original::fabricCount;
            });
            button(1006,480,174,26,"COLOR ORIGINAL",[index](HWND){
                remember();auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=-1;else{p.customRGB=-1;p.tint=0;}p.skin=false;
            });
            int c=secondaryColor?layer.secondaryRGB:layer.customRGB;
            if(c>=0){fill(1010,513,165,25,material(creator::rgb(c)));}else label(1006,513,174,25,"ORIGINAL",cyan,true);
            wheel(1268,531,53,[index](int c){auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=c;else p.customRGB=c;p.skin=false;});
        }else if(section!=EC::Clothes){
            label(1006,430,340,25,nameAt(layer.choice),gold,true);
            label(1006,456,340,25,"SOLO CAMBIA LA PIEZA ACTIVA",cyan,true);
        }
    }else if(eyes){
        button(1006,308,340,28,"OJOS BASE",[](HWND){
            if(modelExtra.layers.size()>250||identityCatalog->faces[0].empty())return;
            remember();auto base=creator::defaultEye(look,modelExtra);
            modelExtra.layers.push_back(base);importPrimary();switchECC(EC::Eyes);
        });
        for(size_t j=appearance::EyeSize;j<=appearance::EyeSpacing;++j)
            step(350+32*(j-appearance::EyeSize),appearance::morphLabels[j],num(look.morph[j]),[j](int d){
                look.eyes=true;
                look.morph[j]=std::clamp(look.morph[j]+d*.05f,appearance::low[j],appearance::high[j]);
            });
        step(420,"COLOR BASE",std::to_string(look.eyeColor+1),[](int d){look.eyeColor=(look.eyeColor+8+d)%8;modelExtra.eyeRGB=-1;});
        step(454,"SUBIR",std::to_string(modelExtra.eyeY),[](int d){modelExtra.eyeY=std::clamp(modelExtra.eyeY+d,-3,3);});
        button(1006,490,340,26,"RESTABLECER PROPORCIONES",[](HWND){
            remember();modelExtra.eyeY=modelExtra.eyeGap=modelExtra.eyeSize=0;
            look.morph[appearance::EyeSize]=look.morph[appearance::EyeSpacing]=1.f;
        });
        button(1006,531,112,26,"PARPADEO",[](HWND){remember();modelExtra.blink=!modelExtra.blink;},modelExtra.blink);
        button(1123,531,99,26,"BRILLO",[](HWND){remember();modelExtra.glint=!modelExtra.glint;},modelExtra.glint);
        wheel(1282,554,25,[](int c){modelExtra.eyeRGB=c;modelExtra.eyeTint=true;look.eyes=true;});
    }
    if(section==EC::Clothes&&!equipped){
        step(413,"CONJUNTO",look.cloth?std::to_string(look.cloth):"NINGUNO",[](int d){look.cloth=(look.cloth+4+d)%4;});
        pick(445,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
        pick(445,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
        button(1006,479,174,26,"COLOR ORIGINAL",[](HWND){remember();if(secondaryColor)modelExtra.clothSecondaryRGB=-1;else modelExtra.clothRGB=-1;});
        wheel(1268,524,49,[](int c){if(secondaryColor)modelExtra.clothSecondaryRGB=c;else modelExtra.clothRGB=c;});
    }
    };
    for(int id:dock::layout.order){
        auto r=dock::layout.get(id);if(r.hidden)continue;
        auto src=eal::active?eal::canvas(id):eas::state.active?eas::canvas(id):workshop::canvas(id);
        if(!r.folded){
            if(id!=dock::Viewport)fill(r.x,r.y+26,r.w,r.h-26,panel);
            size_t first=v.size(),begin=hits.size();current=id;
            drawContent(id);current=-1;
            float sx=r.w/src.w,sy=(r.h-26)/(src.h-25);
            auto dx=[&](float x){return X(r.x)+sx*(x-X(src.x));};
            auto dy=[&](float y){return Y(r.y+26)+sy*(y-Y(src.y+25));};
            for(size_t j=first;j<v.size();++j){v[j].x=dx(v[j].x);v[j].y=dy(v[j].y);}
            for(size_t j=begin;j<hits.size();++j){auto& hit=hits[j];hit.x=dx(hit.x);hit.y=dy(hit.y);hit.w*=sx;hit.h*=sy;}
            if(id==dock::Viewport){if(eal::editing()||(eal::active&&eal::selected>=0))drawEasBones(v,r);else if(!eal::active)drawDirectTools(v,r);}
            if(dock::layout.full<0)for(int j=0;j<3;++j)fill(r.x+r.w-4-4*j,r.y+r.h-4,3,3+4*j,cyan);
        }
        fill(r.x,r.y,r.w,26,head);fill(r.x,r.y+25,r.w,1,cyan);
        static const char* workshopTitles[]={"VISTA","DETALLE","PERSONAJE","CREACION","PERSONALIZAR"};
        auto title=std::string(eal::active?eal::titles[id]:eas::state.active?eas::titles[id]:workshop::modern?workshopTitles[id]:dock::titles[id]);
        if(id==dock::Library&&!workshop::modern)title+="  /  "+std::string(sections[int(section)]);
        if(id==dock::Viewport&&eal::active&&eal::rigged)title=eal::rigEditor.posing?"POSAR":"EDITAR ESQUELETO";
        if(id==dock::Viewport)title+="  /  "+(eal::active?labName:modelPath.empty()?std::string("NUEVO MODELO"):library::nameOf(modelPath.stem()));
        label(r.x+6,r.y,r.w-83,25,title,white,false,1.8f);
        for(int k=0;k<3;++k){
            float x=r.x+r.w-72+k*24;
            bool hot=eal::studio()&&dock::layout.at((mouseX+1)*683,(1-mouseY)*372)==id&&
                (mouseX+1)*683>=x&&(mouseX+1)*683<x+24&&(1-mouseY)*372<r.y+26;
            bool active=eal::studio()&&((k==0&&r.folded)||(k==1&&dock::layout.full==id));
            fill(x+1,r.y+2,22,21,active?shade({.20f,.41f,.44f},.8f+.5f*eas::pulse(identityClock)):
                k==2?(hot?Color{.8f,.3f,.3f}:Color{.44f,.19f,.22f}):hot?Color{.20f,.41f,.44f}:black);
            label(x,r.y,24,25,k==0?(r.folded?"+":"-"):k==1?(dock::layout.full==id?"<>":"O"):"X",white,true);
        }
    }
    fill(0,0,1366,39,panel);
    button(430,5,62,29,"EW",[](HWND h){eterUI::worldMenu(h);});
    if(eal::studio()){
        if(eal::active){
            button(7,5,114,29,"ARCHIVO",[](HWND hwnd){labMenu(hwnd,0);});
            button(124,5,171,29,"HERRAMIENTAS",[](HWND hwnd){labMenu(hwnd,1);});
            button(298,5,126,29,"VISTA",[](HWND hwnd){labMenu(hwnd,2);});
        }else{
        button(7,5,114,29,"ARCHIVO",[](HWND h){eterUI::animationMenu(h,0);});
        button(124,5,171,29,"HERRAMIENTAS",[](HWND h){eterUI::animationMenu(h,1);});
        button(298,5,126,29,"VISTA",[](HWND hwnd){
            auto menu=CreatePopupMenu();
            AppendMenuW(menu,MF_STRING|(eas::camera.bones?MF_CHECKED:0),11,L"Huesos");
            AppendMenuW(menu,MF_STRING|(eas::camera.grid?MF_CHECKED:0),12,L"Cuadricula");
            AppendMenuW(menu,MF_STRING,13,L"Centrar vista");
            AppendMenuW(menu,MF_STRING|MF_GRAYED,0,L"Ventanas");
            for(int i=0;i<dock::Count;++i)if(i!=dock::Settings){
                auto r=dock::layout.get(i);
                const wchar_t* names[]={L"Vista 3D",L"Linea de tiempo",L"",L"Jerarquia de huesos",L"Ajustes"};
                AppendMenuW(menu,MF_STRING|(!r.hidden&&!r.folded?MF_CHECKED:0),i+1,names[i]);
            }
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,10,L"Restaurar distribucion");
            POINT pt{};GetCursorPos(&pt);
            int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
            DestroyMenu(menu);
            if(choice==11)eas::camera.bones=!eas::camera.bones;
            if(choice==12)eas::camera.grid=!eas::camera.grid;
            if(choice==13)eas::camera.frame(appearance::stature(look));
            if(choice==10)dock::layout=eas::defaults();
            else if(choice>0&&choice<=dock::Count)dock::layout.show(choice-1);
            dock::persist();
        });
        }
        button(498,5,114,29,"ECC",[](HWND){animationWorkspace(false);});
        button(622,5,114,29,"EAL",[](HWND){animationWorkspace(true,true);},eal::active);
        button(746,5,114,29,"EAS",[](HWND){animationWorkspace(true);},!eal::active);
        if(eal::active){
            button(895,5,162,29,"DESHACER",[](HWND){labUndo(false);});
            button(1064,5,175,29,"REHACER",[](HWND){labUndo(true);});
            button(1252,5,106,29,"CERRAR",[](HWND){animationWorkspace(false);});
            return;
        }
        button(895,5,162,29,eas::draft&&eas::draft->dirty?"GUARDAR *":"GUARDAR",[](HWND hwnd){saveEasClip(hwnd);});
        button(1064,5,175,29,"RESTAURAR",[](HWND hwnd){restoreEasClip(hwnd);});
        button(1252,5,106,29,"CERRAR",[](HWND){animationWorkspace(false);});
        return;
    }
    button(7,5,114,29,"ARCHIVO",[](HWND hwnd){eccMenu(hwnd,0);});
    button(124,5,171,29,"HERRAMIENTAS",[](HWND hwnd){eccMenu(hwnd,1);});
    button(298,5,126,29,"VISTA",[](HWND hwnd){eccMenu(hwnd,2);});
    button(498,5,114,29,"ECC",[](HWND){},true);
    button(622,5,114,29,"EAL",[](HWND){animationWorkspace(true,true);},eal::active);
    button(746,5,114,29,"EAS",[](HWND){animationWorkspace(true);});
    button(905,5,115,29,"DESHACER",[](HWND){restoreHistory(false);});
    button(1023,5,111,29,"REHACER",[](HWND){restoreHistory(true);});
    button(1137,5,112,29,"GUARDAR",[](HWND hwnd){finishCreator(hwnd,true);});
    button(1252,5,106,29,"CERRAR",[](HWND hwnd){finishCreator(hwnd,false);});
}

