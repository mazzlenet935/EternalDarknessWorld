#include "SurfaceDecals.h"
#include "AssetLibrary.h"
#include "OriginalParts.h"
#include "ClothPhysics.h"
#include "CreatorUI.h"
#include "RaceCatalog.h"
#include <iostream>
#include <set>
using namespace edw;
static float ray(Vec o,Vec d,const identity::Triangle& t){
    Vec a=anatomy::rest(t.bone,t.points[0]),b=anatomy::rest(t.bone,t.points[1]),c=anatomy::rest(t.bone,t.points[2]);
    Vec e=blank::sub(b,a),f=blank::sub(c,a),p=lowpoly::cross(d,f);
    float det=lowpoly::dot(e,p);if(std::abs(det)<1.e-7f)return -1;
    Vec s=blank::sub(o,a);float u=lowpoly::dot(s,p)/det;if(u<-.00001f||u>1.00001f)return -1;
    auto q=lowpoly::cross(s,e);float v=lowpoly::dot(d,q)/det;if(v<-.00001f||u+v>1.00001f)return -1;
    return lowpoly::dot(f,q)/det;
}
static float distance(Vec a,Vec b){auto d=blank::sub(a,b);return std::sqrt(lowpoly::dot(d,d));}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    // Both panels must recover even if a large stride has completely
    // overtaken the hem, where a nearest-point test alone sees no overlap.
    for(int frame=0;frame<48;++frame){
        original::BootSweep sweep;
        float stride=6.f*std::sin(frame*original::pi/24.f);
        for(int leg=0;leg<2;++leg){
            float x=leg?-1.85f:1.85f,z=leg?-stride:stride;
            sweep.set(leg,{x,1.35f,z-2.1f},{x,2.5f,z},{x,10.f,z*.45f});
        }
        for(float side:{-1.f,1.f})for(float x:{-2.f,-1.f,0.f,1.f,2.f})for(float y:{3.65f,5.f,7.f,9.f}){
            auto v=sweep.outside({x,y,side*3.f},side,3.1f);
            for(auto c:sweep.centers)if(std::hypot(x-c.x,y-c.y)<3.f&&(side*(v.z-c.z)<0||distance(v,c)<3.09f))return 82;
        }
    }
    if(original::flowerClearance(16.f,.64f)<1.f||original::flowerClearance(10.f,.64f)!=0)return 83;
    std::filesystem::path root=argv[1];
    identity::Catalog bank(root/"assets/identity");library::Catalog lib;lib.rememberBank(bank);
    for(int mat:{0,creator::naturalSkin,materials::count-1}){
        creator::Snapshot before,after;
        before.extra.skinMaterial=mat;
        before.extra.rgb=0x845624;
        std::stringstream stream;
        if(!creator::writeModel(stream,before)||!creator::readModel(stream,after,bank)||
           after.extra.skinMaterial!=mat||after.extra.rgb!=before.extra.rgb)return 101;
        if(mat){
            int base=4096+16*materials::surfaceIndex[mat];
            if(creator::skinCode(mat)!=base+15||creator::skinCode(mat,7)!=base+7)return 102;
        }else if(creator::skinCode(mat)!=0||creator::skinCode(mat,7)!=1517)return 103;
    }
    original::append(bank);original::appendExpansion(bank);original::appendHeraldry(bank);original::appendTailoring(bank);
    lib.refresh(root,bank);std::set<size_t> ids;
    std::set<int> surfaceLayers;
    for(const auto& entry:lib.entries){
        if(entry.preview!=library::Preview::Material || entry.file || craft::valid(int(entry.index)))continue;
        if(entry.category!=library::Fabrics || entry.index==0 || entry.index>=materials::count ||
           !ids.insert(entry.index).second){
            std::cerr<<"Invalid or duplicate wearable material "<<entry.index<<"\n";return 84;
        }
        int layer=materials::surfaceIndex[entry.index];
        if(layer<0 || layer>=materials::surfaceCount || !surfaceLayers.insert(layer).second)return 86;
    }
    static_assert(std::size(materials::constructionIndex)==craft::count);
    for(int layer:materials::constructionIndex)surfaceLayers.insert(layer);
    if(surfaceLayers.size()!=materials::surfaceCount || *surfaceLayers.begin()!=0 ||
       *surfaceLayers.rbegin()!=materials::surfaceCount-1){
        std::cerr<<"Incomplete PBR coverage\n";return 85;
    }
    if(ids.size()!=materials::count-1||!std::filesystem::exists(lib.folder(library::Fabrics)))return 2;
    for(int i=1;i<materials::count;++i){auto p=materials::get(i);if(p.mass<=0||p.flexibility<0||p.flexibility>1||p.wind<0||p.wind>1||!ids.contains(i))return 3;}
    if(materials::flutter(materials::get(1))<=materials::flutter(materials::get(4))||materials::flutter(materials::get(3))!=0)return 4;
    Vec pin{2,29.15f,3},hem{2,4.65f,5},wind{2,0,2},lag{.01f,0,.01f};
    if(distance(pin,materials::capePoint(pin,wind,lag,1,materials::get(8)))>1.e-6f||distance(hem,materials::capePoint(hem,wind,lag,1,materials::get(3)))>1.e-6f)return 5;
    if(distance(hem,materials::capePoint(hem,wind,lag,1,materials::get(8)))<.1f||
       distance(materials::capePoint(hem,wind,lag,1,materials::get(8)),materials::capePoint(hem,wind,lag,2,materials::get(8)))<.01f)return 6;
    // Check continuity and bound stretching along a longitudinal strip.
    Vec prev=pin;
    for(int i=1;i<=100;++i){Vec p=blank::mix(pin,hem,i/100.f),q=materials::capePoint(p,wind,lag,1,materials::get(8));if(distance(prev,q)>.36f)return 7;prev=q;}
    auto part=[&](size_t slot,const char* n)->const identity::Part&{for(auto& p:bank.parts[slot])if(p.name==n)return p;throw std::runtime_error(n);};
    for(auto sex:{"male","female"}){
        auto body=lowpoly::load(root/"assets/lowpoly"/(std::string(sex)+".bin"));anatomy::prepare(body,std::string(sex)=="female",true);
        for(auto name:{"CORTE - DOBLE ABERTURA","CORTE - ENVOLVENTE","CORTE - OCHO PANELES"}){
            auto& cut=part(3,name);auto mesh=original::fit(cut,body,true);
            cloth::Patch test;if(!test.build(cut,mesh,1,true))return 74;
            int channels=0;
            for(auto& t:mesh){
                channels|=1<<t.channel;
                if(original::fabric(cut,t,18,30)!=(t.channel?original::Damascus:original::Latex))return 75;
            }
            if(channels!=3)return 76;
        }
        for(auto name:{"TUNICA JADE","CHALECO VIAJERO","KIMONO LUNAR","INTERIOR - CAMISETA"}){
            float hem=100;
            for(auto& t:original::fit(part(0,name),body))if(t.bone==4||t.bone==33)
                for(auto point:t.points)hem=std::min(hem,anatomy::rest(t.bone,point).y);
            if(std::abs(hem-lowpoly::waistY)>.16f)return 101;
        }
        // A second strip used to cover the opening but protruded through the shell.
        auto singleInseam=[&](const auto& mesh){
            for(float x:{-.1f,.01f,.1f}){
                int hits=0;
                for(auto& t:mesh)if(ray({x,17,0},{0,1,0},t)>0)++hits;
                if(hits!=1)return false;
            }
            return true;
        };
        for(auto name:{"PANTALON LIENZO","PANTALON CORTO","PANTALON SEDA"})
            if(!singleInseam(original::fit(part(1,name),body)))return 99;
        int innerCount=0;
        for(int slot:{0,1})for(auto& g:bank.parts[slot])if(original::underwear(g)){
            auto mesh=original::fit(g,body);int channels=0;
            for(auto& t:mesh)channels|=1<<t.channel;
            if(channels!=3||original::clearance(g,{},false)>=.01f)return 77;
            if(slot==1){
                if(!singleInseam(mesh))return 98;
                if(g.style==30||(g.style>=33&&g.style!=34)){
                    float floor=original::inseamHeight(body)-.66f;
                    for(auto& t:mesh)for(auto point:t.points)
                        if(anatomy::rest(t.bone,point).y<floor)return 100;
                }
                for(float x:{-.12f,0.f,.12f})for(float y:{15.3f,15.8f,16.35f}){
                    bool closed=false;
                    for(auto& t:mesh)if(ray({x,y,-8},{0,0,1},t)>0){closed=true;break;}
                    if(closed)return 84; // No hanging fabric between the thighs.
                }
            }
            ++innerCount;
        }
        if(innerCount!=11)return 78;
        for(auto& g:bank.parts[1])if(g.name.ends_with(" - GREBAS")&&(original::heraldic(g)||original::flower(g))){
            for(auto& t:body)if((t.bone==37||t.bone==40)&&!original::covers(g,t))return 79;
        }
        auto panels=original::fit(part(3,"VESPERO - FALDON"),body,true);
        size_t joined=0;
        for(auto& f:panels)if(f.materialPreset!=4)for(auto v:f.points){
            auto q=anatomy::rest(f.bone,v);if(q.y<19.17f)continue;
            bool match=false;
            for(auto& belt:panels)if(belt.materialPreset==4)for(auto pt:belt.points)match|=distance(pt,v)<.00001f;
            if(!match)return 80;
            ++joined;
        }
        if(joined<34)return 81;
        // Each skirt must be a single continuous tube with exactly two
        // boundary loops (waist and hem), no floating strips or open sides.
        for(auto name:{"SOMBRA CARMESI - FALDON","SACRED FLOWERS - FALDON"}){
            auto& item=part(3,name);auto mesh=original::fit(item,body,true);
            cloth::Patch patch;if(!patch.build(item,mesh,1,true))return 85;
            using K=joints::Key;std::map<std::pair<K,K>,int> edges;
            for(auto& f:mesh)for(int i=0;i<3;++i){
                auto a=joints::key(anatomy::rest(f.bone,f.points[i]));
                auto b=joints::key(anatomy::rest(f.bone,f.points[(i+1)%3]));
                if(b<a)std::swap(a,b);
                ++edges[{a,b}];
            }
            int waist=0,hem=0;
            for(auto& [edge,n]:edges){
                if(n==2)continue;
                if(n!=1)return 86;
                if(edge.first[1]>190000&&edge.second[1]>190000)++waist;
                else if(edge.first[1]<160000&&edge.second[1]<160000)++hem;
                else return 87;
            }
            if(waist!=64||hem!=64)return 88;
        }
        creator::Extras flowers;
        for(size_t slot=0;slot<bank.parts.size();++slot)for(size_t i=0;i<bank.parts[slot].size();++i){
            auto& item=bank.parts[slot][i];if(!original::flower(item))continue;
            auto mesh=original::fit(item,body,true);
            if(mesh.empty()||mesh.size()>80000)return 69;
            if(slot==10&&item.style>=2)return 89;
            if(slot==10||slot==0||slot==14)for(auto& t:mesh){
                if(t.bone==17||t.bone==23)return 90;
                for(int k=0;k<3;++k){
                    auto v=anatomy::rest(t.bone,blank::sub(t.points[k],t.shellOffset[k]));
                    auto limits=original::pattern(item,t.bone,v);
                    if(v.y<limits.lo-.001f||v.y>limits.hi+.001f)return 91;
                }
            }
            for(auto& t:mesh){
                if((slot==8&&t.bone!=10)||(slot==3&&t.bone!=33))return 70;
                for(auto v:t.points)if(!std::isfinite(v.x+v.y+v.z))return 71;
            }
            if(slot==3){cloth::Patch patch;if(!patch.build(item,mesh,1,true))return 72;}
            flowers.layers.push_back({false,slot,i+1});creator::exclusiveArmor(flowers,bank,flowers.layers.size()-1);
        }
        if(flowers.layers.size()!=9)return 73;
        creator::Extras suit;
        for(size_t slot=0;slot<bank.parts.size();++slot)for(size_t i=0;i<bank.parts[slot].size();++i){
            auto& item=bank.parts[slot][i];if(!original::vespero(item))continue;
            auto mesh=original::fit(item,body,true);
            if(mesh.empty()||mesh.size()>80000)return 65;
            for(auto& t:mesh){
                if((item.name=="VESPERO - MAZA"&&t.bone!=23)||(item.name=="VESPERO - ESCUDO"&&t.bone!=17))return 66;
                for(auto v:t.points)if(!std::isfinite(v.x+v.y+v.z))return 67;
            }
            suit.layers.push_back({false,slot,i+1});creator::exclusiveArmor(suit,bank,suit.layers.size()-1);
        }
        if(suit.layers.size()!=12)return 68;
        auto h=original::fit(part(8,"CORAZON UMBRIO - CAPUCHA"),body,true);
        // Check head vertices in the enclosed rear/side sector against the
        // actual hood surface, rather than relying only on its bounding box.
        size_t tested=0;float minGap=100;
        for(auto& t:body)if(t.bone==10)for(auto v:t.points){
            Vec p=anatomy::rest(10,v),o{0,p.y,-.60f},d=blank::sub(p,o);float angle=std::abs(std::atan2(d.x,d.z));
            if(angle>1.85f||p.y<31.35f||distance(p,o)<.1f)continue;
            d=lowpoly::unit(d);float outer=-1;for(auto& f:h)outer=std::max(outer,ray(o,d,f));
            float gap=outer-distance(p,o);if(gap<.05f){std::cerr<<"hood gap "<<sex<<" at "<<p.x<<","<<p.y<<","<<p.z<<" = "<<gap<<"\n";return 8;}minGap=std::min(minGap,gap);++tested;
        }
        // Crown covers the forehead line continuously across its width.
        for(float x:{-1.f,-.5f,0.f,.5f,1.f}){bool hit=false;for(auto& f:h)hit|=ray({x,36.f,-1.5f},{0,1,0},f)>0;if(!hit)return 9;}
        if(tested<100)return 10;
        // The crown and the covered skull use exactly the same head transform.
        // Re-run radial enclosure at the user's example cranial scale .65/.70/1.
        appearance::Appearance app;creator::Extras edit;edit.body[1].values[6]=.65f;edit.body[1].values[7]=.70f;
        auto matrices=appearance::transforms(blank::Pose{},app);creator::applyRig(matrices,edit,app);
        std::vector<identity::Triangle> posed;
        auto posedAt=[&](Vec p){return appearance::point(matrices,10,anatomy::local(10,p),app);};
        for(auto& t:h)if(t.bone==10&&lowpoly::vertexBone(t.bone,t.joints[1])==10&&lowpoly::vertexBone(t.bone,t.joints[2])==10){
            auto q=t;for(int j=0;j<3;++j)q.points[j]=anatomy::local(10,posedAt(anatomy::rest(10,t.points[j])));posed.push_back(q);}
        size_t scaled=0;
        for(auto& t:body)if(t.bone==10)for(auto v:t.points){auto p=anatomy::rest(10,v);Vec o{0,p.y,-.6f};auto d=blank::sub(p,o);
            if(std::abs(std::atan2(d.x,d.z))>1.7f||p.y<32.0f||distance(p,o)<.1f)continue;
            auto po=posedAt(o),pp=posedAt(p);auto dir=lowpoly::unit(blank::sub(pp,po));float outer=-1;
            for(auto& f:posed)outer=std::max(outer,ray(po,dir,f));
            if(outer-distance(pp,po)<.001f)return 15;++scaled;
        }if(scaled<100)return 16;

        for(auto slot:{0,14,13}){
            auto& p=part(slot,slot==0?"CORAZON UMBRIO - PETO":slot==14?"CORAZON UMBRIO - CINTURON":"CORAZON UMBRIO - CAPA");
            auto mesh=original::fit(p,body,true,false,true);std::set<std::array<int,3>> anchors;size_t gems=0,gold=0;
            for(auto& t:mesh)if(t.rigidDetail){auto a=anatomy::rest(t.bone,t.detailAnchor);anchors.insert({int(a.x*100),int(a.y*100),int(a.z*100)});gems+=t.materialPreset==11;gold+=t.materialPreset==10;}
            if(anchors.size()!=size_t(slot==14?1:2)||gems<10||gold<30){std::cerr<<p.name<<" anchors "<<anchors.size()<<" gems "<<gems<<" gold "<<gold<<"\n";return 11;}
            if(slot==14)for(auto& f:mesh)if(f.rigidDetail)for(auto v:f.points)if(anatomy::rest(f.bone,v).z>=0)return 43;
            if(slot!=13)for(auto a:anchors){float d=0;if(!original::shellDepth(mesh,a[0]/100.f,a[1]/100.f,a[2]<0?-1.f:1.f,d)||std::abs(d-std::abs(a[2]/100.f))>.15f)return 12;}
        }
        // Equipment-dependent crest: never generate the hidden rear jewel,
        // but restore it immediately when the cape is taken off.
        auto& peto=part(0,"CORAZON UMBRIO - PETO");
        auto withCape=original::fit(peto,body,true,true);
        std::set<std::array<int,3>> chestAnchors;
        for(auto& t:withCape)if(t.rigidDetail){
            auto a=anatomy::rest(t.bone,t.detailAnchor);
            if(a.z>=0)return 17;
            chestAnchors.insert({int(a.x*100),int(a.y*100),int(a.z*100)});
        }
        if(chestAnchors.size()!=1)return 18;
        auto& capePart=part(13,"CORAZON UMBRIO - CAPA");
        auto cape=original::fit(capePart,body,true,false,true);
        std::set<int> sides;
        for(auto& t:cape)if(t.rigidDetail){
            Vec a=anatomy::rest(t.bone,t.detailAnchor);float d=0;
            if(a.z<=0||!original::shellDepth(withCape,a.x,a.y,1,d)||std::abs(d-a.z)>.04f)return 19;
            sides.insert(a.x>0?1:-1);
        }
        if(sides.size()!=2)return 20;
        // Centerline rests outside the armor skirt, without a sharp change of
        // angle or a reverse curl. A completely still material stays pinned.
        auto skirtShape=original::skirtShape(body,true);
        float minSkirtGap=100;
        for(auto& t:cape)if(!t.rigidDetail)for(auto v:t.points){
            auto q=anatomy::rest(t.bone,v);
            if(std::abs(q.x)<.02f&&q.y>12.f&&q.y<19.f){
                float st=std::clamp((19.65f-q.y)/8.f,0.f,1.f);
                minSkirtGap=std::min(minSkirtGap,q.z-skirtShape.point(0,st,.19f).z);
            }
        }
        if(minSkirtGap<.04f||minSkirtGap>5.f){std::cerr<<"skirt gap "<<minSkirtGap<<"\n";return 21;}
        Vec pinned{2,28.35f,2},restHem{2,4.65f,4};
        if(distance(pinned,materials::capePoint(pinned,wind,lag,1,materials::get(8),true))>1.e-6f)return 22;
        if(distance(restHem,materials::capePoint(restHem,{}, {},1,materials::get(8),true))>.25f)return 23;
        // Real morphed body: the lower skirt can never taper back onto the
        // enlarged hips; the rear cape wall includes the belt and the skirt.
        appearance::Appearance broad; broad.morph[appearance::Hips]=1.26f;
        auto neutral=original::drapeProfile(body,appearance::Appearance{},0,0,0);
        auto expanded=original::drapeProfile(body,broad,10,0,6);
        if(expanded.hip.z<neutral.hip.z+.4f)return 24;
        Vec last=expanded.radius(19.65f);
        for(float y=19.4f;y>=7.f;y-=.25f){
            auto r=expanded.radius(y);
            if(r.x<last.x-1.e-5f||r.y<last.y-1.e-5f||r.z<last.z-1.e-5f)return 25;
            auto v=expanded.skirt({0,y,.5f});
            if(y<18.85f&&v.z<expanded.radial(0,y)-.001f)return 26;last=r;
        }
        size_t collisionSamples=0;
        for(auto& f:body)if(f.bone==33||f.bone==36||f.bone==39)for(auto v:f.points){
            auto raw=anatomy::rest(f.bone,v);if(raw.y<14.f||raw.y>18.8f)continue;
            auto p=appearance::deform(anatomy::rest(f.bone,morphology::compose(f.bone,secondary::gluteVolume(v,f.bone,10),0,6)),broad);
            auto r=expanded.radius(p.y);
            if(std::hypot(p.x,p.z)>expanded.radial(std::atan2(p.x,p.z),p.y)+.001f)return 32;
            ++collisionSamples;
        }
        if(collisionSamples<100)return 33;
        expanded.beltRear=expanded.waist.z+1.2f;
        if(expanded.rearWall({0,20.05f,0},true)<expanded.beltRear-.001f)return 27;
        auto wall=expanded.rearWall({0,15,0},true);
        if(wall<expanded.radial(0,15))return 28;
        if(expanded.rearWall({expanded.waist.x*.9f,20.05f,0},true)>=expanded.rearWall({0,20.05f,0},true)-.1f)return 34;
        materials::DrapeFrame frame{{.3f,.4f,.5f},{0,0,.05f},{0,.06f,0},{-.04f,0,0}};
        Vec test{2,16,4};if(distance(test,frame.toLocal(frame.toWorld(test)))>.0001f)return 29;
        // Jump / fall produces a distinct drape without moving the shoulder pin.
        auto jump=materials::capePoint(restHem,{}, {0,.04f,0},1,materials::get(8),true);
        auto fall=materials::capePoint(restHem,{}, {0,-.04f,0},1,materials::get(8),true);
        if(distance(jump,fall)<.15f)return 30;
        auto raised=materials::capePoint(restHem,{}, {},1,materials::get(8),true,1.f);
        auto quiet=materials::capePoint(restHem,{}, {},1,materials::get(8),true,0.f);
        if(raised.y<quiet.y+3.f||distance(pinned,materials::capePoint(pinned,{}, {},1,materials::get(8),true,1.f))>.001f)return 53;
        // The cowl is a single smooth dome, with no repeated bumps in width.
        std::map<float,float> widths;
        for(auto& f:h)if(!f.channel&&f.bone==10)for(auto v:f.points){auto q=anatomy::rest(f.bone,v);widths[q.y]=std::max(widths[q.y],std::abs(q.x));}
        bool descending=false;float prevWidth=0;
        for(auto [y,x]:widths){if(x<prevWidth-.03f)descending=true;if(descending&&x>prevWidth+.03f)return 31;prevWidth=x;}
        // Real meshes build small, shared physical lattices. Metal edge
        // samples are more rigid than the wool in the middle of the cape.
        cloth::Patch cp,sp;
        if(!cp.build(capePart,cape,1,false)||cp.nodes.size()>110)return 35;
        auto& skirtPart=part(3,"CORAZON UMBRIO - FALDON");auto skirtMesh=original::fit(skirtPart,body,true);
        if(!sp.build(skirtPart,skirtMesh,1,true)||sp.nodes.size()>110)return 36;
        float low=1,high=0;for(auto& n:cp.nodes){low=std::min(low,n.rigid);high=std::max(high,n.rigid);}
        if(low>=high||high<.95f)return 37;
        // A fast movement cannot tunnel through a thin obstacle even if the
        // starting and ending samples are outside it.
        auto obstacle=[](Vec p){return p.z>.10f&&p.z<.165f;};
        auto hit=cloth::sweep({0,0,0},{0,0,.28f},obstacle);
        if(!hit.hit||hit.p.z>.101f)return 38;
        auto passthrough=[](Vec,Vec p){return p;};auto clear=[](Vec){return false;};
        auto target=[](Vec p){return blank::mul(p,.046f);};
        cp.step(0,target,passthrough,clear);
        Vec pinBefore=cp.nodes.front().pos;
        for(int tick=1;tick<20;++tick){
            auto moving=[&](Vec p){auto q=target(p);q.x+=tick*.006f;return q;};
            cp.step(tick/60.f,moving,passthrough,clear);
        }
        if(distance(cp.nodes.front().pos,cp.nodes.front().target)>.001f)return 39;
        if(distance(cp.nodes.front().pos,pinBefore)<.05f)return 40;
        float maxLag=0;for(auto& n:cp.nodes)if(!n.pin)maxLag=std::max(maxLag,distance(n.pos,n.target));
        if(maxLag<.005f||maxLag>.36f)return 41;
        for(auto& e:cp.links)if(e.rest>.025f&&distance(cp.nodes[e.a].pos,cp.nodes[e.b].pos)>e.rest*1.65f)return 42;
        // Fast vertical acceleration cannot bring the hem up through the waist.
        sp.step(0,target,passthrough,clear);
        for(int tick=1;tick<120;++tick){
            auto jumping=[&](Vec p){auto q=target(p);q.y+=1.8f*std::sin(tick*.055f);q.x+=.3f*std::sin(tick*.04f);return q;};
            sp.step(tick/60.f,jumping,passthrough,clear);
            for(auto& n:sp.nodes)if(distance(n.pos,n.target)>.065f)return 43;
        }
        auto trouser=original::fit(part(1,"PANTALON LIENZO"),body);
        if(std::count_if(trouser.begin(),trouser.end(),[](auto& t){return t.materialPreset==4;})<36)return 44;
        for(auto slot:{3,13,14}){
            const auto& g=part(slot,slot==3?"FALDA CORTA":slot==13?"CAPA DE VIAJERO":"CINTURON DE CUERO");
            if(g.fittedSlot!=slot||original::fit(g,body).empty())return 45;
        }
        auto& obsCape=part(13,"VIGILIA OBSIDIANA - CAPA");
        auto obs=original::fit(obsCape,body,true,false,true);
        cloth::Patch obsPatch;if(!obsPatch.build(obsCape,obs,1,false)||obsPatch.nodes.size()!=cp.nodes.size())return 54;
        for(auto g:{part(15,"VIGILIA OBSIDIANA - GORJAL"),part(15,"CORAZON UMBRIO - GORJAL")}){
            auto collar=original::fit(g,body);if(collar.size()<200)return 55;
            for(auto& f:collar)for(auto v:f.points){auto q=anatomy::rest(f.bone,v);if(f.bone!=7||q.y>31.04f||q.y<29.90f)return 56;}
        }
        auto mask=original::fit(part(8,"CORAZON UMBRIO - MASCARA"),body);
        for(float x:{-1.f,-.5f,0.f,.5f,1.f})for(float y:{32.6f,33.0f,33.4f}){
            float skin=100,outer=100;
            for(auto& t:body)if(t.bone==10){identity::Triangle f{10,t.points,{}};float d=ray({x,y,-10},{0,0,1},f);if(d>=0)skin=std::min(skin,d);}
            for(auto& f:mask){float d=ray({x,y,-10},{0,0,1},f);if(d>=0)outer=std::min(outer,d);}
            if(skin<99&&outer>skin-.03f)return 57;
        }
        original::ContactDepth depth;
        auto obsPeto=original::fit(part(0,"VIGILIA OBSIDIANA - PETO"),body,true);
        for(auto& f:obsPeto)depth.add(anatomy::rest(f.bone,f.points[0]),anatomy::rest(f.bone,f.points[1]),anatomy::rest(f.bone,f.points[2]));
        size_t samples=0;
        for(auto& f:obsPeto)for(auto v:f.points){auto q=anatomy::rest(f.bone,v);if(std::abs(q.x)>3.f||q.y<21.f||q.y>29.f||std::abs(q.z)<.5f)continue;if(depth.depth(q.x,q.y,q.z>0)<std::abs(q.z)-.02f)return 58;++samples;}
        if(samples<100)return 59;
        original::Builder ornament("ADORNO TEST");ornament.box(21,{-4,25,0},{1,1,.4f},original::gold);original::placeForehead(ornament.part.triangles,body);
        for(auto& f:ornament.part.triangles)if(f.bone!=10)return 60;
        for(int bone:{4,21,15,39,36,10}){
            original::placeForehead(ornament.part.triangles,body,bone);
            for(auto& f:ornament.part.triangles)if(f.bone!=bone)return 62;
        }
        original::ContactDepth raisedDepth;
        for(auto f:obsPeto){
            original::editTriangle(f,{0,0,.0625f},{},1.f);
            raisedDepth.add(anatomy::rest(f.bone,f.points[0]),anatomy::rest(f.bone,f.points[1]),anatomy::rest(f.bone,f.points[2]));
        }
        if(depth.depth(0,25,true)<=0||std::abs(raisedDepth.depth(0,25,true)-depth.depth(0,25,true)-1.f)>.002f)return 63;
        for(auto& f:obs)original::editTriangle(f,{.015f,0,.01f},{},1.02f);
        if(!obsPatch.build(obsCape,obs,2,false)||obsPatch.nodes.size()!=cp.nodes.size())return 64;
        creator::Layer accessory{true,6,1};auto layout=surface::layout(body,accessory);if(layout.bone!=10||layout.centerY<layout.low+(layout.high-layout.low)*.65f)return 61;
        std::cout<<sex<<" hood "<<tested<<" sampled covered vertices, min clearance "<<minGap<<"; crown closed, 5 jewel mounts and equipment-dependent rear crest verified\n";
    }
    auto racesData=races::defaults();if(!races::spawnable(racesData).empty())return 51;
    racesData[2].preset=true;racesData[2].model.look.morph[appearance::Height]=1.1f;
    auto citizen=races::variant(racesData[2],123,3,bank);
    if(races::spawnable(racesData).size()!=1||citizen.model.extra.race!="Elfo"||
       citizen.model.look.body!=racesData[2].model.look.body||std::abs(citizen.model.look.morph[appearance::Height]-1.1f)>.056f)return 52;
    construction::Hood hood;
    for(int i=0;i<300;++i)hood.step(i/60.f,{},0,7.3f,true);
    if(hood.down||hood.angle>.10f)return 50;
    hood.reset();
    for(int i=0;i<180&&!hood.down;++i)hood.step(i/60.f,{},0,12.f,true);
    if(!hood.down)return 46;
    float now=hood.time;
    while(hood.angle<1.95f){now+=1.f/60.f;hood.step(now,{},0,0,true);}
    for(int i=0;i<170;++i){now+=1.f/60.f;hood.step(now,{},0,0,true);}
    if(hood.restoring)return 47;
    bool reached=false;
    for(int i=0;i<100;++i){now+=1.f/60.f;hood.step(now,{},0,0,true);reached|=hood.handWeight()>.5f;}
    if(!reached||hood.down||hood.restoring||hood.angle>.02f)return 48;
    if(construction::resistance(3).cut<=construction::resistance(8).cut||construction::Waist{true}.mobility(19.3f)>=construction::Waist{false}.mobility(19.3f))return 49;
    creator::Snapshot child,loadedChild;
    child.look.body=lowpoly::age25;
    child.extra.chibi=true;
    auto whiteSkin=creator::skinColor(child.extra,child.look);
    if(whiteSkin.x!=1||whiteSkin.y!=1||whiteSkin.z!=1||creator::needsEyes(child.extra))return 97;
    child.extra.rgb=0xabcdef;
    std::stringstream childSave;
    if(!creator::writeModel(childSave,child)||!creator::readModel(childSave,loadedChild,bank)||
       loadedChild.extra!=child.extra)return 98;
    for(int mode:{1,2}){
        creator::Snapshot sourceFace,savedFace;
        sourceFace.look.body=lowpoly::age16;
        sourceFace.extra.portraitMode=mode;
        sourceFace.extra.facial.shape[portrait::NoseTip]=-4;
        sourceFace.extra.facial.color[portrait::Lips]=0xaa5588;
        sourceFace.extra.facial.texture=52;
        sourceFace.extra.facial.color[portrait::LowerLip]=0x230056;
        sourceFace.extra.facial.color[portrait::LipEdge]=0xff00ff;
        sourceFace.extra.facial.shape[portrait::EyeGap]=-8;
        sourceFace.extra.facial.type[portrait::EarKind]=4;
        sourceFace.extra.facial.earLines=false;
        sourceFace.extra.facial.liner=0x145390;
        sourceFace.extra.facial.linerStrength=6;
        sourceFace.extra.facial.opacity[portrait::Style::Freckles]=6;
        sourceFace.extra.facial.tint[portrait::Style::LidInk]=0x123456;
        sourceFace.extra.zones[20001].values[2]=.125f;
        sourceFace.extra.hiddenZones=128;
        sourceFace.extra.rgb=0x123456;
        std::stringstream faceSave;
        if(!creator::writeModel(faceSave,sourceFace)||!creator::readModel(faceSave,savedFace,bank)||
           savedFace.extra!=sourceFace.extra)return 99;
    }
    creator::Snapshot blankFace,reloadedFace;
    blankFace.look.body=1;
    creator::initializeEyes(blankFace.extra,blankFace.look);
    creator::initializeEyes(blankFace.extra,blankFace.look);
    if(blankFace.extra.layers.size()!=2||!blankFace.extra.layers[0].iris||
       blankFace.extra.layers[0].eyePart!=1||blankFace.extra.layers[1].eyePart!=2)return 94;
    blankFace.extra.layers.clear();
    std::stringstream removedEyes;
    if(!creator::writeModel(removedEyes,blankFace)||!creator::readModel(removedEyes,reloadedFace,bank))return 95;
    creator::initializeEyes(reloadedFace.extra,reloadedFace.look);
    if(!reloadedFace.extra.layers.empty())return 96;
    creator::Snapshot portrait,copy;
    creator::Layer eye{true,0,1};eye.side=-1;eye.iris=1;
    auto pupil=creator::poseOf(eye,true);pupil.x=.013f;pupil.scale=.85f;
    creator::applyPose(eye,pupil,true);auto opposite=eye;opposite.side=1;
    creator::applyPose(opposite,pupil,true,true);
    if(eye.x||opposite.x||opposite.irisPose[0]!=-.013f)return 88;
    portrait.extra.layers={eye,opposite};std::stringstream savedEyes;
    if(!creator::writeModel(savedEyes,portrait)||!creator::readModel(savedEyes,copy,bank)||copy.extra.layers!=portrait.extra.layers)return 89;
    creator::separateEyes(portrait.extra.layers);
    creator::separateEyes(portrait.extra.layers);
    std::stringstream parts;
    if(portrait.extra.layers.size()!=4||portrait.extra.layers[2].eyePart!=2||
       !creator::writeModel(parts,portrait)||!creator::readModel(parts,copy,bank)||copy.extra.layers!=portrait.extra.layers)return 90;
    for(size_t id=0;id<lowpoly::bodyCount;++id){
        auto raw=lowpoly::load(root/"assets/lowpoly"/(std::string(lowpoly::bodyFiles[id])+".bin"));
        auto body=lowpoly::sectionBody(raw,id);
        for(int side:{-1,1}){
            creator::Layer test{true,0,1};test.side=side;
            auto w=surface::layout(body,test,0,1,id);
            auto& mask=bank.faces[0].front();auto& iris=bank.faces[1].front();
            for(int part:{1,2})if(surface::project(body,mask,0,w,nullptr,nullptr,part).empty())return 91;
            float centered=0;
            for(float dy:{0.f,.017f,-.017f}){
                test.irisPose[1]=dy;
                auto stamp=surface::irisLayout(w,test,mask,iris);
                auto patches=surface::project(body,iris,1,stamp,&mask,&w);
                float area=0;
                for(auto& patch:patches){
                    auto q=surface::posed(patch,body[patch.skin].points,0);
                    auto mid=blank::mul(blank::add(q[0],blank::add(q[1],q[2])),1.f/3);
                    if(!surface::maskAt(&mask,(mid.x-w.x)/1.15f/.036f,(w.centerY-mid.y)/.036f))return 92;
                    area+=std::abs(lowpoly::cross(blank::sub(q[1],q[0]),blank::sub(q[2],q[0])).z);
                }
                if(area<=0||(dy&&area>=centered))return 93;
                if(!dy)centered=area;
            }
        }
    }
    creator::Snapshot e;creator::Layer l{false,0,1};l.primaryMaterial=16;l.secondaryMaterial=31;e.extra.layers.push_back(l);
    std::stringstream ss;if(!creator::writeModel(ss,e))return 13;creator::Snapshot out;if(!creator::readModel(ss,out,bank)||out.extra.layers[0].primaryMaterial!=16||out.extra.layers[0].secondaryMaterial!=31)return 14;
    e.extra.layers[0].primaryMaterial=materials::count-1;
    e.extra.layers[0].secondaryMaterial=82;
    std::stringstream expanded;
    creator::Snapshot restored;
    if(!creator::writeModel(expanded,e)||!creator::readModel(expanded,restored,bank)||
       restored.extra.layers.empty()||restored.extra.layers[0].primaryMaterial!=materials::count-1||
       restored.extra.layers[0].secondaryMaterial!=82)return 87;
    std::cout<<"Material catalog, rigid presets, silk/leather response, pinned cape and new material IDs passed\n";
}
