static archery::Draw bowDraw;
static std::vector<archery::Flight> arrows;
static void shaft(std::vector<Vertex>& v,Vec a,Vec b,float r,Color color){
    Vec delta=blank::sub(b,a);
    if(lowpoly::dot(delta,delta)<1.e-10f)return;
    auto d=lowpoly::unit(delta);
    auto u=blank::mul(lowpoly::unit(lowpoly::cross(d,std::abs(d.y)<.9f?Vec{0,1,0}:Vec{1,0,0})),r);
    for(auto offset:{u,lowpoly::cross(d,u)}){
        auto p=blank::sub(a,offset),q=blank::add(a,offset),s=blank::add(b,offset),t=blank::sub(b,offset);
        quad(v,p,q,s,t,color);quad(v,t,s,q,p,color);
    }
}
static void drawArrow(std::vector<Vertex>& v,Vec tip,Vec d){
    auto at=[&](float t){return blank::sub(tip,blank::mul(d,t));};
    shaft(v,tip,at(.68f),.009f,{.92f,.56f,.19f});
    shaft(v,tip,at(.084f),.023f,{.8f,.94f,1});
    shaft(v,at(.54f),at(.67f),.031f,{1,.25f,.035f});
}
static void drawBow(std::vector<Vertex>& v,Vec grip,float yaw,float tension,bool aiming){
    Vec f{std::sin(yaw),0,std::cos(yaw)};
    auto at=[&](float y,float depth){auto p=blank::add(grip,blank::mul(f,depth));p.y+=y;return p;};
    auto nock=at(0,-.16f-.37f*tension);
    for(float side:{-1.f,1.f}){
        Vec p=grip;
        for(int i=1;i<=9;++i){
            float t=i/9.f;auto q=at(.58f*t*side,-.16f*t*t+.045f*sinf(3.14159f*t));
            shaft(v,p,q,.024f-.011f*t,i<3?Color{.45f,.21f,.07f}:Color{.94f,.61f,.23f});p=q;
        }
        shaft(v,p,nock,.004f,{1,.91f,.68f});
    }
    if(aiming)drawArrow(v,blank::add(nock,blank::mul(f,.68f)),f);
}
static void drawFlights(std::vector<Vertex>& v,const World& w,float yaw,float pitch,float height,bool firstPerson){
    if(bowDraw.hand){
        auto guide=archery::Flight::fire(w.player,yaw,pitch,bowDraw.tension(),height);
        Vec prev=guide.start;
        for(int i=1;i<=840&&guide.active;++i){
            guide.step(*w.terrain);
            if(i%4==0||!guide.active){
                float radius=firstPerson?std::min(.012f,.002f*guide.age*std::hypot(guide.velocity.x,guide.velocity.y,guide.velocity.z)):.012f;
                shaft(v,prev,guide.position,radius,{.69f,.26f,1.f});prev=guide.position;
            }
        }
    }
    for(auto& a:arrows){
        drawArrow(v,a.position,a.direction());
        float length=std::min(.46f,a.age);
        for(int i=0;i<24;++i){
            float t=i/24.f;
            shaft(v,a.point(a.age-t*length),a.point(a.age-(i+1)*length/24.f),.025f*(1-t),{1.f,.27f+.34f*(1-t),.035f});
        }
    }
}
