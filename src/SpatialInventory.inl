namespace edw::spatial {
static Frame frame;
static std::pair<float,float> local(float x,float y){
    auto [u,v]=frame.local(x,y);
    return {u*rpg::FloatingBag::Scale,v*rpg::FloatingBag::Scale};
}
static void cursor(int& x,int& y){
    auto [u,w]=local(2.f*x/std::max(1u,width)-1.f,1.f-2.f*y/std::max(1u,height));
    x=int(std::round((1+u)*width*.5f));y=int(std::round((1-w)*height*.5f));
}
}
