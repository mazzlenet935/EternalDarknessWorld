// Included inside edw::identity after Part and Reader. All points are local to Head.
namespace ysm {
enum Shape { Loose, Bob, Pony, Twins, Braids, Swept };
struct Cut {const char* name; Shape shape; float length,side,flare,part,curl; int locks;};
inline constexpr Cut cuts[]={
    {"TAISHO MAID",Loose,.96f,.29f,.055f,-.02f,.045f,9},
    {"NEW YEAR",Loose,.91f,.34f,.080f,.04f,.020f,11},
    {"ASTRONAUT",Loose,.89f,.23f,.040f,0,.06f,8},
    {"KONGFU",Loose,.98f,.32f,.07f,-.04f,.10f,7},
    {"MAGICAL",Loose,.94f,.38f,.10f,.03f,.14f,10},
    {"HANFU",Loose,1.02f,.35f,.055f,0,.03f,12},
    {"JK",Swept,.90f,.28f,.09f,.055f,.15f,8},
    {"STA",Pony,.71f,.08f,.04f,-.035f,.08f,6},
    {"HAILUO",Braids,1.29f,.18f,.11f,.05f,.045f,6},
    {"ZHIBAN",Twins,1.43f,.26f,.32f,0,.20f,8},
    {"SALESPERSON",Swept,.87f,.26f,.08f,-.045f,.12f,10},
    {"LITTLE",Bob,.78f,.34f,.055f,0,-.045f,9},
    {"MATURED",Loose,1.36f,.26f,.20f,.075f,.10f,12},
    {"MOMO",Bob,.82f,.24f,.090f,-.05f,.08f,7},
    {"KLUONOA",Loose,1.07f,.15f,.16f,.09f,.17f,8},
    {"TACTICS",Pony,.45f,.12f,.07f,-.05f,.15f,8},
    {"MINI",Twins,.74f,.21f,.11f,0,.075f,8},
    {"WEDDING",Loose,.90f,.38f,.10f,.04f,.04f,12},
    {"NINE TAILED",Loose,.95f,.27f,.12f,0,.09f,9},
    {"SURVIVOR",Braids,.76f,.19f,.06f,-.06f,.09f,8},
    {"SAINT",Loose,1.04f,.32f,.055f,.065f,.05f,10},
    {"ELF",Loose,.93f,.34f,.11f,-.08f,.06f,9}
};
// Independently authored neutral meshes. Each lock follows a tapered
// quadratic arc with a closed, bevelled cross section.
inline Part sculpt(const Cut& cut){
    Part out{std::string("YSM ")+cut.name,{}};
    auto lock=[&](Vec a,Vec b,Vec c,float width,float depth,float shade){
        constexpr float ring[][2]={{-1,-.6f},{-.66f,-1},{.66f,-1},{1,-.6f},{1,.6f},{.66f,1},{-.66f,1},{-1,.6f}};
        std::array<Vec,8> prev{},next{};
        auto tri=[&](Vec x,Vec y,Vec z){out.triangles.push_back({10,{x,y,z},{shade,shade,shade}});};
        for(int j=0;j<=5;++j){
            float t=j*.2f,r=j==5?.18f:j==4?.86f:j==0?.75f:1.f;
            auto mid=blank::mix(blank::mix(a,b,t),blank::mix(b,c,t),t);
            for(int k=0;k<8;++k)next[k]=blank::add(mid,{width*ring[k][0]*r,0,depth*ring[k][1]*r});
            if(j)for(int k=0;k<8;++k){
                int n=(k+1)%8;tri(prev[k],prev[n],next[n]);tri(prev[k],next[n],next[k]);
            }
            if(!j||j==5)for(int k=1;k<7;++k)tri(next[0],next[j?k:k+1],next[j?k+1:k]);
            prev=next;
        }
    };
    // Crown, fringe and face framing locks.
    lock({0,.443f,-.036f},{0,.391f,-.04f},{0,.278f,-.04f},.195f,.201f,1);
    for(int k=-3;k<=3;++k){
        float x=k*.048f;
        lock({x*.58f,.424f,-.158f},{x,.362f,-.248f+.028f*std::abs(k)},
             {x+cut.part*.6f,.264f+.022f*(k&1)-.017f*std::abs(k),-.246f+.018f*std::abs(k)},.037f,.05f,.96f);
    }
    bool tied=cut.shape==Twins||cut.shape==Pony||cut.shape==Braids;
    for(float s:{-1.f,1.f}){
        lock({s*.125f,.379f,-.09f},{s*.217f,.26f,-.127f},{s*.194f,.18f-cut.side,-.156f},.045f,.091f,.93f);
        lock({s*.132f,.393f,.01f},{s*.202f,.227f,.044f},{s*.18f,.025f,.091f},.055f,.098f,.875f);
    }
    // Stagger overlapping inner panels under the locks to keep a solid silhouette.
    if(!tied)for(int j=-2;j<=2;++j){
        float u=j*.5f,sweep=cut.shape==Swept?.135f:0.f;
        lock({u*.105f,.384f,.09f},{u*.145f,.22f,.174f},
             {u*(.135f+cut.flare*.73f)+sweep,.47f-cut.length+std::abs(u)*.055f,.176f+cut.curl-.053f*std::abs(u)},
             .081f+.21f*cut.flare,.067f,.82f);
    }
    for(int j=0;j<cut.locks;++j){
        float u=2.f*j/(cut.locks-1)-1.f,edge=std::abs(u),strand=(j%3)*.023f;
        float end=.39f-(tied?.36f:cut.length)+strand+.05f*edge;
        float sweep=cut.shape==Swept?.135f:0.f;
        lock({u*.137f,.402f,.092f},{u*.21f,.28f,.202f-edge*.043f},
             {u*(.19f+cut.flare)+sweep,end,.178f+cut.curl-edge*.066f},(.31f+cut.flare)/cut.locks,.074f,.89f+strand*2);
    }
    if(tied)for(float s:{-1.f,1.f}){
        if(cut.shape==Pony&&s<0)continue;
        float x=cut.shape==Pony?0:s*.168f;
        for(int j=-2;j<=2;++j){
            float u=j*.024f;
            Vec tip{x+u+s*cut.flare,.34f-cut.length+.04f*std::abs(j),.19f+cut.curl};
            Vec root{x+u,.338f,.124f};
            if(cut.shape==Braids){
                for(int q=0;q<6;++q){
                    auto a=blank::mix(root,tip,q/6.f),b=blank::mix(root,tip,(q+1)/6.f);
                    b.y-=.058f;auto mid=blank::mix(a,b,.5f);mid.x+=(q%2?.028f:-.028f);
                    lock(a,mid,b,.033f,.053f,.95f-q*.015f);
                }
            }else lock(root,{x+u+s*cut.flare*.19f,.31f,.31f},tip,.038f,.063f,.95f);
        }
    }
    return out;
}
inline bool loadOriginals(const std::filesystem::path& file,std::vector<Part>& parts){
    if(!std::filesystem::exists(file))return false;
    try{
        Reader r(file,"YHW1");
        if(r.count(24)!=24)return false;
        std::vector<Part> fresh;
        for(int i=0;i<24;++i){
            Part part{r.name(),{}};
            auto n=r.count(16000);if(!n)return false;
            while(n--){
                Triangle t{};t.bone=10;
                for(auto& v:t.points){
                    v={r.get<float>(),r.get<float>(),r.get<float>()};
                    if(!std::isfinite(v.x+v.y+v.z)||lowpoly::dot(v,v)>16)return false;
                }
                float shade=r.get<unsigned char>()/255.f;t.color={shade,shade,shade};
                part.triangles.push_back(t);
            }
            fresh.push_back(std::move(part));
        }
        if(r.f.peek()!=std::char_traits<char>::eof())return false;
        parts=std::move(fresh);return true;
    }catch(const std::runtime_error&){return false;}
}
}
