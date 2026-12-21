#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <memory>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdio>
#include <iterator>
#include <climits>
#include "World.h"
#include "BaseBlank.h"
#include "LowPoly.h"
#include "Appearance.h"
#include "Identity.h"
using Microsoft::WRL::ComPtr;
using namespace DirectX;
using namespace edw;
struct Vertex { float x,y,z,r,g,b,ui; };
struct Color {float r,g,b;};
static void ck(HRESULT hr){if(FAILED(hr)){char msg[80];std::snprintf(msg,sizeof msg,"DirectX error 0x%08lX",static_cast<unsigned long>(hr));throw std::runtime_error(msg);}}
static D3D12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE t){D3D12_HEAP_PROPERTIES h{};h.Type=t;h.CreationNodeMask=h.VisibleNodeMask=1;return h;}
static D3D12_RESOURCE_DESC buffer(UINT64 bytes){D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;}
static D3D12_RESOURCE_BARRIER barrier(ID3D12Resource* r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER t{};t.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;t.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};return t;}
static constexpr const char* shader=R"(
cbuffer Scene : register(b0) { row_major float4x4 vp; float4 eye; };
struct V {float3 p:POSITION;float3 c:COLOR;float ui:TEXCOORD0;};
struct P {float4 p:SV_POSITION;float3 c:COLOR;float fog:TEXCOORD0;};
P VS(V v) {P o; o.p=v.ui>0.5?float4(v.p,1):mul(float4(v.p,1),vp);
o.c=v.c; o.fog=v.ui>0.5?0:saturate((distance(v.p,eye.xyz)-10)/36); return o;}
float4 PS(P p):SV_TARGET {return float4(lerp(p.c,float3(.065,.085,.13),p.fog*.85),1);}
)";
class Renderer {
    static constexpr UINT N=2, capacity=400000;
    ComPtr<ID3D12Device> device;ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;ComPtr<ID3D12DescriptorHeap> rtHeap,dsHeap;
    ComPtr<ID3D12Resource> targets[N], depth, vertices;
    ComPtr<ID3D12CommandAllocator> allocator;ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12RootSignature> root;ComPtr<ID3D12PipelineState> pso,uiPso;
    ComPtr<ID3D12Fence> fence;HANDLE eventHandle{};UINT64 fenceNumber=0;
    UINT stride{},w{},h{};Vertex* mapped{};
    void wait(){++fenceNumber;ck(queue->Signal(fence.Get(),fenceNumber));if(fence->GetCompletedValue()<fenceNumber){ck(fence->SetEventOnCompletion(fenceNumber,eventHandle));WaitForSingleObject(eventHandle,INFINITE);}}
    void surfaces(){
        auto handle=rtHeap->GetCPUDescriptorHandleForHeapStart();
        for(UINT i=0;i<N;i++){ck(swap->GetBuffer(i,IID_PPV_ARGS(&targets[i])));device->CreateRenderTargetView(targets[i].Get(),nullptr,handle);handle.ptr+=stride;}
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w;d.Height=h;d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_D32_FLOAT;d.SampleDesc.Count=1;d.Flags=D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        D3D12_CLEAR_VALUE clear{};clear.Format=d.Format;clear.DepthStencil.Depth=1;
        auto hp=heap(D3D12_HEAP_TYPE_DEFAULT);ck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_DEPTH_WRITE,&clear,IID_PPV_ARGS(&depth)));
        device->CreateDepthStencilView(depth.Get(),nullptr,dsHeap->GetCPUDescriptorHandleForHeapStart());
    }
