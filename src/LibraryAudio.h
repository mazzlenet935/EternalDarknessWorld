#pragma once
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <thread>
#include <filesystem>
#include <fstream>
#include <vector>
#include <array>
#include <chrono>
#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"
#undef STB_VORBIS_HEADER_ONLY
namespace edw::library {
class AudioPreview {
 std::jthread worker;
 std::atomic<int> state{0}; // 0 stopped, 1 loading, 2 playing, -1 error
public:
 ~AudioPreview(){stop();}
 int status()const{return state.load();}
 void stop(){
  if(worker.joinable()){worker.request_stop();worker.join();}
  PlaySoundW(nullptr,nullptr,0);state=0;
 }
 void wave(const std::vector<unsigned char>& data){
  stop();if(data.empty()||!PlaySoundA(reinterpret_cast<LPCSTR>(data.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT))state=-1;else state=2;
 }
 void play(const std::filesystem::path& path){
  stop();auto ext=path.extension().wstring();for(auto& c:ext)c=towlower(c);
  if(ext==L".wav"){state=PlaySoundW(path.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT)?2:-1;return;}
  if(ext!=L".ogg"){state=-1;return;}
  state=1;worker=std::jthread([this,path](std::stop_token token){
   try{
    std::error_code ec;auto bytes=std::filesystem::file_size(path,ec);if(ec||bytes<32||bytes>128ull*1024*1024){state=-1;return;}
    std::vector<unsigned char> data(static_cast<size_t>(bytes));std::ifstream f(path,std::ios::binary);
    if(!f.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size()))||token.stop_requested()){state=token.stop_requested()?0:-1;return;}
    int err=0;stb_vorbis* decoder=stb_vorbis_open_memory(data.data(),int(data.size()),&err,nullptr);
    if(!decoder){state=-1;return;}
    struct Decoder{stb_vorbis* d;~Decoder(){stb_vorbis_close(d);}} guard{decoder};
    auto info=stb_vorbis_get_info(decoder);if(info.channels<1||info.channels>8||info.sample_rate<8000||info.sample_rate>192000){state=-1;return;}
    int channels=info.channels==1?1:2;
    WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=WORD(channels);format.nSamplesPerSec=info.sample_rate;format.wBitsPerSample=16;format.nBlockAlign=WORD(channels*2);format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
    HWAVEOUT output{};if(waveOutOpen(&output,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){state=-1;return;}
    std::array<std::array<short,8192>,3> samples{};std::array<WAVEHDR,3> headers{};bool error=false,eof=false;
    state=2;
    while(!token.stop_requested()){
      bool busy=false;
      for(size_t i=0;i<headers.size();++i){
        auto& h=headers[i];if(h.dwFlags&WHDR_PREPARED){if(!(h.dwFlags&WHDR_DONE)){busy=true;continue;}waveOutUnprepareHeader(output,&h,sizeof h);h={};}
        if(eof)continue;
        int n=stb_vorbis_get_samples_short_interleaved(decoder,channels,samples[i].data(),int(samples[i].size()));
        if(n<=0){eof=true;continue;}
        h.lpData=reinterpret_cast<LPSTR>(samples[i].data());h.dwBufferLength=DWORD(n*channels*sizeof(short));
        if(waveOutPrepareHeader(output,&h,sizeof h)!=MMSYSERR_NOERROR||waveOutWrite(output,&h,sizeof h)!=MMSYSERR_NOERROR){error=true;break;}
        busy=true;
      }
      if(error||(eof&&!busy))break;
      std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }
    waveOutReset(output);for(auto& h:headers)if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(output,&h,sizeof h);waveOutClose(output);state=error?-1:0;
   }catch(...){state=-1;}
  });
 }
};
}
#endif
