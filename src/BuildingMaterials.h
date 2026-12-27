#pragma once
#include "GarmentConstruction.h"
namespace edw::craft {
enum class Stock { Wood,Bamboo,Stone,Clay,Straw,Fiber,Lime,Metal,Textile };
enum class Form { Log,Board,Pillar,Stake,Cane,Block,Slab,Brick,Tile,Bundle,Rope,Panel,Beam,Sheet };
enum class Finish { Bark,Sawn,Lacquer,Stripped,Natural,Rough,Honed,Fired,Woven,Plaster,Aged,Paint };
using S=Stock;using F=Form;using A=Finish;
struct Surface {S stock;F form;A finish;int paint=-1;};
struct Sample {const char* name;const char* group;Surface surface;Vec color;float roughness,shine;};
// Append only. IDs 200+ keep library links independent of wearable materials.
inline constexpr int first=200;
inline constexpr Sample catalog[]={
 {"TRONCO CON CORTEZA","MADERA",{S::Wood,F::Log,A::Bark},{.42f,.26f,.14f},.94f,.02f},
 {"TABLA ASERRADA","MADERA",{S::Wood,F::Board,A::Sawn},{.64f,.43f,.24f},.72f,.06f},
 {"PILAR LACADO","MADERA",{S::Wood,F::Pillar,A::Lacquer,0x942820},{.58f,.16f,.13f},.16f,.48f},
 {"ESTACA DESCORTEZADA","MADERA",{S::Wood,F::Stake,A::Stripped},{.68f,.49f,.29f},.78f,.04f},
 {"BAMBU VERDE","BAMBU",{S::Bamboo,F::Cane,A::Natural},{.41f,.54f,.22f},.4f,.25f},
 {"BAMBU SECO","BAMBU",{S::Bamboo,F::Cane,A::Aged},{.78f,.64f,.36f},.62f,.12f},
 {"PIEDRA BRUTA","CANTERIA",{S::Stone,F::Block,A::Rough},{.51f,.51f,.46f},.98f,.01f},
 {"LOSA PULIDA","CANTERIA",{S::Stone,F::Slab,A::Honed},{.6f,.62f,.64f},.32f,.24f},
 {"LADRILLO COCIDO","ARCILLA",{S::Clay,F::Brick,A::Fired},{.69f,.33f,.2f},.82f,.04f},
 {"TEJA CURVA","ARCILLA",{S::Clay,F::Tile,A::Fired},{.32f,.35f,.38f},.55f,.16f},
 {"PAJA DE TECHUMBRE","FIBRA",{S::Straw,F::Bundle,A::Natural},{.81f,.63f,.29f},.98f,.01f},
 {"CUERDA TRENZADA","FIBRA",{S::Fiber,F::Rope,A::Woven},{.73f,.61f,.39f},.91f,.03f},
 {"REVOCO DE CAL","MURO",{S::Lime,F::Panel,A::Plaster},{.86f,.81f,.69f},.9f,.02f},
 {"VIGA ENVEJECIDA","MADERA",{S::Wood,F::Beam,A::Aged},{.38f,.31f,.24f},.92f,.02f},
 {"TABLA PINTADA","MADERA",{S::Wood,F::Board,A::Paint,0x2A6661},{.16f,.4f,.38f},.53f,.18f},
 {"SILLAR CON MORTERO","CANTERIA",{S::Stone,F::Block,A::Aged},{.53f,.51f,.48f},.86f,.04f}
};
inline constexpr int count=int(std::size(catalog));
inline constexpr bool valid(int id){return id>=first&&id<first+count;}
inline constexpr const Sample& get(int id){return catalog[valid(id)?id-first:0];}
inline Vec tint(const Sample& m){
 int c=m.surface.paint;if(c<0)return m.color;
 return {float(c>>16&255)/255,float(c>>8&255)/255,float(c&255)/255};
}
struct Condition {float durability=1,integrity=1,stability=1;};
struct Component {Surface surface;Condition state{};int garmentMaterial=0;};
using Joint=construction::JointKind;
struct Connection {size_t a,b;Joint kind;float integrity=1;};
inline constexpr bool compatible(S a,S b,Joint j){
 auto wood=[](S s){return s==S::Wood||s==S::Bamboo;};
 auto mineral=[](S s){return s==S::Stone||s==S::Clay||s==S::Lime;};
 switch(j){
 case Joint::Weld:return a==S::Metal&&b==S::Metal;
 case Joint::Nail:return (wood(a)||wood(b))&&!mineral(a)&&!mineral(b);
 case Joint::Mortar:return mineral(a)&&mineral(b);
 case Joint::Lashing:return !mineral(a)&&!mineral(b);
 case Joint::Rivet:return !mineral(a)&&!mineral(b)&&(a==S::Metal||b==S::Metal);
 default:return a==S::Textile||b==S::Textile;
 }
}
inline constexpr bool reshape(Surface& s,F target){
 if(s.stock!=S::Wood)return false;
 if(s.form==F::Log&&(target==F::Board||target==F::Beam||target==F::Stake)){
    s.form=target;s.finish=target==F::Stake?A::Stripped:A::Sawn;s.paint=-1;return true;
 }
 if(s.form==F::Beam&&target==F::Pillar){s.form=target;return true;}
 return false;
}
}
