#include "GameTag.h"
#include <string>
int main(){
    auto valid=[](const std::u16string& s){return edw::profile::validTag(std::u16string_view(s));};
    if(!valid(u"Kioto #/<>|*?\u00f1\u4eac\U0001F409")||valid(u"")||valid(u"a\nb"))return 1;
    std::u16string tag;
    for(int i=0;i<25;++i)tag+=u"\U0001F409";
    if(!valid(tag)||valid(tag+u"!"))return 2;
    if(valid(std::u16string(1,0xd800))||valid(std::u16string(1,0xdc00)))return 3;
    return 0;
}
