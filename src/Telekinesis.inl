// A held key owns at most one target. Losing focus cancels without throwing.
bool canLift=captured&&!spectator&&playerStatus.canSkill()&&playerStatus.canAct()&&!mapOpen&&
             atelier::choice<0&&selectedPlan<0&&!guarding;
bool hold=canLift&&keys['F'];
auto origin=aimOrigin(world),dir=fluid::lookDirection(yaw,pitch);
float force=(190.f+16.f*playerRpg.attributes[rpg::Strength]+10.f*playerRpg.attributes[rpg::Essence])*injuries.grip();
if(hold&&!liftPressed){
    int j=psi::pick(terrain,drops,origin,dir);
    if(j>=0){throwCharge.reset();drops[j].lifted=true;drops[j].thrown=false;}
    else if(atelier::aimed>=0){
        for(auto& u:atelier::layout.items)if(u.id==atelier::targetId){
            atelier::liftId=u.id;atelier::ghost=u;break;
        }
    }else{worldNotice="APUNTA A UN OBJETO CERCANO";noticeTime=1.3f;}
}
liftPressed=hold;
auto sustain=[&](float kg){
    if(!hold)return false;
    if(kg*9.81f>force){worldNotice="DEMASIADO PESO";noticeTime=1.3f;return false;}
    if(!terrain.creative&&!world.vitals.spendMana(d*(3.f+.38f*kg))){
        worldNotice="CHI INSUFICIENTE";noticeTime=1.3f;return false;
    }
    return true;
};
for(auto& obj:drops)if(obj.lifted){
    bool launch=throwCharge.update(d,mouseDownLeft,mouseUpLeft,mouseDownRight,mouseUpRight);
    cancelHands();
    world.leftAttack.cancel();world.rightAttack.cancel();
    leftAimHeld=rightAimHeld=false;leftAimPulse=rightAimPulse=0;
    float kg=psi::mass(obj);
    bool valid=psi::length(psi::diff(obj.p,origin))<=6.5f&&psi::clear(terrain,origin,obj.p)&&sustain(kg);
    if(!valid||launch){
        obj.lifted=false;obj.age=0;
        float speed=valid&&launch?throwCharge.speed(std::min(16.f,std::sqrt(force/kg))):0.f;
        obj.launchCharge=speed>0?throwCharge.total():0.f;
        throwCharge.reset();
        obj.thrown=speed>0&&combatMode&&!network;
        obj.vx=dir.x*speed;obj.vy=dir.y*speed;obj.vz=dir.z*speed;
    }else{
        psi::pull(obj,terrain,psi::advance(origin,dir,2.55f),force,d);
        auto percent=[](float value){return std::to_string(int(100*value))+"%";};
        worldNotice=throwCharge.active()?
            "IZQ "+percent(throwCharge.left.value())+" / DER "+percent(throwCharge.right.value())+" / TOTAL "+percent(throwCharge.total()):
            "LANZAR / "+gameControls::label(VK_LBUTTON)+" + "+gameControls::label(VK_RBUTTON)+" / MAX 200%";
        noticeTime=.15f;
    }
}
if(atelier::liftId){
    auto& u=atelier::ghost;auto p=world.player;
    float kg=u.kind?7.f:19.f;
    bool active=sustain(kg);
    if(active){
        float distance=std::clamp(3.f-pitch*2.2f,1.8f,4.3f);
        float f=1-std::exp(-d*std::min(12.f,force/(kg*2)));
        u.x+=(p.x+std::sin(yaw)*distance-u.x)*f;
        u.z+=(p.z+std::cos(yaw)*distance-u.z)*f;
        u.y=terrain.surfaceField.floorBelow(u.x,p.y+1,u.z);
        auto next=atelier::layout;
        atelier::validSpot=u.supported(terrain)&&next.relocate(u,"",true,p.x,p.y,p.z)&&
            !voxel::intersects(u.box(),p.x,p.y,p.z,.32f,1.8f);
        auto b=u.box();
        for(auto& plan:buildingSite.plans)if(plan.complete())for(auto& q:plan.boxes())
            if(building::overlap(b,q))atelier::validSpot=false;
        atelier::previewOn=true;
        worldNotice=atelier::validSpot?"TELEQUINESIS / SUELTA "+gameControls::label('F')+" PARA COLOCAR":"BUSCA SUELO LIBRE";
        noticeTime=.18f;
    }else{
        if(canLift&&!keys['F']&&atelier::validSpot){
            if(network)onlineGame.moveFixture(u);
            else{
                auto next=atelier::layout;
                if(!next.relocate(u,"",true,p.x,p.y,p.z)||!atelier::commit(terrain,std::move(next))){
                    worldNotice="NO SE PUDO MOVER";noticeTime=2;
                }
            }
        }
        atelier::liftId=0;
    }
}
