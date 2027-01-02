static float labDistance=1e9f;
static void easHoverSkin(std::vector<Vertex>& v){
    auto& e=eas::edit;
    e.hoverPart=e.hoverBone=-1;
    if(!eas::draft||easLooking)return;
    float x=(mouseX+1)*683,y=(1-mouseY)*372;
    if(dock::layout.at(x,y)==dock::Library){
        auto r=dock::layout.get(dock::Library);
        if(r.folded)return;
        float row=(y-r.y-26)*666/(r.h-26);
        if(e.left==1&&eal::active){int b=labBodyRow(x,y);if(b>=0)e.hoverPart=b;}
        else if(e.left==1&&row>=44&&row<44+29*studioZones::pageSize)e.hoverPart=studioZones::row(int((row-44)/29));
        if(e.left==0&&row>=40&&row<572){
            auto& a=eas::state;int index=int((row-40)/28)+a.scroll;
            if(index>=0&&index<a.count)e.hoverBone=a.order[index];
        }
    }else if(inECC(mouseX,mouseY)){
        auto r=dock::layout.get(dock::Viewport);
        if(y<=r.y+63||y>=r.y+r.h-39)return;
        auto inv=XMMatrixInverse(nullptr,XMLoadFloat4x4(&direct.vp));
        auto unproject=[&](float z){
            XMFLOAT3 p;XMStoreFloat3(&p,XMVector3TransformCoord(XMVectorSet(mouseX,mouseY,z,1),inv));
            return Vec{p.x,p.y,p.z};
        };
        auto origin=unproject(0),dir=lowpoly::unit(blank::sub(unproject(1),origin));
        float best=eal::active?labDistance:1e9f;
        auto point=[&](size_t i){return Vec{v[i].x,v[i].y,v[i].z};};
        for(auto [i,part]:easSkinFaces){
            if(i+2>=v.size())continue;
            float d=eas::rayFace(origin,dir,point(i),point(i+1),point(i+2));
            if(d>0&&d<best){best=d;e.hoverPart=part;if(eal::active)eal::hot=-1;}
        }
    }
    if(e.hoverPart<0&&e.hoverBone<0)return;
    int part=e.hoverPart>=0?e.hoverPart:eas::partOf(e.hoverBone);
    if(eas::camera.selected&&e.part==part)return;
    for(auto [i,b]:easSkinFaces)if((b==part||(e.hoverPart<0&&studioZones::driver(b)==part))&&i+2<v.size()){
        for(int k=0;k<3;++k){auto& p=v[i+k];p.r+=.06f;p.g+=.18f;p.b+=.19f;}
    }
}
static void drawEasBones(std::vector<Vertex>& v,dock::Box r){
    auto& edit=eas::edit;
    for(auto& h:edit.handles)h.z=-1;
    bool object=eal::active&&eal::selected>=0;
    if(!object&&(!eas::camera.bones||!eas::draft))return;
    auto& points=edit.screen;
    auto screen=[](float x,float y){return Vec{x/683-1,1-y/372,0};};
    auto inside=[&](Vec q){return q.z>=0&&q.z<=1&&q.x>r.x+6&&q.x<r.x+r.w-6&&q.y>r.y+63&&q.y<r.y+r.h-39;};
    auto segment=[&](Vec a,Vec b,Color color,float thickness){
        float dx=a.x-b.x,dy=a.y-b.y,k=thickness/std::max(.01f,std::hypot(dx,dy));
        quad(v,screen(b.x-dy*k,b.y+dx*k),screen(b.x+dy*k,b.y-dx*k),screen(a.x+dy*k,a.y-dx*k),screen(a.x-dy*k,a.y+dx*k),color,1);
    };
    auto project=[&](Vec p){
        XMFLOAT3 q;
        XMStoreFloat3(&q,XMVector3TransformCoord(XMVectorSet(p.x,p.y,p.z,1),XMLoadFloat4x4(&direct.vp)));
        return Vec{(q.x+1)*683,(1-q.y)*372,q.z};
    };
    auto depth=[](Vec p){return lowpoly::dot(blank::sub(p,eas::camera.eye),eas::camera.forward());};
    int count=eas::camera.bones&&eas::draft?eas::draft->rig.count:0;
    for(int b=0;b<count;++b){
        points[b]={0,0,-1};eal::visible[b]=false;
        if(eas::draft->rig.deleted[b])continue;
        Vec a=eas::camera.joints[b];float da=depth(a);
        if(da>=.013f)points[b]=project(a);
        int parent=eas::draft->rig.parent[b];
        if(parent<0||eas::draft->rig.deleted[parent])continue;
        Vec d=eas::camera.joints[parent];float dd=depth(d);
        if(da<.013f&&dd<.013f)continue;
        if(da<.013f)a=blank::mix(a,d,(.013f-da)/(dd-da));
        else if(dd<.013f)d=blank::mix(d,a,(.013f-dd)/(da-dd));
        auto& start=eal::lineA[b];auto& end=eal::lineB[b];
        start=project(a);end=project(d);
        eal::visible[b]=eal::clipLine(start,end,r.x+5,r.y+62,r.x+r.w-5,r.y+r.h-37);
    }
    float mx=(mouseX+1)*683,my=(1-mouseY)*372;
    bool onView=inECC(mouseX,mouseY)&&!easLooking;
    if(onView&&count)edit.hoverBone=easHitBone(mx,my);
    for(int b=0;b<count;++b){
        Vec a=points[b];
        bool selected=eas::camera.selected&&b==eas::state.bone;
        bool hot=b==edit.hoverBone;
        Color c=selected?shade({.36f,1,.96f},.65f+.55f*eas::pulse(identityClock)):hot?Color{.45f,1,1}:Color{1,.69f,.23f};
        if(eal::visible[b])segment(eal::lineA[b],eal::lineB[b],c,(selected||hot)?1.8f:.75f);
        if(!inside(a))continue;
        float size=(selected||hot)?5.f:2.f;
        quad(v,screen(a.x-size,a.y),screen(a.x,a.y-size),screen(a.x+size,a.y),screen(a.x,a.y+size),c,1);
    }
    auto origin=object?project(labObjects[eal::selected].world.t):points[eas::state.bone];
    if(!edit.tool||(!object&&!eas::camera.selected)||!inside(origin))return;
    int activeAxis=object?labAxis:edit.axis;
    constexpr Color axes[]={{1,.33f,.28f},{.42f,1,.42f},{.33f,.67f,1}};
    for(int k=0;k<3;++k){
        float dx=k==0?65.f:k==1?0.f:-47.f,dy=k==0?0.f:k==1?-65.f:47.f;
        auto x=std::clamp(origin.x+dx,r.x+14,r.x+r.w-14);
        auto y=std::clamp(origin.y+dy,r.y+75,r.y+r.h-48);
        Vec h=edit.handles[k]={x,y,1};
        bool hot=onView&&std::hypot(x-mx,y-my)<13;
        Color ink=activeAxis==k?shade({1,.93f,.57f},.7f+.55f*eas::pulse(identityClock)):hot?Color{1,1,.8f}:axes[k];
        segment(origin,h,ink,hot||activeAxis==k?2.2f:1.4f);
        rect(v,x/683-1-11.f/683,1-y/372+11.f/372,22.f/683,22.f/372,ink);
        text(v,k==0?"X":k==1?"Y":"Z",(x-5)/683-1,1-(y-6)/372,1.7f/372,float(width)/height,{.03f,.04f,.07f});
    }
}
