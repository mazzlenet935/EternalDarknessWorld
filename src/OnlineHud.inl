static void lifeBar(std::vector<Vertex>& v,float x,float y,float aspect,float ratio){
    float w=.25f/aspect;
    rect(v,x-w/2,y,w,.026f,{.015f,.02f,.04f});
    rect(v,x-w/2+.003f,y-.005f,(w-.006f)*std::clamp(ratio,0.f,1.f),.016f,{.94f,.24f,.31f});
}
static void onlineLabels(std::vector<Vertex>& v,float aspect,XMMATRIX vp,const World& world){
    auto label=[&](uint64_t id,Vec pos,bool local){
        auto p=XMVector4Transform(XMVectorSet(pos.x,pos.y+2.15f,pos.z,1),vp);
        float w=XMVectorGetW(p);if(w<.1f||w>55)return;
        float x=XMVectorGetX(p)/w,y=XMVectorGetY(p)/w;
        if(std::abs(x)>1||y<-.95f||y>.96f)return;
        auto card=[&](const std::string& text,float opacity,float rise,bool tag){
            auto first=v.size();
            auto str=local&&tag?titleScreen::tag:titleScreen::wide(text);
            float width=std::min(1.55f,std::max(.135f,(.076f+.033f*float(str.size()))/aspect));
            float cx=std::clamp(x,-.99f+width/2,.99f-width/2);
            rect(v,cx-width/2,y+.034f+rise,width,.068f,tag?Color{.02f,.14f,.16f}:Color{.031f,.045f,.09f});
            titleScreen::name(v,str,cx,y+rise,width-.024f,aspect);
            for(size_t j=first;j<v.size();++j){v[j].material=-15;v[j].fabricU=opacity;}
            y+=.076f;
        };
        if(!local){
            auto it=onlineGame.health.find(id);
            if(onlineGame.fighting.contains(id))lifeBar(v,x,y-.039f,aspect,it==onlineGame.health.end()?1.f:it->second);
        }
        card(onlineGame.name(id),1,0,true);
        if(!onlineGame.ready())return;
        int count=0;
        for(auto i=onlineGame.bubbles().rbegin();i!=onlineGame.bubbles().rend()&&count<6;++i){
            if(i->id!=id)continue;
            float fade=std::clamp(i->age-5.f,0.f,1.f);
            std::vector<std::string> lines;
            for(size_t at=0;at<i->text.size();){
                size_t end=std::min(i->text.size(),at+44);
                while(end<i->text.size()&&end>at&&(i->text[end]&192)==128)--end;
                if(end==at)break;
                lines.push_back(i->text.substr(at,end-at));at=end;
            }
            for(auto j=lines.rbegin();j!=lines.rend();++j)card(*j,1-fade,.075f*fade,false);
            y+=.01f;++count;
        }
    };
    for(auto& [id,a]:onlineGame.players())label(id,{a.pose.x,a.pose.y,a.pose.z},false);
    if(cameraMode!=fluid::CameraMode::First)label(onlineGame.localId(),world.player,true);
}
