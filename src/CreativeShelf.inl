    rpgRect(v,20,20,1632,880,navy);
    rpgText(v,"CREATIVO",60,50,5,aspect,gold);
    block(390,40,110,58,"<",7,-2);
    block(735,40,110,58,">",7,-3);
    block(1300,40,290,58,"VOLVER",7,-1);
    std::vector<int> ids{items::Bow,items::Arrow,items::Table,items::Table+1,items::Table+2};
    for(int id=adventure::Pick;id<=adventure::Campfire;++id)ids.push_back(id);
    for(int id=items::Base;id<items::Bow;++id)ids.push_back(id);
    for(int id=1;id<voxel::StockSize;++id)if(adventure::block(id))ids.push_back(id);
    if(identityCatalog)for(int slot=0;slot<int(identity::partSlots)&&slot<16;++slot)
        for(int j=1;j<=int(identityCatalog->parts[slot].size())&&j<=512;++j)ids.push_back(adventure::gearId(slot,j,0));
    int suits=int((lowpoly::femaleBody(look.body)?catalog.femaleClothes:catalog.maleClothes).size());
    for(int i=1;i<=suits;++i)ids.push_back(adventure::gearId(16,i,0));
    int pages=(int(ids.size())+23)/24;
    creativePage=std::clamp(creativePage,0,pages-1);
    rpgValue(v,513,40,211,58,std::to_string(creativePage+1)+" / "+std::to_string(pages),aspect);
    rpgText(v,"RANURA "+std::to_string(bag.selected+1),921,58,3.4f,aspect,light);
    for(int j=0;j<24&&creativePage*24+j<int(ids.size());++j){
        int id=ids[creativePage*24+j];float x=47+396*(j%4),y=125+103*(j/4);
        block(x,y,383,94,"",7,id);
        itemIcon(v,id,rpgX(x+12),rpgY(y+15),64/836.f,64/470.5f);
        std::string name=adventure::name(id);
        if(adventure::gear(id)){
            int slot=adventure::gearSlot(id),choice=adventure::gearVariant(id);
            name=slot==16?"CONJUNTO "+std::to_string(choice):identityCatalog->parts[slot][choice-1].name;
        }
        rpgValue(v,x+80,y+5,298,47,name,aspect);
        rpgValue(v,x+80,y+50,290,32,adventure::classify(id).label(),aspect);
    }
    for(int j=0;j<9;++j){
        float x=52+j*175.f;
        block(x,766,163,103,"",8,j,j==bag.selected);
        if(bag.hot[j])itemIcon(v,bag.hot[j],rpgX(x+48),rpgY(781),72/836.f,72/470.5f);
        rpgText(v,std::to_string(j+1),x+10,776,3,aspect,gold);
    }
