#include "EASAudio.h"
#include "EASViewport.h"
#include "AnimationStudio.h"
#include <sstream>
using namespace edw;
int main(){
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
    clip.put(15,1,0,{1,0,0});
    clip.put(15,1,.5f,{3,0,0});
    if(clip.retime(15,1,0,1)!=1||std::abs(clip.sample(.75f)[15].position.x-2)>.001f)return 22;
    if(clip.retime(15,1,1,.5f)!=0||clip.motion.tracks[0].keys.size()!=1||clip.sample(.5f)[15].position.x!=1)return 23;
    if(!clip.rig.attach(15,21)||clip.rig.attach(21,15)||clip.rig.attach(15,15))return 24;
    std::stringstream saved;
    clip.write(saved);
    eas::Draft reopened;reopened.motion={"EAS demo",1.f,{}};
    if(!reopened.read(saved)||reopened.dirty||reopened.rig.parent[15]!=21||reopened.sample(.5f)[15].position.x!=1)return 25;
    reopened.remove(15,1,0);
    if(reopened.track(15,1)>=0||!reopened.rig.attach(15,-1))return 26;
    reopened.rig.erase(15);
    if(reopened.rig.attach(21,15)||reopened.rig.parent[16]!=-1)return 27;
    eas::Editor editor;editor.magnify(4,.25f);
    if(editor.at(.25f)!=.25f||editor.position(.25f)!=.25f)return 28;
    editor.magnify(.1f,.5f);
    if(editor.zoom!=1||editor.offset!=0)return 29;
    return 0;
}
