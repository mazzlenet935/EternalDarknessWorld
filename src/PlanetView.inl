// Split only near the camera. At a transition the coarser leaf inserts
// the same edge midpoint as its two smaller neighbours.
auto split=[&](int x,int z,int size){
    float span=size*S::tileSize;
    return size>1&&std::max(std::abs(camera.x-(x+.5f*size)*S::tileSize),
                            std::abs(camera.z-(z+.5f*size)*S::tileSize))<span*6;
};
auto patch=[&](auto&& self,int x,int z,int size)->void{
    float X=x*S::tileSize,Z=z*S::tileSize,s=size*S::tileSize;
    float cx=X+s*.5f,cz=Z+s*.5f;
    if(field.rules.planar()){
        if(std::max(std::abs(cx),std::abs(cz))>=S::radius+s*.5f)return;
    }else if(std::hypot(cx,cz)>S::radius+s*.71f)return;
    if(split(x,z,size)){
        int h=size/2;
        for(int i:{0,h})for(int j:{0,h})self(self,x+i,z+j,h);
        return;
    }
    if(size==1){
        auto it=field.changed.find({x,z});
        if(it!=field.changed.end()){drawTile(x,z,it->second);return;}
    }
    auto vertex=[&](float a,float b){
        if(field.rules.planar())return P{std::clamp(a,-S::radius,S::radius),S::level,std::clamp(b,-S::radius,S::radius)};
        float scale=S::radius/std::max(S::radius,std::hypot(a,b));
        return P{a*scale,field.elevation(a,b),b*scale};
    };
    P corners[]={vertex(X,Z),vertex(X,Z+s),vertex(X+s,Z+s),vertex(X+s,Z)};
    auto triangle=[&](P a,P b,P c){
        auto n=surfaceworld::unit(surfaceworld::cross(b-a,c-a));
        emit(surfaceworld::Triangle{{a,b,c},{n,n,n}});
    };
    bool finer[]={split(x-size,z,size),split(x,z+size,size),split(x+size,z,size),split(x,z-size,size)};
    if(!finer[0]&&!finer[1]&&!finer[2]&&!finer[3]){
        triangle(corners[0],corners[1],corners[2]);triangle(corners[0],corners[2],corners[3]);return;
    }
    P center=vertex(cx,cz);
    for(int i=0;i<4;++i){
        P a=corners[i],b=corners[(i+1)%4];
        if(finer[i]){
            P mid=vertex(i==0?X:i==2?X+s:cx,i==1?Z+s:i==3?Z:cz);
            triangle(a,mid,center);triangle(mid,b,center);
        }else triangle(a,b,center);
    }
};
patch(patch,-1024,-1024,2048);
