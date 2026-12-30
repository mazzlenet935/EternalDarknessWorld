#include "EASAudio.h"
#include "EASViewport.h"
#include "AssetStudio.h"
#include "EASMaterials.h"
#include "RigEditor.h"
#include "Lienzo.h"
#include <sstream>
using namespace edw;
int main(){
    for(int sex:{0,1}){
        appearance::Appearance look;look.body=sex;
        eas::Draft rig{};character::install(rig,look,true);
        eal::RigEditor settings;
        auto original=appearance::transforms(character::star(look),look);
        auto skin=original;
        std::array<Vec,eas::bones> pivot{};eal::Frames joints{};
        for(int i=0;i<eas::base;++i)pivot[i]=blank::point(skin[i],appearance::jointCenter(i,look));
        settings.mirror=true;
        settings.change(rig.rig,pivot,16,1,{1,2,0});
        settings.evaluate(rig.rig,pivot,skin,joints);
        auto same=[](Vec a,Vec b){Vec v=blank::sub(a,b);return lowpoly::dot(v,v)<1.e-7f;};
        if(!same(joints[16].t,blank::add(pivot[16],{1,2,0}))||!same(joints[17].t,pivot[17])||
           !same(joints[22].t,blank::add(pivot[22],{-1,2,0})))return 118;
        for(int i=0;i<eas::base;++i)if(!same(skin[i].t,original[i].t)||!same(skin[i].x,original[i].x))return 119;
        auto center=joints[16].t;auto local=blank::point(eas::Rig::inverse(original[16]),center);
        settings.posing=true;settings.change(rig.rig,pivot,16,0,{0,0,90});
        settings.evaluate(rig.rig,pivot,skin,joints);
        if(!same(blank::point(skin[16],local),center)||same(joints[17].t,pivot[17])||!same(skin[15].t,original[15].t))return 120;
        std::stringstream file;settings.write(file,rig.rig,sex);
        eal::RigEditor loaded;
        if(!loaded.read(file,rig.rig,look)||loaded.posing||loaded.pose[16].rotation.z!=0||loaded.rest[22].position.x!=-1)return 121;
        loaded.keepChildren=false;loaded.change(rig.rig,pivot,16,1,{2,2,0});
        if(!same(loaded.rest[17].position,{1,0,0}))return 122;
        std::stringstream bad;rig.rig.parent[16]=17;loaded.write(bad,rig.rig,sex);
        if(loaded.read(bad,rig.rig,look))return 123;
    }

    for(int sex:{0,1}){
        appearance::Appearance body;body.body=sex;
        eas::Draft rig{};rig.motion.length=1;
        character::install(rig,body,true);
        eas::draft=&rig;
        eas::Studio hierarchy;hierarchy.tree();eas::draft=nullptr;
        if(hierarchy.count!=68||rig.rig.parent[15]!=26||rig.rig.parent[45]!=17||rig.rig.parent[37]!=36)return 111;
        auto pose=character::star(body);
        auto m=appearance::transforms(pose,body);
        std::array<Vec,eas::bones> ends{};
        auto pivot=[&](int i){return appearance::jointCenter(i,body);};
        rig.apply(m,0,pivot,ends);
        auto at=[&](int i){return blank::point(m[i],pivot(i));};
        if(std::abs(at(17).y-at(15).y)>.05f||at(17).x<13||at(23).x>-13||at(38).x<9||at(41).x>-9)return 112;
        if(!(ends[48].x>ends[45].x&&ends[68].x<ends[65].x))return 113;
    }
    {
        Vec a{-1,2,0},b{8,2,0};
        if(!eal::clipLine(a,b,0,0,5,5)||std::abs(a.x)>.001f||std::abs(b.x-5)>.001f)return 114;
        struct Object {eal::Placement pose;};
        std::array<Object,2> objects{};
        eal::sockets[10].t={1,2,3};objects[0].pose.parent=-12;objects[0].pose.local.t={.5f,0,0};
        objects[1].pose.parent=0;
        if(eal::accepts(objects,0,1)||!eal::accepts(objects,1,-1)||eal::parentFrame(objects,0).t.x!=1.5f)return 115;
        lienzo::Canvas canvas;canvas.cols=canvas.rows=1;canvas.rgba={255,0,0,255};
        canvas.paint(10,10);if(canvas.pixels[55]!=0xff0000)return 116;
        canvas.layer=1;canvas.scale(3,0,0);canvas.paint(10,10);if(canvas.pixels[55]!=0xffffff)return 117;
    }

    auto lab=eal::defaults();
    if(lab.at(600,250)!=dock::Viewport||lab.at(30,150)!=dock::Library||lab.at(1190,260)!=dock::Inspector)return 101;
    for(int x:{40,640,1280})if(lab.at(x,620)!=dock::Parts)return 102;
    std::stringstream labSaved;dock::Layout labRestored;
    if(!lab.write(labSaved)||!labRestored.read(labSaved)||labRestored.at(1250,640)!=dock::Parts)return 103;
    if(eal::card(10,47)!=0||eal::card(269,109)!=0||eal::card(273,80)!=-1||
       eal::card(1100,136)!=9||eal::card(36,40)!=-1)return 104;
    auto hit=eal::drop({0,1,3},{.2f,.3f,-1},{0,0,-1},{0,1,0});
    if(std::abs(hit.x-.6f)>.001f||std::abs(hit.y-1.9f)>.001f||std::abs(hit.z)>.001f)return 105;
    if(eal::canvas(dock::Library).h!=eas::canvas(dock::Library).h)return 106;
    eal::History<int> timeline;
    int value=3;timeline.record(1);timeline.record(2);
    if(!timeline.step(false,value)||value!=2||!timeline.step(true,value)||value!=3)return 107;
    timeline.step(false,value);timeline.record(value);value=4;
    if(timeline.step(true,value)||value!=4||!timeline.step(false,value)||value!=2)return 108;
    for(int i=0;i<60;++i)timeline.record(i);
    if(timeline.past.size()!=48||timeline.past.front()!=12)return 109;
    {
        eas::Draft rig{};rig.motion.length=1;
        blank::Pose pose{};pose[15].position={1,2,3};
        rig.put(15,0,0,{12,0,4});eal::applyPose(rig,pose);
        if(pose[15].rotation.x!=12||pose[15].position.y!=2)return 110;
    }
    auto layout=eas::defaults();
    if(layout.at(520,300)!=dock::Viewport||layout.at(520,670)!=dock::Parts||
       layout.at(100,680)!=dock::Library||layout.at(1250,250)!=dock::Inspector)return 1;
    std::stringstream data;
    dock::Layout copy;
    if(!layout.write(data)||!copy.read(data)||!copy.panels[dock::Settings].hidden)return 2;
    eas::Studio a;
    a.tree();
    if(a.count!=int(blank::boneCount))return 3;
    a.folded[0]=true;a.scroll=9;a.tree();
    if(a.count!=1||a.scroll!=0)return 4;
    a.choose(16,15);
    if(a.clip!=14||a.page!=1)return 5;
    a.toggle(1);a.tick(1.25f,1);
    if(!a.playing||a.time!=.25f)return 6;
    a.loop=false;a.rate=4;a.tick(.5f,1);
    if(a.playing||a.time!=1||a.sampleTime(1)>=1)return 7;
    a.toggle(1);a.tick(.1f,1);
    if(!a.playing||a.time!=.2f)return 8;
    layout.toggleFull(dock::Parts);
    auto r=layout.get(dock::Parts);
    a.seek(a.cursor(r.x+424*r.w/756,r),1);
    if(a.playing||std::abs(a.time-.5f)>.001f)return 9;
    eas::Camera cam;
    cam.frame(1);
    if(cam.eye.y<=.92f||cam.forward().z>=0||!cam.grid)return 10;
    Vec initial=cam.eye;
    cam.rotate(10,20);
    if(cam.eye.z!=initial.z||cam.pitch>=-.23f)return 11;
    cam.move(.1f,1,0,0,false);
    if(cam.eye.z>=initial.z||cam.eye.y>=initial.y)return 12;
    cam.selected=true;cam.joint={.3f,1.4f,0};cam.focus(1);
    if(!cam.orbit||cam.center.x!=.3f)return 13;
    float radius=cam.radius;
    cam.rotate(-150,40);
    auto d=blank::sub(cam.eye,cam.center);
    if(std::abs(lowpoly::dot(d,d)-radius*radius)>.0001f)return 14;
    cam.wheel(1);
    if(std::abs(cam.radius-radius+.5f)>.0001f)return 15;
    cam.wheel(1000);if(cam.radius!=.15f)return 16;
    cam.focus(1);if(cam.orbit)return 17;
    cam.frame(1);initial=cam.eye;cam.move(.1f,0,0,1,true);
    if(std::abs(cam.eye.y-initial.y-1.8f)>.0001f)return 18;
    eas::AudioTrack audio;
    eas::Sound pulse;
    pulse.start=.5f;pulse.pcm={20000,-20000};
    audio.sounds={pulse,pulse};audio.rebuild(1);
    if(audio.mix[eas::hz/2]!=32767||audio.mix[eas::hz/2+1]!=-32768||audio.peaks[312]<.99f)return 19;
    eas::Sound sample;
    if(!sample.decode(audio.wave(.5f,1))||sample.pcm[0]!=32767||sample.pcm.size()!=eas::hz/2)return 20;
    if(sample.decode({1,2,3})||!audio.wave(1,1).empty())return 21;
    eas::Draft clip;
    clip.motion={"EAS demo",1.f,{}};
    clip.motion.kind=identity::MotionKind::Combat;
    clip.put(15,1,0,{1,0,0});
    clip.put(15,1,.5f,{3,0,0});
    if(clip.retime(15,1,0,1)!=1||std::abs(clip.sample(.75f)[15].position.x-2)>.001f)return 22;
    if(clip.retime(15,1,1,.5f)!=0||clip.motion.tracks[0].keys.size()!=1||clip.sample(.5f)[15].position.x!=1)return 23;
    if(!clip.rig.attach(15,21)||clip.rig.attach(21,15)||clip.rig.attach(15,15))return 24;
    std::stringstream saved;
    clip.write(saved);
    eas::Draft reopened;reopened.motion={"EAS demo",1.f,{}};
    if(!reopened.read(saved)||reopened.dirty||reopened.rig.parent[15]!=21||reopened.sample(.5f)[15].position.x!=1)return 25;
    if(reopened.motion.allowed(false)||!reopened.motion.allowed(true))return 113;
    reopened.remove(15,1,0);
    if(reopened.track(15,1)>=0||!reopened.rig.attach(15,-1))return 26;
    reopened.rig.erase(15);
    if(reopened.rig.attach(21,15)||reopened.rig.parent[16]!=-1)return 27;
    eas::Editor editor;editor.magnify(4,.25f);
    if(editor.at(.25f)!=.25f||editor.position(.25f)!=.25f)return 28;
    editor.magnify(.1f,.5f);
    if(editor.zoom!=1||editor.offset!=0)return 29;
    clip.motion.tracks[0].keys.push_back({1.25f,{5,0,0}});
    std::stringstream extended;
    clip.write(extended);
    eas::Draft restored;restored.motion=clip.motion;
    if(!restored.read(extended)||restored.motion.tracks[0].keys.back().time!=1.25f)return 30;
    eas::Draft work;work.motion={"arm",1,{}};
    int child=work.rig.create(15),tip=work.rig.create(child);
    if(child!=eas::base||work.rig.attach(15,tip)||work.rig.parent[child]!=15)return 31;
    work.rig.aliases[child]="Arm helper";work.put(child,1,0,{1,0,0});
    work.put(child,1,1,{3,0,0});work.put(tip,2,0,{2,1,1});
    std::stringstream project;work.write(project);
    eas::Draft opened;opened.motion=work.motion;
    if(!opened.read(project)||opened.rig.name(child)!="Arm helper"||opened.joint(child,.5f).position.x!=2)return 32;
    lowpoly::Matrices matrices{};matrices[15].t={5,0,0};
    std::array<Vec,eas::bones> points{};
    opened.apply(matrices,.5f,[](int){return Vec{};},points);
    if(points[child].x!=9||points[tip].x!=11||points[tip].y!=-4)return 33;
    opened.rig.erase(child);
    if(opened.rig.parent[tip]!=15)return 34;
    std::stringstream legacy;
    legacy<<"EDW_EAS_1 arm 1\n";
    for(auto& bone:blank::bones)legacy<<bone.parent<<" 0 0\n";
    legacy<<"-1\n";
    eas::Draft previous;previous.motion=work.motion;
    if(!previous.read(legacy)||previous.rig.count!=eas::base)return 35;
    identity::Layer texture{0,0,1,1,1,1,{255,0,0,128}};
    eas::Atlas atlas;atlas.build({"layer",nullptr,{},nullptr,&texture});
    if(atlas.pixels[0].color.x!=1||atlas.pixels[0].depth!=128.f/255)return 36;
    eas::Cue cue;cue.start=.25f;
    if(cue.drag(true,25,0,.01f,1).start!=.5f||cue.drag(true,-100,0,.01f,1).start!=0)return 37;
    if(cue.drag(false,200,0,0,1).speed!=.25f||cue.drag(false,-200,0,0,1).speed!=4)return 38;
    if(cue.drag(false,0,300,0,1).gainDb!=-60||cue.drag(false,0,-100,0,1).gainDb!=18)return 39;
    if(cue.drag(false,100,100,0,1).bassDb!=18||cue.drag(false,-100,-100,0,1).bassDb!=-18)return 40;
    std::stringstream savedAudio;std::string file;
    cue.speed=2;cue.gainDb=-6;cue.bassDb=3;cue.write(savedAudio,"FX demo.wav");
    eas::Cue loaded;
    if(!loaded.read(savedAudio.str(),file,1)||loaded!=cue||file!="FX demo.wav")return 41;
    if(!loaded.read("0.2 \"old.wav\"",file,1)||loaded.speed!=1||loaded.gainDb||loaded.bassDb)return 42;
    if(loaded.read("0.2 \"bad.wav\" 0 0 0",file,1))return 43;
    audio.sounds={pulse};auto& fx=audio.sounds.front();fx.start=0;fx.speed=2;
    fx.pcm={1000,2000,3000,4000};audio.rebuild(1);
    if(audio.mix[0]!=1000||audio.mix[1]!=3000||audio.mix[2])return 44;
    fx.speed=.5f;fx.gainDb=-6;audio.rebuild(1);
    if(std::abs(audio.mix[1]-752)>2)return 45;
    fx.speed=1;fx.pcm.assign(2000,1000);fx.bassDb=6;fx.gainDb=0;audio.rebuild(1);
    if(std::abs(audio.mix[1900]-1995)>10)return 46;
    if(audio.meter(.04f,12)<=0||audio.meter(.5f,12)!=0||audio.meter(0,0)!=0)return 47;
    work.background="D:\\Media Folder\\scene.gif";
    std::stringstream media;work.write(media);eas::Draft copyMedia;copyMedia.motion=work.motion;
    if(!copyMedia.read(media)||copyMedia.background!=work.background)return 48;
    if(eas::rayFace({0,0,0},{0,0,1},{-1,-1,2},{1,-1,2},{0,1,2})!=2||
       eas::rayFace({3,0,0},{0,0,1},{-1,-1,2},{1,-1,2},{0,1,2})>=0)return 49;
    auto corners=copyMedia.plane.corners(2);
    if(std::abs(corners[0].y-corners[2].y-.8f)>.001f||corners[1].z!=-.6f)return 50;
    lowpoly::Mesh mesh;
    for(int joint:{15,21}){
        lowpoly::Triangle t{};t.bone=joint;
        t.points={Vec{},Vec{1,0,0},Vec{1,1,0}};
        mesh.push_back(t);
        t.points={Vec{},Vec{1,1,0},Vec{0,1,0}};
        mesh.push_back(t);
    }
    atlas.build({"arms",&mesh});
    if(atlas.tiles.size()!=4||atlas.islands!=2)return 51;
    atlas.build({"left",&mesh,{1,1,1},nullptr,nullptr,15});
    if(atlas.tiles.size()!=2||atlas.islands!=1)return 52;
    for(auto& tile:atlas.tiles)for(auto uv:tile.uv)
        if(!(uv.x>=0&&uv.x<=1&&uv.y>=0&&uv.y<=1))return 53;
    return 0;
}
