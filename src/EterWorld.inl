// EW imports always publish a fresh local slot after checking the payload.
constexpr auto surfaceKeys="format.terrain generation.seed clock creative health hunger xp food";
static void worldIn(const Document& d,const fs::path& path){
    int type;uint32_t seed;d.get("generation.type",type);d.get("generation.seed",seed);
    require(type>=0&&type<=4);worlds::Rules rules{worlds::Type(type),seed};
    std::string data=eter::join(d,surfaceKeys)+d.at("terrain.brushes")+"\n"+eter::join(d,"spawn.x spawn.y spawn.z")+
        d.at("player.vitals_mode_progression")+"\n"+d.at("npcs.status_templates")+"\n"+d.at("buildings")+"\nEDW_SUN_1 "+d.at("sun.offset")+"\n"+
        d.at("architecture")+"\n"+d.at("camp")+"\n";
    auto w=std::make_unique<World>(true,true);auto& terrain=*w->terrain;terrain.surfaceField.rules=rules;
    std::istringstream in(data);require(terrain.load(in));
    Vec pos;std::string tag;int gm;float speed;
    require(bool(in>>pos.x>>pos.y>>pos.z)&&lowpoly::dot(pos,pos)<1e9f&&terrain.surfaceField.inside(pos.x,pos.z));
    require(w->vitals.load(in)&&bool(in>>tag>>gm>>speed)&&tag=="EDW_MODE_1"&&gm>=1&&gm<=3&&speed>=1&&speed<=30);
    rpg::Progression progress;rpg::SpiritualCore spirit;status::State statusData;
    require(progress.load(in)&&spirit.load(in)&&adventure::loadActors(in,terrain,statusData));
    size_t count;require(bool(in>>tag>>count)&&tag=="EDW_TEMPLATES_1"&&count<=terrain.mobs.size());
    for(size_t j=0;j<count;++j){
        size_t id;std::string name;creator::Snapshot m;
        require(bool(in>>id>>std::quoted(name))&&id<terrain.mobs.size()&&creator::readModel(in,m,*identityCatalog));
    }
    building::Site site;double offset;architecture::Editor editor;camp::Camp campData;
    require(site.load(in)&&bool(in>>tag>>offset)&&tag=="EDW_SUN_1"&&std::isfinite(offset));
    require(editor.load(in,terrain)&&campData.load(in,terrain,editor));in>>std::ws;require(in.eof());
    adventure::Bag inventory;std::istringstream itemsIn(d.at("inventory"));require(inventory.load(itemsIn));
    tailor::Inventory wardrobe;std::istringstream clothes(d.at("tailoring"));require(wardrobe.read(clothes));
    auto root=titleScreen::root/"Worlds";auto stage=saves::fresh(libraryGameDirectory/"Documents"/"Import","world-");
    require(fs::create_directory(stage));
    try{
        eter::put(stage/"inventory.edw",d.at("inventory"));eter::put(stage/"world-surface.edw",data);
        eter::put(stage/"tailoring.edw",d.at("tailoring"));
        if(!d.at("fixtures").empty()){
            eter::put(stage/"fixtures.edw",d.at("fixtures"));fixtures::Layout check;require(check.load(stage/"fixtures.edw"));
        }
        auto dest=saves::fresh(root,"slot-");
        saves::record(stage,library::nameOf(path.stem())+" - "+library::nameOf(dest.filename()).substr(5),"",rules);
        fs::rename(stage,dest);
    }catch(...){std::error_code ec;fs::remove_all(stage,ec);throw;}
}
static void worldOut(Document& d,World& world,worlds::Rules rules,double offset){
    auto& t=*world.terrain;d.set("generation.type",int(rules.type));
    std::ostringstream out;require(t.save(out));std::istringstream surface(out.str());eter::split(d,surface,surfaceKeys);
    d.add("terrain.brushes",std::string(std::istreambuf_iterator<char>(surface),{}));
    d.set("spawn.x",world.player.x);d.set("spawn.y",world.player.y);d.set("spawn.z",world.player.z);
    out.str("");world.vitals.save(out);out<<"EDW_MODE_1 "<<(spectator?3:t.creative?2:1)<<' '<<world.flySpeed<<'\n';
    playerRpg.save(out);spiritual.save(out);d.add("player.vitals_mode_progression",out.str());
    out.str("");require(adventure::saveActors(out,t,playerStatus));out<<"EDW_TEMPLATES_1 "<<customNPCs.size()<<'\n';
    for(auto& [id,record]:customNPCs){out<<id<<' '<<std::quoted(record.first)<<'\n';require(creator::writeModel(out,record.second));}
    d.add("npcs.status_templates",out.str());d.set("sun.offset",offset);
    out.str("");require(buildingSite.save(out));d.add("buildings",out.str());
    out.str("");require(architect.save(out));d.add("architecture",out.str());
    out.str("");require(playerCamp.save(out));d.add("camp",out.str());
    out.str("");require(bag.save(out));d.add("inventory",out.str());
    out.str("");sewing.write(out);d.add("tailoring",out.str());
    d.add("fixtures",fs::exists(atelier::layoutPath)?eter::bytes(atelier::layoutPath):"");
}
