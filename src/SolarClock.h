#pragma once
#include <chrono>
#include <cmath>
#include <cctype>
#include <sstream>
#include <string>
namespace edw::sunclock {
inline double utc(){return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();}
inline int parse(std::string line){
    for(char& c:line)c=char(std::tolower(static_cast<unsigned char>(c)));
    std::istringstream in(line);std::string cmd,op,arg,extra;
    if(!(in>>cmd>>op>>arg)||cmd!="/time"||op!="set"||(in>>extra))return 0;
    if(arg=="day")return 24;
    if(arg=="night")return 12;
    for(int n=1;n<=24;++n)if(arg==std::to_string(n))return n;
    return 0;
}
// EDW uses midnight for sunlight and noon for darkness.
inline double offset(int hour,double now){return 100.+(hour%24)*50.-std::fmod(now,1200.);}
}
