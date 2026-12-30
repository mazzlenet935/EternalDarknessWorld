#pragma once
#include "Appearance.h"
#include "RunningSlideData.h"
#include <functional>
#include <string_view>
namespace edw::identity {
inline constexpr size_t faceSlots=7,legacyPartSlots=11,partSlots=16;
inline constexpr const char* faceLabels[]={"OJOS","IRIS","CEJAS","BOCA","TATUAJE","MARCA","ADORNO"};
inline constexpr const char* partLabels[]={"SUPERIOR","PANTALON","CALZADO","FALDA","PELO","OREJAS","COLA","ALAS","SOMBRERO","ADORNO CABEZA","ADORNO CUERPO","MOCHILA","ESCOBA","CAPA","CINTURON","COLLAR"};
struct Reader {
    std::ifstream f;
    explicit Reader(const std::filesystem::path& p,const char* magic):f(p,std::ios::binary){
        char m[4];if(!f.read(m,4)||std::string(m,4)!=magic)throw std::runtime_error("Invalid identity bank: "+p.string());
    }
    template<class T>T get(){T x{};if(!f.read(reinterpret_cast<char*>(&x),sizeof x))throw std::runtime_error("Truncated identity bank");return x;}
    uint32_t count(uint32_t max){auto n=get<uint32_t>();if(n>max)throw std::runtime_error("Invalid bank count");return n;}
    std::string name(){std::string s(count(100),' ');if(!f.read(s.data(),s.size()))throw std::runtime_error("Invalid name");return s;}
    std::vector<unsigned char> bytes(size_t n){std::vector<unsigned char> b(n);if(!f.read(reinterpret_cast<char*>(b.data()),n))throw std::runtime_error("Invalid data");return b;}
};
struct Layer{float x,y,w,h;uint32_t cols,rows;std::vector<unsigned char> rgba;};
struct Face{std::string name;std::vector<Layer> layers;};
struct Triangle{int bone;std::array<Vec,3> points;Vec color;std::array<unsigned char,3> joints{};unsigned char channel=0;std::array<Vec,3> shellOffset{};bool rigidDetail=false;Vec detailAnchor{};size_t skinSource=size_t(-1);unsigned char materialPreset=0;};
struct Part{std::string name;std::vector<Triangle> triangles;int fittedSlot=-1,style=0;Vec garmentColor{};bool mpm=false,replacesLegs=false,useSkin=false;int ysmTail=0;bool alignedWing=false;int materialPrimary=0,materialSecondary=0;};
inline bool armor(const Part& p){return p.name.starts_with("SACRED FLOWERS - ")||p.name.starts_with("VESPERO - ")||p.name.starts_with("SOMBRA CARMESI - ")||p.name.starts_with("VIGILIA OBSIDIANA - ")||p.name.starts_with("CORAZON UMBRIO - ");}
// Logical armor sockets intentionally share the old physical banks. This
// preserves every saved catalog index while separating shoulder/wrist/hand.
enum ArmorSocket:size_t {Chest,LegArmor,FootArmor,SkirtArmor,Shoulders,Bracers,Gauntlets,BeltArmor,CapeArmor,CollarArmor,HoodArmor,MaskArmor,ThighArmor,ShieldArmor,MaceArmor,ArmorSocketCount};
inline constexpr size_t armorBanks[]={0,1,2,3,10,10,10,14,13,15,8,8,1,10,10};
inline constexpr const char* armorLabels[]={"PECHERA","GREBAS","BOTAS","FALDON","HOMBRERAS","BRAZALES","GUANTELETES","CINTURON","CAPA","GORJAL","CAPUCHA / TOCADO","MASCARA","MUSLERAS","ESCUDO","MAZA"};
inline size_t armorSocket(size_t bank,const Part& p){
    if(!armor(p))return ArmorSocketCount;
    if(bank==1&&p.name.ends_with("MUSLERAS"))return ThighArmor;
    if(bank==10&&p.name=="VESPERO - ESCUDO")return ShieldArmor;
    if(bank==10&&p.name=="VESPERO - MAZA")return MaceArmor;
    if(bank==10)return p.style==0?Shoulders:p.style==1?Bracers:Gauntlets;
    if(bank==8)return p.name.ends_with("MASCARA")?MaskArmor:HoodArmor;
    for(size_t i=0;i<ArmorSocketCount;++i)if(armorBanks[i]==bank)return i;
    return ArmorSocketCount;
}
inline bool dualColor(size_t slot,const Part& p){return slot<4||armor(p);}
#include "YsmHair.inl"
struct Track{uint32_t bone,channel;std::vector<blank::Key> keys;};
// Adapt the legacy block rig's contact poses before blending. Match only
// the bundled libraries, so a user clip with a similar name stays intact.
inline void retargetContacts(blank::Pose& p,std::string_view name,float phase,const std::vector<Track>& tracks){
    auto split=name.rfind(' ');
    if(split==name.npos)return;
    auto bank=name.substr(0,split),action=name.substr(split+1);
    if(bank!="Studio2"&&bank!="base_blank"&&bank!="Default Girl"&&bank!="Default Boy"&&
       bank!="default_girl"&&bank!="default_boy")return;
    bool boat=action=="boat",sit=action=="sit",ride=action=="ride"||action=="ride_pig";
    bool sneak=action=="sneak"||action=="sneaking";
    if(action=="run"||action=="walk"){
        // Avoid opposing lumbar and chest rotations folding the waist.
        float lean=std::clamp(p[3].rotation.x+p[4].rotation.x,-12.f,28.f);
        p[3].rotation.x=.62f*lean;
        p[4].rotation.x=.38f*lean;
        for(int b:{36,39}){
            float shin=p[b].rotation.x+p[b+1].rotation.x+p[33].rotation.x;
            p[b+2].rotation.x=std::min(p[b+2].rotation.x,std::max(-35.f,80.f-shin));
        }
        return;
    }
    if(action=="jump"||action=="fly"){
        for(int b:{36,39}){
            float excess=std::max(0.f,p[b+1].rotation.x-111.f);
            p[b+1].rotation.x-=excess*.48f;
            auto& ankle=p[b+2].rotation.x;
            ankle=std::clamp(ankle+excess*.18f,-42.f,49.f);
        }
        return;
    }
    if(!boat&&!sit&&!ride&&!sneak)return;
    // Boat originally places a horizontal root under an upright spine.
    // Work in upright space with independent sockets on either side.
    p[0]={};p[2]={};p[33]={};
    float cycle=6.2831853f*phase;
    // Some banks label the moving take "sneak" and the hold "sneaking".
    bool stepping=sneak&&std::any_of(tracks.begin(),tracks.end(),[](const Track& t){
        return (t.bone==36||t.bone==39)&&t.channel==0&&t.keys.size()>1;
    });
    float stride=stepping?std::cos(cycle):0.f;
    float pitch=sneak?25.f:boat?11.f:ride?15.f:7.f;
    p[3].rotation={pitch*.62f,4.f*stride,0};
    p[4].rotation={pitch*.38f,0,0};
    p[8].rotation={};
    p[10].rotation={-pitch*.84f,-4.f*stride,0};
    for(int side=0;side<2;++side){
        float sign=side?-1.f:1.f;
        int leg=side?39:36,arm=side?21:15;
        Vec thigh{},upper{};
        float knee=0,elbow=0;
        if(sneak){
            // Two-link sagittal solve. The stance foot travels backwards,
            // the returning foot lifts smoothly, and the sole stays level.
            float swing=stepping?std::max(0.f,-sign*std::sin(cycle)):0.f;
            float drop=12.8f-1.65f*swing*swing;
            float reach=1.35f+sign*(stepping?4.2f*stride:1.15f);
            constexpr float degrees=57.2957795f;
            knee=2*degrees*std::acos(std::clamp(std::hypot(drop,reach)/18.f,0.f,1.f));
            thigh={-.5f*knee-degrees*std::atan2(reach,drop),sign*3.f,0};
            upper={-16.f+sign*24.f*stride,sign*8.f,-sign*6.f};
            elbow=-64.f+sign*12.f*stride;
            p[2].position.y=-5.2f;
        }else if(ride){
            thigh={-68,sign*26.f,-sign*4.f};knee=76;
            upper={-59,sign*5.f,0};elbow=-38;
        }else if(sit){
            thigh={-128,sign*7.f,0};knee=72;
            upper={-52,sign*6.f,-sign*10.f};elbow=-34;
        }else{
            thigh={-88,sign*6.f,0};knee=59;
            upper={-68,sign*8.f,-sign*9.f};elbow=-28;
        }
        p[leg].rotation=thigh;
        p[leg+1].rotation={knee,0,0};
        p[leg+2].rotation={-thigh.x-knee,0,0};
        p[arm].rotation=upper;
        p[arm+1].rotation={elbow,0,0};
    }
}
enum class MotionKind {Movement,Combat,Interaction,Skill,Passive,Count};
inline constexpr const char* motionLabels[]={"MOVIMIENTO","COMBATE","INTERACCION","HABILIDAD","PASIVA"};
inline MotionKind inferKind(std::string name){
    for(char& c:name)if(c>='A'&&c<='Z')c+=32;
    auto has=[&](const char* word){return name.find(word)!=std::string::npos;};
    if(has("attack")||has("punch")||has("slash")||has("kick")||has("combat")||has("sword")||has("guard")||has("fight")||has("ataque"))return MotionKind::Combat;
    if(has("passive")||has("pasiva"))return MotionKind::Passive;
    if(has("cast")||has("magic")||has("skill")||has("spell"))return MotionKind::Skill;
    if(has("interact")||has("sit")||has("drink")||has("eat ")||has("wave")||has("dance")||has("emote")||has("sleep")||has("use item"))return MotionKind::Interaction;
    return MotionKind::Movement;
}
struct Motion{std::string name;float length;std::vector<Track> tracks;
    MotionKind kind=inferKind(name);
    bool allowed(bool combat)const{return combat||kind!=MotionKind::Combat;}
    const char* category()const{return motionLabels[int(kind)];}
    blank::Pose sample(float seconds)const{
        blank::Pose p{};float t=std::fmod(std::max(0.f,seconds),length);
        for(auto& tr:tracks){auto& k=tr.keys;Vec v=k.front().value;
            auto it=std::lower_bound(k.begin(),k.end(),t,[](const auto& key,float time){return key.time<time;});if(it==k.end())v=k.back().value;else if(it!=k.begin()){auto& a=*(it-1);float dt=it->time-a.time;v=blank::mix(a.value,it->value,dt>0?std::clamp((t-a.time)/dt,0.f,1.f):0.f);}
            auto& b=p[tr.bone];if(tr.channel==0)b.rotation=v;else if(tr.channel==1)b.position=v;else b.scale=v;
        }
        // Imported library clips use the same anatomical constraints as the
        // built-in locomotion clips, then adapt the bundled contact poses.
        blank::constrainHumanPose(p);
        retargetContacts(p,name,t/length,tracks);
        return p;
    }
};
inline Motion runningSlide(){
    Motion m{"Running Slide",slide::length+.0001f,{}};
    for(size_t i=0;i<std::size(slide::bones);++i){
        Track track{uint32_t(slide::bones[i]),0,{}};
        for(size_t f=0;f<std::size(slide::rotations);++f){auto& r=slide::rotations[f][i];track.keys.push_back({float(f)/30.f,{r[0],r[1],r[2]}});}
        m.tracks.push_back(std::move(track));
    }
    Track root{2,1,{}};
    for(size_t f=0;f<std::size(slide::rootHeight);++f)root.keys.push_back({float(f)/30.f,{0,slide::rootHeight[f],0}});
    m.tracks.push_back(std::move(root));return m;
}
struct Voice{std::string name;std::array<std::vector<unsigned char>,3> sounds;};
struct Catalog{
    std::array<std::vector<Face>,faceSlots> faces;
    std::array<std::vector<Part>,partSlots> parts;
    std::vector<Motion> motions;std::vector<Voice> voices;
    bool originalYsm=false;
    size_t extendedStart=0,localStart=0;
    void loadMotions(const std::filesystem::path& file){
        Reader r(file,"EDA1");
        auto count=r.count(2048);
        while(count--){
            Motion motion{r.name(),r.get<float>(),{}};
            if(!(motion.length>0)||!std::isfinite(motion.length))throw std::runtime_error("Invalid motion length");
            auto tracks=r.count(256);
            if(!tracks)throw std::runtime_error("Empty motion");
            while(tracks--){
                Track tr{r.count(blank::boneCount-1),r.count(2),{}};
                auto keys=r.count(10000);
                if(!keys)throw std::runtime_error("Empty track");
                tr.keys.reserve(keys);
                while(keys--){
                    float time=r.get<float>();
                    Vec v{r.get<float>(),r.get<float>(),r.get<float>()};
                    if(!std::isfinite(time)||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)
                       ||(!tr.keys.empty()&&tr.keys.back().time>time))
                        throw std::runtime_error("Invalid motion key");
                    tr.keys.push_back({time,v});
                }
                motion.tracks.push_back(std::move(tr));
            }
            motions.push_back(std::move(motion));
        }
        if(r.f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected motion data");
    }
    explicit Catalog(const std::filesystem::path& dir){
        {Reader r(dir/"faces.edb","EDF1");auto n=r.count(2000);while(n--){
            auto slot=r.count(faceSlots-1);Face f{r.name(),{}};auto count=r.count(32);while(count--){
                Layer l{};l.x=r.get<float>();l.y=r.get<float>();l.w=r.get<float>();l.h=r.get<float>();l.cols=r.count(64);l.rows=r.count(64);l.rgba=r.bytes(size_t(l.cols)*l.rows*4);f.layers.push_back(std::move(l));}
            faces[slot].push_back(std::move(f));}}
        {Reader r(dir/"parts.edb","EDP1");auto n=r.count(512);while(n--){
            auto slot=r.count(partSlots-1);Part p{r.name(),{}};auto count=r.count(100000);p.triangles.reserve(count);while(count--){
                Triangle t{};t.bone=int(r.count(blank::boneCount-1));for(auto& v:t.points)v={r.get<float>(),r.get<float>(),r.get<float>()};
                auto c=r.bytes(4);t.color={c[0]/255.f,c[1]/255.f,c[2]/255.f};p.triangles.push_back(t);}
            parts[slot].push_back(std::move(p));}}
        auto& hair=parts[4];
        originalYsm=ysm::loadOriginals(dir/"ysm-hair.edb",hair);
        if(!originalYsm){
            if(hair.size()!=2)throw std::runtime_error("Unexpected V68 hair slots");
            for(auto& part:hair){
                part.name="YSM "+part.name;
                for(auto& tri:part.triangles){
                    float v=.68f+.32f*std::max({tri.color.x,tri.color.y,tri.color.z});
                    tri.color={v,v,v};
                }
            }
            for(auto& cut:ysm::cuts)hair.push_back(ysm::sculpt(cut));
        }
        loadMotions(dir/"motions.edb");
        motions.push_back(runningSlide());
        // Existing EDW_IDENTITY saves store one-based motion indices.
        extendedStart=motions.size();
        loadMotions(dir/"extended.edb");
        localStart=motions.size();
        if(std::filesystem::exists(dir/"ysm-local.edb")){
            try{loadMotions(dir/"ysm-local.edb");}
            catch(const std::runtime_error&){motions.resize(localStart);}
        }
        {Reader r(dir/"voices.edb","EDV1");auto n=r.count(64);while(n--){
            Voice v{r.name(),{}};for(auto& s:v.sounds)s=r.bytes(r.count(4000000));voices.push_back(std::move(v));}}
    }
};
struct Selection{
    std::array<size_t,faceSlots> face{};std::array<size_t,partSlots> part{},partColor{};size_t motion{},voice{};
    float nose=1;
    bool operator==(const Selection&)const=default;
};
inline void validate(Selection& x,const Catalog& c){
    for(size_t i=0;i<faceSlots;++i)if(x.face[i]>c.faces[i].size())x.face[i]=0;
    for(size_t i=0;i<partSlots;++i){if(x.part[i]>c.parts[i].size())x.part[i]=0;if(x.partColor[i]>8)x.partColor[i]=0;}
    if(x.motion>c.motions.size())x.motion=0;if(x.voice>c.voices.size())x.voice=0;
    if(!std::isfinite(x.nose)||x.nose<.7f||x.nose>1.3f)x.nose=1;
}
inline void write(std::ostream& f,const Selection& x){
    f<<"EDW_IDENTITY_2 "<<x.motion<<' '<<x.voice<<' '<<x.nose<<' ';
    for(auto n:x.face)f<<n<<' ';for(auto n:x.part)f<<n<<' ';for(auto n:x.partColor)f<<n<<' ';f<<'\n';
}
inline bool read(std::istream& f,Selection& x,const Catalog& c){
    Selection s;std::string tag;if(!(f>>tag>>s.motion>>s.voice>>s.nose)||(tag!="EDW_IDENTITY_1"&&tag!="EDW_IDENTITY_2"))return false;
    for(auto& n:s.face)if(!(f>>n))return false;for(size_t i=0,n=tag=="EDW_IDENTITY_1"?legacyPartSlots:partSlots;i<n;++i)if(!(f>>s.part[i]))return false;
    if(tag=="EDW_IDENTITY_2")for(auto& n:s.partColor)if(!(f>>n))return false;
    validate(s,c);x=s;return true;
}
inline bool depth(const lowpoly::Mesh& mesh,int bone,float x,float y,float& z){
    bool hit=false;z=100.f;
    for(auto& t:mesh)if(t.bone==bone){
        auto a=t.points[0],b=t.points[1],c=t.points[2];
        float d=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);if(std::abs(d)<1e-9f)continue;
        float u=((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/d,v=((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/d;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f){z=std::min(z,u*a.z+v*b.z+(1-u-v)*c.z);hit=true;}
    }return hit;
}
inline Vec nose(Vec p,float scale){
    if(p.z>=0)return p;
    const float weight=appearance::region(p.x,0,.052f)*appearance::region(p.y,.16f,.065f);
    p.z-=weight*(scale-1.f)*.07f;return p;
}
inline std::vector<Triangle> project(const lowpoly::Mesh& mesh,const Face& face,size_t slot,float dx=0,float dy=0,float dz=0,float size=1,float degrees=0,
    int side=0,float gap=0,const Face* mask=nullptr){
    // Clip the pupil in source space, before projecting both layers onto the face.
    auto inside=[&](float x,float y){
        if(!mask)return true;
        for(auto& m:mask->layers){
            if(m.w<=0||m.h<=0)continue;
            float u=(x-m.x)/m.w,v=(y-m.y)/m.h;
            if(u<0||u>=1||v<0||v>=1)continue;
            size_t i=(size_t(v*m.rows)*m.cols+size_t(u*m.cols))*4;
            if(i+3<m.rgba.size()&&m.rgba[i+3]>=110&&m.rgba[i]>135)return true;
        }
        return false;
    };
    std::vector<Triangle> result;int bone=slot<4?10:4;float centerY=slot==0||slot==1?.225f:slot==2?.30f:slot==3?.115f:.0f;
    for(auto& l:face.layers){
        for(uint32_t y=0;y<l.rows;++y)for(uint32_t x=0;x<l.cols;++x){
            auto i=(size_t(y)*l.cols+x)*4;auto a=l.rgba[i+3];if(a<110)continue;
            float factor=slot<4?.036f:.055f;
            float xx=l.x*factor, yy=centerY-l.y*factor;
            // Source plane coordinates are centered per layer; vertical plane top is negative.
            float w=l.w*factor,h=l.h*factor;
            float sx=l.x+(x+.5f)*l.w/l.cols,sy=l.y+(y+.5f)*l.h/l.rows;
            int sign=sx<0?-1:1;
            if((side&&side!=sign)||!inside(sx,sy))continue;
            float pivot=side*.0558f;
            auto at=[&](float u,float v,Vec& p){float a=degrees*.01745329252f,ox=(xx+u*w-pivot)*size,oy=(yy-v*h-centerY)*size;
                float px=dx+pivot+sign*gap+ox*std::cos(a)-oy*std::sin(a),py=centerY+dy+ox*std::sin(a)+oy*std::cos(a),z;if(!depth(mesh,bone,px,py,z))return false;p={px,py,z-.003f-float(slot)*.001f-dz};return true;};
            float u=float(x)/l.cols,v=float(y)/l.rows,u1=float(x+1)/l.cols,v1=float(y+1)/l.rows;
            Vec q,r,s,t;if(at(u,v,q)&&at(u1,v,r)&&at(u1,v1,s)&&at(u,v1,t)){
                Vec c{l.rgba[i]/255.f,l.rgba[i+1]/255.f,l.rgba[i+2]/255.f};
                result.push_back({bone,{q,r,s},c});result.push_back({bone,{q,s,t},c});
            }
        }
    }return result;
}

// One-based IDs in the original face bank. The side is the source half, before reflection.
inline bool closedLid(size_t design,int side){
    return design==7||(design==8&&side<0)||((design==9||design==11)&&side>0);
}
inline int oppositeBone(int b){
    if(b>=15&&b<=18)return b+6;
    if(b>=21&&b<=24)return b-6;
    if(b>=36&&b<=38)return b+3;
    if(b>=39&&b<=41)return b-3;
    return b==26?27:b==27?26:b==20?32:b==32?20:b;
}
inline void reflect(Triangle& t){
    t.bone=oppositeBone(t.bone);
    for(auto& j:t.joints)if(j)j=static_cast<unsigned char>(oppositeBone(j));
    std::swap(t.joints[1],t.joints[2]);
    for(auto& p:t.points)p.x=-p.x;
    for(auto& p:t.shellOffset)p.x=-p.x;
    t.detailAnchor.x=-t.detailAnchor.x;
    std::swap(t.shellOffset[1],t.shellOffset[2]);
    std::swap(t.points[1],t.points[2]);
}
}


