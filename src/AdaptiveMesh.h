#pragma once
#include "OriginalParts.h"
#include "CharacterWorkshop.h"
#include <set>
#include <numeric>
#include <type_traits>
#include <memory>

namespace edw::adaptive {
constexpr size_t noSurface=size_t(-1);
using Key=std::array<int,4>;
using Edge=std::pair<Key,Key>;
inline Key key(int joint,Vec p){return {joint,int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};}
template<class T> inline Vec absolute(const T& t,int i){return anatomy::rest(t.bone,t.points[i]);}
template<class T> inline Key corner(const T& t,int i){return key(lowpoly::vertexBone(t.bone,t.joints[i]),blank::mul(absolute(t,i),1.f/16));}
inline Edge edge(Key a,Key b){if(b<a)std::swap(a,b);return {a,b};}
inline int rank(const identity::Part& p,size_t slot){
    if(original::underwear(p))return 5;
    if(identity::armor(p)){
        if(slot==14||slot==15)return 60;
        if(slot==2||slot==10)return 50;
        return 40;
    }
    if(slot<=3)return 20+int(slot);
    return 70+int(slot);
}
inline bool skinnedCover(const identity::Part& p){
    return !p.replacesLegs&&p.fittedSlot>=0&&(p.fittedSlot<=2||(original::heraldic(p)&&p.fittedSlot==10));
}
struct Equipped{
    const identity::Part* part=nullptr;size_t slot=0,id=0;int side=0;bool under=false,mirrored=false;
    bool operator==(const Equipped&)const=default;
};
inline bool onSide(const Equipped& e,const lowpoly::Triangle& t){
    return !e.side||workshop::sideOf(identity::Triangle{t.bone,t.points,{}})==e.side;
}
inline bool coveredBy(const Equipped& e,const lowpoly::Triangle& t,float seam){
    return e.part&&skinnedCover(*e.part)&&onSide(e,t)&&original::covers(*e.part,t,false,seam);
}
inline bool staticRigid(const identity::Part& p,size_t slot){
    return p.fittedSlot<0&&!p.mpm&&!p.replacesLegs&&!original::necklace(p)&&!original::foreheadAccessory(p,slot)&&!original::hood(p,slot)&&
        slot!=3&&slot!=4&&slot!=6&&slot!=7&&slot!=13&&slot>=5;
}
inline bool restrainsChest(const identity::Part& p,size_t slot){return identity::armor(p)&&slot==0;}
inline bool restrainsGlutes(const identity::Part& p,size_t slot){
    return identity::armor(p)&&((slot==1&&!original::heraldic(p))||(slot==3&&original::heraldic(p)));
}
inline bool stableSurface(const Equipped& e){return e.part&&!e.mirrored&&e.part->fittedSlot>=0&&(e.slot<=2||e.slot==10||e.slot==14);}
// A multi-bone garment has one bind-space pivot. Keep its manual delta
// separate from body morphs and from the shared, unedited fitted mesh.
inline bool fittedLayer(const identity::Part& part,const creator::Layer& l){
    return !l.face&&!l.anchor&&!l.mirror&&!part.replacesLegs&&part.fittedSlot>=0&&part.fittedSlot<=2;
}
inline blank::Affine garmentEdit(const creator::Layer& l){
    Vec pivot{0,l.slot==0?26.8f:l.slot==2?2.f:lowpoly::waistY,0};
    Vec rot{l.rx,l.ry,-l.angle};
    blank::Affine a{blank::rotate({l.scale,0,0},rot),blank::rotate({0,l.scale,0},rot),blank::rotate({0,0,l.scale},rot),{}};
    a.t=blank::sub(blank::add(pivot,{16*l.x,16*l.y,-16*l.z}),blank::vector(a,pivot));
    return a;
}
inline Vec garmentDelta(const blank::Affine& a,Vec bind){
    return blank::mul(blank::sub(blank::point(a,bind),bind),1.f/16);
}
// A moved layer cannot reuse the previous skin mask. Cache a conservative
// interior separately so dragging it never rebuilds another layer's coverage.
struct AdjustedMask{
    struct Entry{
        const identity::Part* part;
        int side;
        std::array<float,7> edit;
        bool operator==(const Entry&)const=default;
    };
    const lowpoly::Mesh* source=nullptr;
    std::vector<Entry> entries;
    std::vector<unsigned char> skin;
    float seam=20;
    bool update(const lowpoly::Mesh& mesh,std::vector<Entry> next){
        if(source==&mesh&&entries==next)return false;
        if(source!=&mesh){source=&mesh;seam=original::inseamHeight(mesh);}
        entries=std::move(next);
        if(entries.empty()){bool changed=!skin.empty();skin.clear();return changed;}
        skin.assign(mesh.size(),0);
        for(auto& entry:entries){
            creator::Layer l;l.slot=entry.part->fittedSlot;
            auto& a=entry.edit;l.x=a[0];l.y=a[1];l.z=a[2];l.rx=a[3];l.ry=a[4];l.angle=a[5];l.scale=a[6];
            auto transform=garmentEdit(l);
            for(size_t i=0;i<mesh.size();++i){
                auto& face=mesh[i];
                if(skin[i]||!coveredBy({entry.part,l.slot,0,entry.side},face,seam))continue;
                bool safe=true;
                for(int k=0;k<3;++k){
                    Vec q=absolute(face,k);
                    auto shift=garmentDelta(transform,q);
                    float travel=std::sqrt(lowpoly::dot(shift,shift));
                    auto bounds=original::pattern(*entry.part,face.bone,q,seam);
                    float margin=std::min(q.y-bounds.lo,bounds.hi-q.y);
                    float clearance=original::clearance(*entry.part,q,false);
                    if(travel>clearance*.8f||margin<48*travel){safe=false;break;}
                }
                if(safe)skin[i]=1;
            }
        }
        return true;
    }
};
struct Coverage{
    const lowpoly::Mesh* body=nullptr;
    std::vector<Equipped> equipped;
    std::vector<unsigned char> skin;
    std::map<size_t,std::vector<float>> clearance;
    size_t epoch=0;
    bool update(const lowpoly::Mesh& source,std::vector<Equipped> items){
        if(body==&source&&equipped==items)return false;
        body=&source;equipped=std::move(items);++epoch;
        skin.assign(source.size(),0);clearance.clear();
        if(std::none_of(equipped.begin(),equipped.end(),[](const Equipped& e){return e.part&&skinnedCover(*e.part);}))return true;
        // Neighbourhood erosion leaves an unculled overlap at necklines,
        // cuffs and seams. Only the stable core of an upper piece hides clothing.
        // Both masks must use the same fitted inseam as the clipped shell.
        const bool needsSeam=std::any_of(equipped.begin(),equipped.end(),[](const Equipped& e){
            return e.part&&e.part->fittedSlot==1&&original::underwear(*e.part);
        });
        const float seam=needsSeam?original::inseamHeight(source):20.f;
        std::map<Edge,std::vector<size_t>> adjacent;
        for(size_t i=0;i<source.size();++i)for(int k=0;k<3;++k)
            adjacent[edge(corner(source[i],k),corner(source[i],(k+1)%3))].push_back(i);
        for(const auto& upper:equipped){
            if(!upper.part||!skinnedCover(*upper.part))continue;
            std::vector<unsigned char> cover(source.size(),0),core;
            for(size_t i=0;i<source.size();++i)if(coveredBy(upper,source[i],seam))skin[i]=cover[i]=1;
            if(!stableSurface(upper))continue;
            core=cover;
            for(auto& [e,faces]:adjacent){
                bool border=faces.size()!=2;
                for(auto f:faces)if(!cover[f])border=true;
                if(border)for(auto f:faces)core[f]=0;
            }
            for(const auto& lower:equipped){
                if(lower.id==upper.id||!stableSurface(lower)||rank(*lower.part,lower.slot)>=rank(*upper.part,upper.slot))continue;
                auto& limits=clearance[lower.id];if(limits.empty())limits.assign(source.size(),0.f);
                for(size_t i=0;i<source.size();++i)if(core[i]&&onSide(lower,source[i])&&original::covers(*lower.part,source[i],false,seam)){
                    float distance=100.f;
                    bool flexible=false;
                    for(auto v:source[i].points){
                        auto q=anatomy::rest(source[i].bone,v);
                        if(original::fabricFreedom(*upper.part,upper.slot,q)>.02f)flexible=true;
                        // Lower loose sleeves / trousers are pinned by fitted armor;
                        // other overlapping loose fabrics keep their hidden faces.
                        bool pinned=(lower.slot==1&&(upper.slot==1||upper.slot==2))||(lower.slot==0&&upper.slot==10);
                        if(original::fabricFreedom(*lower.part,lower.slot,q)>.02f&&!pinned)flexible=true;
                        float gap=original::clearance(*upper.part,q,upper.under);
                        if(upper.slot==2){if(q.y>original::bootTop(*upper.part)-.55f)flexible=true;gap=upper.under?.038f:.020f;}
                        distance=std::min(distance,gap);
                    }
                    if(!flexible)limits[i]=std::max(limits[i],distance-.003f);
                }
            }
        }
        return true;
    }
    bool hide(size_t id,const identity::Triangle& t)const{
        if(t.skinSource==noSurface||t.rigidDetail)return false;
        auto it=clearance.find(id);
        if(it==clearance.end()||t.skinSource>=it->second.size())return false;
        float limit=it->second[t.skinSource];if(limit<=0)return false;
        for(auto d:t.shellOffset)if(lowpoly::dot(d,d)>=limit*limit)return false;
        return true;
    }
};

inline std::array<int,6> surfaceMaterial(const lowpoly::Triangle& t){
    return {int(t.region),int(t.shade*4096),0,0,0};
}
inline std::array<int,6> surfaceMaterial(const identity::Triangle& t){
    return {int(t.channel),int(t.color.x*4096),int(t.color.y*4096),int(t.color.z*4096),int(t.rigidDetail),int(t.materialPreset)};
}
inline bool rigidDetail(const lowpoly::Triangle&){return false;}
inline bool rigidDetail(const identity::Triangle& t){return t.rigidDetail;}
inline bool sameMotion(const lowpoly::Triangle&,const lowpoly::Triangle&){return true;}
inline bool sameMotion(const identity::Triangle& a,const identity::Triangle& b){
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)if(corner(a,i)==corner(b,j)){
        auto d=blank::sub(a.shellOffset[i],b.shellOffset[j]);
        if(lowpoly::dot(d,d)>1.e-12f)return false;
    }
    return true;
}
// Shared bind-space fitted meshes. The active avatar keeps a shared
// reference; inactive LRU entries are bounded by triangle count.
struct FittedCache{
    using Mesh=std::vector<identity::Triangle>;
    struct Entry{std::shared_ptr<const Mesh> mesh;size_t used;};
    using K=std::tuple<const lowpoly::Mesh*,const identity::Part*,bool,bool,bool>;
    std::map<K,Entry> entries;size_t clock=0,triangles=0,hits=0,misses=0;
    std::shared_ptr<const Mesh> get(const identity::Part& part,const lowpoly::Mesh& body,bool under,bool hideRear=false,bool skirt=false){
        K k{&body,&part,under,hideRear,skirt};auto it=entries.find(k);
        if(it!=entries.end()){it->second.used=++clock;++hits;return it->second.mesh;}
        ++misses;
        auto mesh=std::make_shared<const Mesh>(original::fit(part,body,under,hideRear,skirt));triangles+=mesh->size();
        entries.emplace(k,Entry{mesh,++clock});
        while(triangles>400000&&entries.size()>1){
            auto oldest=std::min_element(entries.begin(),entries.end(),[](const auto& a,const auto& b){return a.second.used<b.second.used;});
            triangles-=oldest->second.mesh->size();entries.erase(oldest);
        }
        return mesh;
    }
};
struct Disjoint{
    std::vector<size_t> p;
    explicit Disjoint(size_t n):p(n){std::iota(p.begin(),p.end(),size_t(0));}
    size_t root(size_t i){while(p[i]!=i){p[i]=p[p[i]];i=p[i];}return i;}
    void join(size_t a,size_t b){a=root(a);b=root(b);if(a!=b)p[std::max(a,b)]=std::min(a,b);}
};
struct Plane{Vec n;float d;};
struct Volume{
    int bone=-1;
    Vec lo{},hi{};
    std::vector<Plane> planes;
    bool contains(Vec p,float margin)const{
        if(p.x<=lo.x+margin||p.x>=hi.x-margin||p.y<=lo.y+margin||p.y>=hi.y-margin||p.z<=lo.z+margin||p.z>=hi.z-margin)return false;
        for(auto& f:planes)if(lowpoly::dot(f.n,p)>=f.d-margin)return false;
        return true;
    }
    template<class T> bool hides(const T& t,float margin=.12f)const{
        if(t.bone!=bone||rigidDetail(t))return false;
        for(int i=0;i<3;++i)if(lowpoly::vertexBone(t.bone,t.joints[i])!=bone||!contains(absolute(t,i),margin))return false;
        return true;
    }
};
// Closed convex components are certified by topology and half-space tests.
// Open sheets, non-convex geometry, mixed bone weights and flexing assets
// are not eligible. A triangle inside a convex volume is fully contained.
template<class T> std::vector<Volume> volumes(const std::vector<T>& mesh){
    std::vector<Volume> out;if(mesh.empty()||mesh.size()>32000)return out;
    Disjoint sets(mesh.size());std::map<Edge,std::vector<size_t>> edges;
    for(size_t i=0;i<mesh.size();++i)for(int k=0;k<3;++k)edges[edge(corner(mesh[i],k),corner(mesh[i],(k+1)%3))].push_back(i);
    for(auto& [e,faces]:edges)for(size_t k=1;k<faces.size();++k)sets.join(faces[0],faces[k]);
    std::map<size_t,std::vector<size_t>> groups;
    for(size_t i=0;i<mesh.size();++i)groups[sets.root(i)].push_back(i);
    for(auto& [root,group]:groups){
        if(group.size()<4||group.size()>256)continue;
        Volume v;v.bone=mesh[group[0]].bone;v.lo={1.e6f,1.e6f,1.e6f};v.hi={-1.e6f,-1.e6f,-1.e6f};
        Vec center{};std::vector<Vec> vertices;bool valid=true;
        for(size_t i:group)for(int k=0;k<3;++k){
            const auto& t=mesh[i];auto p=absolute(t,k);
            if(t.bone!=v.bone||lowpoly::vertexBone(t.bone,t.joints[k])!=v.bone||rigidDetail(t)||edges[edge(corner(t,k),corner(t,(k+1)%3))].size()!=2)valid=false;
            vertices.push_back(p);center=blank::add(center,p);
            v.lo={std::min(v.lo.x,p.x),std::min(v.lo.y,p.y),std::min(v.lo.z,p.z)};
            v.hi={std::max(v.hi.x,p.x),std::max(v.hi.y,p.y),std::max(v.hi.z,p.z)};
        }
        if(!valid)continue;
        center=blank::mul(center,1.f/vertices.size());
        for(size_t i:group){
            auto& t=mesh[i];auto a=absolute(t,0),b=absolute(t,1),c=absolute(t,2);
            Vec n=lowpoly::cross(blank::sub(b,a),blank::sub(c,a));if(lowpoly::dot(n,n)<1.e-9f){valid=false;break;}
            n=lowpoly::unit(n);float d=lowpoly::dot(n,a);
            if(lowpoly::dot(n,center)>d){n=blank::mul(n,-1);d=-d;}
            if(d-lowpoly::dot(n,center)<.005f){valid=false;break;}
            for(auto p:vertices)if(lowpoly::dot(n,p)>d+.002f){valid=false;break;}
            if(!valid)break;
            bool duplicate=false;for(auto& f:v.planes)if(lowpoly::dot(n,f.n)>.99999f&&std::abs(d-f.d)<.002f){duplicate=true;break;}
            if(!duplicate)v.planes.push_back({n,d});
        }
        if(valid&&v.planes.size()>=4)out.push_back(std::move(v));
        if(out.size()>=128)break;
    }
    return out;
}
inline int chooseLod(float distance,int previous=-1){
    constexpr float limits[]={8,20,45,90};
    int lod=0;while(lod<4&&distance>=limits[lod])++lod;
    if(previous>=0&&previous<=4&&lod!=previous){
        if(lod>previous&&previous<4&&distance<limits[previous]+1.5f)return previous;
        if(lod<previous&&previous>0&&distance>limits[previous-1]-1.5f)return previous;
    }
    return lod;
}
struct Stats{size_t original=0,hidden=0,internal=0,lod=0,submitted=0,rebuilds=0,hits=0,actors=0,cull=0,proxy=0;
    void add(const Stats& b){original+=b.original;hidden+=b.hidden;internal+=b.internal;lod+=b.lod;submitted+=b.submitted;rebuilds+=b.rebuilds;hits+=b.hits;actors+=b.actors;cull+=b.cull;proxy+=b.proxy;}
};
struct Entry{size_t source=0,meshIndex=0;};
template<class T> struct Plan{
    const std::vector<T>* source=nullptr;size_t epoch=0,revision=0;int lod=-1;bool opaque=false,headLock=false;
    std::vector<Entry> active;
    std::vector<T> simplified;
    std::vector<std::array<size_t,3>> pointIds;
    size_t pointCount=0;
    struct PosedPoint{Vec q{},n{};bool ready=false;};
    std::vector<PosedPoint> scratch;
    auto& beginPose(){scratch.resize(pointCount);for(auto& v:scratch)v.ready=false;return scratch;}
    void preparePoints(){
        using PKey=std::array<int,16>;
        std::map<PKey,size_t> unique;
        pointIds.clear();pointIds.reserve(active.size());
        auto quant=[](float f){return int(std::lround(f*1000000));};
        for(auto& e:active){const auto& t=triangle(e);std::array<size_t,3> ids{};
            for(int i=0;i<3;++i){
                auto p=t.points[i];PKey k{t.bone,lowpoly::vertexBone(t.bone,t.joints[i]),quant(p.x),quant(p.y),quant(p.z)};
                if constexpr(std::is_same_v<T,identity::Triangle>){
                    auto d=t.shellOffset[i];k[5]=quant(d.x);k[6]=quant(d.y);k[7]=quant(d.z);k[8]=t.rigidDetail?1:0;
                    if(t.rigidDetail){k[9]=quant(t.detailAnchor.x);k[10]=quant(t.detailAnchor.y);k[11]=quant(t.detailAnchor.z);}
                }else {auto n=t.normals[i];k[5]=quant(n.x);k[6]=quant(n.y);k[7]=quant(n.z);}
                auto [it,added]=unique.emplace(k,unique.size());ids[i]=it->second;
            }pointIds.push_back(ids);
        }pointCount=unique.size();
    }
    Stats stats{};
    void invalidate(){source=nullptr;}
    const T& triangle(const Entry& e)const{return lod>0?simplified[e.meshIndex]:(*source)[e.source];}
    template<class Hidden> bool update(const std::vector<T>& mesh,size_t e,size_t rev,int level,bool solid,Hidden hidden,bool lockHead=false){
        if(source==&mesh&&epoch==e&&revision==rev&&lod==level&&opaque==solid&&headLock==lockHead)return false;
        source=&mesh;epoch=e;revision=rev;lod=level;opaque=solid;headLock=lockHead;active.clear();simplified.clear();stats={};stats.original=mesh.size();
        std::vector<size_t> visible;visible.reserve(mesh.size());
        for(size_t i=0;i<mesh.size();++i)if(hidden(i,mesh[i]))++stats.hidden;else visible.push_back(i);
        // Exact coincident opaque internal faces: only cancel opposing pairs
        // if all three edges belong to two closed sheets. Two-sided hair is kept.
        std::map<Edge,int> degree;
        std::map<std::array<Key,3>,std::vector<size_t>> faces;
        for(auto i:visible){const auto& t=mesh[i];std::array<Key,3> k{corner(t,0),corner(t,1),corner(t,2)};
            for(int j=0;j<3;++j)++degree[edge(k[j],k[(j+1)%3])];
            std::sort(k.begin(),k.end());faces[k].push_back(i);
        }
        std::set<size_t> removed;
        for(auto& [k,group]:faces)if(group.size()==2){
            auto a=group[0],b=group[1];auto& t=mesh[a];auto& u=mesh[b];
            Vec n=lowpoly::cross(blank::sub(absolute(t,1),absolute(t,0)),blank::sub(absolute(t,2),absolute(t,0)));
            Vec m=lowpoly::cross(blank::sub(absolute(u,1),absolute(u,0)),blank::sub(absolute(u,2),absolute(u,0)));
            if(lowpoly::dot(n,m)>0&&surfaceMaterial(t)==surfaceMaterial(u)&&sameMotion(t,u)&&!rigidDetail(t)&&!rigidDetail(u))removed.insert(b);
            else if(solid&&lowpoly::dot(n,m)<0&&degree[edge(k[0],k[1])]>=4&&degree[edge(k[1],k[2])]>=4&&degree[edge(k[2],k[0])]>=4&&!rigidDetail(t)&&!rigidDetail(u)){removed.insert(a);removed.insert(b);}
        }
        std::vector<Volume> inner;if(solid)inner=volumes(mesh);
        std::vector<size_t> kept;kept.reserve(visible.size());
        for(auto i:visible){
            bool skip=removed.count(i)!=0;
            if(!skip)for(auto& v:inner)if(v.hides(mesh[i])){skip=true;break;}
            if(skip)++stats.internal;else kept.push_back(i);
        }
        if(level<=0){for(auto i:kept)active.push_back({i,0});stats.submitted=active.size();preparePoints();return true;}
        // Edge-connected vertex clustering, never sampling away triangles.
        // Lock all boundaries, UV/material transitions, bones and rigid gems.
        struct Node{Key key;Vec p,offset;bool locked=false;};
        std::map<Key,size_t> ids;std::vector<Node> nodes;std::vector<std::array<size_t,3>> corners;
        std::map<std::pair<size_t,size_t>,std::vector<size_t>> links;
        for(size_t f=0;f<kept.size();++f){auto& t=mesh[kept[f]];std::array<size_t,3> ix{};
            for(int j=0;j<3;++j){auto k=corner(t,j);auto it=ids.find(k);
                if(it==ids.end()){ix[j]=nodes.size();ids.emplace(k,ix[j]);nodes.push_back({k,absolute(t,j),{},false});
                    if constexpr(std::is_same_v<T,identity::Triangle>)nodes[ix[j]].offset=t.shellOffset[j];}else {ix[j]=it->second;
                    if constexpr(std::is_same_v<T,identity::Triangle>){auto d=blank::sub(nodes[ix[j]].offset,t.shellOffset[j]);if(lowpoly::dot(d,d)>1.e-10f)nodes[ix[j]].locked=true;}
                }
                if(rigidDetail(t)||(lockHead&&t.bone==10)||lowpoly::vertexBone(t.bone,t.joints[j])!=t.bone)nodes[ix[j]].locked=true;
            }
            for(int j=0;j<3;++j){auto a=ix[j],b=ix[(j+1)%3];if(a>b)std::swap(a,b);links[{a,b}].push_back(f);}
            corners.push_back(ix);
        }
        for(auto& [pair,fs]:links){bool seam=fs.size()!=2||nodes[pair.first].key[0]!=nodes[pair.second].key[0];
            if(fs.size()==2&&surfaceMaterial(mesh[kept[fs[0]]])!=surfaceMaterial(mesh[kept[fs[1]]]))seam=true;
            if(seam)nodes[pair.first].locked=nodes[pair.second].locked=true;
        }
        float cell=level==1?.23f:level==2?.45f:.80f;
        auto bucket=[&](const Node& n){return std::array<int,4>{n.key[0],int(std::floor(n.p.x/cell)),int(std::floor(n.p.y/cell)),int(std::floor(n.p.z/cell))};};
        Disjoint cluster(nodes.size());
        for(auto& [pair,fs]:links){auto a=pair.first,b=pair.second;if(!nodes[a].locked&&!nodes[b].locked&&bucket(nodes[a])==bucket(nodes[b]))cluster.join(a,b);}
        // If a cluster reverses a visible triangle, keep that cluster's
        // original vertices. This prevents folds and silhouette holes.
        std::set<size_t> rejected;
        auto mapped=[&](size_t i){auto r=cluster.root(i);return rejected.count(r)?i:r;};
        for(int pass=0;pass<6;++pass){
            size_t old=rejected.size();
            for(auto& x:corners){
                Vec a=nodes[x[0]].p,b=nodes[x[1]].p,c=nodes[x[2]].p;
                Vec A=nodes[mapped(x[0])].p,B=nodes[mapped(x[1])].p,C=nodes[mapped(x[2])].p;
                Vec n=lowpoly::cross(blank::sub(b,a),blank::sub(c,a)),m=lowpoly::cross(blank::sub(B,A),blank::sub(C,A));
                if(lowpoly::dot(m,m)>1.e-9f&&lowpoly::dot(n,m)<=0)for(auto j:x)rejected.insert(cluster.root(j));
            }
            if(rejected.size()==old)break;
            if(pass==5)for(size_t j=0;j<nodes.size();++j)rejected.insert(cluster.root(j));
        }
        for(size_t f=0;f<kept.size();++f){
            const auto& x=corners[f];auto a=mapped(x[0]),b=mapped(x[1]),c=mapped(x[2]);
            if(a==b||b==c||a==c){++stats.lod;continue;}
            T t=mesh[kept[f]];std::array<size_t,3> ix{a,b,c};
            // Do not collapse across an original skin/material seam.
            for(int j=0;j<3;++j){
                t.points[j]=anatomy::local(t.bone,nodes[ix[j]].p);
                if constexpr(std::is_same_v<T,identity::Triangle>)if(ix[j]!=x[j])t.shellOffset[j]=nodes[ix[j]].offset;
            }
            active.push_back({kept[f],simplified.size()});simplified.push_back(t);
        }
        stats.submitted=active.size();preparePoints();return true;
    }
};
}
