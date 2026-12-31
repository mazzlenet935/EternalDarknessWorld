static spatial::Frame wheelPlane;
static int radialCount(){return radialPage==1?6:building::Count;}
static void radialPosition(int i,int n,float& x,float& y){
    float a=6.2831853f*i/n;
    x=.69f*std::sin(a);y=.71f*std::cos(a);
}
static int wheelHit(float x,float y){
    auto [u,w]=wheelPlane.local(x,y);
    int n=radialCount();
    for(int j=0;j<n;++j){
        float a,b;radialPosition(j,n,a,b);
        if(std::abs(u-a)<.195f&&std::abs(w-b)<.127f)return j;
    }
    return -1;
}
static void toolWheel(std::vector<Vertex>& v,Vec eye,Vec target,float aspect,float tangent,float dt){
    static float tx=.21f,ty=0;
    float mix=1-std::exp(-10.f*dt);
    tx+=(mouseX-tx)*mix;ty+=(mouseY-ty)*mix;
    wheelPlane.setup(eye,target,aspect,tangent,cameraMode==fluid::CameraMode::First,tx,ty);
    size_t first=v.size();
    constexpr float ar=1672.f/941;
    Color ink{.024f,.043f,.075f},gold{1,.78f,.42f},mint{.43f,.91f,.81f},white{.9f,.94f,1};
    auto label=[&](std::string s,float x,float y,float scale,Color c){
        text(v,s.c_str(),x-s.size()*3.f*scale/ar,y+3.5f*scale,scale,ar,c);
    };
    rect(v,-.39f,.23f,.78f,.46f,ink);
    rect(v,-.39f,.23f,.78f,.009f,gold);
    label(radialPage==1?"HERRAMIENTAS":"ESTRUCTURAS",0,.065f,.015f,gold);
    label(gameControls::label('V')+" / ESC   CERRAR",0,-.083f,.008f,mint);
    const char* names[]={"ESTRUCTURAS","CREAR TERRENO","APLANAR TERRENO","EXCAVAR","CANCELAR","CERRAR"};
    const char* hints[]={"PLANOS","+ TERRENO","NIVELAR","- TERRENO","DEJAR HERRAMIENTA","VOLVER AL MUNDO"};
    int n=radialCount(),hover=wheelHit(mouseX,mouseY);
    for(int i=0;i<n;++i){
        float x,y;radialPosition(i,n,x,y);
        bool active=radialPage==1?((i==1&&soilMode<0)||(i==2&&soilMode==2)||(i==3&&soilMode==1)||(i==0&&selectedPlan>=0)):selectedPlan==i;
        Color accent=hover==i?gold:active?mint:Color{.22f,.36f,.41f};
        rect(v,x-.195f,y+.127f,.39f,.254f,accent);
        rect(v,x-.191f,y+.12f,.382f,.24f,hover==i?Color{.12f,.25f,.30f}:ink);
        label(radialPage==1?names[i]:building::recipes[i].name,x,y+.037f,.0074f,hover==i?gold:white);
        if(radialPage==1)label(hints[i],x,y-.055f,.0056f,mint);
        else{
            auto r=building::recipes[i];
            label(std::to_string(r.wood)+" T / "+std::to_string(r.stone)+" P / "+std::to_string(r.fiber)+" F",x,y-.055f,.0056f,mint);
        }
    }
    for(size_t i=first;i<v.size();++i){
        auto& q=v[i];auto p=wheelPlane.point(q.x,q.y);
        q.x=p.x;q.y=p.y;q.z=p.z;q.ui=2;
    }
}
