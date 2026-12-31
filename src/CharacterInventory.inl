// Three lacquered leaves around the live character. All coordinates are in panel space.
const Color jade{.38f,.94f,.82f},brass{.7f,.49f,.22f},ink{.025f,.065f,.086f},thread{.13f,.29f,.30f};
auto leaf=[&](float x,float y,float w,float h){
    auto begin=v.size();
    rpgRect(v,x,y,w,h,ink);
    for(size_t k=begin;k<v.size();++k)v[k].material=-11;
    rpgRect(v,x,y,w,3,brass);rpgRect(v,x,y+h-3,w,3,brass);
    for(float dx:{x,x+w-6})for(float dy:{y,y+h-24})rpgRect(v,dx,dy,6,24,gold);
    for(float dy:{y+9,y+h-11})rpgRect(v,x+15,dy,w-30,2,thread);
};
leaf(20,122,492,656);leaf(532,122,544,656);leaf(1096,122,556,656);
leaf(20,20,1632,84);
rpgText(v,"EQUIPO",52,43,5.7f,aspect,gold);
if(t.creative&&!spectator)block(485,37,438,51,"CATALOGO CREATIVO",7,-1);else rpgText(v,"NIVEL "+std::to_string(playerRpg.level)+" / "+playerRpg.cheng(),370,53,3.3f,aspect,jade);
block(980,37,274,51,"MOCHILA",0,1,floatingBag.open);
block(1268,37,270,51,"ESTADISTICAS",0,2);
block(1554,37,70,51,"X",0,-1);
rpgText(v,"VESTIMENTA",52,157,4.5f,aspect,gold);
auto piece=[&](int slot,float y,const char* title){
    int id=rpgGear(slot);
    std::string name="LIBRE";
    if(id){
        int n=adventure::gearSlot(id),variant=adventure::gearVariant(id);
        name=std::string(adventure::name(id))+" "+std::to_string(variant);
        if(n<16&&identityCatalog&&variant>0&&size_t(variant)<=identityCatalog->parts[n].size())
            name=identityCatalog->parts[n][variant-1].name;
    }else{
        if(slot==4&&look.hair)name="PEINADO "+std::to_string(look.hair);
        if(identityCatalog)for(auto& layer:playerExtra.layers){
            if(layer.face||!layer.choice||layer.slot>=identity::partSlots)continue;
            if(layer.slot!=size_t(slot)&&!(slot==1&&layer.slot==3)&&!(slot==8&&layer.slot==9))continue;
            auto& parts=identityCatalog->parts[layer.slot];
            if(layer.choice<=parts.size()){name=parts[layer.choice-1].name;break;}
        }
        if(name=="LIBRE")for(auto pick:sewing.installedIds()){
            constexpr int garmentSlot[]={0,1,8,1,2,-1};
            int n=int(pick-tailor::Inventory::pickBase);
            if(garmentSlot[n]==slot)name=std::string("SASTRERIA / ")+tailor::labels[n];
        }
    }
    rpgRect(v,46,y,438,68,navy);rpgRect(v,46,y,4,68,name!="LIBRE"?jade:thread);
    item(id,55,y+3,64,62,3,slot);rpgHit(46,y,438,68,3,slot);
    rpgText(v,title,138,y+6,2.55f,aspect,jade);rpgValue(v,130,y+27,342,37,name,aspect);
};
piece(8,210,"CABEZA");piece(4,286,"CABELLO");piece(0,362,"TORSO");
piece(1,438,"PIERNAS");piece(2,514,"PIES");piece(13,590,"CAPA");
std::string sewn="SASTRERIA";
for(auto id:sewing.installedIds())sewn+=" / "+std::string(tailor::labels[id-tailor::Inventory::pickBase]);
rpgValue(v,46,682,438,52,sewn,aspect);
for(int i=0;i<112;++i){
    float a=XM_2PI*i/112;
    rpgRect(v,802+222*cosf(a),413+222*sinf(a),i%7?4:8,i%7?4:8,i%7?thread:brass);
}
rpgPortrait(v,catalog);
for(int i=0;i<2;++i){
    float x=551+258*i;
    int id=bag.hot[i];
    rpgRect(v,x,684,247,67,navy);
    item(id,x,685,65,65,2,i);rpgHit(x,684,247,67,2,i);
    rpgText(v,i?"DERECHA":"IZQUIERDA",x+69,692,2.45f,aspect,jade);
    rpgValue(v,x+62,713,179,33,id?adventure::name(id):"LIBRE",aspect);
}
rpgText(v,"ESTADO",1125,157,4.5f,aspect,gold);
auto bar=[&](int j,const char* title,float value,float maximum,Color tint){
    float y=216+j*47;
    rpgText(v,title,1128,y,3,aspect,light);
    rpgRect(v,1305,y+2,302,19,navy);rpgRect(v,1305,y+2,302*std::clamp(value/std::max(1.f,maximum),0.f,1.f),19,tint);
    rpgValue(v,1390,y-4,195,31,std::to_string(int(value))+" / "+std::to_string(int(maximum)),aspect);
};
bar(0,"VIDA",t.health,stats.healthMax,{.64f,.13f,.22f});
bar(1,"CHI",world.vitals.mana,world.vitals.chiMax,{.11f,.34f,.71f});
bar(2,"ENERGIA",world.vitals.energy,world.vitals.staminaMax,{.07f,.48f,.38f});
std::string wounds="HERIDAS";
for(int i=0;i<3;++i)if(injuries.severity[i]>0)wounds+=i==0?" / TORSO":i==1?" / BRAZOS":" / PIERNAS";
rpgValue(v,1120,349,502,39,wounds=="HERIDAS"?"SIN HERIDAS":wounds,aspect);
rpgText(v,"PODERES",1126,407,3.75f,aspect,gold);
rpgText(v,gameControls::label('F')+"  TELEQUINESIS" ,1126,455,3.3f,aspect,jade);
itemIcon(v,adventure::Magic,rpgX(1126),rpgY(491),32/836.f,32/470.5f);
rpgText(v,"ORBE ESPIRITUAL",1178,496,3,aspect,light);
rpgText(v,"RELIQUIAS",1126,555,3.75f,aspect,gold);
for(int i=0;i<17;++i){
    float x=i?1184+54*((i-1)%8):1124,y=i>8?676:610;
    rpgRect(v,x,y,49,49,thread);rpgRect(v,x+2,y+2,45,45,navy);
    item(rpgGear(100+i),x,y,49,49,3,100+i);
}
leaf(20,796,1632,107);
const char* attr[]={"FUERZA","ESENCIA","SABIDURIA","VITALIDAD","DESTREZA"};
for(int i=0;i<5;++i){
    float x=42+248*i;
    rpgText(v,attr[i],x,817,2.75f,aspect,jade);
    block(x,845,45,39,"-",5,2*i+1);block(x+164,845,45,39,"+",5,2*i);
    rpgValue(v,x+65,846,98,35,std::to_string(playerRpg.attributes[i]),aspect);
}
rpgText(v,"PUNTOS "+std::to_string(playerRpg.points),1300,819,2.8f,aspect,gold);
if(playerRpg.gateReady())block(1290,846,300,38,"CULTIVAR",5,10,true);
else rpgValue(v,1290,845,310,40,std::to_string(bag.rpgItems.yen)+" YEN",aspect);
