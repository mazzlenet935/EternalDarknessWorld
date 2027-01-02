#pragma once
#include "Identity.h"
#include "Portrait.h"
#include "GarmentMaterials.h"
#include "Morphology.h"
#include <map>
#include <iomanip>
#include <sstream>
#include <string_view>
namespace edw::creator {
inline constexpr float railRight=-.70f, panelLeft=.45f, headerBottom=.84f, footerTop=-.57f;
inline constexpr float sliderX=.30f, sliderW=.61f;
inline constexpr size_t pageSize=12;
enum Category : size_t {Body,Shape,Face,Marks,Hair,Clothes,Accessories,Equipment,Voice,CategoryCount};
inline constexpr const char* labels[]={"CUERPO","PROPORCIONES","ROSTRO","MARCAS","CABELLO","VESTIMENTA","ACCESORIOS","EQUIPO","VOZ Y ANIM."};
struct Browser {
    size_t category=Body, sub=0,page=0;
    void open(size_t c){category=std::min(c,size_t(CategoryCount-1));sub=0;page=0;}
    void choose(size_t s,size_t selected=0){sub=s;page=selected/pageSize;}
    static size_t pages(size_t count){return count?(count-1)/pageSize+1:1;}
    void clamp(size_t count){page=std::min(page,pages(count)-1);}
    void move(int direction,size_t count){clamp(count);if(direction<0&&page>0)--page;else if(direction>0&&page+1<pages(count))++page;}
};
inline bool pairedSlot(bool face,size_t slot){
    return face?slot<=2:slot==2||slot==5||slot==7||slot==9||slot==10;
}
struct Layer {
    bool face=false;
    size_t slot=0,choice=0,tint=0;
    float x=0,y=0,z=0,scale=1,angle=0;
    float rx=0,ry=0;
    int anchor=0;
    bool skin=false;
    int customRGB=-1;
    int side=0; // zero retains the entire legacy sheet
    size_t iris=0;
    int irisRGB=-1;
    bool mirror=false,blink=true,glint=true;
    int eyeDistance=0;
    int secondaryRGB=-1;
    int primaryMaterial=0,secondaryMaterial=0;
    int eyePart=0; // 0 complete/legacy, 1 sclera, 2 lashes, 3 mask only
    std::array<float,7> irisPose{0,0,0,0,0,0,1};
    void reset(){irisPose={0,0,0,0,0,0,1};eyeDistance=0;x=y=z=angle=rx=ry=0;scale=1;}
    bool operator==(const Layer&)const=default;
};
// Expand the old combined sheet only once, when entering the editor.
// Keep the original design numbers so existing library references stay stable.
inline void separateEyes(std::vector<Layer>& layers){
    const size_t count=layers.size();
    for(size_t i=0;i<count;++i){
        auto base=layers[i];
        if(!base.face||base.slot||base.eyePart||layers.size()>=256)continue;
        layers[i].eyePart=1;
        base.eyePart=2;base.iris=0;base.irisPose=Layer{}.irisPose;
        base.customRGB=-1;base.tint=0;base.skin=false;
        layers.push_back(base);
    }
}
inline Layer poseOf(Layer p,bool iris){
    if(iris){
        auto& t=p.irisPose;
        p.x=t[0];p.y=t[1];p.z=t[2];p.rx=t[3];p.ry=t[4];p.angle=t[5];p.scale=t[6];
    }
    return p;
}
inline void applyPose(Layer& dst,const Layer& p,bool iris,bool reflect=false){
    float d=reflect?-1.f:1.f;
    if(iris)dst.irisPose={d*p.x,p.y,d*p.z,p.rx,d*p.ry,d*p.angle,p.scale};
    else{
        dst.x=d*p.x;dst.y=p.y;dst.z=d*p.z;dst.rx=p.rx;dst.ry=d*p.ry;dst.angle=d*p.angle;dst.scale=p.scale;
        dst.eyeDistance=p.eyeDistance;
    }
}
struct Transform {
    std::array<float,9> values{0,0,0,0,0,0,1,1,1};
    bool operator==(const Transform&) const=default;
};
inline constexpr int anchors[]={0,10,4,21,15,39,36};
inline constexpr const char* anatomy[]={"ROOT / TODO","CABEZA","CUERPO","BRAZO DERECHO","BRAZO IZQUIERDO","PIERNA DERECHA","PIERNA IZQUIERDA"};
inline constexpr size_t actionCount=14;
inline constexpr int naturalSkin=[]{
    for(int i=1;i<materials::count;++i)if(std::string_view(materials::profiles[i].name)=="PIEL")return i;
    return 0;
}();
static_assert(naturalSkin>0 && materials::surfaceCount<256);
inline float lipCoordinate(uint16_t atlas,float lip){
    // Two independent coordinates in the exact 24 integer bits of a float.
    int tile=int(std::lround(atlas*(8191.f/65535.f)));
    int mask=std::clamp(int(std::lround(lip*128.f))+1024,0,2047);
    return float(tile*2048+mask);
}
// One exact float attribute carries the surface layer and portrait ink
// opacity. Slot 15 identifies ordinary skin without a portrait atlas.
inline float skinCode(int material,int ink=15){
    if(material<=0||material>=materials::count)return ink==15?0.f:1510.f+ink;
    return float(4096+16*materials::surfaceIndex[material]+ink);
}
struct Extras {
    std::array<size_t,actionCount> actions{};
    int glutes=0,muscle=0,fat=0,chestType=0,chestGap=0;
    std::string race;
    int skin=-1,skinMaterial=0;
    std::vector<Layer> layers;
    int rgb=-1,chest=0,eyeY=0,eyeGap=0,eyeSize=0;
    std::array<Transform,7> body{};
    bool blink=true,glint=true;
    int hairTone=-1,legs=0;
    bool eyeTint=false;
    bool eyesConfigured=false;
    bool chibi=false;
    portrait::Style facial{};
    std::map<size_t,Transform> zones;
    uint64_t hiddenZones=0,hiddenDigits=0;
    int portraitMode=0; // 0 original + layers, 1 original alone, 2 layers alone
    int hairRGB=-1,eyeRGB=-1,clothRGB=-1,clothSecondaryRGB=-1;
    bool operator==(const Extras&)const=default;
};
inline constexpr Vec fantasy[]={{.77f,.08f,.09f},{.24f,.51f,.17f},{.43f,.47f,.5f},{.17f,.39f,.74f},{.48f,.19f,.63f},{.1f,.11f,.16f},{.12f,.72f,.65f},{.8f,.48f,.12f}};
inline constexpr int hairColors[]={0x171311,0x3a2418,0x6a4328,0xa56a38,0xd6b56d,0xe5d7b4,0x8c2f24,0xd75b3d,0xefefef,0x9b9b9b,0x56307c,0x314c9e};
inline constexpr int eyeColors[]={0x3c9dff,0x44cc66,0xa442ff,0xff4545,0xe8c547,0x6be8e8,0xf0f0f0,0x262626};
// A blank preset needs visible eyes. An edited character may deliberately have none.
inline bool needsEyes(const Extras& e){
    return !e.chibi&&!e.eyesConfigured&&std::none_of(e.layers.begin(),e.layers.end(),[](const Layer& p){return p.face&&p.slot<2;});
}
inline Layer defaultEye(const appearance::Appearance& look,const Extras& e){
    Layer eye{true,0,1};eye.iris=1;
    eye.blink=e.blink;eye.glint=e.glint;
    eye.irisRGB=e.eyeRGB>=0?e.eyeRGB:eyeColors[look.eyeColor];
    // Fit the narrower male head without pulling the outer edge around the temple.
    float width=look.body==0?.72f:look.body==lowpoly::age16?1.f:.92f;
    float center=look.body==0?.043f:look.body==lowpoly::age16?.063f:.056f;
    eye.scale=width*look.morph[appearance::EyeSize];
    eye.eyeDistance=std::clamp(int(std::round((center*look.morph[appearance::EyeSpacing]-.0558f*eye.scale)/.004f)),-10,10);
    eye.irisPose[6]=.78f;
    return eye;
}
inline void initializeEyes(Extras& e,const appearance::Appearance& look){
    if(needsEyes(e)&&e.layers.size()<=252)e.layers.push_back(defaultEye(look,e));
    e.eyesConfigured=true;
    separateEyes(e.layers);
}
inline Vec rgb(int c){return {float((c>>16)&255)/255,float((c>>8)&255)/255,float(c&255)/255};}
inline Vec skinColor(const Extras& e,const appearance::Appearance& a){
    if(e.rgb>=0)return {float((e.rgb>>16)&255)/255,float((e.rgb>>8)&255)/255,float(e.rgb&255)/255};
    return e.skin>=0?fantasy[e.skin]:appearance::skinPalette[a.skin];
}
inline void applyRig(lowpoly::Matrices& m,const Extras& e,const appearance::Appearance& a){
    for(size_t i=0;i<e.body.size();++i){
        if(e.body[i]==Transform{})continue;
        auto& v=e.body[i].values;Vec angles{v[3],v[4],v[5]};
        int bone=anchors[i];
        Vec pivot=appearance::jointCenter(bone,a);
        blank::Affine local{blank::rotate({v[6],0,0},angles),blank::rotate({0,v[7],0},angles),blank::rotate({0,0,v[8]},angles),{}};
        local.t=blank::sub(blank::add(pivot,{v[0]*16,v[1]*16,v[2]*16}),blank::vector(local,pivot));
        for(int j=0;j<int(blank::boneCount);++j){
            int parent=j;while(parent>=0&&parent!=bone)parent=blank::bones[parent].parent;
            if(parent==bone)m[j]=blank::compose(m[j],local);
        }
    }
}
inline void replacePiece(Layer& l,size_t choice){
    if(!l.face&&l.slot==6&&l.choice!=choice){
        l.customRGB=-1;l.tint=0;l.skin=false;
    }
    l.choice=choice;
}
// Select one model per logical armor socket. Existing unrelated layers,
 // including clothes sharing the same physical resource bank, are untouched.
inline void exclusiveArmor(Extras& e,const identity::Catalog& bank,size_t keep){
    if(keep>=e.layers.size())return;
    auto& target=e.layers[keep];
    if(target.face||target.slot>=identity::partSlots||!target.choice||target.choice>bank.parts[target.slot].size())return;
    size_t slot=target.slot,socket=identity::armorSocket(slot,bank.parts[slot][target.choice-1]);
    if(socket==identity::ArmorSocketCount)return;
    target.side=0;target.mirror=false;
    for(size_t k=e.layers.size();k-->0;)if(k!=keep){
        const auto& old=e.layers[k];
        if(!old.face&&old.slot==slot&&old.choice&&old.choice<=bank.parts[slot].size()&&
           identity::armorSocket(slot,bank.parts[slot][old.choice-1])==socket)e.layers.erase(e.layers.begin()+k);
    }
}
inline std::vector<size_t> instances(const Extras& e,bool face,size_t slot){
    std::vector<size_t> ids;
    for(size_t i=0;i<e.layers.size();++i)if(e.layers[i].face==face&&e.layers[i].slot==slot)ids.push_back(i);
    return ids;
}
struct Snapshot {
    appearance::Appearance look;
    identity::Selection identity;
    Extras extra;
    std::vector<int> wornHistory; // Session only, never export inventory indices.
};
inline bool same(const Snapshot& a,const Snapshot& b){
    auto& x=a.look;auto& y=b.look;
    return x.body==y.body&&x.hair==y.hair&&x.cloth==y.cloth&&x.skin==y.skin&&x.hairColor==y.hairColor&&x.clothColor==y.clothColor&&x.eyeColor==y.eyeColor&&x.eyes==y.eyes&&x.morph==y.morph&&a.identity==b.identity&&a.extra==b.extra&&a.wornHistory==b.wornHistory;
}
inline bool writeModel(std::ostream& out,const Snapshot& m){
    auto& e=m.extra;
    if(e.race.size()>256||e.layers.size()>256)return false;
    bool parts=std::any_of(e.layers.begin(),e.layers.end(),[](const auto& l){return l.eyePart!=0;});
    bool hasPose=parts||std::any_of(e.layers.begin(),e.layers.end(),[](const auto& l){return l.irisPose!=Layer{}.irisPose;});
    out<<(parts?"EDW_MODEL_10 ":hasPose?"EDW_MODEL_9 ":"EDW_MODEL_8 ")<<std::quoted(e.race)<<' '<<e.skin<<' '<<e.layers.size()<<'\n';
    if(!appearance::write(out,m.look))return false;
    identity::write(out,m.identity);
    out<<std::setprecision(9)<<e.rgb<<' '<<e.chest<<' '<<e.eyeY<<' '<<e.eyeGap<<' '<<e.eyeSize<<' '<<e.blink<<' '<<e.glint<<' '<<e.hairTone<<' '<<e.legs<<' '<<e.eyeTint<<' '<<e.hairRGB<<' '<<e.eyeRGB<<' '<<e.clothRGB<<' '<<e.glutes;
    for(auto id:e.actions)out<<' '<<id;
    out<<' '<<e.muscle<<' '<<e.fat<<' '<<e.chestType<<' '<<e.chestGap<<' '<<e.clothSecondaryRGB;
    bool styled=e.skinMaterial||e.facial!=portrait::Style{}||e.hiddenZones||e.hiddenDigits||!e.zones.empty();
    if(e.eyesConfigured||e.chibi||e.portraitMode||styled)out<<' '<<e.eyesConfigured<<' '<<e.chibi;
    if(e.portraitMode||styled)out<<' '<<e.portraitMode;
    if(styled){
        bool extended=e.hiddenDigits||(!e.zones.empty()&&e.zones.rbegin()->first>=20064);
        out<<(extended?" F5 ":" F4 ")<<e.facial.texture;
        for(int x:e.facial.shape)out<<' '<<x;
        out<<' '<<e.facial.earLines;
        for(int x:e.facial.type)out<<' '<<x;
        for(int x:e.facial.color)out<<' '<<x;
        out<<' '<<e.facial.liner<<' '<<e.facial.linerStrength;
        for(int x:e.facial.tint)out<<' '<<x;
        for(int x:e.facial.opacity)out<<' '<<x;
        out<<' '<<e.hiddenZones;
        if(extended)out<<' '<<e.hiddenDigits;
        out<<' '<<e.zones.size();
        for(auto& [index,zone]:e.zones){
            out<<' '<<index;
            for(float x:zone.values)out<<' '<<x;
        }
        if(e.skinMaterial)out<<" SM "<<e.skinMaterial;
    }
    out<<'\n';
    for(auto& b:e.body){for(auto v:b.values)out<<v<<' ';out<<'\n';}
    for(auto& l:e.layers){out<<l.face<<' '<<l.slot<<' '<<l.choice<<' '<<l.tint<<' '<<l.x<<' '<<l.y<<' '<<l.z<<' '<<l.scale<<' '<<l.angle<<' '<<l.rx<<' '<<l.ry<<' '<<l.anchor<<' '<<l.skin<<' '<<l.customRGB<<' '<<l.side<<' '<<l.iris<<' '<<l.irisRGB<<' '<<l.mirror<<' '<<l.blink<<' '<<l.glint<<' '<<l.eyeDistance<<' '<<l.secondaryRGB<<' '<<l.primaryMaterial<<' '<<l.secondaryMaterial;
        if(parts)out<<' '<<l.eyePart;
        if(hasPose)for(float f:l.irisPose)out<<' '<<f;
        out<<'\n';
    }
    return bool(out);
}
inline bool readModel(std::istream& in,Snapshot& model,const identity::Catalog& bank){
    Snapshot m;std::string tag;size_t n;auto& e=m.extra;
    if(!(in>>tag>>std::quoted(e.race)>>e.skin>>n)||(tag!="EDW_MODEL_1"&&tag!="EDW_MODEL_2"&&tag!="EDW_MODEL_3"&&tag!="EDW_MODEL_4"&&tag!="EDW_MODEL_5"&&tag!="EDW_MODEL_6"&&(tag!="EDW_MODEL_7"&&tag!="EDW_MODEL_8"&&tag!="EDW_MODEL_9"&&tag!="EDW_MODEL_10"))||n>256||e.race.size()>256||e.skin< -1||e.skin>=8)return false;
    const bool parts=tag=="EDW_MODEL_10";
    const bool hasPose=parts||tag=="EDW_MODEL_9";
    if(hasPose)tag="EDW_MODEL_8";
    if(!appearance::read(in,m.look)||!identity::read(in,m.identity,bank))return false;
    if(tag!="EDW_MODEL_1"){
        if(!(in>>e.rgb>>e.chest>>e.eyeY>>e.eyeGap>>e.eyeSize>>e.blink>>e.glint)||e.rgb< -1||e.rgb>0xffffff||e.chest<0||e.chest>6)return false;
        std::string options;std::getline(in,options);std::istringstream more(options);
        if(more>>std::ws&&!more.eof()){
            if(!(more>>e.hairTone>>e.legs>>e.eyeTint)||e.hairTone< -1||e.hairTone>11||e.legs<0||e.legs>3)return false;
        }
        if((tag=="EDW_MODEL_3"||tag=="EDW_MODEL_4"||(tag=="EDW_MODEL_5"||(tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8"))))&&(!(more>>e.hairRGB>>e.eyeRGB>>e.clothRGB)||e.hairRGB< -1||e.hairRGB>0xffffff||e.eyeRGB< -1||e.eyeRGB>0xffffff||e.clothRGB< -1||e.clothRGB>0xffffff))return false;
        if(tag=="EDW_MODEL_4"||(tag=="EDW_MODEL_5"||(tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8")))){
            if(!(more>>e.glutes)||e.glutes<0||e.glutes>6)return false;
            for(auto& id:e.actions){
                if(!(more>>id))return false;
                if(id>bank.motions.size())id=0;
            }
        }
        if((tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8"))&&(!(more>>e.muscle>>e.fat>>e.chestType>>e.chestGap)||
            e.muscle< -10||e.muscle>10||e.fat< -10||e.fat>10||e.chestType<0||
            e.chestType>=morphology::count||e.chestGap< -8||e.chestGap>8))return false;
        if((tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8")&&(!(more>>e.clothSecondaryRGB)||e.clothSecondaryRGB< -1||e.clothSecondaryRGB>0xffffff))return false;
        if(tag=="EDW_MODEL_8"&&(more>>std::ws)&&!more.eof()&&!(more>>e.eyesConfigured))return false;
        if(tag=="EDW_MODEL_8"&&(more>>std::ws)&&!more.eof()&&(!(more>>e.chibi)||(e.chibi&&m.look.body!=lowpoly::age25)))return false;
        if(tag=="EDW_MODEL_8"&&(more>>std::ws)&&!more.eof()&&
            (!(more>>e.portraitMode)||e.portraitMode<0||e.portraitMode>2))return false;
        if(tag=="EDW_MODEL_8"&&(more>>std::ws)&&!more.eof()){
            std::string version;
            if(!(more>>version>>e.facial.texture)||(version!="F1"&&version!="F2"&&version!="F3"&&version!="F4"&&version!="F5")||e.facial.texture<0||e.facial.texture>64)return false;
            bool old=version=="F1";
            for(int j=0;j<(old?int(portrait::BrowGap):int(portrait::Count));++j){
                int& x=e.facial.shape[j];if(!(more>>x)||x< -10||x>10)return false;
            }
            if(!old){
                if(!(more>>e.facial.earLines))return false;
                for(int j=0;j<portrait::Families;++j){
                    int& x=e.facial.type[j];if(!(more>>x)||x<0||x>=portrait::options[j])return false;
                }
            }
            for(int j=0;j<(old?6:int(portrait::Dyes));++j){
                int& x=e.facial.color[j];if(!(more>>x)||x< -1||x>0xffffff)return false;
            }
            e.facial.color[portrait::LegacyEar]=-1;
            if((version=="F3"||version=="F4"||version=="F5")&&(!(more>>e.facial.liner>>e.facial.linerStrength)||e.facial.liner< -1||
                e.facial.liner>0xffffff||e.facial.linerStrength<0||e.facial.linerStrength>10))return false;
            if(version=="F4"||version=="F5"){
                for(int& x:e.facial.tint)if(!(more>>x)||x<0||x>0xffffff)return false;
                for(int& x:e.facial.opacity)if(!(more>>x)||x<0||x>10)return false;
                size_t n;
                if(!(more>>e.hiddenZones))return false;
                e.hiddenDigits=0;
                if(version=="F5"&&(!(more>>e.hiddenDigits)||e.hiddenDigits>=512))return false;
                if(!(more>>n)||n>73)return false;
                while(n--){
                    size_t index;if(!(more>>index)||index<20000||index>=20073||e.zones.count(index))return false;
                    for(int j=0;j<9;++j){
                        float& x=e.zones[index].values[j];
                        if(!(more>>x)||!std::isfinite(x)||(j<3?std::abs(x)>2:j<6?std::abs(x)>360:x<.15f||x>4))return false;
                    }
                }
                if((more>>std::ws)&&!more.eof()){
                    std::string token;
                    if(!(more>>token>>e.skinMaterial)||token!="SM"||e.skinMaterial<0||e.skinMaterial>=materials::count)return false;
                }
            }
        }
        for(int v:{e.eyeY,e.eyeGap,e.eyeSize})if(v< -3||v>3)return false;
        for(auto& b:e.body)for(int j=0;j<9;++j){
            float& v=b.values[j];
            if(!(in>>v)||!std::isfinite(v)||(j<3?std::abs(v)>4:j<6?std::abs(v)>360:v<.1f||v>4))return false;
        }
    }
    for(size_t i=0;i<n;++i){
        Layer l;
        if(!(in>>l.face>>l.slot>>l.choice>>l.tint>>l.x>>l.y>>l.z>>l.scale>>l.angle)||!l.choice||l.tint>8)return false;
        if(l.face?(l.slot>=identity::faceSlots||l.choice>bank.faces[l.slot].size()):(l.slot>=identity::partSlots||l.choice>bank.parts[l.slot].size()))return false;
        if(tag!="EDW_MODEL_1"&&(!(in>>l.rx>>l.ry>>l.anchor>>l.skin)||l.anchor<0||l.anchor>6))return false;
        if((tag=="EDW_MODEL_3"||tag=="EDW_MODEL_4"||(tag=="EDW_MODEL_5"||(tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8"))))&&(!(in>>l.customRGB)||l.customRGB< -1||l.customRGB>0xffffff))return false;
        if((tag=="EDW_MODEL_5"||(tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8")))&&(!(in>>l.side>>l.iris>>l.irisRGB>>l.mirror>>l.blink>>l.glint)||
            l.side< -1||l.side>1||l.iris>bank.faces[1].size()||l.irisRGB< -1||l.irisRGB>0xffffff||
            (l.side&&!pairedSlot(l.face,l.slot))||(l.iris&&(!l.face||l.slot!=0))))return false;
        if((tag=="EDW_MODEL_6"||(tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8"))&&(!(in>>l.eyeDistance)||l.eyeDistance< -10||l.eyeDistance>10))return false;
        if((tag=="EDW_MODEL_7"||tag=="EDW_MODEL_8")&&(!(in>>l.secondaryRGB)||l.secondaryRGB< -1||l.secondaryRGB>0xffffff))return false;
        if(tag=="EDW_MODEL_8"&&(!(in>>l.primaryMaterial>>l.secondaryMaterial)||l.primaryMaterial<0||l.primaryMaterial>=materials::count||l.secondaryMaterial<0||l.secondaryMaterial>=materials::count))return false;
        if(parts&&(!(in>>l.eyePart)||l.eyePart<0||l.eyePart>3||(l.eyePart&&(!l.face||l.slot!=0))||(l.eyePart==2&&l.iris)))return false;
        if(hasPose){
            for(auto& f:l.irisPose)if(!(in>>f)||!std::isfinite(f)||std::abs(f)>360)return false;
            auto& t=l.irisPose;
            if(t[6]<.05f||t[6]>5||std::max({std::abs(t[0]),std::abs(t[1]),std::abs(t[2])})>4)return false;
        }
        for(float v:{l.x,l.y,l.z,l.scale,l.angle,l.rx,l.ry})if(!std::isfinite(v)||std::abs(v)>360)return false;
        if(l.scale<.05f||l.scale>5||std::max({std::abs(l.x),std::abs(l.y),std::abs(l.z)})>4)return false;
        if(tag!="EDW_MODEL_5"&&tag!="EDW_MODEL_6"&&(tag!="EDW_MODEL_7"&&tag!="EDW_MODEL_8")&&l.face&&l.slot<2){l.blink=e.blink;l.glint=e.glint;}
        e.layers.push_back(l);
    }
    model=std::move(m);return true;
}
struct History{
    std::vector<Snapshot> past,future;
    void clear(){past.clear();future.clear();}
    static void push(std::vector<Snapshot>& v,const Snapshot& s){if(v.size()>=40)v.erase(v.begin());v.push_back(s);}
    void record(const Snapshot& s){push(past,s);future.clear();}
    bool undo(Snapshot& s){while(!past.empty()){auto p=past.back();past.pop_back();if(same(s,p))continue;push(future,s);s=p;return true;}return false;}
    bool redo(Snapshot& s){while(!future.empty()){auto p=future.back();future.pop_back();if(same(s,p))continue;push(past,s);s=p;return true;}return false;}
};
inline float slider(float x,float lo,float hi){return lo+(hi-lo)*std::clamp((x-sliderX)/sliderW,0.f,1.f);}
inline size_t faceSlot(const Browser& b){return b.category==Marks?3+b.sub+1:b.sub;}
inline size_t partSlot(const Browser& b){return b.category==Hair?4:b.category==Clothes?b.sub-1:b.category==Equipment?11+b.sub:5+b.sub;}
}

