#include "ChatHistory.h"
#include "CommandTools.h"
#include <sstream>
int main(){
 edw::chat::History h;std::string line="/part";
 if(!edw::commands::complete(line,0,true)||line!="/particle ")return 1;
 if(!edw::commands::complete(line,1,true)||line!="/particle smoke ")return 2;
 if(!h.submit("hola")||!h.submit("/gm 2")||h.submit("  "))return 3;
 h.add("CREATIVO",true);line="borrador";h.begin();h.browse(line,-1);if(line!="/gm 2")return 4;
 h.browse(line,-1);if(line!="hola")return 5;
 h.browse(line,1);h.browse(line,1);if(line!="borrador")return 6;
 std::stringstream s;h.save(s);edw::chat::History other;if(!other.load(s)||other.sent!=h.sent||other.messages.size()!=3||!other.messages.back().system)return 7;
 other.begin();line="";other.browse(line,-1);if(line!="/gm 2")return 8;
 other.edit();line+=" ";other.browse(line,-1);other.browse(line,1);if(line!="/gm 2 ")return 9;
 for(int i=0;i<250;i++)other.submit("test "+std::to_string(i));
 if(other.sent.size()!=200||other.messages.size()!=200)return 10;
 other.tick(10);if(other.messages.back().age<9)return 11;
}
