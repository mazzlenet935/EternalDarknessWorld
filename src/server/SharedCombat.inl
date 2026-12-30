    std::unique_ptr<edw::World> arena;
    uint64_t lastAI=0;
    size_t appliedEdits=0;
    bool live(const Player& p,uint64_t now)const{
        return p.session&&p.seen&&now-p.seen<1500&&p.hp>0&&!p.immune;
    }
    bool actorsLoaded=false;
    bool saveActors()try{
        if(!actorsLoaded||!arena||world.directory().empty())return true;
        std::ostringstream out;out<<std::setprecision(9);
        if(!edw::adventure::saveActors(out,*arena->terrain,{}))return false;
        edw::accounts::replace(world.directory()/"Entities"/"npcs.edw",out.str());
        return true;
    }catch(...){return false;}
    void prepare(){
        if(!arena){
            arena=std::make_unique<edw::World>(true,true);
            auto& t=*arena->terrain;
            std::filesystem::create_directories(world.directory()/"Entities");
            std::filesystem::create_directories(world.directory()/"Players");
            std::filesystem::create_directories(world.directory()/"Inventories");
            auto file=world.directory()/"Entities"/"npcs.edw";
            if(std::filesystem::exists(file)){
                edw::status::State ignored;std::ifstream input(file);
                if(!edw::adventure::loadActors(input,t,ignored)||t.mobs.size()!=6)throw std::runtime_error("NPC data");
            }else for(int i=0;i<6;i++){
                float a=i*6.2831853f/6,r=i<3?12.f:23.f,x=std::cos(a)*r,z=std::sin(a)*r;
                t.mobs.push_back({x,t.floorBelow(x,edw::voxel::Top,z),z,a,20,uint8_t(i<3?0:3)});
                if(i<3?!spawnNpcs:!spawnMonsters)t.mobs.back().hp=0;
            }
            world.layout.append(t);actorsLoaded=true;
            if(!saveActors())throw std::runtime_error("NPC save");
        }
        auto& changes=world.changes();
        while(appliedEdits<changes.size()){
            auto& b=changes[appliedEdits++];
            arena->terrain->surfaceField.carve({b[0],b[1],b[2]},b[3]);
        }
    }
    void hurt(ENetHost* host,size_t slot,int source,float amount){
        auto& target=players[slot];
        if(source>=0)broadcast(host,"FIGHT "+std::to_string(target.session)+" 0 "+std::to_string(source));
        target.hp=std::max(0.f,target.hp-amount);
        send(host->peers+slot,"HURT "+std::to_string(source)+" "+std::to_string(amount));
    }
    void attack(ENetHost* host,size_t slot,const std::string& msg){
        auto& p=players[slot];auto now=millis();
        if(!p.seen||now-p.seen>=1500||p.hp<=0)return;
        int magic;float yaw,pitch,charge;
        std::istringstream in(msg.substr(6));
        if(!(in>>magic>>yaw>>pitch>>charge)||!std::isfinite(yaw)||!std::isfinite(pitch)||
           !(charge>=0&&charge<=1)||std::abs(pitch)>1.58f||(magic<0||magic>2))return;
        auto& a=p.record.pos;
        if(magic){
            int side=1;in>>side;
            auto& shown=p.lastOrb[side<0?0:1];
            if(shown&&now-shown<120)return;
            shown=now;
            std::ostringstream out;
            out<<a[0]<<' '<<a[1]<<' '<<a[2]<<' '<<yaw<<' '<<pitch<<' '<<charge<<' '<<(side<0?-1:1);
            p.shared.publish(edw::net::features::channel("CAST"),p.session,out.str(),now,
                [&](const auto& packet){broadcast(host,packet);});
        }
        // Visual replication is per hand. Damage retains the shared cooldown.
        if(magic==2||!live(p,now)||now-p.lastAttack<attackCooldownMs)return;
        p.lastAttack=now;prepare();
        auto& mobs=arena->terrain->mobs;
        arena->player={a[0],a[1],a[2]};
        const auto count=mobs.size();
        std::vector<size_t> slots;
        if(pvp)for(size_t j=0;j<players.size();++j)if(j!=slot&&live(players[j],now)){
            auto& b=players[j].record.pos;
            mobs.push_back({b[0],b[1],b[2],0,players[j].hp});slots.push_back(j);
        }
        int index=edw::fluid::hitTarget(*arena,magic!=0,yaw,pitch,charge);
        mobs.resize(count);
        if(index<0)return;
        float amount=(magic?4.f:2.f)*(1+1.2f*charge);
        if(size_t(index)>=count){
            broadcast(host,"FIGHT "+std::to_string(p.session)+" "+std::to_string(players[slots[index-count]].session)+" -1");
            hurt(host,slots[index-count],-1,amount*float(pvpDamagePercent)/100.f);
        }else{
            broadcast(host,"FIGHT "+std::to_string(p.session)+" 0 "+std::to_string(index));
            auto& m=mobs[index];
            m.angry=true;m.hp=std::max(0.f,m.hp-amount);
            if(!m.hp)send(host->peers+slot,"DEFEAT "+std::to_string(index));
        }
    }
    void simulate(ENetHost* host,uint64_t now){
        if(now-lastAI<100)return;
        lastAI=now;
        if(std::none_of(players.begin(),players.end(),[](auto& p){return p.session!=0;}))return;
        prepare();
        auto& t=*arena->terrain;
        size_t selected=players.size();
        auto target=[&](size_t i){
            auto& m=t.mobs[i];float dist=1e6f;edw::Vec pos{1000,1000,1000};
            selected=players.size();
            for(size_t j=0;j<players.size();++j)if(live(players[j],now)){
                auto& b=players[j].record.pos;
                float d=std::hypot(b[0]-m.x,b[2]-m.z);
                if(d<dist&&std::abs(b[1]-m.y)<4){dist=d;selected=j;pos={b[0],b[1],b[2]};}
            }
            return pos;
        };
        edw::adventure::updateMobs(t,{},.1f,false,0,1,[&](size_t i,float damage){
            if(selected<players.size())hurt(host,selected,int(i),damage*npcDamagePercent/100.f);
        },{},{},target);
        std::string packet="MOBS ";
        for(auto& m:t.mobs){
            if(m.kind==3?!spawnMonsters:!spawnNpcs){m.hp=0;m.respawn=0;}
            float data[]={m.x,m.y,m.z,m.yaw,m.hp,m.attack,m.motion,m.run,m.gait,float(m.angry)};
            packet.append(reinterpret_cast<const char*>(data),sizeof data);
        }
        for(size_t j=0;j<players.size();++j)if(players[j].session){
            auto q=enet_packet_create(packet.data(),packet.size(),0);
            if(q&&enet_peer_send(host->peers+j,1,q)!=0)enet_packet_destroy(q);
        }
    }