public:
    Renderer(HWND hwnd,UINT width,UINT height):w(width),h(height){
        ComPtr<IDXGIFactory4> factory;ck(CreateDXGIFactory2(0,IID_PPV_ARGS(&factory)));
        if(FAILED(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device)))){
            ComPtr<IDXGIAdapter> warp;ck(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp)));ck(D3D12CreateDevice(warp.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device)));
        }
        D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;ck(device->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)));
        DXGI_SWAP_CHAIN_DESC1 sd{};sd.Width=w;sd.Height=h;sd.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=N;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        ComPtr<IDXGISwapChain1> sc;ck(factory->CreateSwapChainForHwnd(queue.Get(),hwnd,&sd,nullptr,nullptr,&sc));ck(sc.As(&swap));factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
        D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.NumDescriptors=N;hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;ck(device->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rtHeap)));
        hd.NumDescriptors=1;hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_DSV;ck(device->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&dsHeap)));stride=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);surfaces();
        D3D12_ROOT_PARAMETER param{};param.ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param.Constants.Num32BitValues=20;param.ShaderVisibility=D3D12_SHADER_VISIBILITY_VERTEX;
        D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=1;rs.pParameters=&param;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ComPtr<ID3DBlob> serialized,error;ck(D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&serialized,&error));ck(device->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(&root)));
        ComPtr<ID3DBlob> vs,ps;ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"VS","vs_5_0",0,0,&vs,&error));ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"PS","ps_5_0",0,0,&ps,&error));
        D3D12_INPUT_ELEMENT_DESC layout[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32_FLOAT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
        D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};p.pRootSignature=root.Get();p.VS={vs->GetBufferPointer(),vs->GetBufferSize()};p.PS={ps->GetBufferPointer(),ps->GetBufferSize()};p.InputLayout={layout,3};
        p.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;p.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;p.RasterizerState.DepthClipEnable=TRUE;
        auto& blend=p.BlendState.RenderTarget[0];blend.SrcBlend=D3D12_BLEND_ONE;blend.DestBlend=D3D12_BLEND_ZERO;blend.BlendOp=D3D12_BLEND_OP_ADD;blend.SrcBlendAlpha=D3D12_BLEND_ONE;blend.DestBlendAlpha=D3D12_BLEND_ZERO;blend.BlendOpAlpha=D3D12_BLEND_OP_ADD;blend.LogicOp=D3D12_LOGIC_OP_NOOP;blend.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
        p.DepthStencilState.DepthEnable=TRUE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;p.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;
        p.DepthStencilState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};p.DepthStencilState.BackFace=p.DepthStencilState.FrontFace;
        p.SampleMask=UINT_MAX;p.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;p.NumRenderTargets=1;p.RTVFormats[0]=sd.Format;p.DSVFormat=DXGI_FORMAT_D32_FLOAT;p.SampleDesc.Count=1;
        ck(device->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&pso)));p.DepthStencilState.DepthEnable=FALSE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;ck(device->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&uiPso)));
        auto hp=heap(D3D12_HEAP_TYPE_UPLOAD);auto bd=buffer(sizeof(Vertex)*capacity);ck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&vertices)));D3D12_RANGE read{0,0};ck(vertices->Map(0,&read,reinterpret_cast<void**>(&mapped)));
        ck(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator)));ck(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator.Get(),pso.Get(),IID_PPV_ARGS(&list)));ck(list->Close());
        ck(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));eventHandle=CreateEvent(nullptr,FALSE,FALSE,nullptr);if(!eventHandle)throw std::runtime_error("Fence event creation failed");
    }
    ~Renderer(){if(vertices&&mapped)vertices->Unmap(0,nullptr);if(eventHandle)CloseHandle(eventHandle);}
    void resize(UINT width,UINT height){if(!width||!height||(width==w&&height==h))return;wait();for(auto& t:targets)t.Reset();depth.Reset();ck(swap->ResizeBuffers(N,width,height,DXGI_FORMAT_R8G8B8A8_UNORM,0));w=width;h=height;surfaces();}
    void draw(const std::vector<Vertex>& v,UINT worldCount,XMMATRIX vp,Vec eye){
        if(v.size()>capacity)throw std::runtime_error("Vertex capacity exceeded");
        memcpy(mapped,v.data(),v.size()*sizeof(Vertex));ck(allocator->Reset());ck(list->Reset(allocator.Get(),pso.Get()));
        UINT i=swap->GetCurrentBackBufferIndex();auto b=barrier(targets[i].Get(),D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);list->ResourceBarrier(1,&b);
        auto rt=rtHeap->GetCPUDescriptorHandleForHeapStart();rt.ptr+=i*stride;auto ds=dsHeap->GetCPUDescriptorHandleForHeapStart();
        const float sky[]={.065f,.085f,.13f,1};list->ClearRenderTargetView(rt,sky,0,nullptr);list->ClearDepthStencilView(ds,D3D12_CLEAR_FLAG_DEPTH,1,0,0,nullptr);list->OMSetRenderTargets(1,&rt,FALSE,&ds);
        D3D12_VIEWPORT viewport{0,0,float(w),float(h),0,1};D3D12_RECT scissor{0,0,LONG(w),LONG(h)};list->RSSetViewports(1,&viewport);list->RSSetScissorRects(1,&scissor);
        struct Constants{XMFLOAT4X4 vp;float eye[4];} c{};XMStoreFloat4x4(&c.vp,vp);c.eye[0]=eye.x;c.eye[1]=eye.y;c.eye[2]=eye.z;
        list->SetGraphicsRootSignature(root.Get());list->SetGraphicsRoot32BitConstants(0,20,&c,0);
        D3D12_VERTEX_BUFFER_VIEW vb{vertices->GetGPUVirtualAddress(),UINT(v.size()*sizeof(Vertex)),sizeof(Vertex)};list->IASetVertexBuffers(0,1,&vb);list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);list->DrawInstanced(worldCount,1,0,0);
        list->SetPipelineState(uiPso.Get());list->DrawInstanced(UINT(v.size())-worldCount,1,worldCount,0);
        b=barrier(targets[i].Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);list->ResourceBarrier(1,&b);ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);ck(swap->Present(1,0));wait();
    }
};
static void tri(std::vector<Vertex>& v,Vec a,Vec b,Vec c,Color co,float ui=0){for(auto p:{a,b,c})v.push_back({p.x,p.y,p.z,co.r,co.g,co.b,ui});}
static void quad(std::vector<Vertex>& v,Vec a,Vec b,Vec c,Vec d,Color co,float ui=0){tri(v,a,b,c,co,ui);tri(v,a,c,d,co,ui);}
static Color shade(Color c,float k){return {c.r*k,c.g*k,c.b*k};}
static void box(std::vector<Vertex>& v,Vec p,Vec s,Color co,float yaw=0){
    Vec q[8];for(int i=0;i<8;i++){float x=(i&1?1.f:-1.f)*s.x*.5f,z=(i&4?1.f:-1.f)*s.z*.5f;q[i]={p.x+x*cosf(yaw)+z*sinf(yaw),p.y+(i&2?s.y:0),p.z-x*sinf(yaw)+z*cosf(yaw)};}
    const int f[6][4]={{0,1,3,2},{4,6,7,5},{0,2,6,4},{1,5,7,3},{2,3,7,6},{0,4,5,1}};
    const float light[]={.64f,.84f,.55f,.77f,1,.4f};
    for(int i=0;i<6;i++)quad(v,q[f[i][0]],q[f[i][1]],q[f[i][2]],q[f[i][3]],shade(co,light[i]));
}
static void rect(std::vector<Vertex>&v,float x,float y,float w,float h,Color c){quad(v,{x,y,0},{x+w,y,0},{x+w,y-h,0},{x,y-h,0},c,1);}
static const char* glyph(char c){
    if(c>='a'&&c<='z')c=char(c-'a'+'A');
    switch(c){
    case 'A':return "01110100011000111111100011000110001";case 'B':return "11110100011000111110100011000111110";
    case 'C':return "01111100001000010000100001000001111";case 'D':return "11110100011000110001100011000111110";
    case 'E':return "11111100001000011110100001000011111";case 'F':return "11111100001000011110100001000010000";
    case 'G':return "01111100001000010111100011000101111";case 'H':return "10001100011000111111100011000110001";
    case 'I':return "11111001000010000100001000010011111";case 'J':return "00111000100001000010000101001001100";
    case 'K':return "10001100101010011000101001001010001";case 'L':return "10000100001000010000100001000011111";
    case 'M':return "10001110111010110101100011000110001";case 'N':return "10001110011010110011100011000110001";
    case 'O':return "01110100011000110001100011000101110";case 'P':return "11110100011000111110100001000010000";
    case 'Q':return "01110100011000110001101011001001101";case 'R':return "11110100011000111110101001001010001";
    case 'S':return "01111100001000001110000010000111110";case 'T':return "11111001000010000100001000010000100";
    case 'U':return "10001100011000110001100011000101110";case 'V':return "10001100011000110001100010101000100";
    case 'W':return "10001100011000110101101011101110001";case 'X':return "10001100010101000100010101000110001";
    case 'Y':return "10001100010101000100001000010000100";case 'Z':return "11111000010001000100010001000011111";
    case '0':return "01110100011001110101110011000101110";case '1':return "00100011000010000100001000010001110";
    case '2':return "01110100010000100010001000100011111";case '3':return "11110000010000101110000010000111110";
    case '4':return "00010001100101010010111110001000010";case '5':return "11111100001000011110000010000111110";
    case '6':return "01110100001000011110100011000101110";case '7':return "11111000010001000100010000100001000";
    case '8':return "01110100011000101110100011000101110";case '9':return "01110100011000101111000010000101110";
    case '.':return "00000000000000000000000000011000110";case '-':return "00000000000000011111000000000000000";
    case '+':return "00000001000010011111001000010000000";case '/':return "00001000100001000100010000100010000";case '%':return "11001110100010000100010001011100110";
    default:return "00000000000000000000000000000000000";
    }
}
static void text(std::vector<Vertex>&v,const char* s,float x,float y,float scale,float aspect,Color c){
    float sx=scale/aspect;for(;*s;s++,x+=6*sx){auto g=glyph(*s);for(int j=0;j<35;j++)if(g[j]=='1')rect(v,x+(j%5)*sx,y-(j/5)*scale,sx*.9f,scale*.9f,c);}
}
static void centered(std::vector<Vertex>&v,const char* s,float y,float scale,float aspect,Color c){text(v,s,-float(strlen(s))*3*scale/aspect,y,scale,aspect,c);}
static std::vector<Vertex> scenery(const World& world){
    std::vector<Vertex> v;v.reserve(90000);
    for(int z=-40;z<40;z++)for(int x=-40;x<40;x++){
        float a=float(x),b=float(z),k=.9f+.1f*sinf(a*1.7f+b*2.1f);
        Color c=std::abs(x)<3&&z>0?Color{.15f,.17f,.19f}:Color{.085f,.135f,.125f};
        quad(v,{a,ground(a,b),b},{a+1,ground(a+1,b),b},{a+1,ground(a+1,b+1),b+1},{a,ground(a,b+1),b+1},shade(c,k));
    }
    for(auto& b:world.obstacles){
        box(v,b.p,b.size,{.23f,.27f,.32f});
        if(b.size.y>2&&b.size.x<2){
            box(v,{b.p.x,b.p.y,b.p.z},{b.size.x*1.3f,.28f,b.size.z*1.3f},{.34f,.34f,.39f});
            box(v,{b.p.x,b.p.y+b.size.y,b.p.z},{b.size.x*1.35f,.22f,b.size.z*1.35f},{.34f,.34f,.39f});
            box(v,{b.p.x,b.p.y+b.size.y+.22f,b.p.z},{.28f,.55f,.28f},{.41f,.24f,.8f});
        }
    }
    for(int i=0;i<18;i++){float x=(i%2?1.f:-1.f)*(9.f+float(i%4)*4),z=-15.f+float(i)*2.7f;
        box(v,{x,ground(x,z),z},{.38f,4.f,.38f},{.12f,.09f,.11f});
        box(v,{x,3.f,z},{2.5f,1.9f,2.4f},{.07f,.16f,.16f},float(i));
        box(v,{x,4.3f,z},{1.6f,1.6f,1.6f},{.1f,.2f,.19f},float(i));
    }
    return v;
}
static appearance::Appearance look,previousLook;
static identity::Selection identityLook,previousIdentity;
static std::unique_ptr<identity::Catalog> identityCatalog;
static float identityClock=0;
static size_t identityPage=0;
static void voiceSound(size_t index){
    if(!identityCatalog||!identityLook.voice||index>=3)return;
    auto& data=identityCatalog->voices[identityLook.voice-1].sounds[index];
    PlaySoundA(reinterpret_cast<LPCSTR>(data.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static void randomIdentity(std::mt19937& rng){
    if(!identityCatalog)return;
    auto choose=[&](size_t n){return std::uniform_int_distribution<size_t>(0,n)(rng);};
    for(size_t i=0;i<identity::faceSlots;++i)identityLook.face[i]=i<4?choose(identityCatalog->faces[i].size()):0;
    for(size_t i=0;i<identity::partSlots;++i)identityLook.part[i]=0;
    identityLook.voice=choose(identityCatalog->voices.size());
    identityLook.nose=std::uniform_real_distribution<float>(.85f,1.15f)(rng);
}

static size_t& bodyChoice=look.body;
static size_t& hairChoice=look.hair;
static size_t& clothChoice=look.cloth;
static bool& eyesEnabled=look.eyes;
static Color material(Vec v){return {v.x,v.y,v.z};}
static bool customizationHint=true;
static void avatar(std::vector<Vertex>&v,const World& w,bool first,const lowpoly::Catalog& catalog,bool preview=false){
    auto p=w.player;float yaw=w.facing;auto part=[&](float x,float y,float z,Vec s,Color c){box(v,{p.x+x*cosf(yaw)+z*sinf(yaw),p.y+y,p.z-x*sinf(yaw)+z*cosf(yaw)},s,c,yaw);};
    if(!first){
        // Ground-contact shadow proxy, not a dynamic shadow map.
        if(!preview)for(int i=0;i<24;i++){float a=i*XM_2PI/24,b=(i+1)*XM_2PI/24;Vec c{p.x,ground(p.x,p.z)+.018f,p.z};Vec q{p.x+.48f*cosf(a),0,p.z+.37f*sinf(a)},r{p.x+.48f*cosf(b),0,p.z+.37f*sinf(b)};q.y=ground(q.x,q.z)+.018f;r.y=ground(r.x,r.z)+.018f;tri(v,c,q,r,{.045f,.06f,.07f});}
        auto idle=blank::sampleClip(0,std::fmod(identityClock,3.f)/3.f);
        auto walking=blank::sampleClip(1,w.gaitPhase);
        auto running=blank::sampleClip(2,w.gaitPhase);
        auto airborne=blank::sampleClip(3,std::clamp(w.airTime/.75f,0.f,1.f));
        auto pose=blank::blend(blank::blend(idle,blank::blend(walking,running,w.runBlend),w.motionBlend),airborne,w.airBlend);
        if(preview&&identityCatalog&&identityLook.motion)pose=identityCatalog->motions[identityLook.motion-1].sample(identityClock);
        const auto& body=catalog.bodies[bodyChoice];
        auto matrices=appearance::transforms(pose,look);
        float footCorrection=-appearance::footHeight(body,matrices,look)*(1.f-w.airBlend);
        const float cy=cosf(yaw),sy=sinf(yaw);
        auto worldPoint=[&](Vec q){return Vec{p.x+q.x*cy+q.z*sy,p.y+q.y+footCorrection,p.z-q.x*sy+q.z*cy};};
        auto drawMesh=[&](const lowpoly::Mesh& mesh,Color color){
            for(auto& t:mesh)for(size_t i=0;i<3;++i){
                Vec local=t.points[i];if(t.bone==10 && &mesh==&body)local=identity::nose(local,identityLook.nose);
                Vec q=worldPoint(appearance::point(matrices,t.bone,local,look));
                Vec n=lowpoly::normal(matrices,t.bone,t.normals[i]);
                n={n.x*cy+n.z*sy,n.y,-n.x*sy+n.z*cy};
                float light=.48f+.52f*std::max(0.f,n.x*.35f+n.y*.84f+n.z*.41f);
                v.push_back({q.x,q.y,q.z,color.r*light,color.g*light,color.b*light,0});
            }
        };
        drawMesh(body,material(appearance::skinPalette[look.skin]));
        if(clothChoice&&!identityLook.part[0]&&!identityLook.part[1]&&!identityLook.part[2]&&!identityLook.part[3]){const auto& cloth=lowpoly::femaleBody(bodyChoice)?catalog.femaleClothes:catalog.maleClothes;drawMesh(cloth[clothChoice-1],material(appearance::clothPalette[look.clothColor]));}
        if(hairChoice&&!identityLook.part[4])drawMesh(catalog.hair[hairChoice-1],material(appearance::hairPalette[look.hairColor]));
        if(identityCatalog){
            for(size_t i=0;i<identity::partSlots;++i)if(identityLook.part[i]){
                const auto& part=identityCatalog->parts[i][identityLook.part[i]-1];
                for(auto& t:part.triangles){
                    auto a=worldPoint(appearance::point(matrices,t.bone,t.points[0],look)),b=worldPoint(appearance::point(matrices,t.bone,t.points[1],look)),c=worldPoint(appearance::point(matrices,t.bone,t.points[2],look));
                    auto n=lowpoly::unit(lowpoly::cross(blank::sub(b,a),blank::sub(c,a)));float light=.55f+.45f*std::abs(n.y);
                    tri(v,a,b,c,material(blank::mul(t.color,light)));
                }
            }
            static size_t cachedBody=999;static std::array<size_t,identity::faceSlots> cached{};
            static std::array<std::vector<identity::Triangle>,identity::faceSlots> decals;
            if(cachedBody!=bodyChoice){cachedBody=bodyChoice;cached.fill(size_t(-1));}
            float blink=std::fmod(identityClock,4.7f);float open=blink>4.5f?std::max(.08f,std::abs(blink-4.6f)*10.f):1.f;
            for(size_t i=0;i<identity::faceSlots;++i){
                auto selected=identityLook.face[i];if(cached[i]!=selected){cached[i]=selected;decals[i].clear();if(selected)decals[i]=identity::project(body,identityCatalog->faces[i][selected-1],i);}
                for(auto& t:decals[i]){
                    std::array<Vec,3> q;for(size_t j=0;j<3;++j){auto local=t.points[j];if(t.bone==10)local=identity::nose(local,identityLook.nose);if(i<2)local.y=.225f+(local.y-.225f)*open;q[j]=worldPoint(appearance::point(matrices,t.bone,local,look));}
                    tri(v,q[0],q[1],q[2],material(t.color));
                }
            }
        }
        if(eyesEnabled&&!identityLook.face[0]){
            // Original face surface with native, optional eye details.
            auto eyeDisc=[&](float center,float y,float rx,float ry,float offset,Color co){
                auto at=[&](float x,float yy,Vec& out){float z;if(!lowpoly::faceDepth(body,x,yy,z))return false;out=worldPoint(appearance::point(matrices,10,{x,yy,z-offset},look));return true;};
                Vec mid;if(!at(center,y,mid))return;
                for(int i=0;i<16;++i){float a=i*XM_2PI/16,b=(i+1)*XM_2PI/16;Vec q,r;if(at(center+rx*cosf(a),y+ry*sinf(a),q)&&at(center+rx*cosf(b),y+ry*sinf(b),r))tri(v,mid,q,r,co);}
            };
            for(float side:{-1.f,1.f}){float x=side*.067f*look.morph[appearance::EyeSpacing],k=look.morph[appearance::EyeSize];eyeDisc(x,.225f,.042f*k,.021f*k,.004f,{.93f,.93f,.95f});eyeDisc(x,.225f,.015f*k,.018f*k,.007f,material(appearance::eyePalette[look.eyeColor]));eyeDisc(x,.225f,.007f*k,.011f*k,.009f,{.03f,.02f,.04f});}
        }
    }
    if(w.magic>0){float d=(.55f-w.magic)*9+1;part(0,1.2f,d,{.29f,.29f,.29f},{.67f,.22f,.96f});}
    if(w.slash>0){for(int i=0;i<10;i++){float a=-1.2f+i*.24f;part(sinf(a)*1.4f,.8f+.1f*i,cosf(a)*1.4f,{.16f,.11f,.16f},{.6f,.77f,1});}}
}
static bool keys[256]{},jumpRequest=false,firstPerson=false,debug=false,focused=true,captured=false,minimized=false;
static enum class Mode{Menu,Playing,Paused,Creator} mode=Mode::Menu;
static UINT width=1280,height=720;static float yaw=0,pitch=.24f;static bool magicRequest=false,slashRequest=false;
static void capture(HWND hwnd,bool on);
enum class Action{FacePrevious,FaceNext,PartPrevious,PartNext,Page,MotionPrevious,MotionNext,VoicePrevious,VoiceNext,VoicePlay,NoseDown,NoseUp,Tab,Body,Hair,Cloth,Skin,HairColor,ClothColor,EyeColor,Eyes,Slider,Random,Reset,Save,Cancel,Focus};
struct Hit {float x,y,w,h;Action action;size_t value;};
static std::vector<Hit> hits;
static Mode creatorReturn=Mode::Menu;
static size_t creatorTab=0;
static float previewYaw=0,previewPitch=.03f,previewZoom=2.6f;
static bool faceFocus=false,previewDrag=false;
static int dragX=0,dragY=0,dragSlider=-1;
static std::filesystem::path appearanceFile;
static std::string saveError;
static std::mt19937 creatorRng(std::random_device{}());
static void openCreator(HWND hwnd){previousLook=look;previousIdentity=identityLook;identityPage=0;creatorReturn=mode;mode=Mode::Creator;capture(hwnd,false);creatorTab=0;previewYaw=0;previewPitch=.03f;previewZoom=2.6f;faceFocus=false;saveError.clear();hits.clear();}
static bool saveLook(){
    auto temp=appearanceFile;temp+=L".tmp";
    {std::ofstream f(temp,std::ios::trunc);if(!appearance::write(f,look))return false;identity::write(f,identityLook);f.close();if(!f)return false;}
    return MoveFileExW(temp.c_str(),appearanceFile.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
static void finishCreator(HWND hwnd,bool save){
    if(save&&!saveLook()){saveError="NO SE PUDO GUARDAR";return;}
    if(!save){look=previousLook;identityLook=previousIdentity;}
    PlaySoundA(nullptr,nullptr,0);
    previewDrag=false;dragSlider=-1;ReleaseCapture();
    mode=save?Mode::Playing:creatorReturn;capture(hwnd,mode==Mode::Playing);
    hits.clear();
}
static void sliderAt(size_t i,float x){
    float t=std::clamp((x-.24f)/.67f,0.f,1.f);
    look.morph[i]=appearance::low[i]+(appearance::high[i]-appearance::low[i])*t;
}
static void creatorClick(HWND hwnd,int mx,int my){
    float x=2.f*mx/std::max(1u,width)-1.f,y=1.f-2.f*my/std::max(1u,height);
    for(auto it=hits.rbegin();it!=hits.rend();++it){const auto h=*it;if(x<h.x||x>h.x+h.w||y>h.y||y<h.y-h.h)continue;
        switch(h.action){
        case Action::Tab:creatorTab=h.value;identityPage=0;faceFocus=h.value==2||h.value==4;break;
        case Action::FacePrevious:case Action::FaceNext:{auto& n=identityLook.face[h.value];auto count=identityCatalog->faces[h.value].size()+1;n=(n+count+(h.action==Action::FaceNext?1:count-1))%count;break;}
        case Action::PartPrevious:case Action::PartNext:{auto& n=identityLook.part[h.value];auto count=identityCatalog->parts[h.value].size()+1;n=(n+count+(h.action==Action::PartNext?1:count-1))%count;break;}
        case Action::Page:identityPage=h.value;break;
        case Action::MotionPrevious:case Action::MotionNext:{auto count=identityCatalog->motions.size()+1;identityLook.motion=(identityLook.motion+count+(h.action==Action::MotionNext?1:count-1))%count;break;}
        case Action::VoicePrevious:case Action::VoiceNext:{auto count=identityCatalog->voices.size()+1;identityLook.voice=(identityLook.voice+count+(h.action==Action::VoiceNext?1:count-1))%count;voiceSound(2);break;}
        case Action::VoicePlay:voiceSound(h.value);break;
        case Action::NoseDown:identityLook.nose=std::max(.7f,identityLook.nose-.05f);break;
        case Action::NoseUp:identityLook.nose=std::min(1.3f,identityLook.nose+.05f);break;
        case Action::Body:look.body=h.value;break;
        case Action::Hair:look.hair=h.value;break;
        case Action::Cloth:look.cloth=h.value;break;
        case Action::Skin:look.skin=h.value;break;
        case Action::HairColor:look.hairColor=h.value;break;
        case Action::ClothColor:look.clothColor=h.value;break;
        case Action::EyeColor:look.eyeColor=h.value;look.eyes=true;break;
        case Action::Eyes:look.eyes=!look.eyes;break;
        case Action::Slider:dragSlider=int(h.value);sliderAt(h.value,x);SetCapture(hwnd);break;
        case Action::Random:appearance::randomize(look,creatorRng);randomIdentity(creatorRng);break;
        case Action::Reset:look=appearance::Appearance{};identityLook={};break;
        case Action::Save:finishCreator(hwnd,true);break;
        case Action::Cancel:finishCreator(hwnd,false);break;
        case Action::Focus:faceFocus=!faceFocus;break;
        }return;
    }
    if(x<.15f&&y<.79f&&y>-.75f){previewDrag=true;dragX=mx;dragY=my;SetCapture(hwnd);}
}
static void capture(HWND hwnd,bool on){
    if(on==captured)return;captured=on;
    if(on){RECT r;GetClientRect(hwnd,&r);POINT a{r.left,r.top},b{r.right,r.bottom};ClientToScreen(hwnd,&a);ClientToScreen(hwnd,&b);RECT clip{a.x,a.y,b.x,b.y};ClipCursor(&clip);SetCapture(hwnd);ShowCursor(FALSE);SetCursorPos((a.x+b.x)/2,(a.y+b.y)/2);}
    else{ClipCursor(nullptr);ReleaseCapture();ShowCursor(TRUE);}
}
static LRESULT CALLBACK wnd(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_SIZE:minimized=wp==SIZE_MINIMIZED;if(!minimized){width=LOWORD(lp);height=HIWORD(lp);if(captured){capture(hwnd,false);capture(hwnd,true);}}return 0;
    case WM_SETFOCUS:focused=true;return 0;
    case WM_KILLFOCUS:if(mode==Mode::Creator){previewDrag=false;dragSlider=-1;ReleaseCapture();}focused=false;std::fill(std::begin(keys),std::end(keys),false);jumpRequest=magicRequest=slashRequest=false;if(mode==Mode::Playing)mode=Mode::Paused;capture(hwnd,false);return 0;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:{
        bool fresh=(lp&(1LL<<30))==0;if(wp<256)keys[wp]=true;
        if(fresh){
            if(wp==VK_RETURN&&mode==Mode::Menu)openCreator(hwnd);
            else if(wp==VK_RETURN&&mode==Mode::Creator)finishCreator(hwnd,true);
            else if(wp==VK_RETURN&&mode==Mode::Paused){mode=Mode::Playing;capture(hwnd,true);}
            else if(wp==VK_F2&&mode!=Mode::Creator)openCreator(hwnd);
            else if(wp==VK_ESCAPE){if(mode==Mode::Creator)finishCreator(hwnd,false);else if(mode==Mode::Menu){DestroyWindow(hwnd);}else if(mode==Mode::Playing){mode=Mode::Paused;capture(hwnd,false);}else{mode=Mode::Playing;capture(hwnd,true);}}
            else if(wp==VK_F5)firstPerson=!firstPerson;
            else if(wp==VK_F3)debug=!debug;
            else if(wp==VK_F6){bodyChoice=(bodyChoice+1)%lowpoly::bodyCount;customizationHint=true;}
            else if(wp==VK_F7){hairChoice=(hairChoice+1)%9;customizationHint=true;}
            else if(wp==VK_F8){clothChoice=(clothChoice+1)%4;customizationHint=true;}
            else if(wp==VK_F9){eyesEnabled=!eyesEnabled;customizationHint=true;}
            else if(wp==VK_F10)customizationHint=!customizationHint;
            else if(wp==VK_MENU&&mode==Mode::Playing)capture(hwnd,!captured);
            else if(wp==VK_SPACE&&mode==Mode::Playing)jumpRequest=true;
        }
        if(msg==WM_SYSKEYDOWN&&wp==VK_F4)return DefWindowProcW(hwnd,msg,wp,lp);return 0;}
    case WM_KEYUP:case WM_SYSKEYUP:if(wp<256)keys[wp]=false;return 0;
    case WM_LBUTTONDOWN:if(mode==Mode::Creator){creatorClick(hwnd,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}if(mode==Mode::Playing){if(!captured)capture(hwnd,true);else magicRequest=true;}return 0;
    case WM_LBUTTONUP:if(mode==Mode::Creator){previewDrag=false;dragSlider=-1;ReleaseCapture();}return 0;
    case WM_MOUSEWHEEL:if(mode==Mode::Creator){previewZoom=std::clamp(previewZoom-GET_WHEEL_DELTA_WPARAM(wp)/120.f*.22f,1.85f,5.f);return 0;}return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_RBUTTONDOWN:if(mode==Mode::Playing&&captured)slashRequest=true;return 0;
    case WM_MOUSEMOVE:if(mode==Mode::Creator){
        int mx=GET_X_LPARAM(lp),my=GET_Y_LPARAM(lp);
        if(dragSlider>=0)sliderAt(size_t(dragSlider),2.f*mx/std::max(1u,width)-1.f);
        if(previewDrag){previewYaw+=(mx-dragX)*.009f;previewPitch=std::clamp(previewPitch+(my-dragY)*.005f,-.45f,.45f);dragX=mx;dragY=my;}return 0;
    }if(captured&&focused&&mode==Mode::Playing){
        RECT r;GetClientRect(hwnd,&r);int cx=r.right/2,cy=r.bottom/2;int dx=GET_X_LPARAM(lp)-cx,dy=GET_Y_LPARAM(lp)-cy;
        if(dx||dy){yaw+=dx*.003f;pitch=std::clamp(pitch+dy*.0025f,-.75f,1.1f);POINT c{cx,cy};ClientToScreen(hwnd,&c);SetCursorPos(c.x,c.y);}
    }return 0;
    case WM_DESTROY:capture(hwnd,false);PostQuitMessage(0);return 0;
    default:return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
static void creatorUI(std::vector<Vertex>& v,float aspect){
    hits.clear();
    const Color panel{.055f,.057f,.091f},card{.105f,.104f,.155f},line{.24f,.23f,.34f},
        accent{.67f,.48f,.86f},white{.91f,.90f,.95f},muted{.53f,.55f,.67f},active{.24f,.17f,.36f};
    auto label=[&](const char* s,float x,float y,float w,float h,Color c,float maxScale=.012f){
        float sc=std::min(maxScale,std::min(h/9.f,w*aspect/(std::max<size_t>(1,strlen(s))*6.f)));
        text(v,s,x,y,sc,aspect,c);
    };
    auto button=[&](const char* s,float x,float y,float w,float h,Action action,size_t value=0,bool chosen=false){
        rect(v,x,y,w,h,chosen?accent:line);rect(v,x+.0025f,y-.004f,w-.005f,h-.008f,chosen?active:card);
        float sc=std::min(.012f,std::min(h/9.f,(w-.022f)*aspect/(std::max<size_t>(1,strlen(s))*6.f)));
        float tx=x+(w-float(strlen(s))*6*sc/aspect)*.5f;
        text(v,s,tx,y-(h-7*sc)*.5f,sc,aspect,chosen?white:muted);
        hits.push_back({x,y,w,h,action,value});
    };
    auto swatches=[&](const Vec* colors,size_t selected,float y,Action action){
        for(size_t i=0;i<8;++i){float x=.24f+.085f*float(i),w=.072f,h=.073f;
            rect(v,x,y,w,h,i==selected?accent:line);rect(v,x+.004f,y-.006f,w-.008f,h-.012f,material(colors[i]));
            hits.push_back({x,y,w,h,action,i});
        }
    };
    auto morphSlider=[&](size_t i,float y){
        label(appearance::morphLabels[i],.24f,y,.50f,.075f,white,.010f);
        char percent[16];std::snprintf(percent,sizeof percent,"%d",int(std::lround(look.morph[i]*100)));
        label(percent,.85f,y,.065f,.075f,muted,.010f);
        constexpr float x=.24f,w=.67f;
        float t=(look.morph[i]-appearance::low[i])/(appearance::high[i]-appearance::low[i]);
        rect(v,x,y-.069f,w,.019f,line);rect(v,x,y-.069f,w*t,.019f,accent);
        rect(v,x+w*t-.008f,y-.049f,.016f,.058f,white);
        hits.push_back({x-.015f,y-.033f,w+.03f,.095f,Action::Slider,i});
    };
    // Header, preview footer, and a persistent right-hand wardrobe panel.
    rect(v,-1,1,2,.17f,{.035f,.037f,.067f});
    rect(v,-1,.835f,2,.005f,accent);
    label("ETERNAL DARKNESS WORLD",-.95f,.953f,.9f,.075f,accent,.013f);
    label("FORJA DE PERSONAJE",-.95f,.875f,.95f,.064f,white,.010f);
    label("0.0.5",.82f,.94f,.13f,.075f,muted,.011f);
    rect(v,.15f,.83f,.85f,1.83f,panel);
    rect(v,.15f,.83f,.005f,1.83f,line);
    const char* tabs[]={"CUERPO","FORMA","ROSTRO","ESTILO","DETALLES","PIEZAS","VOZ"};
    for(size_t i=0;i<7;++i)button(tabs[i],.18f+.114f*float(i),.79f,.109f,.12f,Action::Tab,i,i==creatorTab);
    auto selector=[&](const char* title,const std::string& value,float y,Action previous,Action next,size_t idx){
        label(title,.24f,y,.66f,.06f,white,.009f);
        button("-",.24f,y-.064f,.10f,.09f,previous,idx);
        label(value.c_str(),.36f,y-.085f,.42f,.065f,muted,.009f);
        button("+",.81f,y-.064f,.10f,.09f,next,idx);
    };
    if(creatorTab==0){
        label("TIPO CORPORAL",.24f,.625f,.65f,.075f,white);
        for(size_t i=0;i<lowpoly::bodyCount;++i){float x=.23f+float(i%2)*.354f,y=.54f-float(i/2)*.131f;button(lowpoly::bodyLabels[i],x,y,.337f,.112f,Action::Body,i,look.body==i);}
        label("COLOR DE PIEL",.24f,-.16f,.67f,.075f,white);
        swatches(appearance::skinPalette,look.skin,-.25f,Action::Skin);
        label("FORMA Y RASGOS EN LAS OTRAS PESTANAS",.24f,-.43f,.69f,.070f,muted,.009f);
    }else if(creatorTab==1){
        label("PROPORCIONES",.24f,.625f,.67f,.07f,white);
        for(size_t i=0;i<8;++i)morphSlider(i,.535f-float(i)*.157f);
    }else if(creatorTab==2){
        label("FACCIONES",.24f,.625f,.67f,.07f,white);
        button(look.eyes?"OJOS ACTIVOS":"OJOS DESACTIVADOS",.24f,.52f,.67f,.125f,Action::Eyes,0,look.eyes);
        label("COLOR DE IRIS",.24f,.345f,.67f,.075f,white);
        swatches(appearance::eyePalette,look.eyeColor,.255f,Action::EyeColor);
        morphSlider(appearance::EyeSize,.085f);morphSlider(appearance::EyeSpacing,-.12f);
        label("COLOR DE PIEL",.24f,-.32f,.67f,.075f,white);
        swatches(appearance::skinPalette,look.skin,-.415f,Action::Skin);
    }else if(creatorTab==3){
        label("PEINADO",.24f,.625f,.67f,.075f,white);
        for(size_t i=0;i<9;++i){char s[24];if(i==0)std::snprintf(s,sizeof s,"SIN PELO");else std::snprintf(s,sizeof s,"PELO %zu",i);button(s,.24f+float(i%3)*.227f,.54f-float(i/3)*.1f,.211f,.086f,Action::Hair,i,look.hair==i);}
        label("COLOR DE CABELLO",.24f,.213f,.67f,.075f,white);
        swatches(appearance::hairPalette,look.hairColor,.133f,Action::HairColor);
        label("VESTIMENTA",.24f,-.035f,.67f,.075f,white);
        for(size_t i=0;i<4;++i){char s[24];if(i==0)std::snprintf(s,sizeof s,"SIN ROPA");else std::snprintf(s,sizeof s,"CONJUNTO %zu",i);button(s,.24f+float(i%2)*.339f,-.12f-float(i/2)*.10f,.322f,.087f,Action::Cloth,i,look.cloth==i);}
        label("COLOR DE ROPA",.24f,-.35f,.67f,.07f,white);
        swatches(appearance::clothPalette,look.clothColor,-.435f,Action::ClothColor);
    }else if(creatorTab==4){
        for(size_t i=0;i<identity::faceSlots;++i){
            auto n=identityLook.face[i];auto& list=identityCatalog->faces[i];
            std::string value=n?list[n-1].name+" "+std::to_string(n)+"/"+std::to_string(list.size()):"SIN PIEZA ("+std::to_string(list.size())+")";
            selector(identity::faceLabels[i],value,.625f-float(i)*.165f,Action::FacePrevious,Action::FaceNext,i);
        }
        selector("NARIZ",std::to_string(int(identityLook.nose*100))+"%",-.535f,Action::NoseDown,Action::NoseUp,0);
    }else if(creatorTab==5){
        for(size_t i=0;i<6;++i){size_t k=i+identityPage*6;if(k>=identity::partSlots)break;auto n=identityLook.part[k];auto& list=identityCatalog->parts[k];
            selector(identity::partLabels[k],n?list[n-1].name:"SIN PIEZA ("+std::to_string(list.size())+")",.625f-float(i)*.18f,Action::PartPrevious,Action::PartNext,k);}
        button("ROPA",.24f,-.52f,.31f,.1f,Action::Page,0,identityPage==0);
        button("ADORNOS",.60f,-.52f,.31f,.1f,Action::Page,1,identityPage==1);
    }else{
        auto n=identityLook.motion;selector("ANIMACION DE PRUEBA",n?identityCatalog->motions[n-1].name:"REPOSO ORIGINAL",.61f,Action::MotionPrevious,Action::MotionNext,0);
        n=identityLook.voice;selector("PERFIL DE VOZ",n?identityCatalog->voices[n-1].name:"SILENCIO",.32f,Action::VoicePrevious,Action::VoiceNext,0);
        button("ESCUCHAR VOZ",.24f,.06f,.67f,.12f,Action::VoicePlay,2);
        button("ATAQUE 1",.24f,-.12f,.32f,.12f,Action::VoicePlay,0);
        button("ATAQUE 2",.59f,-.12f,.32f,.12f,Action::VoicePlay,1);
        label("LA VOZ SE USA AL ATACAR EN EL MUNDO",.24f,-.33f,.67f,.065f,muted,.009f);
    }
    rect(v,.19f,-.73f,.78f,.004f,line);
    button("CANCELAR",.19f,-.78f,.36f,.14f,Action::Cancel);
    button("GUARDAR Y JUGAR",.57f,-.78f,.39f,.14f,Action::Save,0,true);
    rect(v,-1,-.76f,1.15f,.24f,{.045f,.047f,.077f});
    button(faceFocus?"CUERPO ENTERO":"VER ROSTRO",-.96f,-.80f,.32f,.12f,Action::Focus);
    button("ALEATORIO",-.61f,-.80f,.31f,.12f,Action::Random);
    button("RESTABLECER",-.27f,-.80f,.38f,.12f,Action::Reset);
    label("ARRASTRA PARA GIRAR - RUEDA PARA ACERCAR",-.96f,-.68f,1.06f,.07f,muted,.010f);
    if(!saveError.empty())label(saveError.c_str(),-.96f,-.58f,1.09f,.075f,{1,.30f,.32f});
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    try{
        WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.lpszClassName=L"EDWGenesis";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);if(!RegisterClassW(&wc))throw std::runtime_error("Window registration failed");
        RECT r{0,0,LONG(width),LONG(height)};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
        HWND hwnd=CreateWindowW(wc.lpszClassName,L"Eternal Darkness World | 0.0.5 Eternal Identity",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
        if(!hwnd)throw std::runtime_error("Window creation failed");
        wchar_t exePath[32768]{};
        DWORD pathLength=GetModuleFileNameW(nullptr,exePath,32768);
        if(!pathLength||pathLength>=32768)throw std::runtime_error("Could not locate game executable");
        auto gameDirectory=std::filesystem::path(exePath).parent_path();
        appearanceFile=gameDirectory/L"character.edw";
        identityCatalog=std::make_unique<identity::Catalog>(gameDirectory/L"assets"/L"identity");
        {std::ifstream saved(appearanceFile);if(appearance::read(saved,look))identity::read(saved,identityLook,*identityCatalog);}
        lowpoly::Catalog catalog(gameDirectory/L"assets"/L"lowpoly");
        ShowWindow(hwnd,show);Renderer renderer(hwnd,width,height);World world;auto scene=scenery(world);std::vector<Vertex> v;v.reserve(scene.size()+20000);
        using Clock=std::chrono::steady_clock;auto last=Clock::now();float accumulator=0,fpsTime=0,fps=0;unsigned frames=0;MSG msg{};
        bool running=true;while(running){
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){running=false;break;}TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;
            auto now=Clock::now();float elapsed=std::chrono::duration<float>(now-last).count();last=now;
            if(minimized||!width||!height){Sleep(20);accumulator=0;continue;}
            renderer.resize(width,height);identityClock+=std::min(elapsed,.1f);
            if(mode==Mode::Playing&&focused){
                accumulator+=std::min(elapsed,.1f);if(magicRequest){voiceSound(0);world.magic=.55f;magicRequest=false;}if(slashRequest){voiceSound(1);world.slash=.32f;slashRequest=false;}
                while(accumulator>=1.f/120){world.step({float(keys['W'])-float(keys['S']),float(keys['D'])-float(keys['A']),yaw,keys[VK_SHIFT],jumpRequest},1.f/120);jumpRequest=false;accumulator-=1.f/120;}
            }else accumulator=0;
            bool creating=mode==Mode::Creator;
            if(creating){
                v.clear();
                // Original dark-fantasy pedestal; no editor/world clutter in the fitting room.
                for(int i=0;i<64;++i){float a=i*XM_2PI/64,b=(i+1)*XM_2PI/64;
                    Vec q{.83f*cosf(a),-.012f,.83f*sinf(a)},r{.83f*cosf(b),-.012f,.83f*sinf(b)};
                    tri(v,{0,-.012f,0},q,r,{.13f,.115f,.19f});quad(v,q,r,{r.x,-.12f,r.z},{q.x,-.12f,q.z},{.24f,.16f,.32f});
                }
                static World mannequin;avatar(v,mannequin,false,catalog,true);
            }else{v=scene;avatar(v,world,firstPerson&&mode==Mode::Playing,catalog);}
            UINT worldCount=UINT(v.size());
            Vec target{world.player.x,world.player.y+(firstPerson&&mode==Mode::Playing?1.63f:1.38f)*look.morph[appearance::Height],world.player.z};
            Vec eye=target;XMVECTOR direction=XMVectorSet(sinf(yaw)*cosf(pitch),-sinf(pitch),cosf(yaw)*cosf(pitch),0);
            if(firstPerson&&mode==Mode::Playing){target={eye.x+sinf(yaw)*cosf(pitch),eye.y-sinf(pitch),eye.z+cosf(yaw)*cosf(pitch)};}
            else{float dist=4.6f;for(float d=.4f;d<=4.6f;d+=.15f){float x=target.x-sinf(yaw)*cosf(pitch)*d,z=target.z-cosf(yaw)*cosf(pitch)*d,y=target.y+sinf(pitch)*d;bool hit=y<ground(x,z)+.2f;for(auto& b:world.obstacles)if(std::abs(x-b.p.x)<b.size.x*.5f+.15f&&std::abs(z-b.p.z)<b.size.z*.5f+.15f&&y<b.p.y+b.size.y+.15f&&y>b.p.y-.15f)hit=true;if(hit){dist=std::max(.3f,d-.15f);break;}}
                XMFLOAT3 e;XMStoreFloat3(&e,XMVectorSubtract(XMVectorSet(target.x,target.y,target.z,1),XMVectorScale(direction,dist)));eye={e.x,e.y,e.z};}
            if(creating){
                target={0,(faceFocus?1.59f:.92f)*look.morph[appearance::Height],0};
                float distance=faceFocus?previewZoom*.38f:previewZoom;
                eye={sinf(previewYaw)*cosf(previewPitch)*distance,target.y+sinf(previewPitch)*distance,cosf(previewYaw)*cosf(previewPitch)*distance};
            }
            float aspect=float(width)/height;XMMATRIX view=XMMatrixLookAtLH(XMVectorSet(eye.x,eye.y,eye.z,1),XMVectorSet(target.x,target.y,target.z,1),XMVectorSet(0,1,0,0));XMMATRIX projection=XMMatrixPerspectiveFovLH(XMConvertToRadians(65),aspect,.06f,110);
            if(creating)projection.r[2]=XMVectorAdd(projection.r[2],XMVectorSet(-.42f,0,0,0));
            Color white{.85f,.88f,.96f},violet{.57f,.34f,.85f},muted{.43f,.52f,.65f};
            if(creating){creatorUI(v,aspect);}
            else if(mode!=Mode::Playing){
                rect(v,-.82f,.42f,1.64f,.85f,{.045f,.05f,.09f});
                centered(v,mode==Mode::Menu?"ETERNAL DARKNESS WORLD":"PAUSA",.33f,.019f,aspect,white);
                centered(v,"ETERNAL IDENTITY 0.0.5",.13f,.012f,aspect,violet);
                centered(v,mode==Mode::Menu?"ENTER - CREAR PERSONAJE":"ENTER - CONTINUAR",-.03f,.014f,aspect,white);
                centered(v,"WASD SPACE SHIFT F5 - F2 PERSONAJE",-.22f,.009f,aspect,muted);
                centered(v,mode==Mode::Menu?"ESC - SALIR":"ESC - CONTINUAR",-.32f,.009f,aspect,muted);
            }else{
                rect(v,-.95f,-.79f,.48f,.16f,{.035f,.04f,.075f});text(v,"VIDA",-.93f,-.81f,.008f,aspect,white);rect(v,-.93f,-.89f,.43f,.035f,{.52f,.15f,.25f});
                rect(v,.47f,-.79f,.48f,.16f,{.035f,.04f,.075f});text(v,"ESPIRITU",.49f,-.81f,.008f,aspect,white);rect(v,.49f,-.89f,.43f,.035f,violet);
                rect(v,-.012f/aspect,.002f,.024f/aspect,.004f,white);rect(v,-.002f/aspect,.012f,.004f/aspect,.024f,white);
            }
            if(mode==Mode::Playing&&customizationHint){
                char info[120];std::snprintf(info,sizeof info,"F6 %s  F7 PELO %zu  F8 ROPA %zu  F9 OJOS %s",lowpoly::bodyLabels[bodyChoice],hairChoice,clothChoice,eyesEnabled?"SI":"NO");
                rect(v,-.97f,.87f,1.94f,.09f,{.035f,.04f,.075f});
                centered(v,info,.85f,.008f,aspect,white);
            }
            fpsTime+=elapsed;++frames;if(fpsTime>=.5f){fps=frames/fpsTime;fpsTime=0;frames=0;}
            if(debug&&!creating){char buf[64];std::snprintf(buf,sizeof buf,"FPS %.0f  TRI %u",fps,worldCount/3);text(v,buf,-.96f,.96f,.009f,aspect,white);}
            renderer.draw(v,worldCount,view*projection,eye);
        }
        PlaySoundA(nullptr,nullptr,0);return 0;
    }catch(const std::exception& e){ClipCursor(nullptr);MessageBoxA(nullptr,e.what(),"Eternal Darkness World - Error",MB_OK|MB_ICONERROR);return 1;}
}
