#pragma once
#include <algorithm>
#include <deque>
#include <iomanip>
#include <istream>
#include <ostream>
#include <string>
#include <vector>
namespace edw::chat {
struct Message { std::string text; bool system=false; float age=0; };
struct History {
 static constexpr size_t Limit=200, MaxInput=180;
 std::deque<std::string> sent;
 std::deque<Message> messages;
 size_t cursor=0, scroll=0;
 std::string draft;
 void begin(){cursor=sent.size();draft.clear();scroll=0;}
 void edit(){cursor=sent.size();draft.clear();}
 void browse(std::string& line,int step){
  if(sent.empty())return;
  if(cursor==sent.size())draft=line;
  if(step<0&&cursor>0)--cursor;
  else if(step>0&&cursor<sent.size())++cursor;
  line=cursor<sent.size()?sent[cursor]:draft;
 }
 void add(std::string line,bool system=false){
  if(line.empty())return;
  if(line.size()>MaxInput+16)line.resize(MaxInput+16);
  messages.push_back({std::move(line),system,0});
  if(messages.size()>Limit)messages.pop_front();
  scroll=0;
 }
 bool submit(const std::string& line,bool online=false){
  if(line.empty()||line.size()>MaxInput||line.find_first_not_of(" \t")==std::string::npos)return false;
  if(sent.empty()||sent.back()!=line){sent.push_back(line);if(sent.size()>Limit)sent.pop_front();}
  if(!online||line.front()=='/')add(line.front()=='/'?line:"TU: "+line);
  begin();return true;
 }
 void tick(float dt){for(auto& m:messages)m.age=std::min(60.f,m.age+std::max(0.f,dt));}
 void save(std::ostream& out)const{
  out<<"EDW_CHAT_1\n"<<sent.size()<<'\n';
  for(auto& s:sent)out<<std::quoted(s)<<'\n';
  out<<messages.size()<<'\n';for(auto& m:messages)out<<m.system<<' '<<std::quoted(m.text)<<'\n';
 }
 bool load(std::istream& in){
  History h;std::string tag,s;size_t n;int system;
  if(!(in>>tag>>n)||tag!="EDW_CHAT_1"||n>Limit)return false;
  for(size_t i=0;i<n;++i){if(!(in>>std::quoted(s))||s.size()>MaxInput)return false;h.sent.push_back(s);}
  if(!(in>>n)||n>Limit)return false;
  for(size_t i=0;i<n;++i){if(!(in>>system>>std::quoted(s))||system<0||system>1||s.size()>MaxInput+16)return false;h.messages.push_back({s,system!=0,60});}
  h.begin();*this=std::move(h);return true;
 }
};
}
