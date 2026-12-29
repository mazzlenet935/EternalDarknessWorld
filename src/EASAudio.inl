namespace studioAudio {
static eas::AudioTrack track;
static eas::Cue pending;
static float originX=0,originY=0,secondsPerPixel=0;
static bool moveCue=false;
static const eas::Cue& settings(int i){
    return eas::edit.dragSound&&eas::edit.sound==i?pending:static_cast<const eas::Cue&>(track.sounds[i]);
}
static eas::Bytes buffer;
static int clip=-1,rate=-1;
static bool running=false;
static std::string message;
static void stop(){
    if(running)PlaySoundW(nullptr,nullptr,0);
    running=false;
}
static auto file(){
    return workshop::root/("eas-audio-"+std::to_string(clip)+".txt");
}
static bool save(){
    auto tmp=file();tmp+=L".tmp";
    std::ofstream f(tmp);
    f<<std::quoted(easMotion()->name)<<'\n'<<std::setprecision(9);
    for(auto& event:track.sounds)event.write(f,library::nameOf(event.path));
    f.close();
    return f&&MoveFileExW(tmp.c_str(),file().c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
static void load(){
    stop();track={};message.clear();clip=eas::state.clip;
    std::ifstream f(file());std::string name;
    if(!easMotion()||!(f>>std::quoted(name))||name!=easMotion()->name)return;
    std::string line,path;
    std::getline(f,line);
    while(track.sounds.size()<16&&std::getline(f,line)){
        eas::Sound sound;
        if(!sound.read(line,path,easDuration()))continue;
        sound.path=library::Catalog::utf(path);
        auto ext=library::lower(library::nameOf(sound.path.extension()));
        if((ext!=".wav"&&ext!=".ogg")||!sound.path.is_absolute()||sound.path.root_name().native().size()!=2)continue;
        if(!sound.load())message="AUDIO NO DISPONIBLE";
        track.sounds.push_back(std::move(sound));
    }
    track.rebuild(easDuration());
}
static void edit(HWND hwnd){
    auto& a=eas::state;
    if(!easMotion())return;
    a.playing=false;stop();message.clear();
    if(clip!=a.clip)load();
    auto& sounds=track.sounds;
    {
        if(sounds.size()>=16||easDuration()>120||a.time>=easDuration()){
            message="MAX 16 SONIDOS / 120 S / ELIGE UN INICIO ANTES DEL FIN";return;
        }
        wchar_t path[32768]{};
        OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=hwnd;of.lpstrFile=path;of.nMaxFile=32768;
        of.lpstrFilter=L"Sonido WAV u OGG\0*.wav;*.ogg\0\0";
        of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        if(!GetOpenFileNameW(&of))return;
        eas::Sound sound;sound.start=a.time;sound.path=path;
        if(!sound.load()){message="USA WAV PCM 8/16 U OGG VORBIS / MAX 32 MB Y 120 S";return;}
        easRecord();eas::camera.selected=false;eas::edit.clear();sounds.push_back(std::move(sound));eas::edit.sound=int(sounds.size())-1;
    }
    track.rebuild(easDuration());
    if(!save())message="NO SE PUDO GUARDAR LA PISTA";
}
static void update(float dt){
    auto& a=eas::state;
    if(clip!=a.clip)load();
    float before=a.time;
    a.tick(dt,easDuration());
    if(!a.playing||track.mix.empty()){stop();return;}
    if(!running||rate!=a.rate||a.time<before){
        stop();rate=a.rate;
        buffer=track.wave(a.time<before?a.time:before,a.speeds[rate]);
        running=!buffer.empty()&&PlaySoundA(reinterpret_cast<LPCSTR>(buffer.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
        if(!running){message="AUDIO NO DISPONIBLE";a.playing=false;}
    }
}
}
