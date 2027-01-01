#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <memory>
#include <array>
#include "VoxelWorld.h"
#include "FluidMotion.h"
#include "PlayerVitals.h"
namespace edw {
struct Vec { float x{},y{},z{}; };
struct Box { Vec p, size; };
inline float ground(float x,float z) { return .17f*std::sin(x*.31f)*std::sin(z*.25f); }
struct Input { float forward{}, side{}, yaw{}; bool sprint{}, jump{}; float pitch{}; bool leftAim{},rightAim{},crouch{},roll{},dodge{},cast{},attack{},holdLeft{},holdRight{},spellLeft{},spellRight{},peaceful{},blockLeft{},blockRight{}; };
struct World {
    Vec player{0,0,0}; float vy{}, facing{}, walk{}, magic{}, slash{};
    bool grounded=true;
    bool combatMode=false;
    static constexpr float Gravity=13.5f,JumpHeight=2.2f;
    bool airJumpUsed=false,jumpWasDown=false,jumpChain=false;
    float jumpOriginY=0;
    static constexpr float prepDuration=.10f;
    float windup=0;
    float takeoffBlend()const{return windup>0?std::min(1.f,(prepDuration-windup)*16.f):0.f;}
    bool prepareJump(bool pressed,bool allowed,float dt){
        if(!allowed||flying||evading()){windup=0;return false;}
        if(!grounded){windup=0;return pressed;}
        if(pressed&&windup<=0)windup=prepDuration;
        if(windup<=0)return false;
        windup=std::max(0.f,windup-dt);
        return windup<=0;
    }
    void resetJump(){windup=0;vy=0;grounded=true;airJumpUsed=jumpWasDown=jumpChain=false;vx=vz=0;evasion=fluid::Evasion::None;actionTime=actionCooldown=0;actionBlend=lowProfile=crouchBlend=landingBlend=0;feet={};leftAttack.cancel();rightAttack.cancel();magic=slash=0;}
    float gaitPhase{}, motionBlend{}, runBlend{}, airBlend{}, airTime{}, aimYaw{},aimPitch{},leftArm{},rightArm{},motionTime{};
    std::vector<Box> obstacles;
    std::unique_ptr<voxel::Terrain> terrain;
    bool flying=false;float flySpeed=5.f;float movementMultiplier=1.f;
    float crouchBlend{},vx{},vz{},localForward{},localSide{},landingBlend{};
    fluid::Evasion evasion=fluid::Evasion::None;
    float actionTime{},actionCooldown{},actionX{},actionZ{},actionBlend{};
    bool crouchWasDown=false,rollWasDown=false,dodgeWasDown=false;
    fluid::Attack leftAttack,rightAttack;
    PlayerVitals vitals;
    bool insufficientMana=false,insufficientEnergy=false;
    bool leftImpact=false,rightImpact=false;
    struct Foot{Vec anchor{},start{},target{},point{};bool ready=false,stance=false;};
    std::array<Foot,2> feet{};
    float actionProgress()const{return evasion==fluid::Evasion::None?0.f:std::clamp(actionTime/fluid::duration(evasion),0.f,1.f);}
    bool evading()const{return evasion!=fluid::Evasion::None;}
    bool invulnerable()const{return (evasion==fluid::Evasion::Roll||evasion==fluid::Evasion::Dodge)&&actionProgress()>.10f&&actionProgress()<.72f;}
    float lowProfile{};
    struct Support {float y;Vec up;bool hit;};
    // Vertical ray from above an ankle. Choose the nearest walkable surface
    // inside one step, including individual stair treads and rotated platforms.
    static Support footRay(const voxel::Terrain& t,float x,float z,float reference,float above=.38f,float below=.46f){
        const float top=reference+above,bottom=reference-below;
        Support result{bottom,{0,1,0},false};
        if(t.smooth){
            t.surfaceField.nearby(x,z,.0005f,bottom,top,[&](const surfaceworld::Triangle& face){
                const auto& p=face.p;
                auto e=p[1]-p[0],f=p[2]-p[0];
                auto n=surfaceworld::cross(e,f);
                if(n.y<=1.e-9f)return false;
                float a=((z-p[0].z)*f.x-(x-p[0].x)*f.z)/n.y;
                float b=(e.z*(x-p[0].x)-e.x*(z-p[0].z))/n.y;
                if(a<-.0001f||b<-.0001f||a+b>1.0001f)return false;
                float y=p[0].y+e.y*a+f.y*b;
                if(y>top||y<result.y)return false;
                n=surfaceworld::unit(n);
                if(n.y>.55f)result={y,{n.x,n.y,n.z},true};
                return false;
            });
        }else{
            float y=t.floorBelow(x,top,z);
            if(y>=bottom&&y<=top)result={y,{0,1,0},true};
        }
        for(auto& box:t.dynamicBoxes){
            float y=box.y+box.h;
            if(y>top||y<result.y)continue;
            float dx=x-box.x,dz=z-box.z,c=std::cos(box.yaw),s=std::sin(box.yaw);
            if(std::abs(dx*c-dz*s)<=box.w*.5f&&std::abs(dx*s+dz*c)<=box.d*.5f)
                result={y,{0,1,0},true};
        }
        return result;
    }
    Support centerRay()const{
        // The ball can touch a walkable incline above the point under its axis.
        return footRay(*terrain,player.x,player.z,player.y,.325f,.26f);
    }
    void resolveRim(float dt){
        if(!grounded||flying||!terrain->smooth||centerRay().hit)return;
        // Only the rim is touching. Find the free side, including steep faces
        // rejected by the walkable-normal filter. Never bypass wall collisions.
        grounded=false;
        float dx=0,dz=0;
        for(int i=0;i<12;++i){
            float a=i*.523598776f,c=std::cos(a),s=std::sin(a);
            if(!collides(player.x+c*.065f,player.y-.003f,player.z+s*.065f)){
                dx+=c;dz+=s;
            }
        }
        float length=std::hypot(dx,dz);
        if(length<.01f){
            for(int i=0;i<12;++i){
                float a=i*.523598776f,c=std::cos(a),s=std::sin(a);
                if(footRay(*terrain,player.x+c*.21f,player.z+s*.21f,player.y,.325f,.26f).hit){
                    dx-=c;dz-=s;
                }
            }
            length=std::hypot(dx,dz);
        }
        if(length<.01f)return;
        // Carry inertia through the short gaps between rim contacts. The
        // regular swept movement resolves the displacement on the next tick.
        dx/=length;dz/=length;
        float speed=vx*dx+vz*dz;
        if(speed<-.05f)return;
        float push=std::max(0.f,std::min(1.65f,std::max(.48f,speed)+32.f*dt)-speed);
        vx+=dx*push;vz+=dz*push;
    }
    float surface(float x,float z,float reference)const{
        if(!terrain)return ground(x,z);
        if(terrain->smooth){
            auto hit=footRay(*terrain,x,z,reference);
            return hit.hit?hit.y:reference;
        }
        for(float y=reference+.30f;y>=reference-.60f;y-=1.f/32)
            if(terrain->solidAt(x,y,z)&&!terrain->solidAt(x,y+.035f,z))return y+.032f;
        return reference;
    }
    void updateFeet(float dt,float speed){
        if(!grounded||flying||evading()){feet={};return;}
        float cy=std::cos(facing),sy=std::sin(facing);
        for(int i=0;i<2;++i){
            auto& foot=feet[i];float x=i?.085f:-.085f;
            Vec home{player.x+x*cy,player.y,player.z-x*sy};
            float phase=std::fmod(gaitPhase+i*.5f,1.f);bool stance=phase<.58f;
            if(!foot.ready){foot.ready=true;foot.anchor=foot.start=foot.target=foot.point=home;foot.point.y=foot.anchor.y=surface(home.x,home.z,player.y);foot.stance=stance;}
            if(speed<.10f){
                foot.point.x=fluid::approach(foot.point.x,home.x,14,dt);foot.point.z=fluid::approach(foot.point.z,home.z,14,dt);
                foot.point.y=fluid::approach(foot.point.y,surface(foot.point.x,foot.point.z,player.y),18,dt);
                foot.anchor=foot.start=foot.target=foot.point;foot.stance=stance;continue;
            }
            float reach=(.22f+.13f*runBlend)*(1.f-.43f*crouchBlend);
            Vec ahead{home.x+vx/std::max(speed,.1f)*reach,player.y,home.z+vz/std::max(speed,.1f)*reach};
            ahead.y=surface(ahead.x,ahead.z,player.y);
            if(stance){
                if(!foot.stance)foot.anchor=foot.point=foot.target;
                // Keep the contact fixed in world coordinates until toe-off, unless turning would overextend the leg.
                if(std::hypot(foot.anchor.x-home.x,foot.anchor.z-home.z)>.48f){foot.anchor.x=fluid::approach(foot.anchor.x,home.x,18,dt);foot.anchor.z=fluid::approach(foot.anchor.z,home.z,18,dt);}
                foot.anchor.y=fluid::approach(foot.anchor.y,surface(foot.anchor.x,foot.anchor.z,player.y),22,dt);
                foot.point=foot.anchor;
            }else{
                if(foot.stance)foot.start=foot.point;
                foot.target=ahead;float t=(phase-.58f)/.42f,b=fluid::smooth(t);
                foot.point={foot.start.x+(ahead.x-foot.start.x)*b,foot.start.y+(ahead.y-foot.start.y)*b+std::sin(3.14159265f*t)*(.12f+.08f*runBlend),foot.start.z+(ahead.z-foot.start.z)*b};
            }
            foot.stance=stance;
        }
    }
    static constexpr float StandingHeight=1.69f,CrouchingHeight=1.22f;
    static float heightAt(float blend){return StandingHeight+(CrouchingHeight-StandingHeight)*blend;}
    float bodyHeight()const{return heightAt(crouchBlend)-lowProfile;}
    World(bool voxels=false,bool smoothWorld=false) {
        if(voxels){terrain=std::make_unique<voxel::Terrain>();if(smoothWorld)terrain->generateSmooth();else terrain->generate();player={.5f,5.f,.5f};return;}
        for(int i=0;i<7;++i) {
            float z=6.f+i*3.1f;
            obstacles.push_back({{-4.2f,0,z},{1.15f,3.2f,1.15f}});
            obstacles.push_back({{4.2f,0,z},{1.15f,3.2f,1.15f}});
        }
        obstacles.push_back({{0,0,28},{8,3,1.2f}});
        obstacles.push_back({{-6,0,13},{2,1.1f,2}});
        obstacles.push_back({{7,0,20},{2.3f,1.4f,2}});
        player.y=ground(0,0);
    }
    bool collides(float x,float y,float z,float height=-1.f)const {
        if(height<0)height=bodyHeight();
        if(!terrain)return false;
        for(auto& b:terrain->dynamicBoxes)if(voxel::intersects(b,x,y+.015f,z,.31f,height-.015f))return true;
        if(terrain->smooth)return terrain->surfaceField.capsule(x,y,z,.31f,height);
        int x0=int(std::floor(x-.31f)),x1=int(std::floor(x+.31f-.001f)),y0=int(std::floor(y+.015f)),y1=int(std::floor(y+height)),z0=int(std::floor(z-.31f)),z1=int(std::floor(z+.31f-.001f));
        for(int a=x0;a<=x1;++a)for(int b=y0;b<=y1;++b)for(int c=z0;c<=z1;++c){
            voxel::I p{a,b,c};if(a<voxel::Min||a>=voxel::Max||c<voxel::Min||c>=voxel::Max||b<voxel::Bottom)return true;
            if(!voxel::solid(terrain->get(p)))continue;auto it=terrain->matter.find(p);if(it==terrain->matter.end()){
                if(voxel::intersects({a+.5f,float(b),c+.5f,1,1,1,0},x,y+.015f,z,.31f,height-.015f))return true;
                continue;
            }
            auto lo=[](float q,int n){return std::clamp(int(std::floor((q-n)*16)),0,15);};
            for(int i=lo(x-.31f,a);i<=lo(x+.31f-.001f,a);++i)for(int j=lo(y+.015f,b);j<=lo(y+height,b);++j)for(int k=lo(z-.31f,c);k<=lo(z+.31f-.001f,c);++k)
                if(it->second.test(voxel::idx(i,j,k))&&voxel::intersects({a+(i+.5f)/16,b+j/16.f,c+(k+.5f)/16,.0625f,.0625f,.0625f,0},x,y+.015f,z,.31f,height-.015f))return true;
        }
        return false;
    }
    bool blocked(float x,float z) const {
        if(terrain&&terrain->smooth)return !terrain->surfaceField.inside(x,z,.34f)||(!flying&&collides(x,player.y,z));
        if(terrain)return x<voxel::Min+.34f||x>=voxel::Max-.34f||z<voxel::Min+.34f||z>=voxel::Max-.34f||(!flying&&collides(x,player.y,z));
        if(std::abs(x)>39 || std::abs(z)>39) return true;
        for(auto& b:obstacles)
            if(std::abs(x-b.p.x)<b.size.x*.5f+.34f &&
               std::abs(z-b.p.z)<b.size.z*.5f+.34f &&
               player.y<b.p.y+b.size.y-.03f &&
               player.y+bodyHeight()>b.p.y) return true;
        return false;
    }
    void step(Input in,float dt) {
        dt=std::clamp(dt,0.f,.05f);
        vitals.tick(dt);insufficientMana=insufficientEnergy=false;
        float f=in.forward,s=in.side,len=std::sqrt(f*f+s*s);
        if(len>1){f/=len;s/=len;}
        float dx=std::sin(in.yaw)*f+std::cos(in.yaw)*s;
        float dz=std::cos(in.yaw)*f-std::sin(in.yaw)*s;
        // Ctrl lowers the body gradually; never stand up into a ceiling.
        actionCooldown=std::max(0.f,actionCooldown-dt);
        bool rollPress=in.roll&&!rollWasDown,slidePress=in.dodge&&!dodgeWasDown;
        rollWasDown=in.roll;dodgeWasDown=in.dodge;crouchWasDown=in.crouch;
        if(flying||!grounded){evasion=fluid::Evasion::None;actionTime=0;}
        if(!evading()&&grounded&&!flying&&actionCooldown<=0){
            if(rollPress){
                if(vitals.spendEnergy(15.f))evasion=fluid::Evasion::Roll;else insufficientEnergy=true;
            }else if(slidePress&&in.sprint&&std::hypot(vx,vz)>4.5f&&len>.05f){
                if(vitals.spendEnergy(12.f))evasion=fluid::Evasion::Slide;else insufficientEnergy=true;
            }
            if(evading()){
                actionTime=0;actionCooldown=fluid::duration(evasion)+.24f;
                float n=std::hypot(dx,dz);
                if(n>.01f){actionX=dx/n;actionZ=dz/n;}
                else if(evasion==fluid::Evasion::Roll){actionX=-std::sin(in.yaw);actionZ=-std::cos(in.yaw);}
                else{actionX=std::sin(facing);actionZ=std::cos(facing);}
                
            }
        }
        float desired=((in.crouch&&!flying)||evasion==fluid::Evasion::Roll||evasion==fluid::Evasion::Slide)?1.f:0.f;
        float lowTarget=evasion==fluid::Evasion::Roll?.30f:evasion==fluid::Evasion::Slide?.22f:0.f;
        float nextLow=fluid::approach(lowProfile,lowTarget,24,dt);
        if(nextLow<.002f)nextLow=0;
        if(nextLow>=lowProfile||flying||!collides(player.x,player.y,player.z,heightAt(crouchBlend)-nextLow))lowProfile=nextLow;
        actionBlend=fluid::approach(actionBlend,evading()?1.f:0.f,20,dt);
        float nextCrouch=crouchBlend+(desired-crouchBlend)*(1.f-std::exp(-15.f*dt));
        if(std::abs(nextCrouch-desired)<.005f)nextCrouch=desired;
        // Keep the crouched pose until the entire upright capsule clears the ceiling.
        if(flying||nextCrouch>=crouchBlend||!collides(player.x,player.y,player.z,StandingHeight-lowProfile))
            crouchBlend=nextCrouch;
        bool sprint=in.sprint&&crouchBlend<.01f&&!in.crouch&&vitals.canSprint();
        if(sprint&&len>.05f&&!flying&&!evading()&&!vitals.spendEnergy(10.f*dt)){vitals.exhausted=true;sprint=false;}
        
        constexpr float walkSpeed=3.4f,runSpeed=walkSpeed*2.30f;
        float speed=flying?flySpeed*(in.sprint?1.6f:1.f):(sprint?runSpeed:walkSpeed)*(1.f-.53f*crouchBlend)*movementMultiplier;
        bool allowAttack=!evading()&&!flying&&!in.peaceful;
        // Reserve in-flight costs until impact. Reject a held cast once it
        // crosses the quick-tap window without enough Chi for full charge.
        auto reserved=[](const fluid::Attack& a){
            return a.active()&&a.spell&&!a.impacted?PlayerVitals::orbCost(a.charging&&a.charge>0?1.f:a.charge):0.f;
        };
        auto hand=[&](fluid::Attack& a,const fluid::Attack& other,bool request,bool held,bool spell,bool blocked){
            if(!a.active()&&a.pendingTap>0){
                if(!spell||!allowAttack||blocked)a.cancel();
                else if(held){
                    a.pendingTap+=dt;
                    if(a.pendingTap>.16f){a.pendingTap=0;insufficientMana=true;}
                    return false;
                }else{a.pendingTap=0;request=true;}
            }
            if(allowAttack&&!blocked&&(a.active()?a.spell:spell)&&(!a.active()||!a.impacted)&&(a.active()||request||held)){
                float freeChi=vitals.mana-reserved(other);
                if(!a.active()&&held&&!a.previousHeld&&vitals.orbVisible()&&freeChi>=10.f&&freeChi<24.f){
                    a.pendingTap=dt;a.previousHeld=true;return false;
                }
                bool charging=(a.charging||!a.active())&&(a.active()?a.heldTime:0.f)+dt>.16f;
                float cost=PlayerVitals::orbCost(charging?1.f:a.active()?a.charge:0.f);
                if(!vitals.orbVisible()||vitals.mana+.001f<cost+reserved(other)){
                    if(a.active()||request||!a.previousHeld)insufficientMana=true;
                    a.cancel();a.previousHeld=held;return false;
                }
            }
            if(!a.step(request,held,spell,allowAttack&&!blocked,in.yaw,in.pitch,dt))return false;
            if(a.spell){
                if(vitals.spendMana(PlayerVitals::orbCost(a.charge)))return true;
                insufficientMana=true;a.cancel();a.previousHeld=held;
            }else{
                if(vitals.spendEnergy(5.f+8.f*a.charge))return true;
                insufficientEnergy=true;
            }
            return false;
        };
        leftImpact=hand(leftAttack,rightAttack,in.cast,in.holdLeft,in.spellLeft,in.blockLeft);
        rightImpact=hand(rightAttack,leftAttack,in.attack,in.holdRight,in.spellRight,in.blockRight);
        if(leftAttack.active()||rightAttack.active())speed*=.60f;
        float desiredX=dx*speed,desiredZ=dz*speed;
        if(evading()){
            float impulse=fluid::actionSpeed(evasion,actionProgress());
            vx=actionX*impulse;vz=actionZ*impulse;
            if(evasion==fluid::Evasion::Roll||evasion==fluid::Evasion::Slide)
                facing+=std::remainder(std::atan2(actionX,actionZ)-facing,6.2831853f)*(1.f-std::exp(-32.f*dt));
        }else{
            float accel=flying?24.f:grounded?(len>.01f?23.f:30.f):(len>.01f?12.f:3.f);
            fluid::accelerate(vx,vz,desiredX,desiredZ,accel*dt);
        }
        aimYaw=in.yaw;aimPitch=in.pitch;motionTime+=dt;
        float blendAim=1.f-std::exp(-17.f*dt);
        leftArm+=(float(in.leftAim)-leftArm)*blendAim;rightArm+=(float(in.rightAim)-rightArm)*blendAim;
        if(!evading()&&(std::hypot(vx,vz)>.08f||in.leftAim||in.rightAim||leftAttack.active()||rightAttack.active())){
            float wanted=rightAttack.active()?rightAttack.heading:leftAttack.active()?leftAttack.heading:(in.leftAim||in.rightAim)?in.yaw:std::atan2(vx,vz);
            float turn=std::remainder(wanted-facing,6.2831853f);
            facing+=turn*(1.f-std::exp(-14.f*dt));walk+=dt*speed*2.5f;
        }
        else walk=0;
        float lastX=player.x,lastZ=player.z;
        // Refine the boundary between a blocked lower position and a clear upper one.
        auto supportHeight=[&](float x,float z,float lower,float upper){
            for(int i=0;i<9;++i){
                float mid=(lower+upper)*.5f;
                if(mid==lower||mid==upper)break;
                if(collides(x,mid,z))lower=mid;else upper=mid;
            }
            return upper;
        };
        auto horizontal=[&](float x,float z){
            if(x==player.x&&z==player.z)return true;
            if(!blocked(x,z)){player.x=x;player.z=z;return true;}
            if(terrain&&grounded&&!flying&&!evading()&&std::hypot(x-player.x,z-player.z)>.00001f){
                if(terrain->smooth&&!terrain->surfaceField.inside(x,z,.34f))return false;
                const int probes=terrain->smooth?5:4;
                for(int probe=1;probe<=probes;++probe){
                    float top=player.y+probe*.0625f;
                    if(collides(player.x,top,player.z))break;
                    if(!collides(x,top,z)){
                        float support=terrain->smooth?supportHeight(x,z,top-.0625f,top):top;
                        player={x,support,z};return true;
                    }
                }
            }
            return false;
        };
        // Axis-separated swept movement prevents tunnelling through microvoxel walls.
        int slices=std::max(1,int(std::ceil(std::hypot(vx,vz)*dt/.045f)));
        for(int i=0;i<slices;++i){
            float sx=player.x,sz=player.z;
            if(!horizontal(player.x+vx*dt/slices,player.z)){vx=0;}
            if(!horizontal(player.x,player.z+vz*dt/slices)){vz=0;}
            if(terrain&&terrain->smooth&&grounded&&!flying&&vy<=0&&!in.jump){
                float travel=std::hypot(player.x-sx,player.z-sz);
                // Only follow a continuous downhill slope. A drop or a freshly
                // excavated hole still enters the normal gravity path.
                if(travel>.00001f&&!collides(player.x,player.y-.002f,player.z)){
                    float lower=player.y-std::min(.09f,travel*1.55f+.003f);
                    if(collides(player.x,lower,player.z))
                        player.y=supportHeight(player.x,player.z,lower,player.y);
                }
            }
        }
        if(evading()){actionTime+=dt;if(actionTime>=fluid::duration(evasion)){evasion=fluid::Evasion::None;actionTime=0;}}

        bool pressed=in.jump&&!jumpWasDown;jumpWasDown=in.jump;
        if(grounded){airJumpUsed=false;jumpChain=false;}
        if(!flying&&!evading()&&pressed&&(grounded||!airJumpUsed)){
            if(grounded){jumpOriginY=player.y;jumpChain=true;}else airJumpUsed=true;
            vy=std::sqrt(2.f*Gravity*JumpHeight);grounded=false;
        }
        if(flying){airJumpUsed=false;jumpChain=false;}

        bool wasGrounded=grounded;float landingVelocity=vy;float previousY=player.y;
        if(terrain){
            if(flying){vy=0;grounded=false;}
            else{
                // Resolve the small sole tolerance on spawn without entering a fall.
                if(terrain->smooth&&wasGrounded&&vy<=0&&!collides(player.x,player.y-.003f,player.z)
                   &&collides(player.x,player.y-.02f,player.z))
                    player.y=supportHeight(player.x,player.z,player.y-.02f,player.y);
                float next=player.y+vy*dt-.5f*Gravity*dt*dt;vy-=Gravity*dt;
                float delta=next-player.y;int slicesY=std::max(1,int(std::ceil(std::abs(delta)/.04f)));
                float increment=delta/slicesY;bool stopped=false;
                for(int i=0;i<slicesY;++i){
                    if(collides(player.x,player.y+increment,player.z)){
                        float lo=0,hi=1;for(int j=0;j<12;++j){float m=(lo+hi)*.5f;if(collides(player.x,player.y+increment*m,player.z))hi=m;else lo=m;}
                        player.y+=increment*lo;grounded=vy<0;
                        if(grounded&&!terrain->creative&&vy<-9&&(!jumpChain||player.y<jumpOriginY-.5f))terrain->health=std::max(0.f,terrain->health-(-vy-9)*.6f);
                        vy=0;stopped=true;break;
                    }
                    player.y+=increment;
                }
                if(!stopped){
                    grounded=vy<=0&&collides(player.x,player.y-(terrain->smooth?.003f:.025f),player.z);
                    if(grounded&&terrain->smooth)vy=0;
                }
                resolveRim(dt);
                if(player.y<(terrain->smooth?surfaceworld::Terrain::bottom:float(voxel::Bottom))){player={.5f,5.f,.5f};resetJump();}
            }
        }else{
        player.y+=vy*dt-.5f*Gravity*dt*dt;vy-=Gravity*dt;
        float floor=ground(player.x,player.z);
        for(auto& b:obstacles) {
            float top=b.p.y+b.size.y;
            if(previousY>=top-.01f && vy<=0 &&
               std::abs(player.x-b.p.x)<b.size.x*.5f+.25f &&
               std::abs(player.z-b.p.z)<b.size.z*.5f+.25f) floor=std::max(floor,top);
        }
        grounded=player.y<=floor;
        if(grounded){player.y=floor;vy=0;}
        }
        if(grounded){airJumpUsed=false;jumpChain=false;}
        float moved=std::hypot(player.x-lastX,player.z-lastZ);
        float actual=dt>0?moved/dt:0;
        float drive=std::clamp(actual/3.4f,0.f,1.f);
        if(!wasGrounded&&grounded)landingBlend=std::clamp(-landingVelocity/8.f,.20f,1.f);
        landingBlend=std::max(0.f,landingBlend-dt*4.f);
        localForward=fluid::approach(localForward,(vx*std::sin(facing)+vz*std::cos(facing))/std::max(actual,.1f),12,dt);
        localSide=fluid::approach(localSide,(vx*std::cos(facing)-vz*std::sin(facing))/std::max(actual,.1f),12,dt);
        localForward=std::clamp(localForward,-1.f,1.f);localSide=std::clamp(localSide,-1.f,1.f);
        float alpha=1.f-std::exp(-12.f*dt);
        motionBlend+=(drive-motionBlend)*alpha;
        runBlend+=(std::clamp((actual-walkSpeed)/(runSpeed-walkSpeed),0.f,1.f)-runBlend)*alpha;
        // Keep half the previous cadence even at the faster sprint speed.
        float strideScale=1.f+runBlend*(runSpeed/6.4f-1.f);
        if(grounded&&!evading())gaitPhase=std::fmod(gaitPhase+.5f*moved/strideScale/((.92f+runBlend*.37f)*(1.f-.34f*crouchBlend)),1.f);
        updateFeet(dt,actual);
        airBlend+=((grounded?0.f:1.f)-airBlend)*alpha;
        if(!grounded)airTime+=dt;else if(airBlend<.01f)airTime=0;
        magic=std::max(0.f,magic-dt); slash=std::max(0.f,slash-dt);
    }
};
}

