#pragma once
namespace edw::render {
inline constexpr const char* shader=R"(
cbuffer Scene : register(b0) { row_major float4x4 vp; float4 eye; float4 packTint; uint4 tiles[2]; float4 solar; float4 reliefParams; };
Texture2DArray rpgArt : register(t0); Texture2D libraryArt : register(t1); SamplerState rpgSampler : register(s0);
struct V {float3 p:POSITION;float3 c:COLOR;float ui:TEXCOORD0;float mat:TEXCOORD1;float2 fabric:TEXCOORD2;};
struct P {float4 p:SV_POSITION;float3 c:COLOR;float fog:TEXCOORD0;float3 world:TEXCOORD1;nointerpolation float mat:TEXCOORD2;float2 fabric:TEXCOORD3;nointerpolation float3 irisTint:TEXCOORD4;float glow:TEXCOORD5;float4 specks:TEXCOORD6;};
P VS(V v) {P o; o.p=v.ui>0.5&&v.ui<1.5?float4(v.p,1):mul(float4(v.p,1),vp);
o.c=(v.ui>0.5||v.mat==990||(v.mat>=1100&&v.mat<1154))?v.c:v.c*packTint.xyz; o.irisTint=1;o.specks=0;
if((v.mat>=1510&&v.mat<=1520)||(v.mat>=4096&&v.mat<8192&&((int)v.mat&15)<11)){
    float3 base=floor(v.c/65536);
    float3 tail=v.c-65536*base;
    o.c=base/255;
    float3 lineRGB=floor(tail/256);
    o.irisTint=lineRGB/255;
    tail-=256*lineRGB;
    o.specks.rgb=floor(tail/16)/15;
    o.specks.a=fmod(tail.x,16)/15;
}
if((v.mat>=1800&&v.mat<1930)||(v.mat>=1300&&v.mat<1430)||(v.mat>=1230&&v.mat<=1240)){
    // Each channel carries two exact 8-bit values for iris or liner.
    float3 hi=floor(v.c/256.0);
    o.irisTint=(v.c-256.0*hi)/255.0;
    o.c=hi/255.0;
}
if(v.mat>=1450&&v.mat<1505){
    // Unpack before interpolation. The UV follows the same atlas as the cheeks.
    if(frac(v.mat)>0){
        float2 tile=floor(v.fabric/2048.0);
        o.specks.xy=tile/8191.0;
        o.specks.zw=(v.fabric-tile*2048.0-1024.0)/128.0;
    }
    float3 skin=floor(v.c/32768.0);
    o.irisTint=v.c-32768.0*skin;
    o.c=skin/255.0;
}
o.glow=max(0.0,-v.ui);o.world=v.p; o.mat=v.mat; o.fabric=v.fabric; o.fog=v.ui>0.5?0:saturate((distance(v.p,eye.xyz)-24)/(abs(v.mat-990.0)<.5?640.0:75.0)); return o;}
float pixelNoise(float2 p) {return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
// Quadratic B-spline reconstruction from the nine surrounding pattern
// samples. Threshold the continuous field rather than blurring the dyes.
float field9(uint bits,float2 t){
    float2 a=.5*(1-t)*(1-t),c=.5*t*t,b=1-a-c;
    float3 w=float3(a.x,b.x,c.x);
    return dot(float3(bits&1,(bits>>1)&1,(bits>>2)&1),w)*a.y+
           dot(float3((bits>>3)&1,(bits>>4)&1,(bits>>5)&1),w)*b.y+
           dot(float3((bits>>6)&1,(bits>>7)&1,(bits>>8)&1),w)*c.y;
}
float3 swatch(uint code){
    if(code==0)return float3(.055,.19,.19);
    uint k=code-1,d=k%8,m=(k%40)/8;
    float3 col=d==0?float3(.90,.82,.65):d==1?float3(.68,.07,.16):
        d==2?float3(.13,.48,.43):d==3?float3(.16,.27,.57):
        d==4?float3(.56,.2,.57):d==5?float3(.11,.12,.17):
        d==6?float3(.95,.62,.16):float3(.88,.40,.5);
    if(k>=40)col=lerp(col,k<80?float3(1,.9,.69):float3(.29,.13,.05),.32);
    return col*(m==0?.91:m==1?1.12:m==2?.99:m==3?.82:.71);
}
// RGB/roughness, DirectX normal XY/AO/metal, emission/transmission.
Texture2DArray surfaces : register(t2);
Texture2DArray detailMap : register(t3);
Texture2D portraitArt : register(t4);
Texture2D irisArt : register(t5);
SamplerState repeatUV : register(s1);
static const int clothMap[134] = {-1,41,44,27,129,130,69,39,42,40,30,131,31,15,46,38,70,71,72,73,74,45,75,76,77,78,28,132,33,32,79,50,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,34,35,36,47,48,49,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,43,37,29};
static const int stockMap[16] = {16,134,133,15,137,138,1,11,18,23,21,25,22,136,135,20};
static const int blockMap[26] = {-1,3,0,1,16,2,4,18,36,51,10,15,7,8,5,53,15,15,-1,-1,-1,-1,-1,-1,-1,57};
float3 finishSurface(int layer,float2 uv,float3 tint,float3 world,float paintMix){
    float2 gx=ddx(uv),gy=ddy(uv);
    float3 px=ddx(world),py=ddy(world);
    float det=gx.x*gy.y-gy.x*gx.y;
    float3 T=(px*gy.y-py*gx.y)*sign(det),B=(py*gx.x-px*gy.x)*sign(det);
    T*=rsqrt(max(dot(T,T),1e-20)); B*=rsqrt(max(dot(B,B),1e-20));
    float3 N=cross(T,B);N*=rsqrt(max(dot(N,N),1e-16));
    float3 view=eye.xyz-world;view*=rsqrt(max(dot(view,view),1e-12));
    if(dot(view,N)<0)N=-N;
    float3 lamp=solar.w>.5?solar.xyz:float3(-.46,.78,.42);
    float3 viewTS=solar.w>.5?float3(dot(T,view),dot(B,view),abs(dot(N,view))):float3(0,0,1);
    float3 L=float3(dot(T,lamp),dot(B,lamp),solar.w>.5?dot(N,lamp):.65);
    float footprint=max(length(gx),length(gy));
    float nearWeight=eye.w>1.5?1-smoothstep(.0018,.0046,footprint):0;
    float amount=reliefParams.y*(layer==134?.38:1.0)*nearWeight*smoothstep(.09,.36,viewTS.z);
    // Keep the zero plane at half height, then refine the first intersection.
    [branch] if(solar.w>.5 && amount>.0001 && layer!=36 && abs(det)>1e-12){
        float2 ray=viewTS.xy*(amount/max(.28,viewTS.z));
        int steps=6+(int)(6*(1-saturate(viewTS.z)));
        float2 offset=ray/steps;
        float2 cursor=uv+.5*ray;
        float prev=1-detailMap.SampleLevel(repeatUV,float3(cursor,layer),0).a;
        [loop] for(int k=1;k<=steps;++k){
            cursor-=offset;
            float gap=1-(float)k/steps-detailMap.SampleLevel(repeatUV,float3(cursor,layer),0).a;
            if(gap<=0){cursor+=offset*saturate(-gap/max(prev-gap,.00001));break;}
            prev=gap;
        }
        uv=cursor;
    }
    float4 base=surfaces.SampleGrad(repeatUV,float3(uv,layer*3),gx,gy);
    float4 packedN=surfaces.SampleGrad(repeatUV,float3(uv,layer*3+1),gx,gy);
    float4 glow=surfaces.SampleGrad(repeatUV,float3(uv,layer*3+2),gx,gy);
    float2 slope=packedN.xy*2-1;
    float ao=pow(saturate(packedN.b),1.4);
    [branch] if(nearWeight>0){
        float4 fine=detailMap.SampleGrad(repeatUV,float3(uv,layer),gx,gy);
        base.rgb=lerp(base.rgb,fine.rgb,nearWeight);
        float du=detailMap.SampleGrad(repeatUV,float3(uv+float2(.0009765625,0),layer),gx,gy).a;
        float dv=detailMap.SampleGrad(repeatUV,float3(uv+float2(0,.0009765625),layer),gx,gy).a;
        slope+=nearWeight*(fine.a-float2(du,dv))*1.15;
        ao*=1-.28*nearWeight*saturate(1-2*fine.a);
    }
    float3 n=normalize(float3(slope*reliefParams.x,max(.18,sqrt(saturate(1-dot(slope,slope))))));
    float3 H=L+viewTS;H*=rsqrt(max(dot(H,H),1e-10));
    float nl=saturate(dot(n,L)),nv=max(.08,saturate(dot(n,viewTS))),nh=saturate(dot(n,H));
    float rough=clamp(base.a,.22,1),a2=rough*rough*rough*rough;
    float denom=1+nh*nh*(a2-1);
    float D=a2/(3.141593*denom*denom);
    float k=(rough+1)*(rough+1)*.125;
    float visibility=.25/((nv*(1-k)+k)*(nl*(1-k)+k));
    float3 F0=lerp(float3(.04,.04,.04),base.rgb,packedN.a);
    float3 F=F0+(1-F0)*pow(1-saturate(dot(H,viewTS)),5);
    float direct=solar.w>.5?smoothstep(-.08,.2,solar.y):1;
    float3 paint=lerp(tint*(.38+base.rgb*1.22),base.rgb*(.5+dot(tint,float3(.25,.47,.13))),paintMix);
    float shade=1+direct*(.76*(nl-saturate(L.z))+.18*(saturate(L.z)-.5));
    return ao*(paint*clamp(shade,.36,1.65)+min(.65,D*F*visibility*nl)*direct)+glow.rgb;
}
)"
R"(// Sample one projection of the same opaque surface. Derivatives are taken
// before choosing a projection, so tile and triangle boundaries share LOD.
float3 groundLayer(int id,float2 uv,float2 dx,float2 dy,float2 light,float2 view,float facing){
    float weight=eye.w>1.5?1-smoothstep(.0018,.0046,max(length(dx),length(dy))):0;
    float h=.5;
    [branch] if(weight>0){
        h=detailMap.SampleGrad(repeatUV,float3(uv,id),dx,dy).a;
        uv+=view*(h-.5)*reliefParams.y*weight*smoothstep(.12,.55,facing)/max(.38,facing);
    }
    float4 base=surfaces.SampleGrad(repeatUV,float3(uv,id*3),dx,dy);
    float4 mapN=surfaces.SampleGrad(repeatUV,float3(uv,id*3+1),dx,dy);
    [branch] if(weight>0)base.rgb=lerp(base.rgb,detailMap.SampleGrad(repeatUV,float3(uv,id),dx,dy).rgb,weight);
    float2 slope=(mapN.xy*2-1)*reliefParams.x;
    float diffuse=clamp(1+dot(slope,light)*.72,.65,1.35);
    return base.rgb*diffuse*lerp(.28,1,mapN.b)*(1-.12*weight*saturate(1-2*h));
}
float3 groundPlane(float2 uv,float2 dx,float2 dy,float2 light,float2 view,float facing,float3 mixWeight){
    float3 result=0;
    [branch] if(mixWeight.x>0)result+=mixWeight.x*groundLayer(0,uv,dx,dy,light,view,facing);
    [branch] if(mixWeight.y>0)result+=mixWeight.y*groundLayer(3,uv,dx,dy,light,view,facing);
    [branch] if(mixWeight.z>0)result+=mixWeight.z*groundLayer(1,uv,dx,dy,light,view,facing);
    return result;
}
)"
R"(float daylight(){return smoothstep(-.14,.26,solar.y);}
float twilight(){return 1-smoothstep(.0,.35,abs(solar.y));}
float3 horizonTint(){
    float3 horizon=lerp(float3(.075,.11,.21),float3(.66,.83,.98),daylight());
    return lerp(horizon,float3(1,.52,.29),.83*twilight());
}
float3 skyColor(float3 ray){
    float3 skyTop=lerp(float3(.013,.019,.067),float3(.13,.44,.87),daylight());
    float3 sky=lerp(horizonTint(),skyTop,pow(saturate(ray.y),.58));
    float sunDistance=length(ray-solar.xyz);
    float moonDistance=length(ray+solar.xyz);
    float3 sunlight=lerp(float3(1,.52,.22),float3(1,.97,.81),smoothstep(0,.44,solar.y));
    float above=smoothstep(-.055,.01,ray.y);
    sky+=sunlight*(.38*exp(-sunDistance*5)+.48*exp(-sunDistance*25))*above;
    sky=lerp(sky,sunlight,(1-smoothstep(.036,.040,sunDistance))*above);
    sky+=float3(.23,.34,.6)*exp(-moonDistance*14)*above;
    sky=lerp(sky,float3(.79,.91,1),(1-smoothstep(.027,.03,moonDistance))*above);
    float3 cell=ray*174;
    float seed=pixelNoise(floor(cell.xy)+floor(cell.z)*float2(113,41));
    float star=step(.993,seed)*(1-smoothstep(.035,.26,length(frac(cell)-.5)));
    sky+=star*smoothstep(.04,.37,ray.y)*(1-daylight())*smoothstep(.035,.05,moonDistance);
    return sky;
}
static const uint panelFont[30]={23530u,27566u,14627u,27502u,31143u,18855u,15203u,23533u,29847u,10825u,23469u,31012u,23549u,24573u,11114u,18862u,5994u,23470u,29351u,9367u,31597u,11117u,24557u,23213u,9389u,30863u,29874u,31118u,25230u,5101u};
)"
R"(float4 PS(P p):SV_TARGET {
  if(p.mat==-20000)return float4(skyColor(normalize(p.c)),1);
  // Metric editor grid. Filter each spacing in screen pixels at grazing angles.
  if(p.mat==-10001){
    float2 pos=p.world.xz;
    float2 footprint=max(fwidth(pos),float2(.00001,.00001));
    float2 minorDist=abs(frac(pos+.5)-.5)/footprint;
    float2 majorDist=abs(frac(pos*.1+.5)-.5)*10/footprint;
    float2 minorInk=saturate(1-minorDist)*saturate(1-footprint*2);
    float2 majorInk=saturate(1.25-majorDist)*saturate(1-footprint*.2);
    float2 axes=saturate(1.55-abs(pos)/footprint);
    float3 sky=float3(.065,.085,.13);
    float3 c=lerp(sky,float3(.19,.25,.30),max(minorInk.x,minorInk.y));
    c=lerp(c,float3(.33,.42,.49),max(majorInk.x,majorInk.y));
    c=lerp(c,float3(.58,.23,.25),axes.y);
    c=lerp(c,float3(.24,.55,.40),axes.x);
    return float4(lerp(c,sky,smoothstep(65,100,max(abs(pos.x),abs(pos.y)))),1);
  }
  if(p.mat>=8192){
    uint key=(uint)p.mat-8192u;
    uint a=key&127u,b=(key>>7)&127u;
    float2 uv=saturate(p.fabric);
    float f=field9(key>>14,uv);
    float aa=clamp(.55*fwidth(f),.018,.24);
    float cover=smoothstep(.5-aa,.5+aa,f);
    float t=field9((uint)round(p.c.r),uv);
    float width=max(.008,fwidth(t));
    float3 col=lerp(swatch(a),swatch(b),cover)*p.c.b;
    if(p.c.g>=0){
        col*=1-.39*smoothstep(.45,.55,t);
        float dash=frac((p.p.x+.67*p.p.y)/10+.5*p.c.g);
        float stroke=1-smoothstep(.36,1.13,abs(t-.5)/width);
        col=lerp(col,dash<.6?float3(1,.84,.42):float3(.12,.16,.19),stroke);
    }
    if(p.c.g<2 && ((f<.5 && a==0)||(f>=.5 && b==0)))discard;
    return float4(col,1);
  }

  // Body-space guide lines are part of the white surface, with pixel-width antialiasing.
  if(p.mat>=1100 && p.mat<1154){
    int zone=(int)p.mat-1100;
    float3 q=float3(p.fabric,p.c.b);
    float3 fw=max(fwidth(q),.0001);
    float dy=min(abs(q.y),abs(q.y-1));
    float dist=min(abs(q.x)/fw.x,min(dy/fw.y,abs(q.z)/fw.z));
    float armhole=abs(p.c.g)/max(.0001,fwidth(p.c.g));
    if(zone==2||zone==4||zone==7||zone==16||zone==17)dist=min(dist,armhole);
    if((zone>=32&&zone<=33)||zone>=46)dist=min(dist,abs(abs(q.x)-1)/fw.x);
    float coverage=1-smoothstep(.35,1.12,dist);
    // Same quadrant order as panelId. Hide labels before they overlap at distance.
    // Invert the surface-to-screen Jacobian so glyphs stay upright on either side.
    float2 qdx=ddx(q.xy),qdy=ddy(q.xy);
    float jac=qdx.x*qdy.y-qdx.y*qdy.x;
    float2 diff=q.xy-float2(sign(q.x)*.46,.5);
    float2 px=float2(diff.x*qdy.y-diff.y*qdy.x,qdx.x*diff.y-qdx.y*diff.x)/(abs(jac)>1.e-10?jac:1);
    int2 cell=(int2)floor(px/2.55+float2(zone>=26?5.5:3.5,2.5));
    if(abs(jac)>1.e-10 && fw.x<.046 && fw.y<.061 && all(cell>=0) && cell.x<(zone>=26?11:7) && cell.y<5 && cell.x%4!=3){
        int digit=26+(q.x>=0?1:0)+(q.z>=0?2:0);
        int glyph=zone>=26?(cell.x<3?zone/26-1:cell.x<7?zone%26:digit):(cell.x<3?zone:digit);
        uint bits=panelFont[glyph];
        if(((bits>>(cell.y*3+2-cell.x%4))&1u)!=0u)coverage=1;
    }
    return float4(lerp(p.c.r*float3(.98,.97,.94),float3(.11,.23,.26),coverage),1);
  }
  if(p.mat>990.5&&p.mat<991.5)return float4(lerp(p.c,float3(.065,.085,.13),p.fog*.85),.28);
  if(p.mat==-15)return float4(p.c,saturate(p.fabric.x));
  if(p.mat==-10)return float4(p.c,.63);
  if(p.mat==-11)return float4(p.c,.86);
  if(p.mat==-14){
    float3 bary=float3(p.fabric,1-p.fabric.x-p.fabric.y);
    float3 d=bary/max(fwidth(bary),float3(.00001,.00001,.00001));
    float edgeInk=1-smoothstep(.18,.78,min(d.x,min(d.y,d.z)));
    return float4(lerp(p.c*.78,float3(.09,.88,.88),edgeInk*.86),1);
  }
  if(p.mat==-16){
    float4 sprite=libraryArt.Sample(rpgSampler,p.fabric);
    clip(sprite.a-.015);
    return float4(sprite.rgb*p.c,sprite.a);
  }
  if(p.mat==-12){float4 art=libraryArt.Sample(rpgSampler,p.c.xy);art.rgb+=float3(.42,1,1)*max(0,p.c.z-1);return art;}
  if(p.mat<-.5){float4 art=rpgArt.Sample(rpgSampler,float3(p.c.xy,-p.mat-1));art.a*=p.c.z;if(p.mat==-8)art.rgb+=float3(.42,1,1)*p.fabric.x;return art;}
  float3 color=p.c;float alpha=1;
  float focus=p.glow;
  int sid=-1;
  int codeMat=(int)p.mat;
  bool paintedSkin=codeMat>=1450 && codeMat<=1504 && frac(p.mat)>0;
  if(paintedSkin || (codeMat>=4096 && codeMat<8192)){
    int layer=paintedSkin?(int)round(frac(p.mat)*256)-1:(codeMat-4096)/16;
    int inkLevel=codeMat&15;
    bool facial=inkLevel!=15;
    // Apply the finish before freckles and portrait ink. Keep eye, brow,
    // hair and garment shaders independent of the character's skin.
    if(eye.w>.5){
      float2 texUV=paintedSkin?p.specks.xy*2.5:(facial?p.fabric*2.5:p.fabric);
      bool natural=layer==clothMap[62];
      float3 finished=finishSurface(layer,texUV,p.c,p.world,natural?.06:.55);
      color=lerp(p.c,finished,natural?.55:1.0);
    }
    if(!paintedSkin)codeMat=facial?1510+inkLevel:2000;
  }
  if(codeMat>=1001 && codeMat<1134)sid=clothMap[codeMat-1000];
  if(codeMat>=1200 && codeMat<1216)sid=stockMap[codeMat-1200];
  bool irisOnly=codeMat>=1800&&codeMat<1930;
  if(irisOnly)codeMat-=500;
  if(codeMat>=1450 && codeMat<=1504){
    float opacity=1-.1*floor((codeMat-1450)/5.0);
    codeMat=1450+(codeMat-1450)%5;
    float3 upper=floor(p.irisTint/1024.0);
    float3 rem=p.irisTint-1024.0*upper;
    float3 lower=floor(rem/32.0);
    float3 border=rem-32.0*lower;
    float2 uv=paintedSkin?p.specks.zw:p.fabric;
    float x=abs(uv.x);
    float arch=exp(-55.0*(x-.27)*(x-.27));
    float width=codeMat==1453?.86:codeMat==1454?1.09:1;
    x/=width;
    float curve=saturate(1-x*x);
    float top=curve*(.68+.24*arch);
    float bottom=curve*.83;
    if(codeMat==1451){top=curve*(.54+.55*arch);bottom=curve*.91;}
    if(codeMat==1452){top=pow(curve,.70)*.94;bottom=pow(curve,.68)*1.05;}
    if(codeMat==1453){top=curve*(.79+.35*arch);bottom=curve*1.10;}
    if(codeMat==1454){top=curve*(.39+.12*arch);bottom=curve*.47;}
    float y=uv.y+.04*x*x;
    float dist=max(max(y-top,-y-bottom),x-1);
    float aa=clamp(fwidth(dist),.012,.07);
    float mask=1-smoothstep(-aa,aa,dist);
    float3 lipstick=lerp(lower,upper,smoothstep(-.025,.025,y));
    float rim=1-smoothstep(.015,.15,-dist);
    lipstick=lerp(lipstick,border,rim)*packTint.xyz/31.0;
    float gloss=exp(-55*(y+.36)*(y+.36)-10*x*x);
    lipstick*=.76+.22*curve-.29*exp(-95*y*y);
    lipstick+=.16*gloss*(.78+.22*cos(uv.x*110));
    color=lerp(color*packTint.xyz,lipstick,mask*opacity);
  }else if(codeMat>=1300 && codeMat<1430){
    int slot=(codeMat-1300)%65;
    float2 pos=p.fabric;
    float r=length(pos);
    float edge=max(.006,fwidth(r));
    float mask=1-smoothstep(1-edge,1+edge,r);
    float3 dye;
    if(slot==0){
      // Imported iris island, with the pupil and the two catchlights
      // following the same moving center as the coloured disc.
      float2 uv=float2(161,184)+float2(-132*pos.x+20*pos.y,-16*pos.x-157*pos.y);
      dye=portraitArt.SampleLevel(rpgSampler,uv/2048.0,0).rgb;
      dye=lerp(dye,float3(.10,.18,.27),smoothstep(.83,.98,r));
      float pupil=length(pos*float2(1.12,1));
      dye=lerp(dye,float3(.07,.105,.18),1-smoothstep(.17,.23,pupil));
    }else{
      int cell=slot-1;
      float2 tile=float2(cell%8,cell/8);
      float4 png=irisArt.SampleLevel(rpgSampler,(tile+clamp(pos*float2(.5,-.5)+.5,.005,.995))/8,0);
      mask*=png.a;
      dye=png.rgb;
    }
    if(codeMat>=1365){
      float value=dot(dye,float3(.3,.55,.15));
      dye=p.irisTint*saturate(value*2.25);
    }
    if(slot==0){
      float shine=min(length((pos-float2(.38,.45))*float2(.85,1))-.21,
                      length(pos-float2(-.57,-.28))-.065);
      dye=lerp(dye,float3(.88,.94,1),1-smoothstep(-.012,.012,shine));
    }
    if(irisOnly)clip(mask-.5);
    if(focus>=1){
      float pairValue=focus-1;
      float whiteFocus=floor(pairValue/256);
      focus=lerp(whiteFocus,pairValue-256*whiteFocus,mask)/255;
    }
    color=lerp(p.c,dye,mask)*packTint.xyz;
)"
R"(  }else if(codeMat==1224){
    color=portraitArt.Sample(rpgSampler,p.fabric).rgb*packTint.xyz;
  }else if(codeMat>=1510&&codeMat<=1520){
    float3 tex=portraitArt.Sample(rpgSampler,p.fabric).rgb;
    float ink=(1-smoothstep(139.0,198.0,tex.r*255))*saturate((tex.r-tex.b)*5);
    float2 grid=p.fabric*106;
    float2 cell=floor(grid);
    float n=pixelNoise(cell);
    float2 center=.22+.56*float2(pixelNoise(cell+19),pixelNoise(cell+83));
    float radius=.06+.09*n;
    float aa=clamp(length(fwidth(grid))*.45,.01,.15);
    float dots=(1-smoothstep(radius-aa,radius+aa,length(frac(grid)-center)))*step(.54,n);
    color=lerp(color,p.specks.rgb,dots*p.specks.a);
    color=lerp(color,p.irisTint,ink*(codeMat-1510)*.1)*packTint.xyz;
    if(focus>=1)focus=(focus-1)*ink;
  }else if(codeMat>=1230&&codeMat<=1240){
    float3 art=portraitArt.Sample(rpgSampler,p.fabric).rgb;
    float ink=(1-smoothstep(139.0,198.0,art.r*255.0))*saturate((art.r-art.b)*5);
    color=lerp(p.c,p.irisTint,ink*(codeMat-1230)*.1)*packTint.xyz;
  }else if(codeMat==1223){
    // Head_Skin has peach fills on the lids and ears, separate from
    // the brown ink. Resolve the fills to the same lit skin as the face.
    float3 art=portraitArt.Sample(rpgSampler,p.fabric).rgb;
    float3 rgb=art*255.0;
    float2 texel=p.fabric*2048.0;
    bool brow=texel.y>1951 && texel.x>448 && texel.x<1082;

    if(brow){
      color=float3(.49,.285,.18)*packTint.xyz;
    }else if(rgb.r>rgb.g && rgb.g>rgb.b){
      float warm=smoothstep(8.0,18.0,rgb.r-rgb.b);
      float fill=warm*smoothstep(139.0,198.0,rgb.r);
      color=lerp(art*packTint.xyz,p.c,fill);
    }else{
      color=art*packTint.xyz;
    }
  }else if(codeMat==1222){
    float grain=pixelNoise(floor(p.world.xz*80+p.world.y*80))-.5;
    color*=1+.085*grain;
  }else if(codeMat==1221){
    float2 xy=p.fabric*2-1;
    float r=length(xy),a=atan2(xy.y,xy.x+.000001);
    float radius=length(xy-float2(.085,-.048))+.013*sin(a*5+r*7)+.008*sin(a*9);
    float phase=radius*11+.19*sin(radius*18);
    float rings=(1-smoothstep(.08,.49,fwidth(phase)))*pow(.5+.5*cos(6.283185*phase),5);
    float split=(1-smoothstep(.001,.014,abs(xy.y+.31*xy.x+.007*sin(xy.x*24))))*smoothstep(.45,.9,xy.x);
    color*=1.13-.22*rings-.32*split-.16*smoothstep(.92,1.03,r)+.045*sin(phase*3.14);
  }else if(codeMat==2000){
    // Already shaded in bind-space coordinates above.
  }else if(eye.w>.5 && sid>=0){
    color=finishSurface(sid,p.fabric,p.c,p.world,codeMat>=1200 ? .51 : (sid>=69 || codeMat>=1032 ? .87 : .25));
  }else if(p.mat>=1200 && p.mat<1216){
    int k=(int)p.mat-1200;
    float2 uv=p.fabric;
    float fade=1-smoothstep(.008,.05,max(length(ddx(uv)),length(ddy(uv))));
    float n=pixelNoise(floor(uv*86))-.5;
    if(k==1)uv=uv.yx;
    float a=uv.x+.009*sin(uv.y*13+uv.x*7)+.004*sin(uv.y*27);
    float tone=.05*n;
    if(k<=3||k==13||k==14){
      float grain=sin(a*96+sin(a*45)*2);
      tone+=(k==0?.22:k==2||k==14?.035:.115)*grain;
      if(k==0||k==13)tone+=.31*(pixelNoise(floor(float2(a*40,uv.y*4)))-.5);
    }else if(k==4||k==5){
      float node=abs(frac(uv.y*3)-.5);
      tone+=.05*sin(uv.x*176)+.19*(1-smoothstep(.012,.052,node))-.34*(1-smoothstep(.003,.015,node));
    }else if(k==8||k==15||k==7){
      float2 cell=uv*(k==8?float2(3,7):k==7?float2(2,2):float2(2,4));
      if(k!=7)cell.x+=.5*fmod(abs(floor(cell.y)),2);
      float2 d=abs(frac(cell)-.5);
      tone+=.24*(pixelNoise(floor(cell))-.5)-.42*smoothstep(.445,.49,max(d.x,d.y));
    }else if(k==9)tone+=.19*cos(uv.x*38)-.33*smoothstep(.89,1,frac(uv.y*4));
    else if(k==10)tone+=.44*(pixelNoise(floor(uv*float2(109,4)))-.5);
    else if(k==11)tone+=.18*cos(uv.y*150+uv.x*72);
    else tone+=(k==6?.38:.14)*(pixelNoise(floor(uv*14))-.5)+.19*n;
    color*=1+fade*tone;
  }else if(p.mat>=1000.5){

    // Fine material grain is suppressed when smaller than a screen pixel.
    int fabric=(int)p.mat-1000;
    if(fabric>=16 && fabric<=31){
      float2 uv=p.fabric;
      float footprint=max(length(ddx(uv)),length(ddy(uv)));
      float coarse=1-smoothstep(.018,.065,footprint);
      float fine=1-smoothstep(.003,.015,footprint);
      float2 f=uv*float2(10,13);
      float grain=pixelNoise(floor(uv*150))-.5;
      float pattern=0;
      if(fabric==16){
        float phase=f.y+.29*sin(f.x*1.9+sin(f.y))+.13*sin(f.x*4+f.y);
        float width=.115+.095*sin(f.x*1.65+floor(phase)*2.41);
        pattern=-.78*(1-smoothstep(width,width+.065,abs(frac(phase)-.5)));
      }else if(fabric==17){
        float2 cell=floor(f),d=frac(f)-.5;
        float r=pixelNoise(cell);
        d+=.22*(float2(r,pixelNoise(cell+9))-.5);
        float dist=length(d*float2(1,.83))+.035*sin(d.x*28+r*9);
        pattern=-.75*(1-smoothstep(.048,.10,abs(dist-.23)))*smoothstep(-.22,-.07,d.y+r*.28);
        pattern-=.22*(1-smoothstep(.12,.22,dist));
      }else if(fabric==19){
        float2 a=sin(uv*62.83);
        pattern=.31*pow(abs(a.x*a.y),4)-.15*smoothstep(.88,1,abs(a.x+a.y)*.5);
      }else if(fabric==20)pattern=.045*sin(uv.y*73);
      else if(fabric==21)pattern=.1*sin(f.x*.6+f.y*.7);
      else if(fabric==22||fabric==23){
        float2 thread=sin(uv*510);
        pattern=fine*(fabric==22?.11:.19)*thread.x*thread.y;
      }else if(fabric==24){
        float2 d=abs(frac(float2(f.x+f.y,f.x-f.y)*.56)-.5);
        pattern=.1-.34*(1-smoothstep(.01,.095,min(d.x,d.y)));
      }else if(fabric==25||fabric==31){
        float2 a=f*(fabric==25?2.5:1.25);
        a.x+=.5*fmod(abs(floor(a.y)),2.0);
        float2 d=frac(a)-.5;
        float edge=fabric==25?length(d*float2(1,1.28))-.36:d.y+.36-1.6*d.x*d.x;
        pattern=.27*(1-smoothstep(.02,.11,abs(edge-.08)))-.53*(1-smoothstep(.01,.085,abs(edge)));
        if(fabric==25)pattern*=1-smoothstep(.006,.026,footprint);
      }else if(fabric==30)pattern=.19*sin(f.y*12+4*sin(f.x*2+sin(f.y*3))+sin(f.x*5));
      float noiseStrength=fabric==18||fabric==27?0:(fabric==26?.31:.105);
      color*=1+coarse*pattern+fine*noiseStrength*grain;
    }else if(fabric==11||fabric==15){
      // Polished gemstone faces are shaded in geometry. No cloth grain.
    }else if(fabric!=3&&fabric!=10&&fabric!=12){
      float scale=fabric==1?155.0:(fabric==4||fabric==5)?72.0:fabric==8?54.0:105.0;
      float2 q=p.fabric*scale;
      float2 cell=floor(q);
      float n=pixelNoise(cell);
      float fade=1.0-saturate(max(length(ddx(q)),length(ddy(q)))-0.5);
      float weave=sin(q.y*3.14159)*sin(q.x*3.14159);
      float nap=pixelNoise(floor(q*.34));
      float textureValue=0;
      if(fabric==1)textureValue=.025*weave+.025*(n-.5);
      else if(fabric==2||fabric==8||fabric==14)textureValue=.22*(n-.5)+.13*(nap-.5);
      else if(fabric==4||fabric==5)textureValue=.16*(n-.5)+.07*(nap-.5);
      else if(fabric==6)textureValue=.035*weave+.03*(n-.5);
      else if(fabric==7)textureValue=.065*weave+.045*(n-.5);
      else if(fabric==13)textureValue=.20*(pixelNoise(floor(q*float2(.08,1.0)))-.5);
      else if(fabric==9)textureValue=.085*weave+.07*(n-.5);
      color*=1.0+fade*textureValue;
    }else{
      // Very fine anisotropic brushed grain; the embossed crest remains geometry.
      float2 q=p.fabric*float2(158.0,28.0);
      float fade=1.0-saturate(max(length(ddx(q)),length(ddy(q)))-.5);
      float grain=pixelNoise(floor(q));
      color*=1.0+fade*.085*(grain-.5);
    }
)"
R"(  }else if(p.mat>989.5&&p.mat<990.5){
    // Continuous material noise in world coordinates, not a repeated block atlas.
    float2 uv=p.world.xz*3.0+p.world.y*float2(.37,.53);
    float2 cell=floor(uv),f=frac(uv);f=f*f*(3.0-2.0*f);
    float n=lerp(lerp(pixelNoise(cell),pixelNoise(cell+float2(1,0)),f.x),lerp(pixelNoise(cell+float2(0,1)),pixelNoise(cell+1),f.x),f.y);
    float detail=pixelNoise(floor(p.world.xz*36+p.world.y*12));
    float fade=1.0-saturate(max(length(ddx(uv)),length(ddy(uv)))-.5);
    float3 sn=p.c*rsqrt(max(dot(p.c,p.c),1e-8));
    float grassMix=smoothstep(.1,.9,p.fabric.x+.12*(n-.5));
    float rockMix=smoothstep(.05,.95,p.fabric.y+.08*(n-.5));
    float3 mw=float3((1-grassMix)*(1-rockMix),grassMix*(1-rockMix),rockMix);
    float3 earth=mw.x*float3(.36,.24,.15)+mw.y*float3(.22,.53,.18)+mw.z*float3(.34,.32,.33);
    float3 q=p.world*.44,dx=ddx(q),dy=ddy(q),Vdir=normalize(eye.xyz-p.world);
    float3 weights=sn*sn;weights*=weights;
    weights=max(weights-.001,0);
    weights/=max(.00001,weights.x+weights.y+weights.z);
    float facing=abs(dot(sn,Vdir));
    color=earth;
    if(eye.w>.5){
        float3 tex=0;
        [branch] if(weights.x>0)tex+=weights.x*groundPlane(q.zy,dx.zy,dy.zy,solar.zy,Vdir.zy,facing,mw);
        [branch] if(weights.y>0)tex+=weights.y*groundPlane(q.xz,dx.xz,dy.xz,solar.xz,Vdir.xz,facing,mw);
        [branch] if(weights.z>0)tex+=weights.z*groundPlane(q.xy,dx.xy,dy.xy,solar.xy,Vdir.xy,facing,mw);
        color=lerp(earth*(.38+tex*1.22),tex*(.5+dot(earth,float3(.25,.47,.13))),.35);
    }else color*=.84+.24*n+.10*detail*fade;
    color*=packTint.xyz*(.60+.40*saturate(dot(sn,solar.xyz)));
    alpha=1;
    if(packTint.w>0.5){
      uint2 xy=(uint2)(frac(p.world.xz)*8.0);
      uint bits=tiles[xy.y/4][xy.y%4];
      float value=float((bits>>(4*xy.x))&15u)/15.0;
      color*=lerp(1.0,.5+value,fade);
    }
  }else if(p.mat>0.5){
    int code=(int)p.mat-1;
    int id=code/8;if(id==8)alpha=.30;else if(id==9)alpha=.56;else if(id==25)alpha=.70; int face=code-id*8; int axis=face/2; int side=face-axis*2;
    float2 uv=axis==0?p.world.yz:(axis==1?p.world.xz:p.world.xy);
    float2 px=floor(frac(uv)*16.0);
    float n=pixelNoise(px+float2(id*19,face*7));
    float grain=pixelNoise(floor(px/2.0)+float2(id*7,face*11));
    int blockLayer=blockMap[clamp(id,0,25)];
    if(eye.w>.5 && id<=25 && blockLayer>=0){
      if(id==1 && !(axis==1 && side==1))blockLayer=0;
      color=finishSurface(blockLayer,uv,color,p.world,.54);
    }else if(id==1){
      float y=frac(p.world.y)*16.0;
      float fringe=11.0+floor(pixelNoise(float2(px.x+px.y,5))*4.0);
      if((axis==1&&side==0)||(axis!=1&&y<fringe))
        color*=float3(1.54,.65,.74);
      color*=.83+.19*n+.15*grain;
    }else if(id==3){color*=.79+.27*n+.15*grain;}
    else if(id==10){color*=.55+.55*n+.38*grain;}
    else color*=.86+.23*n;
  }
  if(focus>0)color=lerp(color,float3(.32,1,.91),saturate(focus));
  if(solar.w>.5){
    float3 lightColor=lerp(float3(.38,.47,.71),float3(1.06,1.03,.98),daylight());
    lightColor+=twilight()*float3(.31,.06,-.08);
    float3 faceNormal=cross(ddy(p.world),ddx(p.world));
    faceNormal*=rsqrt(max(dot(faceNormal,faceNormal),1e-16));
    if(dot(faceNormal,eye.xyz-p.world)<0)faceNormal=-faceNormal;
    float diffuse=saturate(dot(faceNormal,solar.xyz));
    float direct=lerp(.82,1.14,diffuse);
    if(codeMat==990)direct=1;
    color*=lightColor*lerp(1,direct,daylight());
    return float4(lerp(color,horizonTint(),p.fog*.93),alpha);
  }
  return float4(lerp(color,float3(.065,.085,.13),p.fog*.85),alpha);
}
)";
}

