// Fixed to the player's horizontal frame. Only the observer moves with the cursor.
namespace spatial {
struct Frame {
    Vec center,right,normal;
    float half=1.66f;
    Vec point(float x,float y)const{
        return {center.x+right.x*x*half,center.y+y*half*941/1672,center.z+right.z*x*half};
    }
    GameCamera setup(const World& w,float aspect,float offset){
        float a=w.facing,s=std::sin(a),c=std::cos(a);
        auto at=[&](float x,float y,float z){return Vec{w.player.x+c*x+s*z,w.player.y+y,w.player.z-s*x+c*z};};
        center=at(1.12f,1.23f,.92f);
        right={std::cos(a-.18f),0,-std::sin(a-.18f)};
        normal={-right.z,0,right.x};
        float distance=std::max(2.28f,3.96f/std::max(.3f,aspect));
        return {at(1.12f+offset,1.46f,.92f-distance),at(.61f,1.20f,.92f)};
    }
};
static Frame frame;
static XMFLOAT4X4 inverse;
static float drift=0;
static std::pair<float,float> local(float x,float y){
    auto inv=XMLoadFloat4x4(&inverse);
    auto unproject=[&](float z){
        XMFLOAT3 p;XMStoreFloat3(&p,XMVector3TransformCoord(XMVectorSet(x,y,z,1),inv));
        return Vec{p.x,p.y,p.z};
    };
    auto a=unproject(0),dir=blank::sub(unproject(.95f),a);
    float den=procedural::dot(dir,frame.normal);
    if(std::abs(den)<.00001f)return {-3,-3};
    float t=procedural::dot(blank::sub(frame.center,a),frame.normal)/den;
    auto p=blank::sub(blank::add(a,blank::mul(dir,t)),frame.center);
    return {procedural::dot(p,frame.right)/frame.half,p.y/frame.half*1672/941};
}
static void cursor(int& x,int& y){
    auto [u,w]=local(2.f*x/std::max(1u,width)-1.f,1.f-2.f*y/std::max(1u,height));
    x=int(std::round((1+u)*width*.5f));y=int(std::round((1-w)*height*.5f));
}
}
