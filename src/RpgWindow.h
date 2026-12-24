#pragma once
#include <algorithm>
namespace edw::rpg {
struct FloatingBag {
 static constexpr float Scale=.90f,Width=620.f,Height=660.f,CanvasW=1672.f,CanvasH=941.f;
 float x=1027,y=123,offsetX=0,offsetY=0;
 bool open=false,dragging=false;
 static float localX(int px,unsigned w){return ((2.f*px/std::max(1u,w)-1.f)/Scale+1.f)*CanvasW*.5f;}
 static float localY(int py,unsigned h){return (1.f-(1.f-2.f*py/std::max(1u,h))/Scale)*CanvasH*.5f;}
 void start(float mx,float my){dragging=true;offsetX=mx-x;offsetY=my-y;}
 void move(float mx,float my){if(!dragging)return;x=std::clamp(mx-offsetX,0.f,CanvasW-Width);y=std::clamp(my-offsetY,0.f,CanvasH-Height);}
 void close(){open=dragging=false;}
};
}
