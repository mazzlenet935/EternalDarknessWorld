{
    bool allowed=captured&&!spectator&&!guarding&&selectedPlan<0&&atelier::choice<0&&!atelier::liftId&&
        playerStatus.canAct()&&playerStatus.canAttack()&&!world.evading()&&
        std::none_of(drops.begin(),drops.end(),[](const auto& obj){return obj.lifted;});
    if(!allowed||!bag.canDrawBow()||(bowDraw.hand&&(bowDraw.hand<0?leftItem:item)!=items::Bow))bowDraw.cancel();
    auto handleBow=[&](int side,int id,bool& press,bool& release){
        if(id!=items::Bow)return;
        if(allowed&&press&&!bowDraw.hand){
            if(bag.canDrawBow())bowDraw.hand=side;
            else{worldNotice="SIN FLECHAS";noticeTime=1.25f;}
        }
        if(bowDraw.hand==side){
            bowDraw.held+=d;
            float tension=bowDraw.tension();
            worldNotice="TENSION "+std::to_string(int(100*tension))+"%";noticeTime=.12f;
            if(release){
                if(bag.canDrawBow()){
                    if(network){
                        sendBag();
                        onlineGame.shoot(yaw,pitch,tension,side,combatMode,arrowHeight(world));
                    }
                    bag.spendArrow();
                    bag.syncStorage(terrain);rpgDirty=true;
                    arrows.push_back(archery::Flight::fire(world.player,yaw,pitch,tension,arrowHeight(world)));
                    arrows.back().harmful=combatMode;
                }
                bowDraw.cancel();
            }
        }
        press=release=false;
    };
    handleBow(-1,leftItem,mouseDownLeft,mouseUpLeft);
    handleBow(1,item,mouseDownRight,mouseUpRight);
}
