#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>
namespace edw::eas {
using Bytes=std::vector<unsigned char>;
inline constexpr int hz=22050;
struct Cue {
    std::filesystem::path path;
    float start=0,speed=1,gainDb=0,bassDb=0;
    bool operator==(const Cue&)const=default;
    Cue drag(bool move,float dx,float dy,float secondsPerPixel,float duration)const{
        Cue next=*this;
        if(move)next.start=std::clamp(start+dx*secondsPerPixel,0.f,std::nextafter(duration,0.f));
        else if(std::abs(dx)>1.7f*std::abs(dy))next.speed=std::clamp(speed*std::exp(-dx*.012f),.25f,4.f);
        else if(std::abs(dy)>1.7f*std::abs(dx))next.gainDb=std::clamp(gainDb-dy*.25f,-60.f,18.f);
        else next.bassDb=std::clamp(bassDb+(dx+dy)*.12f,-18.f,18.f);
        return next;
    }
    bool read(std::string line,std::string& filename,float duration){
        std::istringstream in(line);
        if(!(in>>start>>std::quoted(filename))||!(start>=0&&start<duration)||filename.size()>32768)return false;
        speed=1;gainDb=bassDb=0;
        in>>std::ws;
        if(!in.eof()&&!(in>>speed>>gainDb>>bassDb))return false;
        return speed>=.25f&&speed<=4&&gainDb>=-60&&gainDb<=18&&bassDb>=-18&&bassDb<=18;
    }
    void write(std::ostream& out,const std::string& filename)const{
        out<<std::setprecision(9)<<start<<' '<<std::quoted(filename)<<' '<<speed<<' '<<gainDb<<' '<<bassDb<<'\n';
    }
};
struct Sound: Cue {
    std::array<float,624> envelope{};
    std::vector<short> pcm;
    bool decode(const Bytes& data){
        auto n=data.size();
        auto u16=[&](size_t i){return unsigned(data[i])+(unsigned(data[i+1])<<8);};
        auto u32=[&](size_t i){return u16(i)+(u16(i+2)<<16);};
        auto tag=[&](size_t i,const char* s){return i+4<=n&&!std::memcmp(data.data()+i,s,4);};
        pcm.clear();
        if(tag(0,"RIFF")&&tag(8,"WAVE")){
            unsigned rate=0,channels=0,bits=0;
            size_t offset=0,len=0;
            for(size_t i=12;i+8<=n;){
                size_t size=u32(i+4);
                if(size>n-i-8)return false;
                if(tag(i,"fmt ")&&size>=16){
                    if(u16(i+8)!=1)return false;
                    channels=u16(i+10);rate=u32(i+12);bits=u16(i+22);
                }
                if(tag(i,"data")){offset=i+8;len=size;}
                i+=8+size+(size&1);
            }
            if(!rate||rate<8000||rate>192000||!channels||channels>2||(bits!=16&&bits!=8))return false;
            size_t stride=channels*(bits/8),frames=len/stride;
            if(frames>120ull*rate)return false;
            for(size_t j=0;j<frames*hz/rate;++j){
                size_t p=offset+(j*rate/hz)*stride;
                int value=0;
                for(unsigned c=0;c<channels;++c,p+=bits/8)
                    value+=bits==16?int(int16_t(u16(p))):(int(data[p])-128)*256;
                pcm.push_back(short(value/int(channels)));
            }
        }
#ifdef EDW_EAS_VORBIS
        else if(tag(0,"OggS")){
            int error=0;
            auto d=stb_vorbis_open_memory(data.data(),int(n),&error,nullptr);
            if(!d)return false;
            struct Guard{stb_vorbis* p;~Guard(){stb_vorbis_close(p);}} guard{d};
            auto rate=stb_vorbis_get_info(d).sample_rate;
            if(rate<8000||rate>192000)return false;
            short chunk[4096];size_t base=0;
            while(int got=stb_vorbis_get_samples_short_interleaved(d,1,chunk,4096)){
                if(base+got>120ull*rate)return false;
                while(pcm.size()*rate/hz<base+got)
                    pcm.push_back(chunk[pcm.size()*rate/hz-base]);
                base+=got;
            }
        }
#endif
        return !pcm.empty();
    }
    bool load(){
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        auto n=f.tellg();
        if(n<=0||n>32*1024*1024)return false;
        Bytes data(static_cast<size_t>(n));f.seekg(0);
        return f.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size()))&&decode(data);
    }
};
struct AudioTrack {
    std::vector<Sound> sounds;
    std::vector<short> mix;
    std::array<float,624> peaks{};
    void rebuild(float duration){
        mix.clear();peaks.fill(0);
        if(duration<=0||duration>120||sounds.empty())return;
        mix.resize(size_t(std::ceil(duration*hz)));
        std::vector<float> sum(mix.size());
        for(auto& s:sounds){
            s.envelope.fill(0);
            if(s.pcm.empty())continue;
            size_t off=size_t(std::clamp(s.start,0.f,duration)*hz);
            const float gain=std::pow(10.f,s.gainDb/20);
            // 180 Hz low shelf, evaluated after resampling each cue.
            const float A=std::pow(10.f,s.bassDb/40),w=6.2831853f*180/hz;
            const float c=std::cos(w),k=std::sqrt(2*A)*std::sin(w);
            const float a0=A+1+(A-1)*c+k;
            const float b0=A*(A+1-(A-1)*c+k)/a0,b1=2*A*(A-1-(A+1)*c)/a0,b2=A*(A+1-(A-1)*c-k)/a0;
            const float a1=-2*(A-1+(A+1)*c)/a0,a2=(A+1+(A-1)*c-k)/a0;
            float z1=0,z2=0;
            for(size_t j=0;off+j<mix.size();++j){
                double pos=double(j)*s.speed;size_t i=size_t(pos);
                if(i>=s.pcm.size())break;
                float x=s.pcm[i]+float(pos-i)*(s.pcm[std::min(i+1,s.pcm.size()-1)]-s.pcm[i]);
                float y=x;
                if(s.bassDb!=0){y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;}
                sum[off+j]+=y*gain;
                auto& peak=s.envelope[i*s.envelope.size()/s.pcm.size()];
                peak=std::max(peak,std::abs(y*gain)/32768.f);
            }
        }
        for(size_t i=0;i<mix.size();++i)mix[i]=short(std::clamp(sum[i],-32768.f,32767.f));
        for(size_t i=0;i<mix.size();++i){
            auto& p=peaks[i*peaks.size()/mix.size()];
            p=std::max(p,std::abs(int(mix[i]))/32768.f);
        }
    }
    float meter(float time,int bar)const{
        if(mix.empty()||time<0||bar<0||bar>=13)return 0;
        int end=int(time*hz)-(12-bar)*hz/100;
        if(end<0||end>=int(mix.size()))return 0;
        int peak=0;
        for(int j=std::max(0,end-hz/100);j<=end;++j)peak=std::max(peak,std::abs(int(mix[j])));
        return std::sqrt(peak/32768.f);
    }
    Bytes wave(float start,float speed)const{
        Bytes data;
        size_t begin=size_t(std::max(0.f,start)*hz);
        if(begin>=mix.size()||speed<=0)return data;
        unsigned count=unsigned((mix.size()-begin)/speed);
        auto word=[&](unsigned n){data.push_back(n&255);data.push_back((n>>8)&255);};
        auto number=[&](unsigned n){word(n);word(n>>16);};
        auto tag=[&](const char* p){data.insert(data.end(),p,p+4);};
        data.reserve(44+count*2);
        tag("RIFF");number(36+count*2);tag("WAVE");tag("fmt ");number(16);
        word(1);word(1);number(hz);number(hz*2);word(2);word(16);tag("data");number(count*2);
        for(unsigned j=0;j<count;++j)word(unsigned(mix[begin+size_t(j*speed)]));
        return data;
    }
};
}

