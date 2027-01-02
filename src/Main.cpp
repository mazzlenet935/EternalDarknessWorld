#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <commdlg.h>
#include <cwctype>
#include "LibraryAudio.h"
#include <memory>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <wincodec.h>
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
#include "Online.h"
#include "NetMotion.h"
#include "NetBag.h"
#include "Database.h"
#include "SavedSessions.h"
#include "GameTag.h"
#include "Saves.h"
#include "RpgFoundation.h"
#include "SpiritualCore.h"
#include "RpgWindow.h"
#include "CameraMotion.h"
#include "InventoryPlane.h"
#include "CombatMotion.h"
#include "ArcShot.h"
#include "Adventure.h"
#include "BodyState.h"
#include "Telekinesis.h"
#include "CommandTools.h"
#include "SolarClock.h"
#include "ChatHistory.h"
#include "HandActions.h"
#include "Architecture.h"
#include "Camp.h"
#include "NpcAppearance.h"
#include "NpcMotion.h"
#include "BaseBlank.h"
#include "LowPoly.h"
#include "Chibi.h"
#include "Appearance.h"
#include "CorrectiveRig.h"
#include "SecondaryMotion.h"
#include "ProceduralMotion.h"
#include "Identity.h"
#include "OriginalParts.h"
#include "ClothPhysics.h"
#include "MPMParts.h"
#include "YsmTails.h"
#include "CreatorUI.h"
#include "SurfaceDecals.h"
#include "RaceCatalog.h"
#include "CharacterStates.h"
#include "CharacterWorkshop.h"
#include "AssetStudio.h"
#include "RigEditor.h"
#include "EASMaterials.h"
#include "EASViewport.h"
#define EDW_EAS_VORBIS
#include "EASAudio.h"
#undef EDW_EAS_VORBIS
#include "ViewportTools.h"
#include "VoxelAnimalModels.h"
#include "ColorWheel.h"
#include "AssetLibrary.h"
#include "RenderShader.h"
#include "AdaptiveMesh.h"
#include "RenderSettings.h"
#include "EFENative.h"
#include "ClientConfig.h"
#include "Blueprints.h"
#include "Tailoring.h"
#include <type_traits>
using Microsoft::WRL::ComPtr;
using namespace DirectX;
using namespace edw;
static std::vector<unsigned char> portraitInk;
struct Vertex { float x,y,z,r,g,b,ui; float material=0; float fabricU=0,fabricV=0; };
struct Color {float r,g,b;};
static graphics::Settings renderOptions;
static bool efeNativeRequested=false; // F9: native frame generation
static std::filesystem::path renderOptionsFile;
static bool renderPanel=false,rightAltHeld=false;
static building::Site buildingSite;
static int soilMode=0; // negative adds matter, positive excavates
static float soilRadius=1.25f,soilWait=0;
static std::optional<float> levelHeight;
static bool soilPress=false,soilHeld=false,soilSafe=false;
static surfaceworld::Ray soilHit{};
static bool removePlan=false;
static int selectedPlan=-1,planRotation=0,aimedPlan=-1;
static std::optional<building::Plan> planPreview;
static bool planValid=false,planPlace=false;
static int buildHoldTarget=-1;static float buildHoldTime=0;static bool buildHoldDone=false;
static bool entityVisible(const World& w,float x,float y,float z){return renderOptions.within(x-w.player.x,y-w.player.y,z-w.player.z);}

static void ck(HRESULT hr){if(FAILED(hr)){char msg[80];std::snprintf(msg,sizeof msg,"DirectX error 0x%08lX",static_cast<unsigned long>(hr));throw std::runtime_error(msg);}}
static D3D12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE t){D3D12_HEAP_PROPERTIES h{};h.Type=t;h.CreationNodeMask=h.VisibleNodeMask=1;return h;}
static D3D12_RESOURCE_DESC buffer(UINT64 bytes){D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;}
static D3D12_RESOURCE_BARRIER barrier(ID3D12Resource* r,D3D12_RESOURCE_STATES a,D3D12_RESOURCE_STATES b){D3D12_RESOURCE_BARRIER t{};t.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;t.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,a,b};return t;}
using edw::render::shader;
static bool itemArtReady=false,statusArtReady=false;
static std::array<bool,65> irisAvailable{};
static std::filesystem::path pendingIris;
class Renderer {
    static constexpr UINT N=2;
    size_t capacity=800000;
    ComPtr<ID3D12Device> device;ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;ComPtr<ID3D12DescriptorHeap> rtHeap,dsHeap,rpgHeap;
    ComPtr<ID3D12Resource> targets[N], depth, vertices,rpgTexture,libraryTexture,portraitTexture,irisTexture,surfaceTexture,detailTexture;
    float normalStrength=1.5f,depthScale=.022f;
    ComPtr<ID3D12CommandAllocator> allocator;ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12RootSignature> root;ComPtr<ID3D12PipelineState> pso,uiPso,transparentPso;
    ComPtr<ID3D12Fence> fence;HANDLE eventHandle{};UINT64 fenceNumber=0;
    UINT stride{},w{},h{};Vertex* mapped{};
    efe_native::Engine efeNative;
    ComPtr<ID3D12CommandAllocator> efeAllocator;ComPtr<ID3D12GraphicsCommandList> efeList;
    bool efeLastGenerated=false,efeFailed=false;
    UINT64 efeGeneratedTotal=0;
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
        D3D12_DESCRIPTOR_HEAP_DESC sh{};sh.NumDescriptors=6;sh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;sh.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;ck(device->CreateDescriptorHeap(&sh,IID_PPV_ARGS(&rpgHeap)));
        D3D12_SHADER_RESOURCE_VIEW_DESC nullView{};nullView.Format=DXGI_FORMAT_R8G8B8A8_UNORM;nullView.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2DARRAY;nullView.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;nullView.Texture2DArray.MipLevels=1;nullView.Texture2DArray.ArraySize=9;device->CreateShaderResourceView(nullptr,&nullView,rpgHeap->GetCPUDescriptorHandleForHeapStart());
        auto previewHandle=rpgHeap->GetCPUDescriptorHandleForHeapStart();previewHandle.ptr+=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        auto surfaceHandle=previewHandle;surfaceHandle.ptr+=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        device->CreateShaderResourceView(nullptr,&nullView,surfaceHandle);
        surfaceHandle.ptr+=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        device->CreateShaderResourceView(nullptr,&nullView,surfaceHandle);
        nullView.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;nullView.Texture2D.MipLevels=1;device->CreateShaderResourceView(nullptr,&nullView,previewHandle);
        surfaceHandle.ptr+=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        device->CreateShaderResourceView(nullptr,&nullView,surfaceHandle);
        surfaceHandle.ptr+=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        device->CreateShaderResourceView(nullptr,&nullView,surfaceHandle);
        D3D12_ROOT_PARAMETER param[2]{};param[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param[0].Constants.Num32BitValues=40;param[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_ALL;
        D3D12_DESCRIPTOR_RANGE range{};range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;range.NumDescriptors=6;range.OffsetInDescriptorsFromTableStart=D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
        param[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;param[1].DescriptorTable={1,&range};param[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sampler.MaxAnisotropy=1;sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;sampler.MaxLOD=D3D12_FLOAT32_MAX;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=2;rs.pParameters=param;D3D12_STATIC_SAMPLER_DESC samplers[2]={sampler,sampler};
        samplers[1].ShaderRegister=1;samplers[1].AddressU=samplers[1].AddressV=D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        samplers[1].Filter=D3D12_FILTER_ANISOTROPIC;samplers[1].MaxAnisotropy=4;samplers[1].MaxLOD=8.f;rs.NumStaticSamplers=2;rs.pStaticSamplers=samplers;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ComPtr<ID3DBlob> serialized,error;ck(D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&serialized,&error));ck(device->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(&root)));
        ComPtr<ID3DBlob> vs,ps;ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"VS","vs_5_0",0,0,&vs,&error));ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"PS","ps_5_0",0,0,&ps,&error));
        D3D12_INPUT_ELEMENT_DESC layout[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32_FLOAT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",1,DXGI_FORMAT_R32_FLOAT,0,28,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",2,DXGI_FORMAT_R32G32_FLOAT,0,32,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
        D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};p.pRootSignature=root.Get();p.VS={vs->GetBufferPointer(),vs->GetBufferSize()};p.PS={ps->GetBufferPointer(),ps->GetBufferSize()};p.InputLayout={layout,5};
        p.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;p.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;p.RasterizerState.DepthClipEnable=TRUE;
        auto& blend=p.BlendState.RenderTarget[0];blend.SrcBlend=D3D12_BLEND_ONE;blend.DestBlend=D3D12_BLEND_ZERO;blend.BlendOp=D3D12_BLEND_OP_ADD;blend.SrcBlendAlpha=D3D12_BLEND_ONE;blend.DestBlendAlpha=D3D12_BLEND_ZERO;blend.BlendOpAlpha=D3D12_BLEND_OP_ADD;blend.LogicOp=D3D12_LOGIC_OP_NOOP;blend.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
        p.DepthStencilState.DepthEnable=TRUE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;p.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;
        p.DepthStencilState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};p.DepthStencilState.BackFace=p.DepthStencilState.FrontFace;
        p.SampleMask=UINT_MAX;p.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;p.NumRenderTargets=1;p.RTVFormats[0]=sd.Format;p.DSVFormat=DXGI_FORMAT_D32_FLOAT;p.SampleDesc.Count=1;
        ck(device->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&pso)));p.DepthStencilState.DepthEnable=FALSE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;blend.BlendEnable=TRUE;blend.SrcBlend=D3D12_BLEND_SRC_ALPHA;blend.DestBlend=D3D12_BLEND_INV_SRC_ALPHA;ck(device->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&uiPso)));
        p.DepthStencilState.DepthEnable=TRUE;p.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS_EQUAL;blend.BlendEnable=TRUE;blend.SrcBlend=D3D12_BLEND_SRC_ALPHA;blend.DestBlend=D3D12_BLEND_INV_SRC_ALPHA;
        ck(device->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&transparentPso)));
        auto hp=heap(D3D12_HEAP_TYPE_UPLOAD);auto bd=buffer(sizeof(Vertex)*capacity);ck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&vertices)));D3D12_RANGE read{0,0};ck(vertices->Map(0,&read,reinterpret_cast<void**>(&mapped)));
        ck(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator)));ck(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator.Get(),pso.Get(),IID_PPV_ARGS(&list)));ck(list->Close());
        ck(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));eventHandle=CreateEvent(nullptr,FALSE,FALSE,nullptr);if(!eventHandle)throw std::runtime_error("Fence event creation failed");
    }
    // Three RGBA8 layers per surface, each with a full mip chain.
    void loadSurfaces(const std::filesystem::path& file){
        std::ifstream input(file,std::ios::binary);
        constexpr UINT slices=materials::surfaceCount*3,levels=slices*9;
        if(!input||std::filesystem::file_size(file)!=slices*87381ull*4)return;
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        d.Width=d.Height=256;d.DepthOrArraySize=slices;d.MipLevels=9;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
        std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(levels);
        UINT64 total=0;device->GetCopyableFootprints(&d,0,levels,0,footprints.data(),nullptr,nullptr,&total);
        ComPtr<ID3D12Resource> staging;auto hp=heap(D3D12_HEAP_TYPE_UPLOAD);auto bd=buffer(total);
        ck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&staging)));
        BYTE* mem=nullptr;D3D12_RANGE empty{0,0};ck(staging->Map(0,&empty,reinterpret_cast<void**>(&mem)));
        for(auto& entry:footprints){
            const auto& f=entry.Footprint;
            for(UINT y=0;y<f.Height;++y)
                input.read(reinterpret_cast<char*>(mem+entry.Offset+size_t(y)*f.RowPitch),f.Width*4);
        }
        staging->Unmap(0,nullptr);if(!input)return;
            auto def=heap(D3D12_HEAP_TYPE_DEFAULT);ck(device->CreateCommittedResource(&def,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&surfaceTexture)));
            ck(allocator->Reset());ck(list->Reset(allocator.Get(),nullptr));
            for(UINT i=0;i<levels;++i){D3D12_TEXTURE_COPY_LOCATION dst{},src{};dst.pResource=surfaceTexture.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=i;src.pResource=staging.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;src.PlacedFootprint=footprints[i];list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);}
            auto b=barrier(surfaceTexture.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);wait();
            D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=d.Format;srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2DARRAY;srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;srv.Texture2DArray.MipLevels=9;srv.Texture2DArray.ArraySize=slices;auto handle=rpgHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr+=2*device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            device->CreateShaderResourceView(surfaceTexture.Get(),&srv,handle);
    }
    void loadDetail(const std::filesystem::path& file){
        std::ifstream settings(file.parent_path().parent_path()/L"surface-depth.txt");
        float strength=0,scale=0;
        if(settings>>strength>>scale&&std::isfinite(strength)&&std::isfinite(scale)){
            normalStrength=std::clamp(strength,0.f,3.f);depthScale=std::clamp(scale,0.f,.05f);
        }
        constexpr UINT slices=materials::surfaceCount,batch=16;
        std::ifstream input(file,std::ios::binary|std::ios::ate);
        if(!surfaceTexture.Get()||!input||std::streamoff(input.tellg())!=std::streamoff(slices*1310720ull))return;
        input.seekg(0);
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        d.Width=d.Height=1024;d.DepthOrArraySize=slices;d.MipLevels=2;
        d.Format=DXGI_FORMAT_BC3_UNORM;d.SampleDesc.Count=1;
        auto def=heap(D3D12_HEAP_TYPE_DEFAULT),hp=heap(D3D12_HEAP_TYPE_UPLOAD);
        ComPtr<ID3D12Resource> tex,staging;
        if(FAILED(device->CreateCommittedResource(&def,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&tex))))return;
        auto bd=buffer(batch*1310720ull);
        if(FAILED(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&staging))))return;
        // BC3 block rows are already pitch-aligned for both 1024 and 512.
        for(UINT start=0;start<slices;start+=batch){
            UINT count=std::min(batch,slices-start);
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[batch*2]{};UINT64 bytes=0;
            device->GetCopyableFootprints(&d,start*2,count*2,0,fp,nullptr,nullptr,&bytes);
            if(bytes!=1310720ull*count)return;
            char* mem=nullptr;D3D12_RANGE empty{0,0};
            if(FAILED(staging->Map(0,&empty,reinterpret_cast<void**>(&mem))))return;
            input.read(mem,std::streamsize(bytes));staging->Unmap(0,nullptr);if(!input)return;
            ck(allocator->Reset());ck(list->Reset(allocator.Get(),nullptr));
            for(UINT i=0;i<count*2;++i){
                D3D12_TEXTURE_COPY_LOCATION dst{},src{};
                dst.pResource=tex.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=start*2+i;
                src.pResource=staging.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;src.PlacedFootprint=fp[i];
                list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
            }
            if(start+count==slices){auto b=barrier(tex.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);}
            ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);wait();
        }
        D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=d.Format;srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
        srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;srv.Texture2DArray.MipLevels=2;srv.Texture2DArray.ArraySize=slices;
        auto handle=rpgHeap->GetCPUDescriptorHandleForHeapStart();
        handle.ptr+=3*device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        detailTexture=tex;device->CreateShaderResourceView(tex.Get(),&srv,handle);
    }
    bool loadRpg(const std::filesystem::path& dir){
        constexpr UINT tw=1280,th=720,slices=9;
        const wchar_t* names[]={L"character.jpg",L"backpack.jpg",L"physical.jpg",L"chi.jpg",L"resources.jpg",L"elemental.jpg",L"advanced.jpg",L"items.jpg",L"status-icons.png"};
        HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);struct Scope{HRESULT h;~Scope(){if(SUCCEEDED(h))CoUninitialize();}} scope{com};
        try {
            ComPtr<IWICImagingFactory> factory;ck(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
            D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=tw;d.Height=th;d.DepthOrArraySize=slices;d.MipLevels=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprints[slices]{};UINT rows[slices]{};UINT64 rowBytes[slices]{},total=0;device->GetCopyableFootprints(&d,0,slices,0,footprints,rows,rowBytes,&total);
            ComPtr<ID3D12Resource> staging;auto hp=heap(D3D12_HEAP_TYPE_UPLOAD);auto bd=buffer(total);ck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&staging)));
            std::vector<BYTE> pixels(tw*th*4);BYTE* mem=nullptr;D3D12_RANGE noRead{0,0};ck(staging->Map(0,&noRead,reinterpret_cast<void**>(&mem)));
            for(UINT i=0;i<slices;++i){
                if(i>=7&&!std::filesystem::exists(dir/names[i])){for(UINT y=0;y<th;++y)memset(mem+footprints[i].Offset+size_t(y)*footprints[i].Footprint.RowPitch,0,tw*4);continue;}
                ComPtr<IWICBitmapDecoder> decoder;auto file=dir/names[i];ck(factory->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
                ComPtr<IWICBitmapFrameDecode> frame;ck(decoder->GetFrame(0,&frame));UINT iw=0,ih=0;ck(frame->GetSize(&iw,&ih));if(iw!=tw||ih!=th)throw std::runtime_error("RPG texture dimensions");
                ComPtr<IWICFormatConverter> convert;ck(factory->CreateFormatConverter(&convert));ck(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
                ck(convert->CopyPixels(nullptr,tw*4,UINT(pixels.size()),pixels.data()));for(UINT y=0;y<th;++y)memcpy(mem+footprints[i].Offset+size_t(y)*footprints[i].Footprint.RowPitch,pixels.data()+size_t(y)*tw*4,tw*4);
            }staging->Unmap(0,nullptr);
            auto def=heap(D3D12_HEAP_TYPE_DEFAULT);ck(device->CreateCommittedResource(&def,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&rpgTexture)));
            ck(allocator->Reset());ck(list->Reset(allocator.Get(),nullptr));
            for(UINT i=0;i<slices;++i){D3D12_TEXTURE_COPY_LOCATION dst{},src{};dst.pResource=rpgTexture.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=i;src.pResource=staging.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;src.PlacedFootprint=footprints[i];list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);}
            auto b=barrier(rpgTexture.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);wait();
            D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=d.Format;srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2DARRAY;srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;srv.Texture2DArray.MipLevels=1;srv.Texture2DArray.ArraySize=slices;device->CreateShaderResourceView(rpgTexture.Get(),&srv,rpgHeap->GetCPUDescriptorHandleForHeapStart());itemArtReady=std::filesystem::exists(dir/names[7]);statusArtReady=std::filesystem::exists(dir/names[8]);return true;
        }catch(...){return false;}
    }
    // Decode selected image only; preserve aspect/alpha, cap GPU allocation to 768 pixels per axis.
    bool loadLibraryImage(const std::filesystem::path& path,UINT& iw,UINT& ih,bool portrait=false,std::vector<BYTE>* iris=nullptr){
      iw=ih=0;HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);struct Scope{HRESULT h;~Scope(){if(SUCCEEDED(h))CoUninitialize();}} scope{com};
      try{
        ComPtr<IWICImagingFactory> factory;ck(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        ComPtr<IWICBitmapDecoder> decoder;ck(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder));
        ComPtr<IWICBitmapFrameDecode> frame;ck(decoder->GetFrame(0,&frame));UINT w0=0,h0=0;ck(frame->GetSize(&w0,&h0));
        if(!w0||!h0||w0>32768||h0>32768)return false;
        double f=std::min(1.,(portrait?2048.:768.)/std::max(w0,h0));UINT tw=std::max(1u,UINT(w0*f)),th=std::max(1u,UINT(h0*f));
        if(iris)tw=th=128;
        ComPtr<IWICBitmapScaler> scaler;ck(factory->CreateBitmapScaler(&scaler));ck(scaler->Initialize(frame.Get(),tw,th,WICBitmapInterpolationModeFant));
        ComPtr<IWICFormatConverter> convert;ck(factory->CreateFormatConverter(&convert));ck(convert->Initialize(scaler.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        std::vector<BYTE> pixels(size_t(tw)*th*4);ck(convert->CopyPixels(nullptr,tw*4,UINT(pixels.size()),pixels.data()));
        if(portrait){
            portraitInk.resize(size_t(tw)*th);
            for(size_t j=0;j<portraitInk.size();++j)portraitInk[j]=pixels[j*4]<178&&pixels[j*4]>pixels[j*4+2]+30;
        }
        if(iris)*iris=std::move(pixels);else uploadImage(pixels,tw,th,portrait);iw=w0;ih=h0;return true;
      }catch(...){return false;}
    }
    size_t imageSerial=0;
    void uploadImage(const std::vector<BYTE>& pixels,UINT tw,UINT th,bool portrait=false,bool iris=false){
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=tw;d.Height=th;d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};UINT rows=0;UINT64 rowBytes=0,total=0;device->GetCopyableFootprints(&d,0,1,0,&footprint,&rows,&rowBytes,&total);
        auto upload=heap(D3D12_HEAP_TYPE_UPLOAD);auto bd=buffer(total);ComPtr<ID3D12Resource> staging;ck(device->CreateCommittedResource(&upload,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&staging)));
        BYTE* mem=nullptr;D3D12_RANGE noRead{0,0};ck(staging->Map(0,&noRead,reinterpret_cast<void**>(&mem)));for(UINT y=0;y<th;++y)memcpy(mem+footprint.Offset+size_t(y)*footprint.Footprint.RowPitch,pixels.data()+size_t(y)*tw*4,tw*4);staging->Unmap(0,nullptr);
        auto def=heap(D3D12_HEAP_TYPE_DEFAULT);ComPtr<ID3D12Resource> tex;ck(device->CreateCommittedResource(&def,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&tex)));
        ck(allocator->Reset());ck(list->Reset(allocator.Get(),nullptr));D3D12_TEXTURE_COPY_LOCATION dst{},src{};dst.pResource=tex.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;src.pResource=staging.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;src.PlacedFootprint=footprint;list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
        auto b=barrier(tex.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);wait();
        auto handle=rpgHeap->GetCPUDescriptorHandleForHeapStart();handle.ptr+=(iris?5:portrait?4:1)*device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=d.Format;srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;srv.Texture2D.MipLevels=1;device->CreateShaderResourceView(tex.Get(),&srv,handle);if(iris)irisTexture=tex;else if(portrait)portraitTexture=tex;else{libraryTexture=tex;++imageSerial;}
    }
    // First 48 cells are the built-in iris library. User PNGs stay local
    // and use stable numbered slots, independent of directory ordering.
    void loadIrises(const identity::Catalog& bank,const std::filesystem::path& dir){
        std::vector<BYTE> sheet(1024*1024*4);
        irisAvailable.fill(false);irisAvailable[0]=true;
        for(int slot=0;slot<64;++slot){
            std::vector<BYTE> pixels;
            int w=128,h=128;
            if(slot<48){
                if(size_t(slot)>=bank.faces[1].size()||bank.faces[1][slot].layers.empty())continue;
                const auto& l=bank.faces[1][slot].layers.front();
                w=int(l.cols);h=int(l.rows);pixels=l.rgba;
                if(!w||!h||pixels.size()!=size_t(w*h*4))continue;
            }else{
                auto path=dir/(std::to_string(slot-47)+".png");
                UINT iw,ih;
                if(!std::filesystem::exists(path)||!loadLibraryImage(path,iw,ih,false,&pixels))continue;
            }
            irisAvailable[slot+1]=true;
            for(int y=0;y<128;++y)for(int x=0;x<128;++x){
                int dst=((slot/8*128+y)*1024+slot%8*128+x)*4;
                int src=((y*h/128)*w+x*w/128)*4;
                std::copy_n(pixels.data()+src,4,sheet.data()+dst);
            }
        }
        uploadImage(sheet,1024,1024,false,true);
    }
    ~Renderer(){if(vertices&&mapped)vertices->Unmap(0,nullptr);if(eventHandle)CloseHandle(eventHandle);}
    bool nativeGenerated()const{return efeLastGenerated;}
    bool nativeUnavailable()const{return efeFailed;}
    UINT64 nativeGeneratedTotal()const{return efeGeneratedTotal;}
    void resize(UINT width,UINT height){if(!width||!height||(width==w&&height==h))return;wait();efeNative.releaseTextures();efeLastGenerated=false;for(auto& t:targets)t.Reset();depth.Reset();ck(swap->ResizeBuffers(N,width,height,DXGI_FORMAT_R8G8B8A8_UNORM,0));w=width;h=height;surfaces();}
    void draw(const std::vector<Vertex>& v,UINT worldCount,XMMATRIX vp,Vec eye,bool studio,UINT backgroundCount=0,XMMATRIX backgroundVP=XMMatrixIdentity(),Vec backgroundEye={},Vec sunDir={},bool nativeRequested=false){
        efeLastGenerated=false;
        if(!nativeRequested){efeNative.invalidate();efeFailed=false;}
        bool nativeActive=nativeRequested&&!studio&&worldCount>0&&!efeFailed&&efeNative.prepare(device.Get(),w,h);
        if(nativeActive&&(!efeAllocator||!efeList)){
            efeAllocator.Reset();efeList.Reset();
            if(FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&efeAllocator)))||
               FAILED(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,efeAllocator.Get(),nullptr,IID_PPV_ARGS(&efeList)))||
               FAILED(efeList->Close())){efeAllocator.Reset();efeList.Reset();nativeActive=false;}
        }
        if(nativeRequested&&!nativeActive&&!studio&&worldCount>0)efeFailed=true;
        if(v.size()>capacity){
            // Large collections of layered decals can outgrow the initial upload heap.
            const size_t next=(v.size()+65535)&~size_t(65535);
            if(next>size_t(UINT_MAX)/sizeof(Vertex))throw std::runtime_error("D3D12 vertex view size exceeded");
            auto props=heap(D3D12_HEAP_TYPE_UPLOAD);auto desc=buffer(sizeof(Vertex)*next);
            ComPtr<ID3D12Resource> replacement;
            ck(device->CreateCommittedResource(&props,D3D12_HEAP_FLAG_NONE,&desc,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&replacement)));
            Vertex* target=nullptr;D3D12_RANGE read{0,0};
            ck(replacement->Map(0,&read,reinterpret_cast<void**>(&target)));
            wait();vertices->Unmap(0,nullptr);vertices=std::move(replacement);mapped=target;capacity=next;
        }
        static std::vector<std::pair<float,UINT>> translucent;translucent.clear();UINT opaque=backgroundCount,runBegin=backgroundCount;
        if(backgroundCount)memcpy(mapped,v.data(),backgroundCount*sizeof(Vertex));
        for(UINT j=backgroundCount;j+2<worldCount;j+=3){int id=v[j].material>0?int(v[j].material-1)/8:0;
            if(v[j].material==-16||v[j].material==-12||v[j].material==991.f||id==voxel::Glass||id==voxel::Water||id==voxel::Acid){
                if(j>runBegin){memcpy(mapped+opaque,v.data()+runBegin,(j-runBegin)*sizeof(Vertex));opaque+=j-runBegin;}runBegin=j+3;
                float x=(v[j].x+v[j+1].x+v[j+2].x)/3-eye.x,y=(v[j].y+v[j+1].y+v[j+2].y)/3-eye.y,z=(v[j].z+v[j+1].z+v[j+2].z)/3-eye.z;translucent.push_back({x*x+y*y+z*z,j});
            }
        }
        if(worldCount>runBegin){memcpy(mapped+opaque,v.data()+runBegin,(worldCount-runBegin)*sizeof(Vertex));opaque+=worldCount-runBegin;}
        std::sort(translucent.begin(),translucent.end(),[](auto a,auto b){return a.first>b.first;});
        UINT cursor=opaque;for(auto a:translucent){memcpy(mapped+cursor,v.data()+a.second,3*sizeof(Vertex));cursor+=3;}
        memcpy(mapped+worldCount,v.data()+worldCount,(v.size()-worldCount)*sizeof(Vertex));ck(allocator->Reset());ck(list->Reset(allocator.Get(),pso.Get()));
        UINT i=swap->GetCurrentBackBufferIndex();auto b=barrier(targets[i].Get(),D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);list->ResourceBarrier(1,&b);
        auto rt=rtHeap->GetCPUDescriptorHandleForHeapStart();rt.ptr+=i*stride;auto ds=dsHeap->GetCPUDescriptorHandleForHeapStart();
        const float sky[]={.065f,.085f,.13f,1},backdrop[]={.745f,.785f,.785f,1};list->ClearRenderTargetView(rt,sky,0,nullptr);list->ClearDepthStencilView(ds,D3D12_CLEAR_FLAG_DEPTH,1,0,0,nullptr);list->OMSetRenderTargets(1,&rt,FALSE,&ds);
        D3D12_VIEWPORT viewport{0,0,float(w),float(h),0,1};D3D12_RECT scissor{0,0,LONG(w),LONG(h)};list->RSSetViewports(1,&viewport);list->RSSetScissorRects(1,&scissor);
        struct Constants{XMFLOAT4X4 vp;float eye[4];float tint[4];uint32_t tile[8];float sun[4];float relief[4];} c{};XMStoreFloat4x4(&c.vp,vp);c.eye[0]=eye.x;c.eye[1]=eye.y;c.eye[2]=eye.z;c.eye[3]=detailTexture.Get()?2.f:(surfaceTexture.Get()?1.f:0.f);
        c.relief[0]=normalStrength*.5f;c.relief[1]=depthScale*.5f;
        c.sun[0]=sunDir.x;c.sun[1]=sunDir.y;c.sun[2]=sunDir.z;
        c.sun[3]=lowpoly::dot(sunDir,sunDir)>.5f?1.f:0.f;
        for(int j=0;j<3;++j)c.tint[j]=packs::active.light[j]*.01f;
        if(packs::active.tile.size()==64){
            c.tint[3]=1;
            for(int j=0;j<64;++j){char digit=packs::active.tile[j];
                c.tile[j/8]|=uint32_t(digit<='9'?digit-'0':digit-'a'+10)<<((j%8)*4);}
        }
        list->SetGraphicsRootSignature(root.Get());list->SetGraphicsRoot32BitConstants(0,40,&c,0);ID3D12DescriptorHeap* heaps[]={rpgHeap.Get()};list->SetDescriptorHeaps(1,heaps);list->SetGraphicsRootDescriptorTable(1,rpgHeap->GetGPUDescriptorHandleForHeapStart());
        D3D12_VERTEX_BUFFER_VIEW vb{vertices->GetGPUVirtualAddress(),UINT(v.size()*sizeof(Vertex)),sizeof(Vertex)};list->IASetVertexBuffers(0,1,&vb);list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);if(backgroundCount){
            if(studio&&eal::studio()){
                auto r=dock::layout.get(dock::Viewport);
                D3D12_RECT area{LONG(w*r.x/1366),LONG(h*(r.y+26)/744),LONG(w*(r.x+r.w)/1366),LONG(h*(r.y+r.h-32)/744)};
                list->RSSetScissorRects(1,&area);
            }
            Constants bg=c;XMStoreFloat4x4(&bg.vp,backgroundVP);bg.eye[0]=backgroundEye.x;bg.eye[1]=backgroundEye.y;bg.eye[2]=backgroundEye.z;
            list->SetGraphicsRoot32BitConstants(0,40,&bg,0);list->DrawInstanced(backgroundCount,1,0,0);
            if(!eal::studio())list->ClearDepthStencilView(ds,D3D12_CLEAR_FLAG_DEPTH,1,0,0,nullptr);list->SetGraphicsRoot32BitConstants(0,40,&c,0);
        }
        if(studio){
            auto r=dock::layout.get(dock::Viewport);
            D3D12_RECT area{LONG(w*r.x/1366),LONG(h*(r.y+26)/744),LONG(w*(r.x+r.w)/1366),LONG(h*(r.y+r.h-32)/744)};
            list->RSSetScissorRects(1,&area);
        }
        list->DrawInstanced(opaque-backgroundCount,1,backgroundCount,0);if(worldCount>opaque){list->SetPipelineState(transparentPso.Get());list->DrawInstanced(worldCount-opaque,1,opaque,0);}
        if(studio)list->RSSetScissorRects(1,&scissor);
        // Native EFE observes the world before HUD; the HUD is redrawn unchanged on synthetic frames.
        if(nativeActive){list->OMSetRenderTargets(0,nullptr,FALSE,nullptr);efeNative.capture(list.Get(),targets[i].Get());list->OMSetRenderTargets(1,&rt,FALSE,&ds);}
        // HUD, inventory and catalog swatches use neutral studio lighting.
        list->SetGraphicsRoot32BitConstant(0,0,35);
        list->SetPipelineState(uiPso.Get());list->DrawInstanced(UINT(v.size())-worldCount,1,worldCount,0);
        b=barrier(targets[i].Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);list->ResourceBarrier(1,&b);ck(list->Close());ID3D12CommandList* lists[]={list.Get()};queue->ExecuteCommandLists(1,lists);
        const HRESULT realPresent=swap->Present(1,0);ck(realPresent);
        // One extra image through the game's own DXGI swapchain. No second simulation update.
        if(nativeActive&&efeNative.ready()&&realPresent==S_OK){
            ck(efeAllocator->Reset());ck(efeList->Reset(efeAllocator.Get(),nullptr));
            const UINT next=swap->GetCurrentBackBufferIndex();
            auto nextRT=rtHeap->GetCPUDescriptorHandleForHeapStart();nextRT.ptr+=next*stride;
            auto state=barrier(targets[next].Get(),D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);efeList->ResourceBarrier(1,&state);
            efeNative.predict(efeList.Get(),nextRT);
            efeList->SetGraphicsRootSignature(root.Get());efeList->SetGraphicsRoot32BitConstants(0,40,&c,0);efeList->SetGraphicsRoot32BitConstant(0,0,35);
            efeList->SetDescriptorHeaps(1,heaps);efeList->SetGraphicsRootDescriptorTable(1,rpgHeap->GetGPUDescriptorHandleForHeapStart());
            efeList->RSSetViewports(1,&viewport);efeList->RSSetScissorRects(1,&scissor);efeList->OMSetRenderTargets(1,&nextRT,FALSE,&ds);
            efeList->IASetVertexBuffers(0,1,&vb);efeList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            efeList->SetPipelineState(uiPso.Get());efeList->DrawInstanced(UINT(v.size())-worldCount,1,worldCount,0);
            state=barrier(targets[next].Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);efeList->ResourceBarrier(1,&state);
            ck(efeList->Close());ID3D12CommandList* generatedLists[]={efeList.Get()};queue->ExecuteCommandLists(1,generatedLists);const HRESULT generatedPresent=swap->Present(1,0);ck(generatedPresent);
            if(generatedPresent==S_OK){efeLastGenerated=true;++efeGeneratedTotal;}
        }
        wait();
    }
};
#include "EASMedia.inl"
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
    case '#':return "01010010101111101010111110101001010";
    case '.':return "00000000000000000000000000011000110";case '-':return "00000000000000011111000000000000000";
    case '_':return "00000000000000000000000000000011111";case '?':return "01110100010001000100001000000000100";case '+':return "00000001000010011111001000010000000";case '/':return "00001000100001000100010000100010000";case '%':return "11001110100010000100010001011100110";
    case '<':return "00001000100010001000001000001000001";case '>':return "10000010000010000010001000100010000";case ':':return "00000000000010000000001000000000000";
    default:return "00000000000000000000000000000000000";
    }
}
static void text(std::vector<Vertex>&v,const char* s,float x,float y,float scale,float aspect,Color c){
    float sx=scale/aspect;for(;*s;s++,x+=6*sx){auto g=glyph(*s);for(int j=0;j<35;j++)if(g[j]=='1')rect(v,x+(j%5)*sx,y-(j/5)*scale,sx,scale,c);}
}
static void centered(std::vector<Vertex>&v,const char* s,float y,float scale,float aspect,Color c){text(v,s,-float(strlen(s))*3*scale/aspect,y,scale,aspect,c);}
static Color voxelColor(voxel::Block b){
    static constexpr Color colors[]={{0,0,0},{.28f,.48f,.24f},{.40f,.29f,.20f},{.43f,.46f,.49f},{.39f,.25f,.14f},{.19f,.39f,.19f},{.74f,.65f,.40f},{.51f,.32f,.25f},{.42f,.72f,.77f},{.12f,.35f,.60f},{.13f,.14f,.17f},{.57f,.40f,.23f},{.50f,.43f,.28f},{.83f,.89f,.94f},{.65f,.37f,.26f},{.95f,.32f,.07f},{.48f,.32f,.19f},{.47f,.31f,.17f}};
    return b==voxel::Acid?Color{.30f,.91f,.16f}:colors[b];
}
static Color rarityColor(int id){auto d=items::get(id);if(!d)return {.67f,.72f,.8f};constexpr Color c[]={{.72f,.76f,.81f},{.28f,.84f,.43f},{.28f,.59f,1.f},{.77f,.37f,1.f},{1.f,.66f,.15f},{1.f,.26f,.47f}};return c[int(d->rarity)];}
#include "BowRender.inl"
static void itemIcon(std::vector<Vertex>& v,int id,float x,float y,float w,float h){
 if(items::fixture(id)){
    Color wood{.76f,.45f,.19f},cloth=id==items::Table+1?Color{.45f,.82f,1}:Color{.98f,.39f,.52f};
    if(id==items::Table){
        rect(v,x,y-.28f*h,w,.22f*h,wood);rect(v,x+w*.15f,y-.3f*h,w*.7f,.12f*h,cloth);
        for(float a:{.08f,.8f})rect(v,x+a*w,y-.5f*h,.12f*w,.4f*h,wood);
    }else{
        rect(v,x+.4f*w,y,.2f*w,.2f*h,wood);rect(v,x+.44f*w,y-.2f*h,.12f*w,.75f*h,wood);
        rect(v,x+.1f*w,y-.25f*h,.8f*w,.15f*h,cloth);rect(v,x+.3f*w,y-.38f*h,.4f*w,.3f*h,cloth);
        rect(v,x+.2f*w,y-.9f*h,.6f*w,.1f*h,wood);
    }return;
 }
 if(id==items::Bow||id==items::Arrow){
    auto line=[&](float a,float b,float c,float d,float t,Color co){
        float len=std::hypot(c-a,d-b);if(len<.001f)return;
        float u=(b-d)*t/len,z=(c-a)*t/len;
        auto pt=[&](float i,float j){return Vec{x+w*i,y-h*j,0};};
        quad(v,pt(a-u,b-z),pt(a+u,b+z),pt(c+u,d+z),pt(c-u,d-z),co,1);
    };
    if(id==items::Bow){
        line(.13f,.2f,.8f,.87f,.014f,{1,.88f,.59f});
        for(int i=0;i<12;++i){
            float a=i/12.f,b=(i+1)/12.f;
            line(.13f+.67f*a+.24f*sinf(a*3.14159f),.2f+.67f*a-.24f*sinf(a*3.14159f),.13f+.67f*b+.24f*sinf(b*3.14159f),.2f+.67f*b-.24f*sinf(b*3.14159f),.043f,{.92f,.55f,.19f});
        }
        return;
    }
    line(.16f,.84f,.83f,.17f,.025f,{1,.86f,.61f});
    tri(v,{x+.89f*w,y-.11f*h,0},{x+.61f*w,y-.18f*h,0},{x+.82f*w,y-.39f*h,0},{.71f,.93f,1},1);
    line(.19f,.81f,.31f,.69f,.067f,{1,.34f,.08f});return;
 }
 if(id>=items::Base+items::Count&&id<items::Base+items::CatalogCount){
    rect(v,x,y,w,h,{.15f,.21f,.24f});Color c=id==building::materialIds[0]?Color{.65f,.40f,.19f}:id==building::materialIds[1]?Color{.66f,.68f,.72f}:Color{.59f,.75f,.31f};
    for(int i=0;i<3;++i)rect(v,x+w*(.13f+i*.13f),y-h*(.16f+i*.19f),w*.53f,h*.19f,shade(c,1.f-.11f*i));return;
 }
 if(items::get(id)){Color c=rarityColor(id);rect(v,x,y,w,h,c);if(itemArtReady&&items::index(id)<items::Count){auto t=items::uv(id);float k=w*.035f,l=h*.035f;Vertex a{x+k,y-l,0,t.x0,t.y0,1,1,-8},b{x+w-k,y-l,0,t.x1,t.y0,1,1,-8},cc{x+w-k,y-h+l,0,t.x1,t.y1,1,1,-8},d{x+k,y-h+l,0,t.x0,t.y1,1,1,-8};v.insert(v.end(),{a,b,cc,a,cc,d});}else rect(v,x+w*.18f,y-h*.18f,w*.64f,h*.64f,{.11f,.08f,.22f});return;}

 if(adventure::block(id)){Color c=voxelColor(voxel::Block(id));Vec a{x+w*.5f,y,0},b{x+w,y-h*.25f,0},d{x,y-h*.25f,0},e{x+w*.5f,y-h*.5f,0},f{x,y-h*.75f,0},g{x+w*.5f,y-h,0},k{x+w,y-h*.75f,0};
 quad(v,a,b,e,d,shade(c,1.25f),1);quad(v,d,e,g,f,shade(c,.8f),1);quad(v,e,b,k,g,shade(c,.57f),1);
 if(id==voxel::Grass){quad(v,d,e,{e.x,e.y-h*.14f,0},{d.x,d.y-h*.14f,0},{.30f,.62f,.28f},1);}
 }else if(adventure::gear(id)){auto tint=appearance::clothPalette[adventure::gearColor(id)%8];Color c{tint.x,tint.y,tint.z};rect(v,x+w*.18f,y-h*.16f,w*.64f,h*.65f,c);rect(v,x,y-h*.18f,w*.22f,h*.29f,c);rect(v,x+w*.78f,y-h*.18f,w*.22f,h*.29f,c);}
 else if(id==adventure::Campfire){rect(v,x,y-h*.72f,w,h*.16f,{.55f,.31f,.14f});for(int j=0;j<3;++j)rect(v,x+w*(.2f+j*.22f),y-h*(.18f+j%2*.15f),w*.23f,h*.55f,{1,.45f,.12f});}
 else if(id==adventure::Berries){for(int i=0;i<3;++i)rect(v,x+w*(.09f+i*.25f),y-h*(.23f+(i%2)*.2f),w*.33f,h*.35f,{.72f,.14f,.32f});rect(v,x+w*.45f,y,w*.2f,h*.25f,{.3f,.7f,.34f});}
 else if(id==adventure::Magic){quad(v,{x+w*.5f,y,0},{x+w,y-h*.5f,0},{x+w*.5f,y-h,0},{x,y-h*.5f,0},{.39f,.26f,.75f},1);quad(v,{x+w*.5f,y-h*.2f,0},{x+w*.8f,y-h*.5f,0},{x+w*.5f,y-h*.8f,0},{x+w*.2f,y-h*.5f,0},{.65f,.85f,1},1);}
 else if(id>=adventure::Pick&&id<=adventure::Sword){
 for(int i=0;i<7;++i)rect(v,x+w*(.12f+i*.105f),y-h*(.78f-i*.10f),w*.13f,h*.13f,i<3?Color{.51f,.34f,.18f}:Color{.70f,.78f,.82f});
 if(id!=adventure::Sword)for(int i=0;i<4;++i)rect(v,x+w*(.42f+i*.12f),y-h*(.03f+i*.09f),w*.18f,h*.13f,{.73f,.81f,.84f});
 else rect(v,x+w*.24f,y-h*.57f,w*.43f,h*.10f,{.79f,.61f,.27f});
 }
}
static bool visibleSphere(Vec p,Vec eye,Vec forward,float radius,float aspect,float maxDistance){
    Vec d{p.x-eye.x,p.y-eye.y,p.z-eye.z};float dist2=d.x*d.x+d.y*d.y+d.z*d.z;
    if(dist2>(maxDistance+radius)*(maxDistance+radius))return false;
    float along=d.x*forward.x+d.y*forward.y+d.z*forward.z;
    if(along < -radius)return false;
    // Conservative cone enclosing the rectangular 65 degree frustum.
    float tangent=.6371f*std::sqrt(1+aspect*aspect);
    float radial=std::sqrt(std::max(0.f,dist2-along*along));
    return radial<=std::max(0.f,along)*tangent+radius*(1+tangent);
}
static void drawDrop(std::vector<Vertex>& v,const adventure::Drop& d){
 if(d.lifted)for(int j=0;j<16;++j){
    float a=j*XM_2PI/16+d.age;
    box(v,{d.p.x+.25f*cosf(a),d.p.y-.09f,d.p.z+.25f*sinf(a)},{.04f,.015f,.04f},{.29f,1,.91f});
 }
 if(adventure::gear(d.id)){auto tint=appearance::clothPalette[adventure::gearColor(d.id)%8];Color c{tint.x,tint.y,tint.z};int slot=adventure::gearSlot(d.id);
  if(slot==8){box(v,d.p,{.30f,.035f,.30f},c,d.age*2);box(v,{d.p.x,d.p.y+.035f,d.p.z},{.16f,.13f,.16f},c,d.age*2);}
  else if(slot==2){for(float x:{-.08f,.08f})box(v,{d.p.x+x,d.p.y,d.p.z},{.10f,.09f,.20f},c,d.age*2);}
  else box(v,d.p,{.25f,.045f,.22f},c,d.age*2);
 }else if(items::get(d.id))box(v,d.p,{.20f,.20f,.20f},rarityColor(d.id),d.age*2);else box(v,{d.p.x,d.p.y-.1f,d.p.z},{.20f,.2f,.20f},adventure::block(d.id)?voxelColor(voxel::Block(d.id)):Color{.76f,.16f,.34f},d.age*2);
}
static unsigned worldEpoch=0;
// Offline worlds persist their simulation clock. Online clients share the UTC phase.
static Vec solarDirection(double seconds){
    constexpr double cycleSeconds=1200.0;
    const float angle=XM_2PI*float(std::fmod(seconds,cycleSeconds)/cycleSeconds+1.0/6.0);
    return {std::cos(angle),.96f*std::sin(angle),.28f*std::sin(angle)};
}
static void solarSky(std::vector<Vertex>& v,Vec forward,float aspect){
    // Screen triangle with unnormalized corner rays for the 65 degree world camera.
    Vec right=lowpoly::unit(lowpoly::cross(Vec{0,1,0},forward));
    Vec up=lowpoly::cross(forward,right);
    float spread=std::tan(XMConvertToRadians(32.5f));
    auto vertex=[&](float x,float y){
        Vec ray=blank::add(forward,blank::add(blank::mul(right,x*aspect*spread),blank::mul(up,y*spread)));
        v.push_back({x,y,.999999f,ray.x,ray.y,ray.z,1,-20000.f});
    };
    vertex(-1,-1);vertex(3,-1);vertex(-1,3);
}
static void terrainScene(std::vector<Vertex>& v,World& world,Vec camera,Vec forward,float aspect,Vec sunDir={.32f,.87f,.35f}){
    auto& field=world.terrain->surfaceField;
    if(field.rules.debug()){
        box(v,{0,4.5f,0},{1024,.5f,1024},{.094f,.13f,.18f});
        return;
    }
    using S=surfaceworld::Terrain;using P=surfaceworld::Point;
    auto packTerrain=[](std::vector<Vertex>& output,const surfaceworld::Triangle& t){
        for(size_t i=0;i<3;++i){auto p=t.p[i];auto n=t.normals[i];
            float depth=t.depth[i];
            float grass=std::clamp((n.y-.42f)*2.2f,0.f,1.f)*std::clamp(1-depth*2,0.f,1.f);
            float rock=std::clamp((depth-1.8f)*.45f+(.6f-n.y),0.f,1.f);
            // Carry the smooth density normal through the terrain vertex color channel.
            output.push_back({p.x,p.y,p.z,n.x,n.y,n.z,0,990.f,grass,rock});
        }
    };
    auto emit=[&](const surfaceworld::Triangle& t){packTerrain(v,t);};
    // Keep packed vertices only for nearby edited tiles. Collision queries may
    // rebuild a tile before the renderer sees it, so key by the edit journal.
    struct PackedTile{
        size_t edits=0;
        std::vector<Vertex> vertices;
        struct Batch{Vec center;float radius;size_t begin,end;};
        std::vector<Batch> batches;
    };
    static std::map<S::Key,PackedTile> tiles;
    static unsigned epoch=0;
    static size_t journalSize=0,packedCount=0;
    if(epoch!=worldEpoch||journalSize>field.brushes.size()){
        tiles.clear();epoch=worldEpoch;packedCount=0;
    }
    journalSize=field.brushes.size();
    auto drawTile=[&](int x,int z,const S::Tile& tile){
        auto& cache=tiles[{x,z}];
        if(cache.edits!=tile.edits.size()||tile.dirty){
            const auto& mesh=field.mesh(x,z);
            if(packedCount-cache.vertices.size()+mesh.size()*3>600000){
                packedCount-=cache.vertices.size();tiles.erase({x,z});
                for(auto& face:mesh)emit(face);
                return;
            }
            packedCount-=cache.vertices.size();
            cache={};cache.edits=tile.edits.size();
            auto& data=cache.vertices;data.reserve(mesh.size()*3);
            for(auto& face:mesh)packTerrain(data,face);
            packedCount+=data.size();
            for(size_t i=0;i<data.size();i+=192){
                size_t end=std::min(i+192,data.size());
                Vec lo{data[i].x,data[i].y,data[i].z},hi=lo;
                for(size_t j=i+1;j<end;++j){
                    auto& a=data[j];
                    lo={std::min(lo.x,a.x),std::min(lo.y,a.y),std::min(lo.z,a.z)};
                    hi={std::max(hi.x,a.x),std::max(hi.y,a.y),std::max(hi.z,a.z)};
                }
                auto d=blank::sub(hi,lo);
                cache.batches.push_back({blank::mix(lo,hi,.5f),.5f*std::sqrt(lowpoly::dot(d,d)),i,end});
            }
        }
        for(auto& batch:cache.batches)
            if(visibleSphere(batch.center,camera,forward,batch.radius,aspect,10000.f))
                v.insert(v.end(),cache.vertices.begin()+batch.begin,cache.vertices.begin()+batch.end);
    };
#include "PlanetView.inl"
    if(soilMode&&soilHit.hit){
        auto c=soilHit.p;
        Color tint=!soilSafe?Color{1,.18f,.25f}:soilMode<0?Color{.24f,1,.71f}:Color{1,.55f,.12f};
        for(int axis=0;axis<3;++axis){
            if(soilMode==2&&axis!=1)continue;
            auto at=[&](int i){
                float a=i*6.2831853f/48.f,u=soilRadius*std::cos(a),w=soilRadius*std::sin(a);
                return Vec{c.x+(axis==0?0:u),c.y+(axis==1?0:axis==0?u:w),c.z+(axis==2?0:w)};
            };
            for(int i=0;i<48;++i)shaft(v,at(i),at(i+1),.012f,tint);
        }
    }
}

static void planWire(std::vector<Vertex>& v,const voxel::DynamicBox& b,Color color){
    constexpr float e=.025f;
    for(float x:{-b.w*.5f,b.w*.5f})for(float z:{-b.d*.5f,b.d*.5f})box(v,{b.x+x,b.y,b.z+z},{e,b.h,e},color);
    for(float y:{b.y,b.y+b.h-e}){
        for(float z:{-b.d*.5f,b.d*.5f})box(v,{b.x,y,b.z+z},{b.w,e,e},color);
        for(float x:{-b.w*.5f,b.w*.5f})box(v,{b.x+x,y,b.z},{e,e,b.d},color);
    }
}
// Each recipe unit is a separate original low-poly asset, shared by ghost and solid rendering.
static void drawBuildPart(std::vector<Vertex>& v,const building::Plan& p,const building::Part& q,bool solid,Color ghost,bool hideA=false,bool hideB=false){
    using surfaceworld::Point;
    auto toVec=[&](Point a){auto b=p.transform(a);return Vec{b.x,b.y,b.z};};
    auto shade=[](Color c,float f){return Color{c.r*f,c.g*f,c.b*f};};
    if(p.type==building::Foundation||p.type==building::Floor){
        bool slab=p.type==building::Foundation;
        size_t begin=v.size();
        Vec center=toVec({0,0,q.a.z});
        float width=2*q.radius-(slab?0.f:.002f);
        Color tint=slab?Color{.62f,.625f,.61f}:shade({.76f,.52f,.29f},1.f+.065f*std::sin(q.a.z*47));
        box(v,center,{3.f,building::deckHeight,width},solid?tint:ghost,p.rotation*1.57079633f);
        for(size_t i=begin;i<v.size();++i){
            auto& a=v[i];a.material=solid?(slab?1222.f:1201.f):991.f;
            a.fabricU=(p.rotation%2?a.z:a.x)+q.a.z;
            a.fabricV=(p.rotation%2?a.x:a.z)+a.y;
        }
        return;
    }
    int finish=building::surfaceId(q.shape);
    Vec base=craft::tint(craft::get(finish));
    Color bark{base.x,base.y,base.z};
    Color cut{.73f,.51f,.28f};size_t first=v.size();
    auto face=[&](Point a,Point b,Point c,Color col){tri(v,toVec(a),toVec(b),toVec(c),solid?col:shade(ghost,.65f+.35f*col.r));};

    constexpr int sides=8;constexpr float pi=3.14159265f;
    if(q.shape==building::Rock){
        Point lo=q.a+Point{0,-q.depth,0},hi=q.a+Point{0,q.depth,0};
        for(int j=0;j<sides;++j){
            auto at=[&](int k){float a=2*pi*k/sides,r=q.radius*(k%3==0?.88f:1.f);return q.a+Point{std::cos(a)*r,.015f*std::sin(a*3),std::sin(a)*r};};
            face(lo,at(j+1),at(j),shade(bark,.72f+.05f*(j%4)));face(hi,at(j),at(j+1),shade(bark,.92f+.05f*(j%4)));
        }
    }else{
        Point delta=q.b-q.a;float len=surfaceworld::length(delta);if(len<.001f)return;Point axis=delta*(1.f/len);
        Point u=std::abs(axis.z)>.99f?Point{0,1,0}:Point{-axis.y,axis.x,0};
        u=u*(1.f/surfaceworld::length(u));
        Point w{axis.y*u.z-axis.z*u.y,axis.z*u.x-axis.x*u.z,axis.x*u.y-axis.y*u.x};
        bool timber=q.shape==building::Plank;
        bool cabin=timber&&building::vertical(p.type);
        bool deckLog=timber&&p.type==building::Roof;
        bool round=cabin||deckLog||q.shape==building::Log;
        float ru=q.radius,rv=q.depth;
        if(timber&&!building::vertical(p.type))std::swap(ru,rv);
        const int count=round?16:8;
        const float seed=std::abs(std::sin(q.a.y*31.3f+q.a.z*12.1f+p.p.x*4.3f+p.p.z*7.7f+q.a.x)*53.11f);
        const float shift=seed-std::floor(seed);
        if(deckLog)bark=shade(p.type==building::Roof?Color{.47f,.275f,.14f}:Color{.78f,.565f,.33f},.91f+.16f*shift);
        if(cabin)bark=shade({.71f,.47f,.245f},.90f+.18f*shift);
        auto point=[&](Point pos,float x,float y){return pos+u*(x*ru)+w*(y*rv);};
        auto push=[&](Point pos,float x,float y,Color col,int mat){
            Vec a=toVec(pos);if(!solid)col=shade(ghost,.65f+.35f*col.r);
            v.push_back({a.x,a.y,a.z,col.r,col.g,col.b,0,solid?float(mat):991.f,x,y});
        };
        for(int j=0;j<count;++j){
            auto profile=[&](int k,float& x,float& y){
                float angle=2*pi*(float(k%count)+.5f)/float(count);
                x=std::cos(angle);y=std::sin(angle);
                if(cabin){x=std::clamp(x*1.085f,-1.f,1.f);y*=1.019591f;}
                else if(deckLog){
                    y=std::clamp(y*1.085f,-1.f,1.f);
                    x=std::clamp(x*(p.type==building::Roof?1.02f:(x>0?1.85f:1.04f)),-1.f,1.f);
                }
                else if(timber){
                    constexpr float e=.89f,xs[]={1,e,-e,-1,-1,-e,e,1},ys[]={e,1,1,e,-e,-1,-1,-e};
                    x=xs[k%8];y=ys[k%8];
                }
            };
            float x,y,X,Y;profile(j,x,y);profile(j+1,X,Y);
            auto sideVertex=[&](bool end,bool next){
                float h=next?X:x,z=next?Y:y,along=end?len:0;
                float t=float(j+int(next))/float(count);
                float U=t,V=shift+along/(q.material==2?.32f:1.65f);
                float occlusion=1.f;
                if(timber){
                    U=shift+along/2.8f;
                    // The sawmill atlas contains four horizontal boards.
                    float transverse=(cabin||deckLog)?((j<count/2)?t*4-1:3-t*4):(std::abs(X-x)>std::abs(Y-y)?h:z);
                    V=.125f+.25f*std::floor(shift*4)+transverse*.105f;
                    occlusion=deckLog?1.f-.29f*std::pow(std::abs(z),8.f):cabin?1.f-.42f*std::pow(std::abs(h),6.f):(j%2?1.f:.78f);
                }
                push(point(end?q.b:q.a,h,z),U,V,shade(bark,occlusion),1000+finish);
            };
            bool hidden=cabin&&q.a.y>0&&q.a.x>=-1.5f&&q.b.x<=1.5f&&x==X&&std::abs(x)==1.f;
            if(hidden){
                float other=q.a.y+2*q.radius*x;
                bool opening=(p.type==building::DoorFrame&&other<2.025f)||(p.type==building::WindowFrame&&other>.9f&&other<1.8f);
                hidden=other>0&&other<building::wallHeight&&(!opening||q.a.x>0||q.b.x<0)&&p.complete();
            }
            if(deckLog&&y==Y&&std::abs(y)==1.f&&std::abs(q.a.z+y*rv*2)<1.5f&&p.complete())hidden=true;
            if(!hidden){
            sideVertex(false,false);sideVertex(false,true);sideVertex(true,true);
            sideVertex(false,false);sideVertex(true,true);sideVertex(true,false);
            }
            auto cap=[&](Point c,float h,float z){
                push(point(c,h,z),.5f+.5f*h,.5f+.5f*z,q.material==0?shade(cut,.96f+.14f*shift):bark,q.material==0?1221:1000+finish);
            };
            if(!hideA){cap(q.a,0,0);cap(q.a,X,Y);cap(q.a,x,y);}
            if(!hideB){cap(q.b,0,0);cap(q.b,x,y);cap(q.b,X,Y);}
        }
        return;
    }
    Vec a=toVec(q.a),axis=blank::sub(toVec(q.b),a);
    axis=q.shape==building::Rock?Vec{0,1,0}:lowpoly::unit(axis);
    Vec across=lowpoly::unit(lowpoly::cross(axis,std::abs(axis.y)>.9f?Vec{1,0,0}:Vec{0,1,0}));
    across=blank::add(across,blank::mul(lowpoly::cross(axis,across),.77f));
    for(size_t i=first;i<v.size();++i){
        auto& vertex=v[i];vertex.material=solid?1000.f+finish:991.f;
        if(!solid)continue;
        Vec d=blank::sub({vertex.x,vertex.y,vertex.z},a);
        vertex.fabricU=lowpoly::dot(d,across)+q.a.x*.23f+q.a.y*.43f+q.a.z*.37f;
        vertex.fabricV=lowpoly::dot(d,axis);
    }
}
namespace atelier {static void station(std::vector<Vertex>&,int,Vec,bool);}
static void drawBuilding(std::vector<Vertex>& v,Vec eye,Vec forward,float aspect){
    auto extras=[&](const building::Plan& p,Color tint){
        size_t start=v.size();
        if(p.type>=building::Table){
            if(std::hypot(p.p.x-eye.x,p.p.z-eye.z)<22&&v.size()<620000)
                atelier::station(v,p.type-building::Table,{p.p.x,p.p.y,p.p.z},false);
        }
        if(!p.complete())for(size_t i=start;i<v.size();++i){
            auto& q=v[i];q.material=991.f;q.r=tint.r;q.g=tint.g;q.b=tint.b;
        }
        return p.type>=building::Table;
    };
    auto assemble=[&](const building::Plan& p,bool preview,Color tint){
        using namespace building;
        const Plan* cursor=planPreview&&planValid?&*planPreview:nullptr;
        if(p.type==Trim){
            auto resolved=buildingSite.resolvedTrim(p,false,cursor);
            drawBuildPart(v,resolved,templateParts(Trim).front(),!preview&&p.complete(),tint);
            return;
        }
        Site::End left{},right{},builtLeft{},builtRight{};
        if(vertical(p.type)&&p.type!=Frame){
            left=buildingSite.joint(p,-1,false,cursor);
            right=buildingSite.joint(p,1,false,cursor);
            builtLeft=buildingSite.joint(p,-1,true);
            builtRight=buildingSite.joint(p,1,true);
        }
        bool rim=buildingSite.hasRim(p);
        if(rim){
            Part course{0,Plank,{-1.5f,-.08f,0},{1.5f,-.08f,0},.08f,.13f};
            drawBuildPart(v,p,course,!preview&&p.complete(),tint,left.joined,right.joined);
        }
        std::array<int,3> seen{};
        if(p.type==Foundation&&(preview||p.complete()||p.paid[1]==0)){
            auto slab=templateParts(Foundation).at(4);slab.radius=1.5f;
            drawBuildPart(v,p,slab,!preview&&p.complete(),tint);return;
        }
        for(auto q:templateParts(p.type)){
            bool solid=!preview&&p.installed(q,seen);
            bool hideA=false,hideB=false;
            if(vertical(p.type)&&q.shape==Plank){
                int row=int(q.a.y/.225f);
                if(q.a.x< -1.49f){q.a.x-=left.extension(row,p.rotation);hideA=solid&&(builtLeft.joined||builtLeft.trim);}
                if(q.b.x>1.49f){q.b.x+=right.extension(row,p.rotation);hideB=solid&&(builtRight.joined||builtRight.trim);}
            }
            if(q.shape==Lashing){
                // Fibre is recessed in fixed joinery. Only the open frame has exposed wraps.
                if(p.type!=Frame)continue;
                float x=q.a.x<0?-1.37f:1.37f;
                for(int turn=0;turn<3;++turn)for(int k=0;k<10;++k){
                    auto knot=[&](int n){
                        float a=n*.62831853f;
                        return Point{x+.136f*std::cos(a),2.388f+turn*.024f,.136f*std::sin(a)};
                    };
                    drawBuildPart(v,p,{2,Lashing,knot(k),knot(k+1),.013f,.013f},solid,tint);
                }
                continue;
            }
            drawBuildPart(v,p,q,solid,tint,hideA,hideB);
        }
    };
    for(auto& p:buildingSite.plans){
        if(!visibleSphere({p.p.x,p.p.y+1,p.p.z},eye,forward,3.5f,aspect,float(renderOptions.distance)))continue;
        if(extras(p,{.19f,.57f,1}))continue;
        if(p.legacy){for(auto b:p.boxes())if(p.complete())box(v,{b.x,b.y,b.z},{b.w,b.h,b.d},p.type==building::Foundation?Color{.48f,.49f,.45f}:Color{.46f,.30f,.16f});else planWire(v,b,{.23f,.72f,.81f});continue;}
        assemble(p,false,{.27f,.76f,.83f});
    }
    if(planPreview&&!extras(*planPreview,planValid?Color{.18f,1,.52f}:Color{1,.2f,.23f}))
        assemble(*planPreview,true,planValid?Color{.36f,.95f,.66f}:Color{.95f,.27f,.28f});
}
static appearance::Appearance look,previousLook;
static identity::Selection identityLook,previousIdentity;
static std::unique_ptr<identity::Catalog> identityCatalog;
static std::map<int,identity::Motion> easOriginals;
static std::filesystem::path easPath(int i){return workshop::root/("eas-clip-"+std::to_string(i)+".edanim");}
static const identity::Motion& originalClip(int i){
    auto it=easOriginals.find(i);
    return it==easOriginals.end()?identityCatalog->motions[i]:it->second;
}
static void applySavedClip(int i,const identity::Motion& clip){
    auto& live=identityCatalog->motions[i];
    easOriginals.try_emplace(i,live);
    live=clip;
}
static void loadSavedClips(){
    std::error_code ec;
    for(std::filesystem::directory_iterator it(workshop::root,ec),end;!ec&&it!=end;it.increment(ec)){
        auto file=it->path().filename().wstring();
        if(!file.starts_with(L"eas-clip-")||!file.ends_with(L".edanim"))continue;
        int i=-1;std::wistringstream in(file.substr(9));
        if(!(in>>i)||i<0||size_t(i)>=identityCatalog->motions.size()||it->path().filename()!=easPath(i).filename())continue;
        std::ifstream f(it->path());eas::Draft saved;saved.motion=originalClip(i);
        if(f&&saved.read(f))applySavedClip(i,saved.motion);
    }
}
static void selectEasClip(int index){
    auto& a=eas::state;
    a.choose(index,int(identityCatalog->motions.size()));
    eas::draft=nullptr;eas::camera.selected=false;
    if(identityCatalog->motions.empty())return;
    auto [it,fresh]=eas::drafts.try_emplace(a.clip);
    eas::draft=&it->second;
    if(fresh){
        auto& original=originalClip(a.clip);
        eas::draft->motion=original;
        std::ifstream f(easPath(a.clip));
        if(f){eas::Draft loaded;loaded.motion=original;if(loaded.read(f))*eas::draft=std::move(loaded);}
    }
    if(a.bone>=eas::draft->rig.count||eas::draft->rig.deleted[a.bone])a.bone=0;
    a.tree();
}
static const identity::Motion* easMotion(){
    if(eas::draft)return &eas::draft->motion;
    int i=eas::state.clip;
    return identityCatalog&&i>=0&&i<int(identityCatalog->motions.size())?&identityCatalog->motions[i]:nullptr;
}
static float easDuration(){auto m=easMotion();return m?m->length:0.f;}
static float identityClock=0;

static void voiceSound(size_t index){
    if(!identityCatalog||!identityLook.voice||index>=3)return;
    auto& data=identityCatalog->voices[identityLook.voice-1].sounds[index];
    PlaySoundA(reinterpret_cast<LPCSTR>(data.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static void randomIdentity(std::mt19937& rng){
    if(!identityCatalog)return;
    auto choose=[&](size_t n){return std::uniform_int_distribution<size_t>(0,n)(rng);};
    for(size_t i=0;i<identity::faceSlots;++i)identityLook.face[i]=i<4?choose(identityCatalog->faces[i].size()):0;
    for(size_t i=0;i<identity::partSlots;++i){identityLook.part[i]=0;identityLook.partColor[i]=0;}
    // Keep random outfits practical: occasionally add small head or body ornaments.
    for(size_t i:{size_t(5),size_t(8),size_t(9),size_t(10),size_t(14),size_t(15)})if(choose(3)==0)identityLook.part[i]=choose(identityCatalog->parts[i].size());
    identityLook.voice=choose(identityCatalog->voices.size());
    identityLook.nose=std::uniform_real_distribution<float>(.85f,1.15f)(rng);
}

static Color material(Vec v){return {v.x,v.y,v.z};}
static bool showHud=true;
static creator::Extras modelExtra,playerExtra;
static size_t actionChoice=0;
static std::filesystem::path modelPath;
static size_t layerIndex=0;
static bool layerPanel=false;
static races::List raceList;
static std::map<size_t,std::pair<std::string,creator::Snapshot>> customNPCs;
static World* activeWorld=nullptr;
struct LayerCache{Vec lastGaze{100,100,0};cloth::Patch clothPatch;adaptive::Plan<identity::Triangle> meshPlan;size_t meshRevision=0;bool under=false,hideRear=false,skirt=false;Vec hangDirection{0,-1,0},hangVelocity{},hangAnchor{};float hangTime=-1;blank::Affine edit{};Vec pivot{};size_t irisStart=0;int gap=0,blinkStep=-1;surface::Layout surfaceLayout{};std::vector<surface::Patch> patches;creator::Layer spec;size_t body=size_t(-1);std::vector<identity::Triangle> mesh;};
struct AvatarCache{
 Vec eyeOffset{},eyeLocal[2]{},gaze{};float gazeTime=-1;
 size_t eyeBody=size_t(-1);

 procedural::ContactFilter feetContact;
 adaptive::Coverage coverage;
 adaptive::AdjustedMask adjusted;
 adaptive::Plan<lowpoly::Triangle> skinPlan,hairPlan,clothPlan;
 std::array<adaptive::Plan<identity::Triangle>,identity::partSlots> partPlans;
 std::array<cloth::Patch,identity::partSlots> clothPatches;
 construction::Hood hood;secondary::Spring capeLift;float capeClock=-1;
 struct Occluder{size_t owner,slot;int priority;adaptive::Volume volume;};
 std::vector<Occluder> occluders;
 size_t geometryEpoch=0;
 materials::DrapeProfile drape;size_t drapeBody=size_t(-1),drapeEpoch=size_t(-1),drapeVersion=0;std::array<float,appearance::MorphCount> drapeMorph{};std::array<int,3> drapeAnatomy{};bool drapeBelt=false;original::ContactDepth upperContact;size_t upperEpoch=~size_t(0),upperBody=~size_t(0);std::array<int,5> upperShape{};std::vector<creator::Layer> upperLayers;
 bool overBudget=false;states::Player actions;secondary::Rig dynamics;std::vector<LayerCache> layers;size_t footBody=size_t(-1);std::array<float,appearance::MorphCount> footMorph{};float restFoot=0;
 size_t fitBody=999,cachedBody=999;
 std::array<size_t,identity::partSlots> fittedChoice{};std::array<bool,identity::partSlots> fittedUnder{},fittedHideRear{},fittedSkirt{};std::array<std::shared_ptr<const std::vector<identity::Triangle>>,identity::partSlots> fittedMeshes;
 size_t woundBody=~size_t(0),woundId=0;
 std::array<std::vector<surface::Patch>,3> wounds;
 std::array<size_t,identity::faceSlots> cached{};std::array<std::vector<surface::Patch>,identity::faceSlots> decals;int decalBlink=-1;
};
static AvatarCache playerAvatarCache;
static tailor::Inventory sewing;
static body::Injuries injuries;
static size_t woundDesign=0;
static void chooseWound(){
    auto& marks=identityCatalog->faces[5];
    size_t saved=0;
    if(std::ifstream(renderOptionsFile.parent_path()/"wound.edw")>>saved&&saved&&saved<=marks.size()){
        woundDesign=saved;return;
    }
    // Imported banks can have generic numeric names. Prefer named wounds, then blood-red artwork.
    float best=-1;
    for(size_t i=0;i<marks.size();++i){
        const auto& f=marks[i];float score=0;int count=0;
        for(auto& l:f.layers)for(size_t k=0;k+3<l.rgba.size();k+=4)if(l.rgba[k+3]>=110){
            score+=std::max(0,int(l.rgba[k])-std::max(l.rgba[k+1],l.rgba[k+2]));++count;
        }
        if(!count)continue;
        score/=count;
        auto name=library::lower(f.name);
        for(auto term:{"herida","wound","scar","cicatriz","scratch","sangre"})if(name.find(term)!=std::string::npos)score+=300;
        if(score>best){best=score;woundDesign=i+1;}
    }
}
static Color threadColor(int code,bool textured){
    if(!code)return {.055f,.19f,.19f};
    int thread=(code-1)/40;code=1+(code-1)%40;
    auto c=tailor::dyes[(code-1)%8];
    if(thread)c=blank::mix(c,thread==1?Vec{1,.9f,.69f}:Vec{.29f,.13f,.05f},.32f);
    constexpr float sheen[]={.91f,1.12f,.99f,.82f,.71f};
    return shade({c.x,c.y,c.z},textured?sheen[(code-1)/8]:1.f);
}
// Encode two neighbouring swatches and the 3x3 boundary in one exact
// 23-bit integer. Only boundary fragments run the spline filter.
struct ClothFilter {
    int key=0,traceBits=0;
    ClothFilter(const tailor::Piece& piece,int i,const tailor::Mask* trace=nullptr){
        int a=piece.cells[i],b=a,bits=0;
        for(int j=0;j<9;++j){
            int x=std::clamp(i%tailor::W+j%3-1,0,tailor::W-1);
            int y=std::clamp(i/tailor::W+j/3-1,0,tailor::H-1);
            int k=y*tailor::W+x,c=piece.cells[k];
            if(c!=a){if(b==a||!c)b=c;bits|=1<<j;}
            if(trace&&(*trace)[k])traceBits|=1<<j;
        }
        if(bits||(traceBits&&traceBits!=511))key=8192+a+128*b+16384*bits;
    }
    void put(Vertex& vertex,float u,float v,float light,int blink=-1)const{
        if(!key)return;
        vertex.material=float(key);
        vertex.fabricU=u;vertex.fabricV=v;
        vertex.r=float(traceBits);vertex.g=float(blink);vertex.b=light;
    }
};
static adaptive::Stats adaptiveFrame;
static adaptive::FittedCache sharedFitted;
struct DirectEdit {
    struct FaceSample{size_t first;const lowpoly::Triangle* face;size_t target;};
    std::vector<FaceSample> samples;
    creator::Transform before{};
    std::vector<lowpoly::FaceUV> texels;
    bool collecting=false;
    size_t nativeSelection=gizmo::none;
    std::vector<gizmo::EyeFace> eyes;
    size_t selected=gizmo::none,base=0;
    gizmo::Tool tool=gizmo::Select;
    size_t pendingPick=gizmo::none;int pickX=0,pickY=0;bool pickGesture=false;
    std::vector<Vec> points;
    std::vector<gizmo::Range> ranges;
    std::vector<gizmo::Handle> handles;
    XMFLOAT4X4 vp{};
    bool dragging=false,trial=false;
    float cx=0,cy=0,angle=0,lastAngle=0;
    float x=0,y=0;
    gizmo::Handle handle{};
    creator::Layer initial{},otherInitial{};
    size_t other=gizmo::none;
    bool iris=false;
    void clear(){nativeSelection=gizmo::none;selected=gizmo::none;pendingPick=gizmo::none;pickGesture=false;handles.clear();dragging=false;}
};
static DirectEdit direct;
static bool eyeMirror=false;
static size_t otherEye(size_t index){
    auto& layers=modelExtra.layers;
    if(index>=layers.size())return gizmo::none;
    auto& p=layers[index];
    if(!p.face||p.slot>1||!p.side)return gizmo::none;
    size_t ordinal=0;
    for(size_t i=0;i<index;++i)if(layers[i].face&&layers[i].slot==p.slot&&(layers[i].eyePart==2)==(p.eyePart==2)&&layers[i].side==p.side)++ordinal;
    for(size_t i=0;i<layers.size();++i)if(layers[i].face&&layers[i].slot==p.slot&&(layers[i].eyePart==2)==(p.eyePart==2)&&layers[i].side==-p.side){
        if(!ordinal)return i;
        --ordinal;
    }
    return gizmo::none;
}
static void setEyePose(size_t index,const creator::Layer& pose,bool iris){
    creator::applyPose(modelExtra.layers[index],pose,iris);
    auto other=otherEye(index);
    if(eyeMirror&&other!=gizmo::none)creator::applyPose(modelExtra.layers[other],pose,iris,true);
}
// Low 8 bits identify the installed layer. Higher bits identify the hit surface.
static constexpr size_t irisHit=256,rightHit=512;
static bool editableHit(size_t id){return id<1024&&(id%256)<modelExtra.layers.size();}
static std::vector<std::pair<size_t,int>> easSkinFaces;
static float previewYaw=0,previewPitch=.03f,previewZoom=2.6f;
static void renderAvatar(std::vector<Vertex>&v,const World& w,bool first,const lowpoly::Catalog& catalog,
 const appearance::Appearance& look,const identity::Selection& identityLook,AvatarCache& cache,bool preview=false,
 const voxel::Terrain* terrain=nullptr,float clockOffset=0,const blank::Pose* authoredPose=nullptr,int heldItem=adventure::Empty,int leftItem=adventure::Empty,bool detail=true,const creator::Extras* extra=nullptr,int lod=0,const tailor::Inventory* worn=nullptr,bool isolated=false,bool showWounds=false){
    if(&cache==&playerAvatarCache)worn=&sewing;
    if(preview||first)lod=0;
    ++adaptiveFrame.actors;
    size_t bodyChoice=look.body,hairChoice=look.hair,clothChoice=look.cloth;bool eyesEnabled=look.eyes;
    float clock=identityClock+clockOffset;
    auto p=w.player;float yaw=w.facing;auto part=[&](float x,float y,float z,Vec s,Color c){box(v,{p.x+x*cosf(yaw)+z*sinf(yaw),p.y+y,p.z-x*sinf(yaw)+z*cosf(yaw)},s,c,yaw);};
    {
        // Ground-contact shadow proxy, not a dynamic shadow map.
        if(!preview&&!w.terrain&&!terrain)for(int i=0;i<24;i++){float a=i*XM_2PI/24,b=(i+1)*XM_2PI/24;Vec c{p.x,ground(p.x,p.z)+.018f,p.z};Vec q{p.x+.48f*cosf(a),0,p.z+.37f*sinf(a)},r{p.x+.48f*cosf(b),0,p.z+.37f*sinf(b)};q.y=ground(q.x,q.z)+.018f;r.y=ground(r.x,r.z)+.018f;tri(v,c,q,r,{.045f,.06f,.07f});}
        const auto& body=catalog.sections[bodyChoice];if(cache.footBody!=bodyChoice||cache.footMorph!=look.morph){cache.footBody=bodyChoice;cache.footMorph=look.morph;cache.restFoot=-appearance::footHeight(body,appearance::transforms(blank::Pose{},look),look);}
        lowpoly::Matrices matrices;
        std::array<Vec,eas::bones> extendedPoints{};
        float footCorrection=0;
        if(!preview&&extra&&identityCatalog){
            if(w.windup<=0)if(auto assigned=cache.actions.sample(w,identityClock,*extra,*identityCatalog))authoredPose=assigned;
        }
        if(authoredPose){
            matrices=zora::fittedPose(*authoredPose,look);
            footCorrection=cache.restFoot;
        }else if(preview){
            auto pose=blank::sampleClip(0,std::fmod(identityClock,3.f)/3.f);
            if(eas::state.active&&easMotion())pose=eas::draft->sample(eas::state.sampleTime(easDuration()));
            else if(identityCatalog&&identityLook.motion)pose=identityCatalog->motions[identityLook.motion-1].sample(identityClock);
            else if(eal::active||eal::capturing)pose=character::star(look);
            else if(auto idle=procedural::baseClip(identityCatalog.get(),1,false))pose=idle->sample(identityClock);
            else anatomy::relax(pose,lowpoly::femaleBody(bodyChoice));
            if(eal::active&&eal::editing()&&!eal::rigEditor.posing)pose=character::star(look);
            matrices=zora::fittedPose(pose,look);
            footCorrection=-appearance::footHeight(body,matrices,look);
        }else{
            matrices=procedural::solve(w,look,terrain,identityCatalog.get());
            // The locomotion solver handles each foot separately; never pull the whole character to its lowest swinging foot.
            footCorrection=cache.restFoot;
            float authored=procedural::authoredWeight(w);
            if(authored>0)footCorrection+=( -appearance::footHeight(body,matrices,look)-footCorrection)*authored;
        }
        if(!preview&&w.terrain&&w.terrain->smooth&&(&cache==&playerAvatarCache))
            procedural::placeFeet(matrices,w,look,*w.terrain,cache.feetContact);
        auto drawHeld=[&](auto handPoint){
            int rightItem=heldItem;
            for(int hand:{17,23}){int heldItem=hand==17?leftItem:rightItem;
            if(heldItem==items::Bow){
                bool aiming=&cache==&playerAvatarCache&&bowDraw.hand==(hand==17?-1:1);
                drawBow(v,handPoint(hand,{0,-.15f,0}),yaw,aiming?bowDraw.tension():0.f,aiming);
            }else if(heldItem==items::Arrow){
                drawArrow(v,handPoint(hand,{0,.24f,0}),{0,1,0});
            }else if(adventure::block(heldItem)){
                box(v,handPoint(hand,{0,-.18f,0}),{.23f,.23f,.23f},voxelColor(voxel::Block(heldItem)),yaw);
            }else if(heldItem==adventure::Berries){
                box(v,handPoint(hand,{0,-.20f,0}),{.15f,.14f,.14f},{.68f,.14f,.25f},yaw);
            }else if(adventure::toolFor(heldItem)){
                auto h=[&](float x,float y,float z){return handPoint(hand,{x,y,z});};
                quad(v,h(-.025f,-.03f,0),h(.025f,-.03f,0),h(.025f,-.67f,0),h(-.025f,-.67f,0),{.51f,.33f,.18f});
                Vec q=h(0,-.69f,0);box(v,q,heldItem==adventure::Pick?Vec{.27f,.07f,.09f}:Vec{.15f,.16f,.07f},{.54f,.59f,.66f},yaw);
            }
            if(heldItem==adventure::Sword){
                auto h=[&](float x,float y,float z){return handPoint(hand,{x,y,z});};
                quad(v,h(-.046f,-.13f,0),h(.046f,-.13f,0),h(.038f,-.92f,0),h(-.038f,-.92f,0),{.73f,.80f,.90f});
                tri(v,h(-.038f,-.92f,0),h(.038f,-.92f,0),h(0,-1.08f,0),{.89f,.93f,1});
                quad(v,h(-.046f,-.13f,.015f),h(-.038f,-.92f,.015f),h(.038f,-.92f,.015f),h(.046f,-.13f,.015f),{.44f,.57f,.70f});
                box(v,h(0,-.13f,0),{.23f,.055f,.055f},{.50f,.37f,.18f},yaw);
            }
            if(adventure::gear(heldItem)){auto c=appearance::clothPalette[adventure::gearColor(heldItem)%8];box(v,handPoint(hand,{0,-.2f,0}),{.18f,.10f,.18f},{c.x,c.y,c.z},yaw);}
            if(heldItem!=items::Bow&&heldItem!=items::Arrow&&items::get(heldItem))box(v,handPoint(hand,{0,-.17f,0}),{.13f,.21f,.13f},rarityColor(heldItem),yaw);
            if(heldItem==adventure::Campfire)box(v,handPoint(hand,{0,-.2f,0}),{.24f,.12f,.24f},{.64f,.35f,.15f},yaw);
            if(heldItem==adventure::Magic){
                    const auto& a=hand==17?w.leftAttack:w.rightAttack;
                    float r=.11f+.10f*a.charge;
                    box(v,handPoint(hand,{0,-.23f,0}),{r,r,r},{.78f,.29f,.99f},yaw);
            }
            }
        };
        int skinMaterial=extra?extra->skinMaterial:0;
        float skinCode=creator::skinCode(skinMaterial);
        if(extra&&extra->chibi){
            const auto rig=chibi::rig(matrices);
            const Vec baseSkin=creator::skinColor(*extra,look);
            const float c=cosf(yaw),sn=sinf(yaw);
            float floorY=1000.f;
            for(const auto& t:catalog.chibi)for(int i=0;i<3;++i){
                int bone=t.joints[i];
                if(bone==38||bone==41)floorY=std::min(floorY,blank::point(rig[bone],chibi::rest(t,i)).y);
            }
            auto placed=[&](Vec q){
                return Vec{p.x-(q.x*c+q.z*sn)*blank::modelScale,
                           p.y+(q.y-floorY)*blank::modelScale,
                           p.z+(q.x*sn-q.z*c)*blank::modelScale};
            };
            if(!preview&& &cache==&playerAvatarCache){
                cache.eyeBody=lowpoly::bodyCount;
                cache.eyeOffset=blank::sub(placed(blank::point(rig[10],{0,25.22f,-2.13f})),p);
            }
            for(const auto& t:catalog.chibi){
                if(first&&!procedural::armBone(t.bone))continue;
                for(int i=0;i<3;++i){
                    const auto& bone=rig[t.joints[i]];
                    Vec q=placed(blank::point(bone,chibi::rest(t,i)));
                    Vec n=blank::vector(bone,t.normals[i]);
                    float light=.65f+.35f*std::max(0.f,n.y*.72f-n.z*.64f-n.x*.22f);
                    Vec color=blank::mul(chibi::tint(t.tint[i],baseSkin),light);
                    Vec bind=chibi::rest(t,i);
                    bool exposed=t.tint[0]==std::array<unsigned char,3>{255,255,255}&&t.tint[1]==t.tint[0]&&t.tint[2]==t.tint[0];
                    v.push_back({q.x,q.y,q.z,color.x,color.y,color.z,0,exposed?skinCode:0.f,(bind.x+.73f*bind.z)/16.f,bind.y/16.f});
                }
            }
            if(!preview)drawHeld([&](int hand,Vec offset){
                Vec wrist=blank::point(rig[hand],{hand==17?9.5f:-9.5f,20.4f,0});
                return placed(blank::add(wrist,blank::vector(matrices[hand],blank::mul(offset,16.f))));
            });
            return;
        }
        if(extra){
            creator::applyRig(matrices,*extra,look);
            if(preview)footCorrection=-appearance::footHeight(body,matrices,look);
        }
        if(preview&&eal::editing()&&eas::draft){
            auto pivot=[&](int b){return appearance::jointCenter(b,look);};
            if(eal::active){
                // Derive auxiliary FBX joints without rebinding the weighted surface.
                auto auxiliary=matrices;
                eas::draft->apply(auxiliary,0,pivot,extendedPoints);
                for(int b=0;b<eas::draft->rig.count;++b)
                    eal::origins[b]=b<eas::base?blank::point(matrices[b],pivot(b)):extendedPoints[b];
                eal::rigEditor.evaluate(eas::draft->rig,eal::origins,matrices,eal::frames);
            }else{
                eas::draft->apply(matrices,eas::state.sampleTime(easDuration()),pivot,extendedPoints);
                footCorrection=-appearance::footHeight(body,matrices,look);
            }
        }
        auto& dynamics=cache.dynamics;
        auto motionFrame=secondary::capture(matrices,look,p,yaw,footCorrection,preview?(eas::state.active?size_t(eas::state.clip+1):identityLook.motion):0,preview);
        motionFrame.flying=!preview&&w.flying;
        motionFrame.crouch=preview?0.f:w.crouchBlend;
        motionFrame.airborne=!preview&&!w.grounded;
        dynamics.update(motionFrame,identityClock);
        float liftTarget=(!w.grounded&&!preview)?std::clamp(-w.vy/9.f,0.f,1.f):0.f;
        float capeDt=identityClock-cache.capeClock;
        if(cache.capeClock<0||capeDt>.25f||capeDt<0){cache.capeLift={};cache.capeLift.position=cache.capeLift.previous=liftTarget;}
        else if(capeDt>0.0001f)cache.capeLift.follow(liftTarget,2.7f,.73f,0,capeDt);
        cache.capeClock=identityClock;
        float capeFall=std::clamp(cache.capeLift.position,0.f,1.f);
        bool wearingHood=false;
        if(identityCatalog){
            if(identityLook.part[8])wearingHood=original::hood(identityCatalog->parts[8][identityLook.part[8]-1],8);
            if(extra)for(auto& l:extra->layers)if(!l.face&&l.slot==8&&l.choice&&!l.anchor)
                wearingHood|=original::hood(identityCatalog->parts[8][l.choice-1],8);
        }
        // A shared wind gust is infrequent; landing and rapid movement also
        // release the hood. Preview uses the same state at full detail.
        float gust=std::pow(std::max(0.f,std::sin(clock*.31f+p.x*.12f)),24.f)*5.8f;
        cache.hood.step(identityClock,motionFrame.torso,motionFrame.airborne?1.f:0.f,1.5f+gust,wearingHood);
        if(wearingHood&&cache.hood.handWeight()>0&&!first){
            int hand=leftItem==adventure::Empty?17:23,upper=hand==17?15:21,lower=upper+1;
            float side=hand==17?1.f:-1.f;
            Vec target=construction::hoodFold({side*2.5f,36.f,1.8f},cache.hood.angle);
            Vec destination=blank::point(matrices[4],appearance::deform(target,look));
            procedural::reachArm(matrices,look,upper,lower,hand,destination,cache.hood.handWeight(),side);
        }
        secondary::HairContacts contact;
        contact.fit(matrices,look,extra?extra->glutes:0);
        if(extra){
            float fat=std::max(0,extra->fat)*.1f,muscle=std::max(0,extra->muscle)*.1f;
            contact.bounds[1].r+=.05f*fat+.023f*muscle;
            contact.bounds[5].r+=.045f*fat+.013f*muscle;
            for(int i:{2,3,4})contact.bounds[i].r+=.025f*(fat+muscle);
        }
        // Shared world-space wind field, sampled continuously in time and space.
        Vec windWorld{1.5f+gust+.8f*std::sin(clock*.71f+p.z*.13f),.12f*std::sin(clock*1.3f),.7f*std::cos(clock*.49f+p.x*.17f)};
        Vec windLocal{windWorld.x*std::cos(yaw)-windWorld.z*std::sin(yaw),windWorld.y,windWorld.x*std::sin(yaw)+windWorld.z*std::cos(yaw)};
        auto windFlex=[&](Vec q,float weight,float mass){return blank::add(q,blank::mul(windLocal,.012f*weight/std::max(.1f,mass)));};
        bool chestLocked=false,glutesLocked=false;
        auto restrictBody=[&](size_t slot,size_t choice){
            if(!identityCatalog||!choice)return;
            const auto& part=identityCatalog->parts[slot][choice-1];
            chestLocked|=adaptive::restrainsChest(part,slot);glutesLocked|=adaptive::restrainsGlutes(part,slot);
        };
        if(identityCatalog){
            for(size_t i=0;i<identity::partSlots;++i)restrictBody(i,identityLook.part[i]);
            if(extra&&!first)for(auto& l:extra->layers)if(!l.face&&!l.anchor&&!l.x&&!l.y&&!l.z&&!l.rx&&!l.ry&&!l.angle&&l.scale==1)restrictBody(l.slot,l.choice);
        }
        corrective::Rig helpers;
        helpers.solve(matrices,look,extra?extra->muscle:0);
        zora::Grip grip;
        if(!preview&&(detail||first)&&(w.leftAttack.active()||w.rightAttack.active()))
            grip.build(w.leftAttack.weight(),w.rightAttack.weight(),bodyChoice);
        auto deformPart=[&](int bone,Vec point,bool hair,bool torso,bool rigid=false){
            if(extra&&!extra->zones.empty()){
                Vec bind=anatomy::rest(bone,point);
                bind=gizmo::bodyEdit(bind,bone,bodyChoice,*extra);
                size_t part=hair?gizmo::HairZone:gizmo::ClothZone;
                if(hair&&extra->zones.count(part))bind=gizmo::applyZone(bind,blank::bones[hair?10:33].pivot,extra->zones.at(part),1);
                point=anatomy::local(bone,bind);
            }
            if(torso&&!hair&&!rigid)point=helpers.apply(bone,point);
            if(hair&&bone==10)return windFlex(dynamics.hair(point),std::clamp((.31f-point.y)/.65f,0.f,1.f),.35f);
            if(!rigid&&(bone==17||bone==23))point=grip.bend(bone,point,bodyChoice);
            if(torso&&bodyChoice!=lowpoly::age16)point=dynamics.glutes(point,bone,extra?extra->glutes:0,rigid||glutesLocked?0.f:1.f,bodyChoice);
            if(torso&&bone==4&&bodyChoice!=lowpoly::age16)point=dynamics.chest(point,extra?extra->chest:0,lowpoly::femaleBody(bodyChoice),
                extra?extra->chestType:0,extra?extra->chestGap:0,rigid||chestLocked?0.f:1.f,bodyChoice);
            if(extra&&!hair)return morphology::compose(bone,point,extra->muscle,extra->fat);
            return point;
        };
        Vec skin=extra?creator::skinColor(*extra,look):appearance::skinPalette[look.skin];
        auto layered=[&](bool face,size_t slot){return extra&&std::any_of(extra->layers.begin(),extra->layers.end(),[&](const auto& l){return l.face==face&&l.slot==slot;});};
        const float cy=cosf(yaw),sy=sinf(yaw);
        auto worldPoint=[&](Vec q){return Vec{p.x+q.x*cy+q.z*sy,p.y+q.y+footCorrection,p.z-q.x*sy+q.z*cy};};
        auto headAt=[&](Vec local){return worldPoint(appearance::point(matrices,10,local,look));};
        if(!preview && &cache==&playerAvatarCache){
            Vec eyes[2]{};
            for(int i=0;i<2;++i){
                int sign=i?1:-1;
                float u=sign*.0558f,y=surface::facialHeight(0,look.body);
                if(extra){
                    u+=sign*extra->eyeGap*.008f;
                    y+=extra->eyeY*.01f;
                    for(const auto& l:extra->layers)if(l.face&&l.slot==0&&l.eyePart!=2&&!l.anchor){
                        int side=l.mirror?-sign:sign;
                        if(l.side&&l.side!=side)continue;
                        float angle=l.angle*XM_PI/180,scale=l.scale*(l.side?1.f:1.f+extra->eyeSize*.08f);
                        float pivot=l.side*.0558f,r=(side*.0558f-pivot)*scale;
                        float gap=l.eyeDistance*.004f+(l.side?0.f:extra->eyeGap*.008f);
                        float radius=.15f;
                        if(l.rx||l.ry)radius=surface::layout(body,l).radius;
                        u=(l.mirror?-1.f:1.f)*(l.x+l.z+l.ry*XM_PI/180*radius+pivot+side*gap+r*std::cos(angle));
                        y=surface::facialHeight(0,look.body)+l.y+(l.side?0.f:extra->eyeY*.01f)+l.rx*XM_PI/180*radius+r*std::sin(angle);
                        break;
                    }
                }
                float x=u*1.15f;
                auto& q=cache.eyeLocal[i];
                if(cache.eyeBody!=bodyChoice||q.x!=x||q.y!=y){
                    float z;
                    if(!lowpoly::faceDepth(body,x,y,z))z=-.12f;
                    q={x,y,z};
                }
                eyes[i]=headAt(identity::nose(q,identityLook.nose));
            }
            cache.eyeBody=bodyChoice;
            cache.eyeOffset=blank::sub(blank::mix(eyes[0],eyes[1],.5f),p);
        }
        if(preview&&eal::editing()){
            for(int j=0;j<int(blank::boneCount);++j){
                auto pivot=anatomy::local(j,appearance::bindPivot(j,look));
                eas::camera.joints[j]=worldPoint(appearance::point(matrices,j,pivot,look));
                if(eal::active){
                    auto& m=eal::frames[j];auto q=m.t;
                    eas::camera.joints[j]=worldPoint(blank::mul({-q.x,q.y+.2f,-q.z},blank::modelScale));
                    auto basis=[&](Vec v){return Vec{v.x*cy+v.z*sy,-v.y,-v.x*sy+v.z*cy};};
                    eal::sockets[j]={basis(m.x),blank::mul(basis(m.y),-1),basis(m.z),eas::camera.joints[j]};
                    if(j==10)eal::sockets[j].t=blank::add(eas::camera.joints[j],blank::mul(eal::sockets[j].y,.14f));
                }
            }
            if(eas::draft)for(int j=eas::base;j<eas::draft->rig.count;++j){
                auto q=eal::active?eal::frames[j].t:extendedPoints[j];
                eas::camera.joints[j]=worldPoint(blank::mul({-q.x,q.y+.2f,-q.z},blank::modelScale));
            }
            eas::camera.joint=eas::camera.joints[eas::state.bone];
        }
        bool alternateLegs=identityCatalog&&(mpm::alternative(*identityCatalog,identityLook.part[1])||
            (extra&&std::any_of(extra->layers.begin(),extra->layers.end(),[](const auto& p){
                return !p.face&&p.slot==1&&mpm::alternative(*identityCatalog,p.choice);
            })));
        auto hiddenLeg=[&](int bone){
            if(alternateLegs)return bone>=36&&bone<=41;
            if(!extra||!extra->legs)return false;
            return (bone>=36&&bone<=38&&extra->legs!=1)||(bone>=39&&bone<=41&&extra->legs!=2);
        };
        const size_t viewKey=(first?1u:0u)|(alternateLegs?2u:0u)|(size_t(extra?extra->legs:0)<<2)|(identityLook.nose!=1.f?16u:0u);
        using Equipped=adaptive::Equipped;
        std::vector<Equipped> equipped;
        std::vector<adaptive::AdjustedMask::Entry> adjusted;
        if(identityCatalog){
            for(size_t i=0;i<identity::partSlots;++i)if(identityLook.part[i])
                equipped.push_back({&identityCatalog->parts[i][identityLook.part[i]-1],i,i,0,false,false});
            if(extra&&!first)for(size_t k=0;k<extra->layers.size();++k){const auto& l=extra->layers[k];
                if(l.face||l.anchor)continue;
                if(l.x||l.y||l.z||l.rx||l.ry||l.angle||l.scale!=1){
                    const auto& item=identityCatalog->parts[l.slot][l.choice-1];
                    if(adaptive::fittedLayer(item,l))adjusted.push_back({&item,l.side,{l.x,l.y,l.z,l.rx,l.ry,l.angle,l.scale}});
                    continue;
                }
                equipped.push_back({&identityCatalog->parts[l.slot][l.choice-1],l.slot,identity::partSlots+k,l.mirror?-l.side:l.side,false,l.mirror});
            }
        }
        bool flowerSkirt=false,vesperoPanels=false,capeEquipped=false, armorSkirtEquipped=false, looseSkirt=(worn&&worn->worn[tailor::Skirt]>=0),looseCape=false,wearsBelt=false;
        auto noteGarment=[&](size_t slot,const identity::Part& item){
            capeEquipped|=slot==13&&!item.mpm;
            flowerSkirt|=slot==3&&original::flower(item);
            vesperoPanels|=slot==3&&original::vespero(item);
            armorSkirtEquipped|=slot==3&&(original::heraldic(item)||original::flower(item)||original::crimson(item));
            looseSkirt|=slot==3&&!item.mpm&&!item.replacesLegs;looseCape|=slot==13&&!item.mpm;wearsBelt|=slot==14;
        };
        for(auto e:equipped)noteGarment(e.slot,*e.part);
        if(extra&&identityCatalog&&!first)for(auto& l:extra->layers)if(!l.face&&l.choice)
            noteGarment(l.slot,identityCatalog->parts[l.slot][l.choice-1]);
        auto hideRearCrest=[&](const identity::Part& item,size_t slot){return capeEquipped&&slot==0&&original::umbral(item);};
        auto coverSkirt=[&](const identity::Part& item,size_t slot){return armorSkirtEquipped&&slot==13&&!item.mpm;};
        auto underlayer=[&](const identity::Part& item,size_t slot){
            if(slot==13&&!item.mpm){
                bool chest=false,cloth=false;
                for(auto e:equipped)if(e.slot==0){chest|=identity::armor(*e.part);cloth|=!identity::armor(*e.part);}
                return chest&&cloth;
            }
            if(!identity::armor(item)&&slot!=2)return false;
            for(auto e:equipped){
                if(e.part==&item||e.part->replacesLegs||e.part->fittedSlot<0)continue;
                if((slot==2||(slot==3&&original::heraldic(item)))&&e.slot==1)return true;
                if(identity::armor(item)&&!identity::armor(*e.part)&&
                   (e.slot==slot||(slot==10&&e.slot==0)||(slot==14&&(e.slot==0||e.slot==1))))return true;
            }
            return false;
        };
        for(auto& e:equipped)e.under=underlayer(*e.part,e.slot);
        if(cache.adjusted.update(body,std::move(adjusted)))cache.skinPlan.invalidate();
        if(cache.coverage.update(body,equipped)){
            cache.occluders.clear();
            for(auto& e:equipped)if(!e.side&&!e.mirrored&&adaptive::staticRigid(*e.part,e.slot)){
                for(auto& volume:adaptive::volumes(e.part->triangles))
                    cache.occluders.push_back({e.id,e.slot,adaptive::rank(*e.part,e.slot),std::move(volume)});
            }
            ++cache.geometryEpoch;
        }
        auto skinVolumeHidden=[&](const lowpoly::Triangle& t){
            // Rigid head volumes can hide rigid head skin. Neck joints,
            // morphing torso, and animated appendages are never assumed enclosed.
            if(t.bone!=10||identityLook.nose!=1.f)return false;
            for(auto q:t.points)if(anatomy::rest(t.bone,q).y<33.f)return false;
            for(auto& e:cache.occluders)if(e.volume.hides(t,.35f))return true;
            return false;
        };
        auto partVolumeHidden=[&](size_t id,const identity::Part& item,size_t slot,const identity::Triangle& t){
            if(!adaptive::staticRigid(item,slot))return false;
            for(auto& e:cache.occluders)if(e.owner!=id&&e.priority>adaptive::rank(item,slot)&&e.volume.hides(t,.23f))return true;
            return false;
        };
        auto recordPlan=[&](const auto& plan,bool rebuilt){adaptiveFrame.add(plan.stats);if(rebuilt)++adaptiveFrame.rebuilds;else ++adaptiveFrame.hits;};
        auto clothFlex=[&](const identity::Part& item,size_t slot,int joint,Vec base,Vec local,int primary=0,Vec shellOffset={},int secondary=0,const identity::Triangle* triangle=nullptr){
            Vec rest=anatomy::rest(joint,base);
            identity::Triangle sample{};sample.color=item.garmentColor;
            auto kind=original::fabric(item,sample,primary,secondary);
            const auto& profile=materials::get(kind==original::Plain?0:int(kind)-1000);
            if(slot==13&&!item.mpm){
                Vec q=anatomy::rest(joint,local);
                // The upper seam and shoulder straps stay anchored; only the hanging cloth bends.
                bool close=item.fittedSlot==13;
                if(q.y>=(close?28.35f:29.10f)||q.z<.65f)return local;
                auto moved=materials::capePoint(q,windLocal,dynamics.clothLag,clock,materials::get(primary?primary:item.materialPrimary),close,capeFall);
                // The pose-space contact envelope below handles inward motion.
                return original::local(joint,moved);
            }
            float weight=original::fabricFreedom(item,slot,rest);
            if(weight<=0)return local;
            if(profile.flexibility<=0&&!(slot==3&&original::heraldic(item)))return local;
            for(auto e:equipped)if(e.part!=&item&&identity::armor(*e.part)){
                if((slot==1&&e.slot==1)||(slot==3&&e.slot==3&&!identity::armor(item))||(slot==0&&e.slot==10)||
                   (slot==1&&e.slot==2&&rest.y<original::bootTop(*e.part)+.3f))return local;
            }
            const auto& motionProfile=(slot==3&&original::heraldic(item))?materials::get(4):profile;
            if(slot==1||slot==3){construction::Waist waist{wearsBelt};weight*=waist.mobility(rest.y);}
            if(original::hood(item,slot))return local; // separate sewn cowl simulation
            Vec d=blank::add(blank::mul(dynamics.clothLag,motionProfile.flexibility),blank::mul(windLocal,.0035f*materials::flutter(motionProfile)));
            d.y-=.0025f;
            float maxMove=item.fittedSlot>=0?.008f:.028f;
            maxMove*=std::max(.15f,motionProfile.flexibility);
            if(slot==13){maxMove=.065f;d=blank::add(d,{.007f*std::sin(clock*2.0f+rest.y*.24f),0,.013f*std::cos(clock*1.7f+rest.y*.31f)});}
            if(slot==3){maxMove=original::heraldic(item)?.012f:.025f;
                d=blank::add(blank::mul(dynamics.clothLag,original::heraldic(item)?.22f:.42f),blank::mul(windLocal,.006f*materials::flutter(motionProfile)));
                // A falling cloth billows radially and remains pinned at waist.
                Vec radial=lowpoly::unit(Vec{rest.x,0,rest.z});
                d=blank::add(d,blank::mul(radial,std::max(0.f,dynamics.clothLag.y)*.12f));
            }
            // Fitted cloth cannot move inward through its shared skin shell.
            if(lowpoly::dot(shellOffset,shellOffset)>1.e-8f){
                auto n=lowpoly::unit(shellOffset);float inward=lowpoly::dot(d,n);
                if(inward<0)d=blank::sub(d,blank::mul(n,inward));
            }
            float len=std::sqrt(lowpoly::dot(d,d));
            if(len>maxMove)d=blank::mul(d,maxMove/len);
            if(item.fittedSlot<0)d=blank::mul(d,1.8f);
            return blank::add(local,blank::mul(d,weight));
        };
        // Shared, pose-space garment contact proxies. Keep cloth on the
        // authored side of the body and include the equipment envelope.
        bool hasChest=false,hasGorget=false,hasLegArmor=false;
        bool hasNecklace=false,hasBoots=false,hasPants=false;
        if(extra&&identityCatalog)for(auto& l:extra->layers)if(!l.face&&l.choice&&!l.anchor){
            hasBoots|=l.slot==2;hasPants|=l.slot==1;
            hasLegArmor|=l.slot==1&&identity::armor(identityCatalog->parts[1][l.choice-1]);
        }
        for(auto e:equipped){
            hasBoots|=e.slot==2;hasPants|=e.slot==1;
            hasChest|=e.slot==0&&identity::armor(*e.part);
            hasGorget|=e.slot==15&&identity::armor(*e.part);
            hasLegArmor|=e.slot==1&&identity::armor(*e.part);
            hasNecklace|=original::necklace(*e.part);
        }
        if(extra&&identityCatalog)for(auto& l:extra->layers)if(!l.face&&l.slot==15&&l.choice)
            hasNecklace|=original::necklace(identityCatalog->parts[l.slot][l.choice-1]);
        std::array<int,5> upperShape{extra?extra->chest:0,extra?extra->chestType:0,extra?extra->chestGap:0,extra?extra->muscle:0,extra?extra->fat:0};
        bool upperDirty=cache.upperEpoch!=cache.geometryEpoch||cache.upperBody!=bodyChoice||cache.upperShape!=upperShape;
        size_t countUpper=0;
        if((looseCape||hasNecklace)&&extra&&identityCatalog&&!first)for(auto l:extra->layers){
            if(l.face||!l.choice||l.anchor||(l.slot!=0&&l.slot!=11&&l.slot!=14&&l.slot!=15))continue;
            if(original::necklace(identityCatalog->parts[l.slot][l.choice-1]))continue;
            l.tint=0;l.customRGB=l.secondaryRGB=-1;l.skin=false;
            if(countUpper==cache.upperLayers.size()){cache.upperLayers.push_back(l);upperDirty=true;}
            else if(cache.upperLayers[countUpper]!=l){cache.upperLayers[countUpper]=l;upperDirty=true;}
            ++countUpper;
        }
        if((looseCape||hasNecklace)&&countUpper!=cache.upperLayers.size()){cache.upperLayers.resize(countUpper);upperDirty=true;}
        if((looseCape||hasNecklace)&&upperDirty){
            cache.upperEpoch=cache.geometryEpoch;cache.upperBody=bodyChoice;cache.upperShape=upperShape;cache.upperContact={};
            auto sample=[&](int bone,Vec v,Vec shell={},bool rigid=false){return anatomy::rest(bone,blank::add(deformPart(bone,blank::sub(v,shell),false,true,rigid),shell));};
            for(auto& t:body)if(t.bone==4||t.bone==7)cache.upperContact.add(sample(t.bone,t.points[0]),sample(t.bone,t.points[1]),sample(t.bone,t.points[2]));
            auto raster=[&](const identity::Part& item,const auto& mesh){
                for(auto& t:mesh)if(t.bone==4||t.bone==7||t.bone==33){
                    std::array<Vec,3> q;for(int i=0;i<3;++i)q[i]=t.rigidDetail?blank::add(sample(t.bone,t.detailAnchor,{},true),blank::mul(blank::sub(t.points[i],t.detailAnchor),16.f)):sample(t.bone,t.points[i],t.shellOffset[i],identity::armor(item));
                    cache.upperContact.add(q[0],q[1],q[2]);
                }
            };
            for(auto e:equipped)if(e.id<identity::partSlots&&(e.slot==0||e.slot==15||e.slot==14||e.slot==11)){
                auto& item=*e.part;if(original::necklace(item))continue;
                auto fitted=item.fittedSlot>=0?sharedFitted.get(item,body,e.under,hideRearCrest(item,e.slot),false):nullptr;
                raster(item,fitted?*fitted:item.triangles);
            }
            for(auto& l:cache.upperLayers){
                auto& item=identityCatalog->parts[l.slot][l.choice-1];
                auto fitted=item.fittedSlot>=0?sharedFitted.get(item,body,underlayer(item,l.slot),hideRearCrest(item,l.slot),false):nullptr;
                auto mesh=fitted?*fitted:item.triangles;
                if(!item.mpm&&l.slot==0&&!fitted)for(auto& t:mesh)for(auto& v:t.points)
                    v=anatomy::sculpt(t.bone,v,lowpoly::femaleBody(bodyChoice));
                workshop::isolate(mesh,l.side);
                for(auto& t:mesh){
                    original::editTriangle(t,{l.x,l.y,-l.z},{l.rx,l.ry,-l.angle},l.scale);
                    if(l.mirror)identity::reflect(t);
                }
                raster(item,mesh);
            }
        }
        auto at=[&](int bone,Vec rest){return appearance::point(matrices,bone,original::local(bone,rest),look);};
        Vec rear=lowpoly::unit(blank::sub(at(4,{0,25,1}),at(4,{0,25,0})));
        auto capsule=[&](Vec q,Vec a,Vec b,float radius,bool backOnly){
            Vec axis=blank::sub(b,a),delta=blank::sub(q,a);
            Vec d=blank::sub(delta,blank::mul(axis,std::clamp(lowpoly::dot(delta,axis)/std::max(1.e-6f,lowpoly::dot(axis,axis)),0.f,1.f)));
            if(backOnly){float z=lowpoly::dot(d,rear),squared=std::max(0.f,lowpoly::dot(d,d)-z*z);
                if(squared<radius*radius){float target=std::sqrt(radius*radius-squared);if(z<target&&z>-.12f)q=blank::add(q,blank::mul(rear,target-z));}return q;}
            float section=std::sqrt(std::max(0.f,radius*radius-d.y*d.y));d.y=0;float len=std::sqrt(lowpoly::dot(d,d));
            if(len<section)q=blank::add(q,blank::mul(len>.0001f?blank::mul(d,1.f/len):rear,section-len));
            return q;
        };
        // Cache static anatomy/material envelope on morph/equipment changes;
        // only the small pelvis basis and animated limb proxies update per frame.
        std::array<int,3> drapeAnatomy{extra?extra->glutes:0,extra?extra->muscle:0,extra?extra->fat:0};
        if((looseSkirt||looseCape)&&(cache.drapeBody!=bodyChoice||cache.drapeEpoch!=cache.geometryEpoch||cache.drapeMorph!=look.morph||cache.drapeAnatomy!=drapeAnatomy||cache.drapeBelt!=wearsBelt)){
            ++cache.drapeVersion;cache.drapeBody=bodyChoice;cache.drapeEpoch=cache.geometryEpoch;cache.drapeMorph=look.morph;cache.drapeAnatomy=drapeAnatomy;cache.drapeBelt=wearsBelt;
            auto& d=cache.drape;d=original::drapeProfile(body,look,drapeAnatomy[0],drapeAnatomy[1],drapeAnatomy[2]);
            if(wearsBelt){
                d.beltRear=d.radial(0,20.05f)+.22f;
                // Include physical trim and even the rigid jewel vertex bounds.
                for(auto e:equipped)if(e.slot==14){
                    const auto& item=*e.part;
                    auto fitted=item.fittedSlot>=0?sharedFitted.get(item,body,e.under):nullptr;
                    const auto& mesh=fitted?*fitted:item.triangles;
                    for(auto& f:mesh)for(auto v:f.points){
                        auto q=appearance::deform(anatomy::rest(f.bone,morphology::compose(f.bone,v,drapeAnatomy[1],drapeAnatomy[2])),look);
                        d.beltRear=std::max(d.beltRear,q.z+.16f);
                    }
                }
            }
        }
        const auto& pelvis=matrices[33];
        auto toRenderVector=[](Vec q){return Vec{-q.x*blank::modelScale,q.y*blank::modelScale,-q.z*blank::modelScale};};
        materials::DrapeFrame drapeFrame{blank::add(toRenderVector(pelvis.t),{0,.2f*blank::modelScale,0}),toRenderVector(pelvis.x),toRenderVector(pelvis.y),toRenderVector(pelvis.z)};
        struct LimbContact{Vec upper,knee,ankle,toe;};
        std::array<LimbContact,2> limbs{};
        if(looseSkirt||looseCape)for(int j=0;j<2;++j){
            int leg=j?39:36;float side=j?-1.f:1.f;
            limbs[j]={at(leg,{side*1.85f,17.5f,0}),at(leg,{side*1.85f,10,0}),at(leg+1,{side*1.85f,2.5f,0}),at(leg+2,{side*1.85f,1.35f,-2.1f})};
        }
        const float skirtPad=hasLegArmor?.64f:hasPants?.29f:.08f;
        original::BootSweep boots;
        if(vesperoPanels&&hasBoots)for(int j=0;j<2;++j){
            auto& l=limbs[j];
            boots.set(j,drapeFrame.toLocal(l.toe),drapeFrame.toLocal(l.ankle),drapeFrame.toLocal(l.knee));
        }
        auto hoodContact=[&](const identity::Part& item,size_t slot,Vec bind,Vec q){
            if(!original::hood(item,slot)||bind.y<30.f)return q;
            float a=cache.hood.angle;
            if(a<.001f)return q;
            Vec fold=construction::hoodFold(bind,a);
            Vec moved=at(4,fold);
            float seam=anatomy::ease((bind.y-30.f)/2.5f);
            // Blend into the collar rather than detaching the entire hood.
            auto result=blank::mix(q,moved,seam*anatomy::ease(a/.55f));
            // Keep the folding shell outside the head and upper torso.
            for(int i:{0,1,2,6}){const auto& b=contact.bounds[i];
                Vec d=blank::sub(result,b.a);d=blank::sub(d,blank::mul(b.axis,std::clamp(lowpoly::dot(d,b.axis)*b.inv,0.f,1.f)));
                float len=cloth::length(d),r=b.r+.025f;
                if(len<r&&seam>.05f)result=blank::add(result,blank::mul(len>.001f?blank::mul(d,1.f/len):rear,(r-len)*seam));
            }
            return result;
        };
        auto garmentContact=[&](const identity::Part& item,size_t slot,int bone,Vec local,Vec q){
            Vec rest=anatomy::rest(bone,local);
            if(slot==13&&!item.mpm&&rest.z>.25f){
                float pin=item.fittedSlot==13?28.35f:29.15f;
                float free=anatomy::ease((pin-rest.y)/2.8f);
                // Project onto the actual rear plate, including embossed crests.
                // The shoulder seam also follows this envelope; only its motion is pinned.
                Vec corrected=q;
                if(rest.y>=19.f&&rest.y<=31.5f){
                    float depth=cache.upperContact.depth(rest.x,rest.y,true);
                    if(depth>0){
                        auto surface=at(4,{rest.x,rest.y,depth+.13f});
                        float push=lowpoly::dot(blank::sub(surface,corrected),rear);
                        if(push>0||rest.y>27.7f)corrected=blank::add(corrected,blank::mul(rear,push>0?push:push*anatomy::ease((rest.y-27.7f)/.65f)));
                    }
                }
                Vec seated=corrected;
                if(free<=0)return seated;
                // Inner wall is in the pelvis frame: the actual morphed
                // hips, belt, skirt and cape now use the same collision scale.
                auto u=drapeFrame.toLocal(corrected);
                float y=(u.y+.2f)/cache.drape.height-.2f;
                if(y<23.f&&(looseSkirt||y>11.f)){
                    float wall=cache.drape.rearWall(u,looseSkirt);
                    float contact=anatomy::ease((23.f-y)/2.9f);
                    if(!looseSkirt)contact*=anatomy::ease((y-11.f)/3.f);
                    // Allow the skirt itself to swing outward while maintaining clearance.
                    if(looseSkirt)wall+=.18f+std::max(0.f,dynamics.clothLag.z*8.f)+std::abs(dynamics.clothLag.y)*2.f;
                    if(flowerSkirt)wall+=original::flowerClearance(y,.07f);
                    u.z+=std::max(0.f,wall-u.z)*contact;
                    corrected=drapeFrame.toWorld(u);
                }
                
                for(auto& limb:limbs){
                    corrected=capsule(corrected,limb.upper,limb.knee,hasLegArmor?.119f:.096f,true);
                    corrected=capsule(corrected,limb.knee,limb.ankle,.105f,true);
                }
                return blank::mix(seated,corrected,free);
            }
            if(slot==3&&!item.mpm&&!item.replacesLegs){
                auto seat=drapeFrame.toLocal(q);
                float a=std::atan2(seat.x,seat.z),r=std::hypot(seat.x,seat.z);
                float loose=anatomy::ease((19.65f-rest.y)/1.65f);
                float surface=cache.drape.radial(a,seat.y);
                float target=std::max(r,surface+skirtPad*loose);
                if(original::flower(item)||original::crimson(item)){
                    // Only trousers under the skirt need room at the hips.
                    // Greaves stop below the hem, leaving the waist fitted.
                    float waist=anatomy::ease((19.81f-rest.y)/2.9f);
                    float pad=original::crimson(item)&&hasPants?.22f:.05f;
                    float fitted=surface-.18f+(.18f+pad)*waist;
                    target=std::clamp(r,fitted,fitted+.08f+.16f*waist);
                }
                if(original::vespero(item)&&rest.y>18.f){
                    // Follow the local waist sector down to the shared panel seam.
                    float pin=surface-(wearsBelt?.12f:.07f);
                    loose=anatomy::ease((19.18f-rest.y)/1.18f);
                    target=pin+(target-pin)*loose;
                }
                seat.x=std::sin(a)*target;seat.z=std::cos(a)*target;
                Vec corrected=drapeFrame.toWorld(seat);
                // Preserve the conical fall around hips, and resolve moving
                // legs only below the pelvic attachment.
                float w=anatomy::ease((17.5f-rest.y)/3.f);
                if(w<=0)return corrected;
                Vec safe=corrected;
                // Resolve toward the exterior of the original angular sector;
                // never push a panel across the opposite thigh or invert it.
                Vec local=drapeFrame.toLocal(corrected);
                float angle=std::atan2(rest.x,rest.z);
                Vec radial=lowpoly::unit(blank::sub(drapeFrame.toWorld({std::sin(angle),local.y,std::cos(angle)}),drapeFrame.toWorld({0,local.y,0})));
                for(int pass=0;pass<2;++pass)for(auto& limb:limbs){
                    for(int segment=0;segment<(hasBoots?3:2);++segment){
                        Vec a=segment==2?limb.ankle:segment?limb.knee:limb.upper,b=segment==2?limb.toe:segment?limb.ankle:limb.knee;
                        auto axis=blank::sub(b,a);auto d=blank::sub(safe,a);
                        d=blank::sub(d,blank::mul(axis,std::clamp(lowpoly::dot(d,axis)/std::max(1.e-6f,lowpoly::dot(axis,axis)),0.f,1.f)));
                        float radius=segment?(hasBoots?.132f:hasLegArmor?.121f:.105f):(hasLegArmor?.138f:.111f);
                        float l2=lowpoly::dot(d,d);
                        if(l2<radius*radius){float k=lowpoly::dot(d,radial);
                            safe=blank::add(safe,blank::mul(radial,std::max(0.f,-k+std::sqrt(std::max(0.f,k*k+radius*radius-l2)))));
                        }
                    }
                }
                if(hasBoots&&rest.y<13.f&&original::vespero(item)){
                    auto point=drapeFrame.toLocal(safe);
                    float radius=.146f/blank::modelScale;
                    safe=drapeFrame.toWorld(boots.outside(point,rest.z<0?-1.f:1.f,radius));
                }
                return blank::mix(corrected,safe,w);
            }
            return q;
        };
        // ECO: the expensive scene queries run only on the low-resolution
        // cloth lattice of nearby actors. Far LODs keep the analytic drape.
        const voxel::Terrain* clothTerrain=preview?nullptr:(terrain?terrain:w.terrain.get());
        std::vector<cloth::Capsule> clothObstacles,armObstacles,skirtObstacles;
        struct AssetContact{const adaptive::Volume* volume;materials::DrapeFrame frame;Vec center;};
        std::vector<AssetContact> assetContacts;
        if(!first&&lod<=1&&(looseSkirt||looseCape)){
            auto handAt=[&](int hand,Vec v){return worldPoint(appearance::point(matrices,hand,blank::add(v,deformPart(hand,{},false,false)),look));};
            for(int hand:{17,23}){
                int item=hand==17?leftItem:heldItem;
                int upper=hand==17?15:21,lower=upper+1;
                armObstacles.push_back({worldPoint(appearance::point(matrices,upper,{},look)),worldPoint(appearance::point(matrices,lower,{},look)),.075f});
                armObstacles.push_back({worldPoint(appearance::point(matrices,lower,{},look)),handAt(hand,{}),.068f});
                if(adventure::toolFor(item)||item==adventure::Sword){
                    float end=item==adventure::Sword?-1.08f:-.69f;
                    clothObstacles.push_back({handAt(hand,{0,-.03f,0}),handAt(hand,{0,end,0}),.045f});
                    if(item!=adventure::Sword)clothObstacles.push_back({handAt(hand,{-.16f,end,0}),handAt(hand,{.16f,end,0}),.07f});
                }else if(adventure::block(item)||adventure::gear(item)||items::get(item)||item==adventure::Campfire){
                    auto q=handAt(hand,{0,-.18f,0});clothObstacles.push_back({q,q,.13f});
                }
            }
            // Reuse the optimizer's certified closed rigid volumes for
            // worn accessories instead of constructing triangle colliders.
            for(auto& e:cache.occluders){
                if(e.slot!=9&&e.slot!=10&&e.slot!=11&&e.slot!=12&&e.slot!=14)continue;
                const auto& g=e.volume;Vec center=blank::mix(g.lo,g.hi,.5f);
                auto pos=[&](Vec v){return worldPoint(at(g.bone,v));};
                Vec origin=pos(center);
                materials::DrapeFrame frame{origin,blank::sub(pos(blank::add(center,{1,0,0})),origin),blank::sub(pos(blank::add(center,{0,1,0})),origin),blank::sub(pos(blank::add(center,{0,0,1})),origin)};
                assetContacts.push_back({&g,frame,center});if(assetContacts.size()>=12)break;
            }
            if(clothTerrain){int count=0;for(auto& mob:clothTerrain->mobs){
                if(mob.hp<=0)continue;float d=std::hypot(mob.x-p.x,mob.z-p.z);
                if(d<.12f||d>1.65f||std::abs(mob.y-p.y)>1.8f)continue;
                clothObstacles.push_back({{mob.x,mob.y+.25f,mob.z},{mob.x,mob.y+1.43f,mob.z},.23f});if(++count==4)break;
            }}
            // Prior/active skirt lattice supplies soft-to-soft contact for a
            // cape, regardless of the user's layer order.
            auto rememberSkirt=[&](const cloth::Patch& patch){
                if(!looseSkirt||!patch.ready||!patch.loop||std::abs(identityClock-patch.time)>.18f)return;
                for(int row=1;row<patch.rows;++row)for(int col=0;col<patch.cols;++col){
                    auto& n=patch.nodes[patch.id(col,row)];
                    if(n.bind.z<0)continue;
                    auto upper=patch.nodes[patch.id(col,row-1)].pos;
                    skirtObstacles.push_back({upper,n.pos,.035f});
                }
            };
            if(identityLook.part[3])rememberSkirt(cache.clothPatches[3]);
            if(extra)for(size_t i=0;i<std::min(cache.layers.size(),extra->layers.size());++i)
                if(!extra->layers[i].face&&extra->layers[i].slot==3)rememberSkirt(cache.layers[i].clothPatch);
        }
        auto clothSolid=[&](Vec q){
            if(clothTerrain&&clothTerrain->solidAt(q.x,q.y,q.z))return true;
            for(auto& o:clothObstacles)if(o.contains(q))return true;
            for(auto& o:armObstacles)if(o.contains(q))return true;
            for(auto& o:assetContacts)if(o.volume->contains(blank::add(o.center,o.frame.toLocal(q)),-.10f))return true;
            return false;
        };
        auto toAvatar=[&](Vec q){float x=q.x-p.x,z=q.z-p.z;return Vec{x*cy-z*sy,q.y-p.y-footCorrection,x*sy+z*cy};};
        auto patchContact=[&](const identity::Part& item,size_t slot,Vec bind,Vec q){
            int bone=slot==3?33:4;
            return worldPoint(garmentContact(item,slot,bone,original::local(bone,bind),toAvatar(q)));
        };
        auto prepareCloth=[&](cloth::Patch& patch,const identity::Part& item,size_t slot,const std::vector<identity::Triangle>& mesh,size_t revision,int primary=0,int secondary=0,bool standard=true){
            if(first||lod>1||!standard||item.mpm||item.replacesLegs||(slot!=3&&slot!=13)){if(patch.valid())patch.clear();return;}
            if(!patch.build(item,mesh,revision+cache.drapeVersion*65537u,slot==3,primary,secondary))return;
            int bone=slot==3?33:4;
            auto target=[&](Vec bind){
                auto local=original::local(bone,bind);
                if(slot==13)local=deformPart(bone,local,false,true,true);
                local=clothFlex(item,slot,bone,original::local(bone,bind),local,primary);
                auto q=(slot==13&&bind.y>26.f?appearance::surfacePoint:appearance::point)(matrices,bone,local,look);
                return patchContact(item,slot,bind,worldPoint(q));
            };
            auto solid=[&](Vec q){if(clothSolid(q))return true;if(slot==13)for(auto& o:skirtObstacles)if(o.contains(q))return true;return false;};
            patch.step(identityClock,target,[&](Vec bind,Vec q){return patchContact(item,slot,bind,q);},solid);
            if(slot==3&&patch.ready&&skirtObstacles.empty()){
                for(int row=1;row<patch.rows;++row)for(int col=0;col<patch.cols;++col){
                    auto& n=patch.nodes[patch.id(col,row)];if(n.bind.z>=0)skirtObstacles.push_back({patch.nodes[patch.id(col,row-1)].pos,n.pos,.035f});
                }
            }
        };
        auto applyCloth=[&](cloth::Patch& patch,const identity::Part& item,size_t slot,Vec bind,Vec q){
            if(!patch.ready||!patch.valid()||(slot==13&&bind.z<.45f))return q;
            auto offset=patch.displacement(bind);
            if(cloth::length(offset)<.0001f)return q;
            if(slot==3){
                auto local=drapeFrame.toLocal(toAvatar(q));
                auto changed=drapeFrame.toLocal(toAvatar(blank::add(q,offset)));
                float angle=std::atan2(local.x,local.z),a=std::atan2(changed.x,changed.z);
                a=angle+std::clamp(std::remainder(a-angle,2*original::pi),-.07f,.07f);
                float r=std::clamp(std::hypot(changed.x,changed.z),std::hypot(local.x,local.z)-.12f,std::hypot(local.x,local.z)+.40f);
                changed={r*std::sin(a),local.y+std::clamp(changed.y-local.y,-.22f,.12f),r*std::cos(a)};
                auto safe=worldPoint(garmentContact(item,slot,33,original::local(33,bind),drapeFrame.toWorld(changed)));
                if(clothSolid(safe)&&!clothSolid(q))safe=cloth::sweep(q,safe,clothSolid).p;
                return safe;
            }
            auto moved=patchContact(item,slot,bind,blank::add(q,offset));
            if(clothSolid(moved))moved=cloth::sweep(q,moved,clothSolid).p;
            return patchContact(item,slot,bind,moved);
        };
        auto necklacePoint=[&](Vec local){
            Vec rest=anatomy::rest(4,local);
            bool back=rest.z>=0;
            auto sample=[&](float x,float y){return cache.upperContact.depth(x,y,back);};
            float depth=sample(rest.x,rest.y);
            if(depth>0){
                float nearby=(sample(rest.x-.18f,rest.y)+sample(rest.x+.18f,rest.y)
                             +sample(rest.x,rest.y-.24f)+sample(rest.x,rest.y+.24f))*.25f;
                depth=std::max(depth,nearby);
                // Seat the whole rigid pendant on the outer chest relief.
                if(!back&&rest.y<27.1f){
                    float support=depth;
                    for(float y:{25.25f,25.85f,26.45f})for(float x:{-.4f,0.f,.4f})
                        support=std::max(support,sample(x,y));
                    depth+=(support-depth)*anatomy::ease((27.1f-rest.y)/.55f);
                }
                float target=(back?1.f:-1.f)*(depth+.19f);
                float weight=anatomy::ease(std::abs(rest.z)/.65f);
                rest.z+=(target-rest.z)*weight;
            }
            return original::local(4,rest);
        };
        auto rigidPoint=[&](const identity::Part& item,const identity::Triangle& t,Vec point){
            Vec anchor=t.detailAnchor;
            Vec moved=original::necklace(item)?necklacePoint(anchor):deformPart(t.bone,anchor,false,true,identity::armor(item)||(item.fittedSlot==13));
            Vec base=original::necklace(item)?appearance::point(matrices,t.bone,moved,look):appearance::surfacePoint(matrices,t.bone,moved,look);
            if(item.fittedSlot==13){Vec rest=anatomy::rest(t.bone,moved);float depth=cache.upperContact.depth(rest.x,rest.y,true);if(depth>0){auto seat=at(4,{rest.x,rest.y,depth+.08f});float push=lowpoly::dot(blank::sub(seat,base),rear);base=blank::add(base,blank::mul(rear,push));}}
            Vec offset=blank::vector(matrices[t.bone],blank::mul(blank::sub(point,anchor),16.f));
            return blank::add(base,{-offset.x*blank::modelScale,offset.y*blank::modelScale,-offset.z*blank::modelScale});
        };
        bool showWire=preview&&eal::editing()&&eas::edit.left==2&&eas::edit.wire;
        auto labSurface=[&](int bone){
            if(!preview||!eal::active||!eal::editing())return 0.f;
            int part=eas::partOf(bone);
            easSkinFaces.emplace_back(v.size(),part);
            if(!eas::camera.selected)return 0.f;
            bool selected=eas::edit.part>=0?part==eas::edit.part:bone==eas::state.bone;
            return selected?.10f+.21f*eas::pulse(identityClock):0.f;
        };
        auto drawGarment=[&](const identity::Part& part,const identity::Triangle& t,
                             const std::array<Vec,3>& points,Vec color,int primary=0,int secondary=0){
            auto n=lowpoly::unit(lowpoly::cross(blank::sub(points[1],points[0]),blank::sub(points[2],points[0])));
            float glow=labSurface(t.bone);
            if(glow>0)color=blank::add(color,{glow*.4f,glow,glow});
            if(showWire&&eas::wirePart==&part){
                for(int j=0;j<3;++j){
                    Vec p0=points[j];
                    v.push_back({p0.x,p0.y,p0.z,color.x,color.y,color.z,0,-14,float(j==0),float(j==1)});
                }
                return;
            }
            auto kind=original::fabric(part,t,primary,secondary);
            if(kind==original::Plain){float light=.5f+.5f*std::abs(n.x*.32f+n.y*.84f+n.z*.43f);
                tri(v,points[0],points[1],points[2],material(blank::mul(color,light)));return;}
            Vec lamp=lowpoly::unit(Vec{.32f,.84f,.43f});
            Vec view=preview?Vec{std::sin(previewYaw)*std::cos(previewPitch),std::sin(previewPitch),std::cos(previewYaw)*std::cos(previewPitch)}:lowpoly::unit(Vec{-.25f,.40f,.85f});
            Vec half=lowpoly::unit(blank::add(lamp,view));
            for(int i=0;i<3;++i){
                Vec smooth=n;
                if((materials::get(int(kind)-1000).shape==materials::Cloth||(t.channel==0&&original::heraldic(part)))&&lowpoly::dot(t.shellOffset[i],t.shellOffset[i])>1.e-8f){
                    smooth=lowpoly::normal(matrices,lowpoly::vertexBone(t.bone,t.joints[i]),lowpoly::unit(t.shellOffset[i]));
                    smooth={smooth.x*cy+smooth.z*sy,smooth.y,-smooth.x*sy+smooth.z*cy};
                }
                float diffuse=std::abs(lowpoly::dot(smooth,lamp)),spec=std::abs(lowpoly::dot(smooth,half));
                const auto& profile=materials::get(int(kind)-1000);
                bool solid=profile.shape==materials::Plate||profile.shape==materials::Gem;
                float sheen=profile.shine*std::pow(spec,5.f+36.f*(1-profile.roughness));
                if(solid)sheen+=.075f*std::pow(spec,4.f);
                float light=solid?.36f+.68f*diffuse:.54f+.44f*diffuse;
                Vec reflection=solid?blank::add(Vec{.64f,.64f,.64f},blank::mul(color,.36f)):Vec{.95f,.93f,.88f};
                Vec col=blank::add(blank::mul(color,light),blank::mul(reflection,sheen));
                Vec q=points[i],bind=anatomy::rest(t.bone,t.points[i]);
                v.push_back({q.x,q.y,q.z,std::min(1.f,col.x),std::min(1.f,col.y),std::min(1.f,col.z),0,float(kind),(bind.x+bind.z*.73f)/16.f,bind.y/16.f});
            }
        };
        bool injured=showWounds&&woundDesign&&injuries.severity!=std::array<float,3>{};
        const bool originalFace=lowpoly::femaleBody(bodyChoice)&&(!extra||extra->portraitMode!=2);
        const bool originalOnly=originalFace&&extra&&extra->portraitMode==1;
        bool nativeEyes=!originalFace&&!isolated&&detail&&!first&&eyesEnabled&&!identityLook.face[1]&&
            !identityLook.face[0]&&!layered(true,0)&&identityCatalog&&!identityCatalog->faces[0].empty()&&!identityCatalog->faces[1].empty();
        bool needSurface=detail&&identityCatalog&&(nativeEyes||injured||
            std::any_of(identityLook.face.begin(),identityLook.face.end(),[](size_t n){return n!=0;})||
            (extra&&std::any_of(extra->layers.begin(),extra->layers.end(),[](const auto& l){return l.face;})));
        std::vector<size_t> skinAt(needSurface?body.size():0,size_t(-1));
        // Retain a small lead before the head catches up. Never offset the aim ray.
        Vec gaze{};
        if(!preview&&!first&&detail){
            Vec aim=fluid::lookDirection(w.aimYaw,w.aimPitch);
            Vec localX=lowpoly::unit(blank::sub(headAt({.1f,0,0}),headAt({})));
            Vec localY=lowpoly::unit(blank::sub(headAt({0,.1f,0}),headAt({})));
            float dx=lowpoly::dot(aim,localX)-.32f*std::sin(procedural::angleDiff(w.aimYaw,w.facing));
            float dy=lowpoly::dot(aim,localY)-.4f*std::sin(w.aimPitch);
            Vec target{.023f*std::clamp(dx*1.55f,-1.f,1.f),.017f*std::clamp(dy*2,-1.f,1.f),0};
            float dt=clock-cache.gazeTime;
            cache.gaze=dt<0||dt>.25f?target:blank::mix(cache.gaze,target,1-std::exp(-20.f*dt));
            cache.gazeTime=clock;
            gaze={std::round(cache.gaze.x*1000)*.001f,std::round(cache.gaze.y*1000)*.001f,0};
        }
        const portrait::Style defaults{};
        const auto& style=extra?extra->facial:defaults;
        const bool sculpt=originalFace&&(style.shape!=defaults.shape||style.type!=defaults.type);
        portrait::Forehead forehead;
        if(sculpt&&(style.type[portrait::BrowKind]||style.type[portrait::EyeKind]||
            style.amount(portrait::BrowGap)||style.amount(portrait::BrowThickness)||style.amount(portrait::BrowTilt)||
            style.amount(portrait::BrowHeight)||style.amount(portrait::EyeGap)||style.amount(portrait::EyeTilt)||
            style.amount(portrait::EyeWidth)||style.amount(portrait::EyeHeight)))forehead.build(body,bodyChoice,style);
        int irisSlot=irisAvailable.at(style.texture)?style.texture:0;
        auto dye=[&](int field,int fallback){
            return style.color[field]<0?fallback:style.color[field];
        };
        auto drawMesh=[&](const lowpoly::Mesh& mesh,Color color,bool hair=false,int trim=-1){
            auto& plan=&mesh==&body?cache.skinPlan:hair?cache.hairPlan:cache.clothPlan;
            bool skinMesh=&mesh==&body;
            bool rebuild=plan.update(mesh,cache.geometryEpoch,viewKey,lod,false,[&](size_t index,const lowpoly::Triangle& t){
                return (first&&!procedural::armBone(t.bone))||hiddenLeg(t.bone)||(skinMesh&&(cache.coverage.skin[index]||(!cache.adjusted.skin.empty()&&cache.adjusted.skin[index])||skinVolumeHidden(t)));
            },skinMesh);
            recordPlan(plan,rebuild);
            auto& posedCache=plan.beginPose();
            for(size_t face=0;face<plan.active.size();++face){auto entry=plan.active[face];const auto& t=plan.triangle(entry);
            bool editingSkin=preview&&skinMesh&&eal::editing()&&eas::draft;
            if(originalFace&&skinMesh&&t.feature==portrait::Iris)continue;
            if(editingSkin&&eas::draft->rig.hidden[eas::partOf(t.bone)])continue;
            bool needZone=direct.collecting||(originalFace&&t.region==1)||(extra&&(extra->hiddenZones||extra->hiddenDigits||!extra->zones.empty()));
            size_t zone=skinMesh?(needZone?gizmo::target(t,bodyChoice,originalFace,style):gizmo::none):size_t(hair?gizmo::HairZone:gizmo::ClothZone);
            // Removing the mouth hides its interior and paint, never the surrounding face.
            if(extra&&gizmo::hidden(*extra,zone)&&zone!=gizmo::WhiteZone&&
               (zone!=gizmo::MouthZone||t.feature==portrait::Oral))continue;
            if((first&&!procedural::armBone(t.bone))||hiddenLeg(t.bone))continue;
            if(direct.collecting){
                size_t firstVertex=v.size()-direct.base;
                size_t target=zone;
                if(originalFace&&skinMesh&&t.region==1)direct.samples.push_back({firstVertex,&t,zone});
                auto& ranges=direct.ranges;
                if(!ranges.empty()&&ranges.back().id==target&&ranges.back().last==firstVertex)ranges.back().last+=3;
                else ranges.push_back({firstVertex,firstVertex+3,target,{}});
            }
            if(editingSkin)easSkinFaces.emplace_back(v.size(),eas::partOf(t.bone));
            float layerGlow=skinMesh?0.f:labSurface(hair?10:t.bone);
            for(size_t i=0;i<3;++i){

                auto& storedPoint=posedCache[plan.pointIds[face][i]];
                if(!storedPoint.ready){
                int joint=lowpoly::vertexBone(t.bone,t.joints[i]);
                Vec local=lowpoly::rebase(t.points[i],t.bone,joint);if(joint==10 && &mesh==&body)local=identity::nose(local,identityLook.nose);
                if(sculpt&&skinMesh&&t.region==1){
                    Vec bind=anatomy::rest(joint,local);
                    auto shaped=portrait::deform(bind,bodyChoice,t.feature,style,t.ear[i]);
                    if(t.feature==portrait::Brow)shaped=forehead.fit(shaped,portrait::heads[bodyChoice].scale);
                    local=anatomy::local(joint,shaped);
                }
                if(extra&&!extra->zones.empty()){
                    if(originalFace&&skinMesh&&t.region==1)
                        local=anatomy::local(joint,gizmo::faceEdit(anatomy::rest(joint,local),bodyChoice,zone,*extra));
                    if(zone==gizmo::ClothZone&&extra->zones.count(zone))
                        local=anatomy::local(joint,gizmo::applyZone(anatomy::rest(joint,local),blank::bones[33].pivot,extra->zones.at(zone),1));
                }
                Vec originalPoint=local;
                local=deformPart(joint,local,hair,!hair);
                Vec posed=appearance::surfacePoint(matrices,joint,local,look);
                Vec q=worldPoint(hair&&joint==10?contact.resolve(posed,local):posed);
                Vec n=(preview||detail)?appearance::surfaceNormal(matrices,joint,local,t.normals[i],look,posed):lowpoly::normal(matrices,joint,t.normals[i]);
                if(!hair&&(preview||detail)&&lowpoly::dot(blank::sub(local,originalPoint),blank::sub(local,originalPoint))>1.e-12f){
                    // Re-evaluate tangents after volume controls and secondary motion.
                    Vec normal=t.normals[i],axis=std::abs(normal.y)<.9f?Vec{0,1,0}:Vec{1,0,0};
                    Vec u=lowpoly::unit(lowpoly::cross(axis,normal));
                    auto tangent=[&](Vec direction){
                        auto sample=deformPart(joint,blank::add(originalPoint,blank::mul(direction,.001f)),false,true);
                        return blank::sub(appearance::surfacePoint(matrices,joint,sample,look),posed);
                    };
                    Vec cross=lowpoly::cross(tangent(u),tangent(lowpoly::cross(normal,u)));
                    if(lowpoly::dot(cross,cross)>1.e-16f)n=lowpoly::unit(cross);
                }
                n={n.x*cy+n.z*sy,n.y,-n.x*sy+n.z*cy};
                storedPoint={q,n,true};
                }
                Vec q=storedPoint.q,n=storedPoint.n;
                float light=.48f+.52f*std::max(0.f,n.x*.35f+n.y*.84f+n.z*.41f);
                if(preview){
                    Vec view{std::sin(previewYaw)*std::cos(previewPitch),std::sin(previewPitch),std::cos(previewYaw)*std::cos(previewPitch)};
                    float facing=std::max(0.f,lowpoly::dot(n,view));
                    float lateral=n.x*std::cos(previewYaw)-n.z*std::sin(previewYaw);
                    light=.41f+.47f*std::max(0.f,.67f*facing+.59f*n.y-.45f*lateral)
                          +.16f*std::max(0.f,lateral)+.09f*std::max(0.f,n.y);
                }
                light=light*t.shade+layerGlow;
                if(editingSkin&&eas::camera.selected){
                    int id=lowpoly::vertexBone(t.bone,t.joints[i]);
                    if(eas::edit.part>=0?eas::partOf(t.bone)==eas::edit.part:id==eas::state.bone)
                        light+=.09f+.17f*eas::pulse(identityClock);
                }
                if(needSurface&&i==0&& &mesh==&body)skinAt[entry.source]=v.size();
                Color shadeColor=color;
                if(trim>=0){
                    float bindY=(t.points[0].y+t.points[1].y+t.points[2].y)*(16.f/3.f)+blank::bones[t.bone].pivot.y;
                    if((t.bone==4&&(bindY>28.6f||bindY<21.f))||((t.bone==16||t.bone==22)&&bindY<19.1f)||
                       ((t.bone==37||t.bone==40)&&bindY<3.5f))shadeColor=material(creator::rgb(trim));
                }
                bool wire=showWire&&eas::wireMesh==&mesh&&(eas::wireGroup<0||eas::wireGroup==eas::partOf(t.bone));
                if(originalFace&&skinMesh&&t.region==1&&!wire){
                    auto bind=anatomy::rest(t.bone,t.points[i]);
                    if(t.feature==portrait::Sclera){
                        auto uv=portrait::eyeUV(bind,bodyChoice,style,gaze);
                        if(extra&&extra->zones.count(gizmo::IrisZone)){
                            auto& a=extra->zones.at(gizmo::IrisZone).values;
                            uv=blank::rotate({(uv.x-a[0]*42)/a[6],(uv.y-a[1]*36)/a[7],0},{-a[3],-a[4],-a[5]});uv.z=0;
                        }
                        if(direct.collecting){
                            if(!i)direct.eyes.push_back({v.size()-direct.base,{}});
                            direct.eyes.back().uv[i]=uv;
                        }
                        int white=dye(portrait::Whites,0xffffff),iris=dye(portrait::Irises,0xffffff);
                        auto pair=[&](int shift){return float(((white>>shift)&255)*256+((iris>>shift)&255));};
                        float code=1300.f+irisSlot+(style.color[portrait::Irises]>=0?65.f:0.f);
                        bool noIris=extra&&gizmo::hidden(*extra,gizmo::IrisZone),noWhite=extra&&gizmo::hidden(*extra,gizmo::WhiteZone);
                        if(noIris)uv={3,3,0};
                        if(noWhite)code+=500;
                        v.push_back({q.x,q.y,q.z,pair(16),pair(8),pair(0),0,code,uv.x,uv.y});
                        continue;
                    }
                    const auto& h=portrait::heads[bodyChoice];
                    int ink=t.feature==portrait::Brow?style.color[portrait::Brows]:
                            t.feature==portrait::Lash?style.color[portrait::Lashes]:-1;
                    bool paint=style.color[portrait::Lips]>=0||style.color[portrait::LowerLip]>=0||
                               style.color[portrait::LipEdge]>=0||style.type[portrait::PaintKind]!=0;
                    if(t.feature==portrait::LipSurface&&paint&&style.opacity[portrait::Style::LipAlpha]&&
                       !(extra&&gizmo::hidden(*extra,gizmo::MouthZone))){
                        int upper=dye(portrait::Lips,0xad4359),lower=dye(portrait::LowerLip,upper);
                        int edge=dye(portrait::LipEdge,upper);
                        // Encode a lit skin channel and three five-bit makeup channels.
                        auto channel=[&](float base,int shift){
                            int lit=int(std::clamp(base*light,0.f,1.f)*255+.5f);
                            return float((lit<<15)|(((upper>>(shift+3))&31)<<10)|
                                         (((lower>>(shift+3))&31)<<5)|((edge>>(shift+3))&31));
                        };
                        float cheek=portrait::fall(std::abs(bind.x-h.center)/h.scale-1.24f,.93f)*
                                    portrait::fall((bind.y-h.y)/h.scale+.61f,.6f);
                        Vec base=blank::mix(skin,creator::rgb(style.tint[portrait::Style::Blush]),cheek*style.opacity[portrait::Style::Blush]*.088f);
                        float code=1450.f+style.type[portrait::PaintKind]+5*(10-style.opacity[portrait::Style::LipAlpha]);
                        float u=(bind.x-h.center)/(.413f*h.scale),w=(bind.y-h.mouth+.007f)/(.150f*h.scale);
                        if(skinMaterial){
                            code+=(materials::surfaceIndex[skinMaterial]+1)/256.f;
                            u=creator::lipCoordinate(t.uv[i].u,u);
                            w=creator::lipCoordinate(t.uv[i].v,w);
                        }
                        v.push_back({q.x,q.y,q.z,channel(base.x,16),channel(base.y,8),channel(base.z,0),0,code,u,w});
                        continue;
                    }
                    if(t.feature==portrait::Skin||t.feature==portrait::Ear||t.feature==portrait::LipSurface){
                        using Paint=portrait::Style;
                        bool lid=zone==gizmo::LidZone,ear=zone==gizmo::EarZone;
                        int inkColor=ear?style.tint[Paint::EarInk]:lid?style.tint[Paint::LidInk]:style.liner<0?0x6a2313:style.liner;
                        int alpha=ear?(style.earLines?style.opacity[Paint::EarInk]:0):lid?style.opacity[Paint::LidInk]:style.linerStrength;
                        float x=std::abs(bind.x-h.center)/h.scale,y=(bind.y-h.y)/h.scale;
                        float cheek=bind.z<-.5f&&!ear&&!lid?portrait::fall(x-1.24f,.93f)*portrait::fall(y+.61f,.6f):0;
                        Vec baseColor=blank::mix(skin,creator::rgb(style.tint[Paint::Blush]),cheek*style.opacity[Paint::Blush]*.088f);
                        float dots=(bind.z<-.5f&&!ear&&!lid)?portrait::fall(y+.55f,.56f)*portrait::fall(x-.85f,1.34f):0;
                        auto packLine=[&](float base,int shift){
                            int a=int(std::clamp(base*light,0.f,1.f)*255+.5f);
                            int freckles=(style.tint[Paint::Freckles]>>(shift+4))&15;
                            return float((a<<16)|(((inkColor>>shift)&255)<<8)|(freckles<<4)|int(dots*style.opacity[Paint::Freckles]*1.5f+.5f));
                        };
                        float u=t.uv[i].u/65535.f,w=t.uv[i].v/65535.f;
                        size_t line=ear?gizmo::EarInkZone:gizmo::LinerZone;
                        if(extra&&!lid&&extra->zones.count(line)){
                            auto& a=extra->zones.at(line).values;
                            Vec center=ear?Vec{.956f,.92f,0}:Vec{u>.5f?.73f:.27f,.57f,0};
                            auto uv=blank::rotate({(u-center.x-a[0]) /a[6],(w-center.y+a[1])/a[7],0},{-a[3],-a[4],-a[5]});
                            u=center.x+uv.x;w=center.y+uv.y;
                        }
                        v.push_back({q.x,q.y,q.z,packLine(baseColor.x,16),packLine(baseColor.y,8),packLine(baseColor.z,0),0,
                            creator::skinCode(skinMaterial,alpha),u,w});
                        continue;
                    }
                    if(ink>=0)shadeColor=material(creator::rgb(ink));
                    bool solid=ink>=0||(t.feature==portrait::Ear&&(!style.earLines||style.type[portrait::EarKind]==4));
                    float code=solid?0.f:t.feature==portrait::Oral?1224.f:1223.f;
                    v.push_back({q.x,q.y,q.z,shadeColor.r*light,shadeColor.g*light,shadeColor.b*light,0,code,
                                 t.uv[i].u/65535.f,t.uv[i].v/65535.f});
                    continue;
                }
                if(skinMesh&&skinMaterial&&!wire){
                    Vec bind=anatomy::rest(t.bone,t.points[i]);
                    v.push_back({q.x,q.y,q.z,shadeColor.r*light,shadeColor.g*light,shadeColor.b*light,0,skinCode,
                        (bind.x+.73f*bind.z)/16.f,bind.y/16.f});
                    continue;
                }
                v.push_back({q.x,q.y,q.z,shadeColor.r*light,shadeColor.g*light,shadeColor.b*light,0,wire?-14.f:0.f,float(i==0),float(i==1)});
            }
            }
        };
        if(!isolated)drawMesh(body,material(skin));
        if(eal::capturing)eal::layerStart=v.size();
        if(!first&&worn){
            for(int shape=0;shape<tailor::Shapes;++shape){
                int id=worn->worn[shape];if(id<0||id>=int(worn->stock.size()))continue;
                auto& piece=worn->stock[id];size_t beginGarment=v.size();
                for(auto& f:tailor::surface(body,shape)){
                    int code=piece.cells[f.cell];ClothFilter filter(piece,f.cell);
                    if(!code&&!filter.key)continue;
                    auto point=[&](const tailor::Point& u){
                        auto bind=u.p;
                        if(extra&&extra->zones.count(20040+shape)){
                            Vec pivot=blank::bones[shape==tailor::Cap?10:shape==tailor::Shirt?4:33].pivot;
                            bind=gizmo::applyZone(bind,pivot,extra->zones.at(20040+shape),1);
                        }
                        auto base=original::local(u.joint,bind);
                        auto local=blank::add(deformPart(u.joint,base,false,true),blank::mul(tailor::fitting(u,piece),1.f/16.f));
                        if(shape==tailor::Skirt){
                            static const auto skirt=original::fitted("SASTRERIA",3,0,original::ink);
                            auto posed=appearance::point(matrices,33,local,look);
                            return worldPoint(garmentContact(skirt,3,33,local,posed));
                        }
                        return worldPoint(appearance::surfacePoint(matrices,u.joint,local,look));
                    };
                    auto color=shade(threadColor(code,true),.79f+.21f*std::abs(f.a.n.z));
                    tri(v,point(f.a),point(f.b),point(f.c),color);
                    int j=3;
                    for(auto u:{f.a,f.b,f.c}){
                        filter.put(v[v.size()-j--],u.u-f.cell%tailor::W,u.v-f.cell/tailor::W,.79f+.21f*std::abs(f.a.n.z));
                    }
                }
                if(preview&&!direct.trial&&v.size()>beginGarment)
                    direct.ranges.push_back({beginGarment-direct.base,v.size()-direct.base,tailor::Inventory::pickBase+shape,{}});
            }
        }
        Vec faceForward=lowpoly::unit(blank::sub(headAt({0,0,-.1f}),headAt({})));
        auto drawPatch=[&](const surface::Patch& patch,Vec color,float offset){
            if(patch.skin>=skinAt.size())return;
            size_t index=skinAt[patch.skin];
            if(index==size_t(-1)||index+2>=v.size())return;
            std::array<Vec,3> skinPoints;
            for(size_t j=0;j<3;++j)skinPoints[j]={v[index+j].x,v[index+j].y,v[index+j].z};
            auto q=surface::posed(patch,skinPoints,patch.frontal?0.f:offset);
            // Same lift on both sides of every shared edge, including the iris.
            if(patch.frontal){
                Vec center=blank::mul(blank::add(q[0],blank::add(q[1],q[2])),1.f/3);
                for(auto& corner:q){
                    if(offset<.001f)corner=blank::mix(center,corner,1.002f);
                    corner=blank::add(corner,blank::mul(faceForward,offset));
                }
            }
            float glow=labSurface(10);
            if(glow>0)color=blank::add(color,{glow*.4f,glow,glow});
            tri(v,q[0],q[1],q[2],material(color));
        };
        float blinkPhase=std::fmod(clock,4.7f);
        int blinkStep=blinkPhase>4.5f?std::clamp(int(std::abs(blinkPhase-4.6f)*40.f),0,4):4;
        auto blinkOpen=[](int step){return .14f+.86f*step/4.f;};
        if(clothChoice&&!(extra&&identityCatalog&&std::any_of(extra->layers.begin(),extra->layers.end(),[](const auto& l){return !l.face&&l.slot<4&&!identity::armor(identityCatalog->parts[l.slot][l.choice-1]);}))&&
            !(identityCatalog&&[&](){for(size_t i=0;i<4;++i)if(identityLook.part[i]&&!identity::armor(identityCatalog->parts[i][identityLook.part[i]-1]))return true;return false;}())){const auto& cloth=lowpoly::femaleBody(bodyChoice)?catalog.femaleClothes:catalog.maleClothes;drawMesh(cloth[clothChoice-1],material(extra&&extra->clothRGB>=0?creator::rgb(extra->clothRGB):appearance::clothPalette[look.clothColor]),false,extra?extra->clothSecondaryRGB:-1);}
        const bool layeredHair=extra&&std::any_of(extra->layers.begin(),extra->layers.end(),[](const auto& layer){return !layer.face&&layer.slot==4;});
        if(hairChoice&&!identityLook.part[4]&&!layeredHair)drawMesh(catalog.hairstyle(bodyChoice,hairChoice-1),material(extra&&extra->hairRGB>=0?creator::rgb(extra->hairRGB):extra&&extra->hairTone>=0?creator::rgb(creator::hairColors[extra->hairTone]):appearance::hairPalette[look.hairColor]),true);
        if(identityCatalog){
            auto& fitBody=cache.fitBody;auto& fittedChoice=cache.fittedChoice;auto& fittedMeshes=cache.fittedMeshes;
            if(fitBody!=bodyChoice){fitBody=bodyChoice;fittedChoice.fill(size_t(-1));for(auto& plan:cache.partPlans)plan.invalidate();for(auto& mesh:fittedMeshes)mesh.reset();}
            for(size_t i=0;i<identity::partSlots;++i)if(!identityLook.part[i]&&fittedMeshes[i]){cache.partPlans[i].invalidate();fittedMeshes[i].reset();fittedChoice[i]=0;}
            for(size_t i=0;i<identity::partSlots;++i)if(identityLook.part[i]){
                const auto& part=identityCatalog->parts[i][identityLook.part[i]-1];
                if(alternateLegs&&!part.replacesLegs&&(i==1||i==2))continue;
                bool under=underlayer(part,i),hideRear=hideRearCrest(part,i),skirt=coverSkirt(part,i);
                if(part.fittedSlot>=0&&(fittedChoice[i]!=identityLook.part[i]||cache.fittedUnder[i]!=under||cache.fittedHideRear[i]!=hideRear||cache.fittedSkirt[i]!=skirt)){
                    fittedChoice[i]=identityLook.part[i];cache.fittedUnder[i]=under;cache.fittedHideRear[i]=hideRear;cache.fittedSkirt[i]=skirt;fittedMeshes[i]=sharedFitted.get(part,body,under,hideRear,skirt);cache.partPlans[i].invalidate();
                }
                if(original::foreheadAccessory(part,i)&&(fittedChoice[i]!=identityLook.part[i]||!fittedMeshes[i])){
                    auto mesh=std::make_shared<std::vector<identity::Triangle>>(part.triangles);original::placeForehead(*mesh,body);fittedMeshes[i]=mesh;fittedChoice[i]=identityLook.part[i];cache.partPlans[i].invalidate();
                }
                const auto& triangles=(part.fittedSlot>=0||original::foreheadAccessory(part,i))?*fittedMeshes[i]:part.triangles;
                auto& clothPatch=cache.clothPatches[i];prepareCloth(clothPatch,part,i,triangles,cache.geometryEpoch);
                auto& plan=cache.partPlans[i];
                bool rebuilt=plan.update(triangles,cache.geometryEpoch,identityLook.part[i]*32+viewKey,lod,adaptive::staticRigid(part,i),
                    [&](size_t,const identity::Triangle& t){return (first&&!procedural::armBone(t.bone))||(!part.replacesLegs&&hiddenLeg(t.bone))||cache.coverage.hide(i,t)||partVolumeHidden(i,part,i,t);});
                recordPlan(plan,rebuilt);
                auto& posedPoints=plan.beginPose();
                for(size_t face=0;face<plan.active.size();++face){const auto& t=plan.triangle(plan.active[face]);
                    if((first&&!procedural::armBone(t.bone))||(!part.replacesLegs&&hiddenLeg(t.bone)))continue;
                    auto pointOnGarment=[&](int index){
                        if(t.rigidDetail)return worldPoint(rigidPoint(part,t,t.points[index]));
                        if(original::necklace(part))return worldPoint(appearance::point(matrices,4,necklacePoint(t.points[index]),look));
                        int joint=lowpoly::vertexBone(t.bone,t.joints[index]);
                        Vec local=lowpoly::rebase(t.points[index],t.bone,joint);
                        if(!part.mpm&&i<3&&part.fittedSlot<0)local=anatomy::sculpt(joint,local,lowpoly::femaleBody(bodyChoice));
                        if(i==6||i==7)local=dynamics.appendages.deform(local,joint,i,part.mpm,part.ysmTail!=0,part.alignedWing);
                        if(i==6){Vec tail=lowpoly::rebase(local,joint,33);local=windFlex(local,std::clamp((std::sqrt(lowpoly::dot(tail,tail))-.22f)/.65f,0.f,1.f),.85f);}
                        if(!part.replacesLegs){Vec base=blank::sub(local,t.shellOffset[index]);
                            local=blank::add((i==3&&!part.mpm)?base:deformPart(joint,base,i==4,i<4||(identity::armor(part)&&i!=13)||(i==13&&part.fittedSlot==13),identity::armor(part)|| (i==13&&part.fittedSlot==13)),t.shellOffset[index]);
                            local=clothFlex(part,i,joint,base,local,0,t.shellOffset[index],0,&t);}
                        Vec q=((i<4||(identity::armor(part)&&i!=13)||(i==13&&part.fittedSlot==13&&anatomy::rest(joint,local).y>26.f))&&!part.replacesLegs&&!(i==3&&!part.mpm)?appearance::surfacePoint:appearance::point)(matrices,joint,local,look);
                        auto posed=worldPoint(i==4&&joint==10?contact.resolve(q,local):hoodContact(part,i,anatomy::rest(t.bone,t.points[index]),garmentContact(part,i,joint,local,q)));
                        return applyCloth(clothPatch,part,i,anatomy::rest(t.bone,t.points[index]),posed);
                    };
                    std::array<Vec,3> points;
                    for(int j=0;j<3;++j){auto id=plan.pointIds[face][j];if(!posedPoints[id].ready){posedPoints[id].q=pointOnGarment(j);posedPoints[id].ready=true;}points[j]=posedPoints[id].q;}
                    drawGarment(part,t,points,identity::dualColor(i,part)?original::materialColor(t,-1,-1,identityLook.partColor[i]):original::tint(t.color,identityLook.partColor[i]));
                }
            }
            if((extra||nativeEyes)&&!first){
                static const creator::Extras emptyEyes{};
                const size_t authored=extra?extra->layers.size():0;
                cache.layers.resize(authored+size_t(nativeEyes));
                size_t budget=512000;cache.overBudget=false;
                for(size_t k=0;k<cache.layers.size();++k){
                    auto& stored=cache.layers[k];
                    auto l=k<authored?extra->layers[k]:creator::defaultEye(look,extra?*extra:emptyEyes);
                    bool movingAppendage=!l.face&&(l.slot==6||l.slot==7);
                    bool legModel=!l.face&&l.slot==1&&mpm::alternative(*identityCatalog,l.choice);
                    if(alternateLegs&&!l.face&&!legModel&&(l.slot==1||l.slot==2))continue;
                    if(extra&&l.face&&l.slot<2&&!l.side){l.y+=extra->eyeY*.01f;l.scale*=1.f+extra->eyeSize*.08f;}
                    if(l.face&&(!detail||(originalOnly&&l.slot<4)))continue;
                    // Tint is evaluated during drawing. Do not project a new decal
                    // for every pixel of a drag across the color wheel.
                    stored.spec.customRGB=l.customRGB;
                    stored.spec.tint=l.tint;stored.spec.irisRGB=l.irisRGB;stored.spec.secondaryRGB=l.secondaryRGB;
                    stored.spec.skin=l.skin;stored.spec.primaryMaterial=l.primaryMaterial;stored.spec.secondaryMaterial=l.secondaryMaterial;
                    int gap=extra&&l.face&&l.slot<2&&!l.side?extra->eyeGap:0;
                    float spacing=gap*.008f+l.eyeDistance*.004f;
                    const int eyeBlink=l.face&&l.slot<2&&l.blink?blinkStep:4;
                    bool under=!l.face&&underlayer(identityCatalog->parts[l.slot][l.choice-1],l.slot);
                    bool hideRear=!l.face&&hideRearCrest(identityCatalog->parts[l.slot][l.choice-1],l.slot);
                    bool skirt=!l.face&&coverSkirt(identityCatalog->parts[l.slot][l.choice-1],l.slot);
                    if(stored.body!=bodyChoice||stored.spec!=l||stored.gap!=gap||stored.blinkStep!=eyeBlink||stored.under!=under||stored.hideRear!=hideRear||stored.skirt!=skirt){
                        stored.under=under;stored.hideRear=hideRear;stored.skirt=skirt;
                        stored.gap=gap;stored.blinkStep=eyeBlink;
                        stored.body=bodyChoice;stored.spec=l;
                        if(l.face){
                            stored.mesh.clear();
                            stored.surfaceLayout=surface::layout(body,l,spacing,blinkOpen(eyeBlink),bodyChoice);
                            stored.patches.clear();
                            if(l.eyePart!=3&&!(l.slot==6&&(l.choice<=120||(l.choice>=135&&l.choice<=160))))stored.patches=surface::project(body,identityCatalog->faces[l.slot][l.choice-1],l.slot,stored.surfaceLayout,nullptr,nullptr,l.eyePart);
                            stored.irisStart=stored.patches.size();
                            stored.lastGaze={100,100,0};
                            if(l.slot<2&&!l.side){
                                auto mid=stored.patches.begin()+stored.irisStart;
                                auto first=[](auto& patch){return patch.half<0;};
                                std::stable_partition(stored.patches.begin(),mid,first);

                            }
                        }
                        else{
                            stored.meshPlan.invalidate();++stored.meshRevision;
                            stored.patches.clear();
                            auto& part=identityCatalog->parts[l.slot][l.choice-1];
                            stored.mesh=part.fittedSlot>=0?*sharedFitted.get(part,body,under,hideRear,skirt):part.triangles;
                            if(!part.mpm&&l.slot<3&&part.fittedSlot<0)for(auto& t:stored.mesh)for(auto& p:t.points)
                                p=anatomy::sculpt(t.bone,p,lowpoly::femaleBody(bodyChoice));
                            bool ornament=original::foreheadAccessory(part,l.slot);
                            workshop::isolate(stored.mesh,l.side);
                            if(ornament)original::placeForehead(stored.mesh,body,l.anchor?creator::anchors[l.anchor]:10);
                            stored.pivot={};
                            if(!stored.mesh.empty()){
                                Vec sum{};bool rigid=true;
                                for(auto& t:stored.mesh){
                                    rigid&=t.bone==stored.mesh.front().bone;
                                    for(auto p:t.points)sum=blank::add(sum,p);
                                }
                                if(rigid)stored.pivot=blank::mul(sum,1.f/(3*stored.mesh.size()));
                            }
                            if(movingAppendage){
                                // Keep the authored mesh in the cache. Apply secondary
                                // motion before the user's transform on every draw.
                                stored.edit=secondary::attachmentEdit({l.rx,l.ry,-l.angle},l.scale,{l.x,l.y,-l.z},l.mirror);
                            }else if(adaptive::fittedLayer(part,l)){
                                stored.edit=adaptive::garmentEdit(l);
                            }else for(auto& t:stored.mesh){
                                original::editTriangle(t,{l.x,l.y,-l.z},{l.rx,l.ry,-l.angle},l.scale);
                            }
                        }
                        if(l.mirror&&!l.face)for(auto& t:stored.mesh)identity::reflect(t);
                    }
                    if(l.face&&l.slot==6&&(l.choice<=120||(l.choice>=135&&l.choice<=160))){
                        // Flat, double-sided cutout, anchored at the top of the artwork.
                        const auto& layout=stored.surfaceLayout;
                        const auto& design=identityCatalog->faces[6][l.choice-1];
                        const bool hanging=l.choice<=120||(l.choice>=135&&l.choice<=151);
                        float angle=layout.centerU/layout.radius*(l.mirror?-1.f:1.f);
                        
                        Vec origin{layout.x+std::sin(angle)*(layout.rx+.006f),layout.centerY,layout.z-std::cos(angle)*(layout.rz+.006f)};
                        
                        float minX=1.e6f,maxX=-1.e6f,minY=1.e6f,maxY=-1.e6f;
                        for(const auto& im:design.layers){minX=std::min(minX,im.x);maxX=std::max(maxX,im.x+im.w);minY=std::min(minY,im.y);maxY=std::max(maxY,im.y+im.h);}
                        float pivotX=(minX+maxX)*.5f,pivotY=hanging?minY:(minY+maxY)*.5f;
                        auto at=[&](Vec q){return worldPoint(appearance::point(matrices,layout.bone,q,look));};
                        Vec anchor=at(origin);
                        Vec normal=lowpoly::unit(blank::sub(at(blank::add(origin,{std::sin(angle),0,-std::cos(angle)})),anchor));
                        Vec right=lowpoly::unit(blank::sub(at(blank::add(origin,{std::cos(angle),0,std::sin(angle)})),anchor));
                        Vec down{0,-1,0};
                        if(hanging){
                            float dt=identityClock-stored.hangTime;
                            if(stored.hangTime<0||dt<0||dt>.2f){stored.hangDirection=down;stored.hangVelocity={};}
                            else if(dt>1.e-5f){
                                float mass=std::clamp(.35f*l.scale,.12f,2.f);
                                Vec motion=blank::mul(blank::sub(anchor,stored.hangAnchor),1.f/dt);
                                Vec force=blank::add(Vec{0,-9.81f,0},blank::mul(windWorld,1.f/mass));
                                force=blank::sub(force,blank::mul(motion,1.8f));
                                Vec target=lowpoly::unit(force);
                                for(int j=0;j<4;++j){
                                    float h=dt*.25f;
                                    stored.hangVelocity=blank::add(stored.hangVelocity,blank::mul(blank::sub(target,stored.hangDirection),55.f*h));
                                    stored.hangVelocity=blank::mul(stored.hangVelocity,std::exp(-7.f*h));
                                    stored.hangDirection=lowpoly::unit(blank::add(stored.hangDirection,blank::mul(stored.hangVelocity,h)));
                                }
                            }
                            stored.hangTime=identityClock;stored.hangAnchor=anchor;
                            down=stored.hangDirection;
                            // Contact half-space: prevent the free end from entering its anchor surface.
                            float inward=lowpoly::dot(down,normal);
                            if(inward<0)down=blank::sub(down,blank::mul(normal,inward));
                            down=lowpoly::unit(blank::add(down,blank::mul(normal,.035f)));
                            right=lowpoly::unit(blank::sub(right,blank::mul(down,lowpoly::dot(right,down))));
                        }
                        auto point=[&](float x,float y){
                            Vec q{(x-pivotX)*.055f*l.scale,-(y-pivotY)*.055f*l.scale,0};
                            q=blank::rotate(q,{l.rx,l.ry,-l.angle});
                            if(!hanging)return at(blank::add(origin,blank::rotate(q,{0,-angle*57.29578f,0})));
                            Vec offset=blank::add(blank::mul(right,q.x),blank::add(blank::mul(down,-q.y),blank::mul(normal,q.z)));
                            float inward=lowpoly::dot(offset,normal);
                            if(inward<0)offset=blank::sub(offset,blank::mul(normal,inward));
                            return blank::add(anchor,offset);
                        };
                        size_t beginLayer=v.size();
                        for(const auto& im:design.layers){
                            if(!im.cols||!im.rows)continue;
                            float dx=im.w/im.cols,dy=im.h/im.rows;
                            for(unsigned y=0;y<im.rows;++y)for(unsigned x=0;x<im.cols;++x){
                                size_t n=(size_t(y)*im.cols+x)*4;
                                if(n+3>=im.rgba.size()||im.rgba[n+3]<110)continue;
                                if(budget<4){cache.overBudget=true;break;}budget-=4;
                                Vec c{im.rgba[n]/255.f,im.rgba[n+1]/255.f,im.rgba[n+2]/255.f};
                                c=l.customRGB>=0?blank::mul(creator::rgb(l.customRGB),std::max({.32f,c.x,c.y,c.z})):original::tint(c,l.tint);
                                float u=im.x+x*dx,t=im.y+y*dy;
                                auto a=point(u,t),b=point(u+dx,t),d=point(u,t+dy),e=point(u+dx,t+dy);
                                auto col=material(l.skin?skin:c);
                                tri(v,a,b,e,col);tri(v,a,e,d,col);tri(v,e,b,a,col);tri(v,d,e,a,col);
                            }
                        }
                        if(preview && &cache==&playerAvatarCache&&v.size()>beginLayer){
                            auto basis=[&](Vec q){return blank::sub(at(q),at({}));};
                            direct.ranges.push_back({beginLayer-direct.base,v.size()-direct.base,k,{basis({.1f,0,0}),basis({0,.1f,0}),basis({0,0,-.1f})}});
                        }
                        continue;
                    }
                    if(l.face){
                        if(l.iris&&(stored.lastGaze.x!=gaze.x||stored.lastGaze.y!=gaze.y)){
                            stored.lastGaze=gaze;
                            stored.patches.resize(stored.irisStart);
                            const auto& mask=identityCatalog->faces[0][l.choice-1];
                            const auto& design=identityCatalog->faces[1][l.iris-1];
                            l.irisPose[0]+=gaze.x*l.scale*(l.mirror?-1.f:1.f);
                            l.irisPose[1]+=gaze.y*l.scale;
                            auto stamp=surface::irisLayout(stored.surfaceLayout,l,mask,design);
                            auto iris=surface::project(body,design,1,stamp,&mask,&stored.surfaceLayout);
                            if(!l.side)std::stable_partition(iris.begin(),iris.end(),[](auto& patch){return patch.half<0;});
                            stored.patches.insert(stored.patches.end(),iris.begin(),iris.end());
                        }
                        if(stored.patches.size()>budget){cache.overBudget=true;break;}
                        budget-=stored.patches.size();
                        size_t beginLayer=v.size();
                        size_t startRange=beginLayer,hit=k;
                        auto emitRange=[&](){
                            if(!preview||k>=authored||&cache!=&playerAvatarCache||v.size()<=startRange)return;
                            const auto& layout=stored.surfaceLayout;
                            auto at=[&](Vec q){return worldPoint(appearance::point(matrices,layout.bone,q,look));};
                            auto basis=[&](Vec q){return blank::sub(at(q),at({}));};
                            float side=l.mirror?-1.f:1.f,a=layout.centerU/layout.radius*side;
                            direct.ranges.push_back({startRange-direct.base,v.size()-direct.base,hit,
                                {basis({.1f*side*std::cos(a),0,.1f*side*std::sin(a)}),basis({0,.1f,0}),basis({.1f*std::sin(a),0,-.1f*std::cos(a)})}});
                        };
                        for(size_t i=0;i<stored.patches.size();++i){
                            const auto& patch=stored.patches[i];
                            const bool iris=l.iris&&i>=stored.irisStart;
                            size_t part=k+(iris?irisHit:0)+(l.slot<2&&!l.side&&patch.half>0?rightHit:0);
                            if(part!=hit){emitRange();startRange=v.size();hit=part;}
                            Vec color=l.customRGB>=0?blank::mul(creator::rgb(l.customRGB),std::max({.32f,patch.color.x,patch.color.y,patch.color.z})):original::tint(patch.color,l.tint);
                            if(iris){
                                color=patch.color;
                                float value=std::max({color.x,color.y,color.z});
                                if(l.irisRGB>=0&&(!l.glint||value<.97f))color=blank::mul(creator::rgb(l.irisRGB),value);
                            }else if(extra&&extra->eyeTint&&l.slot==1&&!l.tint&&l.customRGB<0)
                                color=blank::mul(creator::rgb(extra->eyeRGB>=0?extra->eyeRGB:creator::eyeColors[look.eyeColor]),std::max({patch.color.x,patch.color.y,patch.color.z}));
                            if(l.eyePart==2&&l.customRGB>=0)color=creator::rgb(l.customRGB);
                            float offset=l.slot<2?.00035f+(l.eyePart==2?.00034f:(iris||l.slot==1)?.00017f:0.f)+float(k)*.0000002f:
                                .0011f+float(k)*.000004f+float(l.slot)*.00012f;
                            drawPatch(patch,l.skin&&!iris?skin:color,offset);
                        }
                        emitRange();
                        continue;
                    }
                    int anchor=creator::anchors[l.anchor];
                    if(l.mirror)anchor=identity::oppositeBone(anchor);
                    const auto& layerPart=identityCatalog->parts[l.slot][l.choice-1];
                    const size_t owner=identity::partSlots+k;
                    bool standard=!l.anchor&&!l.x&&!l.y&&!l.z&&!l.rx&&!l.ry&&!l.angle&&l.scale==1&&!l.mirror;
                    bool fitEdit=!standard&&adaptive::fittedLayer(layerPart,l);
                    prepareCloth(stored.clothPatch,layerPart,l.slot,stored.mesh,stored.meshRevision,l.primaryMaterial,l.secondaryMaterial,!l.anchor&&!legModel&&!l.face);
                    auto& plan=stored.meshPlan;
                    bool rebuilt=plan.update(stored.mesh,cache.geometryEpoch,stored.meshRevision*32+viewKey,lod,adaptive::staticRigid(layerPart,l.slot),
                        [&](size_t,const identity::Triangle& t){return (!legModel&&hiddenLeg(l.anchor?anchor:t.bone))||(standard&&(cache.coverage.hide(owner,t)||partVolumeHidden(owner,layerPart,l.slot,t)));});
                    recordPlan(plan,rebuilt);
                    if(plan.active.size()>budget){cache.overBudget=true;break;}
                    budget-=plan.active.size();
                    size_t beginLayer=v.size();
                    auto& posedPoints=plan.beginPose();
                    for(size_t face=0;face<plan.active.size();++face){const auto& t=plan.triangle(plan.active[face]);
                        if(!legModel&&hiddenLeg(l.anchor?anchor:t.bone))continue;
                        std::array<Vec,3> p;
                        for(int q=0;q<3;++q){
                            size_t pointId=plan.pointIds[face][q];
                            if(posedPoints[pointId].ready){p[q]=posedPoints[pointId].q;continue;}
                            auto remember=[&](Vec v){posedPoints[pointId].ready=true;posedPoints[pointId].q=v;p[q]=v;};
                            if(!l.face&&!l.anchor){
                                const auto& fittedItem=identityCatalog->parts[l.slot][l.choice-1];
                                if(t.rigidDetail){
                                    if(fitEdit){
                                        auto detail=t;
                                        detail.detailAnchor=blank::add(t.detailAnchor,adaptive::garmentDelta(stored.edit,anatomy::rest(t.bone,t.detailAnchor)));
                                        Vec offset=blank::vector(stored.edit,blank::sub(t.points[q],t.detailAnchor));
                                        remember(worldPoint(rigidPoint(fittedItem,detail,blank::add(detail.detailAnchor,offset))));
                                    }else remember(worldPoint(rigidPoint(fittedItem,t,t.points[q])));
                                    continue;
                                }
                                if(original::necklace(fittedItem)){remember(worldPoint(appearance::point(matrices,4,necklacePoint(t.points[q]),look)));continue;}
                            }
                            int joint=l.anchor?t.bone:lowpoly::vertexBone(t.bone,t.joints[q]);
                            Vec rest=t.points[q];
                            if(movingAppendage){
                                const auto& part=identityCatalog->parts[l.slot][l.choice-1];
                                rest=dynamics.appendages.deform(rest,t.bone,l.slot,part.mpm,part.ysmTail!=0,part.alignedWing);
                        if(l.slot==6){Vec tail=lowpoly::rebase(rest,t.bone,33);rest=windFlex(rest,std::clamp((std::sqrt(lowpoly::dot(tail,tail))-.22f)/.65f,0.f,1.f),.85f);}
                                rest=blank::point(stored.edit,rest);
                            }
                            Vec point=lowpoly::rebase(rest,t.bone,joint);
                            if(!l.anchor&&!legModel){const auto& item=identityCatalog->parts[l.slot][l.choice-1];
                                Vec base=blank::sub(point,t.shellOffset[q]);
                                point=blank::add((l.slot==3&&!item.mpm)?base:deformPart(joint,base,l.slot==4,l.slot<4||(identity::armor(item)&&l.slot!=13)||(l.slot==13&&item.fittedSlot==13),identity::armor(item)||(l.slot==13&&item.fittedSlot==13)),t.shellOffset[q]);
                                if(fitEdit)point=blank::add(point,adaptive::garmentDelta(stored.edit,anatomy::rest(t.bone,t.points[q])));
                                point=clothFlex(item,l.slot,joint,base,point,l.primaryMaterial,t.shellOffset[q],l.secondaryMaterial,&t);
                            }
                            auto mapped=(!legModel&&!l.face&&(l.slot<4||(identity::armor(identityCatalog->parts[l.slot][l.choice-1])&&l.slot!=13)||(l.slot==13&&layerPart.fittedSlot==13&&anatomy::rest(joint,point).y>26.f))&&!l.anchor&&!(l.slot==3&&!layerPart.mpm)?appearance::surfacePoint:appearance::point)(matrices,l.anchor?anchor:joint,point,look);
                            if(!l.anchor&&!l.face&&l.slot==4&&t.bone==10)mapped=contact.resolve(mapped,point);
                            if(!l.face&&!l.anchor&&!legModel)mapped=garmentContact(identityCatalog->parts[l.slot][l.choice-1],l.slot,joint,point,mapped);
                            if(standard&&!l.face)mapped=hoodContact(layerPart,l.slot,anatomy::rest(t.bone,t.points[q]),mapped);
                            remember(applyCloth(stored.clothPatch,layerPart,l.slot,anatomy::rest(t.bone,t.points[q]),worldPoint(mapped)));
                        }
                        const auto& part=identityCatalog->parts[l.slot][l.choice-1];
                        Vec color=identity::dualColor(l.slot,part)?original::materialColor(t,l.customRGB,l.secondaryRGB,l.tint):
                            l.customRGB>=0?blank::mul(creator::rgb(l.customRGB),std::max({l.slot==6?.30f:0.f,t.color.x,t.color.y,t.color.z})):original::tint(t.color,l.tint);
                        drawGarment(part,t,p,l.skin?skin:color,l.primaryMaterial,l.secondaryMaterial);
                    }
                    if(preview && &cache==&playerAvatarCache&&v.size()>beginLayer){
                        int bone=l.anchor?anchor:stored.mesh.front().bone;
                        auto basis=[&](Vec offset){
                            auto at=[&](Vec q){return worldPoint(appearance::point(matrices,bone,q,look));};
                            return blank::sub(at(offset),at({}));
                        };
                        direct.ranges.push_back({beginLayer-direct.base,v.size()-direct.base,k,
                            {basis({l.mirror?-.1f:.1f,0,0}),basis({0,.1f,0}),basis({0,0,-.1f})}});
                    }
                }
            }
            auto& cachedBody=cache.cachedBody;auto& cached=cache.cached;auto& decals=cache.decals;
            if(cachedBody!=bodyChoice){cachedBody=bodyChoice;cached.fill(size_t(-1));}
            if(detail)for(size_t i=0;i<identity::faceSlots;++i){
                if(originalOnly&&i<4)continue;
                auto selected=identityLook.face[i];
                if(cached[i]!=selected||(i<2&&cache.decalBlink!=blinkStep)){
                    cached[i]=selected;decals[i].clear();
                    if(selected){
                        creator::Layer layer{true,i,selected};
                        auto layout=surface::layout(body,layer,0,i<2?blinkOpen(blinkStep):1.f,bodyChoice);
                        decals[i]=surface::project(body,identityCatalog->faces[i][selected-1],i,layout);
                    }
                }
                for(auto& t:decals[i])drawPatch(t,t.color,i<2?.00035f+float(i)*.00017f:.0011f+float(i)*.00012f);
            }
            if(injured&&detail){
                if(cache.woundId!=woundDesign||cache.woundBody!=bodyChoice){
                    cache.woundId=woundDesign;cache.woundBody=bodyChoice;
                    for(auto& zone:cache.wounds)zone.clear();
                }
                for(int z=0;z<3;++z)if(injuries.severity[z]>0){
                    auto& patches=cache.wounds[z];
                    if(patches.empty()){
                        creator::Layer layer{true,5,woundDesign};
                        layer.anchor=2+2*z;layer.scale=z==0?.78f:.43f;
                        auto layout=surface::layout(body,layer);
                        patches=surface::project(body,identityCatalog->faces[5][woundDesign-1],5,layout);
                    }
                    for(auto& patch:patches)drawPatch(patch,patch.color,.0022f);
                }
            }
            cache.decalBlink=blinkStep;
        }
        if(!preview){
            auto handPoint=[&](int bone,Vec q){q=blank::add(q,deformPart(bone,Vec{},false,false));return worldPoint(appearance::point(matrices,bone,q,look));};
            drawHeld(handPoint);
        }
    }
}
static int visibleHand(const World& world,int item){
    return item==adventure::Magic&&!world.vitals.orbVisible()?adventure::Empty:item;
}
static void avatar(std::vector<Vertex>& v,const World& w,bool first,const lowpoly::Catalog& catalog,bool preview=false,int heldItem=adventure::Empty,int leftItem=adventure::Empty,int lod=0){
 size_t start=v.size();
 renderAvatar(v,w,first,catalog,look,identityLook,playerAvatarCache,preview,nullptr,0,nullptr,visibleHand(w,heldItem),visibleHand(w,leftItem),preview||lod<=1,preview?&modelExtra:&playerExtra,lod,nullptr,false,!preview);
}
struct NpcVisual{npc::Profile profile;AvatarCache cache;npc::Animator animator;float labelY=0,animationClock=0,nextPose=0;int lod=-1;blank::Pose cachedPose{};std::vector<Vertex> mesh;Vec meshOrigin{};float meshYaw=0,nextMesh=0;int meshLod=-1;bool drawn=false;};
static std::vector<NpcVisual> npcVisuals;
static void reconcileRaceActors(voxel::Terrain& t){
    const auto rules=t.surfaceField.rules;
    if(rules.planar())return;
    if(rules.type==worlds::Type::Story||rules.type==worlds::Type::Procedural){
        if(!t.mobs.empty())return;
        bool story=rules.type==worlds::Type::Story;

        constexpr const char* names[]={"AKARI","REN","SORA","VIGIA","RONIN","CAZADORA"};
        auto racesAvailable=races::spawnable(raceList);
        for(size_t i=0;i<6;++i){
            uint32_t bits=t.hash(int(i),4211);
            float angle=i*1.04719755f+float(bits%750)*.001f;
            float distance=(i<3?11.f:25.f)+float((bits>>10)%11);
            float x=story?worlds::storySite(i).first:std::cos(angle)*distance,z=story?worlds::storySite(i).second:std::sin(angle)*distance;
            t.mobs.push_back({x,t.floorBelow(x,voxel::Top,z),z,angle,20,uint8_t(i<3?0:3)});
            auto& info=customNPCs[i];
            if(!story&&identityCatalog&&!racesAvailable.empty()){
                auto c=races::variant(raceList[racesAvailable[bits%racesAvailable.size()]],t.seed,i,*identityCatalog);
                info={std::move(c.name),std::move(c.model)};
            }else{
                info.first=story?names[i]:adventure::mobName(i,i>=3);
                auto& a=info.second.look;a.body=bits%2;a.hair=1+(bits>>5)%8;
                a.cloth=1+(bits>>8)%3;a.clothColor=(bits>>12)%8;a.hairColor=(bits>>16)%8;
                info.second.extra.race="HUMANO";
            }
        }
        npcVisuals.clear();return;
    }
    auto eligible=races::spawnable(raceList);
    std::vector<voxel::Mob> mobs;
    std::map<size_t,std::pair<std::string,creator::Snapshot>> models;
    // Keep saved actor snapshots only when their saved race still exists.
    for(size_t k=0;k<t.mobs.size()&&mobs.size()<6;++k){size_t i=t.mobs.size()>=12?(k<(t.mobs.size()+1)/2?k*2:(k-(t.mobs.size()+1)/2)*2+1):k;auto it=customNPCs.find(i);
        if(it==customNPCs.end()||!races::saved(raceList,it->second.second.extra.race))continue;
        models.emplace(mobs.size(),std::move(it->second));mobs.push_back(std::move(t.mobs[i]));
    }
    t.mobs=std::move(mobs);customNPCs=std::move(models);
    if(identityCatalog&&!eligible.empty())for(size_t i=t.mobs.size();i<6;++i){
        size_t r=eligible[(i+t.seed)%eligible.size()];
        auto c=races::variant(raceList[r],t.seed,i,*identityCatalog);
        float a=float(i)*6.2831853f/6,dist=i<3?12.f:23.f,x=std::cos(a)*dist,z=std::sin(a)*dist;
        t.mobs.push_back({x,t.floorBelow(x,voxel::Top,z),z,a,20,uint8_t(i<3?0:3)});
        customNPCs[i]={std::move(c.name),std::move(c.model)};
    }
    npcVisuals.clear();
}

static net::Game onlineGame;
static bool onlinePanel=false,replaceAddress=false;
static std::string serverAddress="127.0.0.1:27015";
static void remoteAvatars(std::vector<Vertex>& v,const World& world,const lowpoly::Catalog& catalog,Vec eye,Vec forward,float aspect){
    struct Remote {
        AvatarCache cache;
        creator::Snapshot model;
        std::string wire,fabric;
        tailor::Inventory garments;
        bool dressed=false;
    };
    static std::map<uint64_t,Remote> caches;
    std::erase_if(caches,[](const auto& entry){return !onlineGame.players().contains(entry.first);});
    static World replica;
    for(const auto& [id,actor]:onlineGame.players()){
        const auto& p=actor.pose;
        if(v.size()>650000||!visibleSphere({p.x,p.y+1,p.z},eye,forward,2,aspect,float(renderOptions.entities)))continue;
        replica.player={p.x,p.y,p.z};
        replica.facing=p.yaw;replica.aimYaw=p.yaw+p.lookOffset;replica.aimPitch=p.lookPitch;
        replica.gaitPhase=p.phase;replica.motionBlend=p.motion;replica.runBlend=p.run;
        replica.localForward=p.motion;replica.motionTime=identityClock;
        replica.airBlend=p.air;replica.grounded=p.air<.4f;replica.vy=p.vy;replica.crouchBlend=p.crouch;net::animate(replica,p.action);
        appearance::Appearance app{};
        app.body=p.body<catalog.bodies.size()?p.body:0;app.skin=p.skin;
        auto& remote=caches[id];
        auto it=onlineGame.outfits.find(id);
        if(it==onlineGame.outfits.end()){remote.dressed=false;remote.wire.clear();}
        else if(remote.wire!=it->second){
            remote.wire=it->second;remote.dressed=false;
            std::istringstream stream(remote.wire);
            if(identityCatalog)remote.dressed=creator::readModel(stream,remote.model,*identityCatalog);
            remote.cache={};
        }
        int right=0,left=0;
        if(auto h=onlineGame.equipment.find(id);h!=onlineGame.equipment.end()){
            right=h->second.first;left=h->second.second;
        }


        auto wear=onlineGame.fabrics.find(id);
        if(wear==onlineGame.fabrics.end()){remote.garments={};remote.fabric.clear();}
        else if(remote.fabric!=wear->second){
            remote.fabric=wear->second;remote.garments={};
            auto& data=remote.fabric;
            constexpr size_t size=tailor::N+2;
            if(data.size()%size==0&&data.size()/size<=tailor::Shapes)
            for(size_t i=0;i<data.size();i+=size){
                tailor::Piece piece;piece.shape=(unsigned char)data[i];piece.easeCm=(unsigned char)data[i+1];
                if(piece.shape>=tailor::Shapes||piece.easeCm>6)continue;
                std::memcpy(piece.cells.data(),data.data()+i+2,tailor::N);
                if(*std::max_element(piece.cells.begin(),piece.cells.end())>120)continue;
                remote.garments.worn[piece.shape]=int(remote.garments.stock.size());
                remote.garments.stock.push_back(piece);
            }
        }
        auto& model=remote.model;
        renderAvatar(v,replica,false,catalog,remote.dressed?model.look:app,remote.dressed?model.identity:identity::Selection{},remote.cache,false,world.terrain.get(),
                     0,nullptr,right,left,true,remote.dressed?&model.extra:nullptr,1,&remote.garments);

    }
}
static void npcAvatars(std::vector<Vertex>& v,const World& world,const lowpoly::Catalog& catalog,Vec eye,Vec forward,float aspect,float dt){
 const auto& t=*world.terrain;
 if(npcVisuals.size()!=t.mobs.size()){npcVisuals.clear();npcVisuals.resize(t.mobs.size());
    for(auto& [i,data]:customNPCs)if(i<npcVisuals.size())npcVisuals[i].profile={data.second.look,data.second.identity,data.first+" / "+data.second.extra.race};
 }
 std::vector<std::pair<float,size_t>> visible;
 for(size_t i=0;i<t.mobs.size();++i){auto& m=t.mobs[i];auto& visual=npcVisuals[i];visual.drawn=false;visual.animationClock+=dt;
    if(!customNPCs.contains(i)||m.hp<=0||!entityVisible(world,m.x,m.y,m.z)||!visibleSphere({m.x,m.y+1,m.z},eye,forward,2.0f,aspect,float(renderOptions.entities))){++adaptiveFrame.cull;continue;}
    visible.emplace_back(std::hypot(m.x-eye.x,m.z-eye.z),i);}
 std::sort(visible.begin(),visible.end());int rank=0,rebuilt=0;
 for(auto [distance,i]:visible){auto& m=t.mobs[i];auto& visual=npcVisuals[i];if(v.size()>650000){++adaptiveFrame.cull;continue;}
   visual.lod=renderOptions.lod(distance,rank++);if(rebuilt>=1&&visual.mesh.empty())visual.lod=4;visual.drawn=true;
   if(visual.lod==4){
       // Very distant camera-facing proxy, no per-bone skinning or cloth.
       float h=1.8f*visual.profile.look.morph[appearance::Height],w=.42f*visual.profile.look.morph[appearance::Build];
       float phase=visual.animationClock*6.f,step=.08f*std::sin(phase)*m.motion;
       Vec right=lowpoly::unit(Vec{forward.z,0,-forward.x});Vec root{m.x,m.y,m.z};
       auto flat=[&](float x,float y){return blank::add(root,blank::add(blank::mul(right,x),{0,y,0}));};
       auto patch=[&](float x,float y,float rx,float ry,Color color){quad(v,flat(x-rx,y-ry),flat(x+rx,y-ry),flat(x+rx,y+ry),flat(x-rx,y+ry),color);};
       auto skin=appearance::skinPalette[visual.profile.look.skin];auto cloth=appearance::clothPalette[visual.profile.look.clothColor];
       patch(0,h*.91f,w*.38f,h*.09f,material(skin));patch(0,h*.65f,w*.5f,h*.19f,material(cloth));
       patch(-w*.24f,h*.235f+step,w*.20f,h*.235f,material(cloth));patch(w*.24f,h*.235f-step,w*.20f,h*.235f,material(cloth));
       patch(-w*.65f,h*.59f,w*.12f,h*.18f,material(skin));patch(w*.65f,h*.59f,w*.12f,h*.18f,material(skin));
       visual.labelY=npc::nameplateHeight(m.y+h);++adaptiveFrame.proxy;++adaptiveFrame.actors;continue;
   }
   bool refresh=visual.mesh.empty()||visual.meshLod!=visual.lod||visual.animationClock>=visual.nextMesh;
   // Stagger expensive geometry refreshes; uncached actors use a proxy until their turn.
   if(refresh&&rebuilt>=1&&!visual.mesh.empty())refresh=false;
   if(refresh){++rebuilt;
   static World pose;pose.player={m.x,m.y,m.z};pose.facing=m.yaw;pose.aimYaw=m.yaw;pose.aimPitch=0;pose.gaitPhase=m.gait;pose.motionBlend=m.motion;pose.runBlend=m.run;
   pose.motionTime=m.phase;pose.grounded=true;pose.airBlend=0;pose.rightArm=m.attack>.8f?.85f:0;pose.leftArm=0;
   auto motion=npc::choose(m.motion,m.run,m.attack);
   if(visual.animationClock>=visual.nextPose||motion!=visual.animator.state||!visual.animator.initialized){visual.cachedPose=visual.animator.update(identityCatalog.get(),lowpoly::femaleBody(visual.profile.look.body),motion,visual.animationClock,float(i)*.137f);visual.nextPose=visual.animationClock+(visual.lod>=3?.12f:visual.lod==2?.066f:visual.lod==1?.033f:0.f);}
   visual.mesh.clear();renderAvatar(visual.mesh,pose,false,catalog,visual.profile.look,visual.profile.identity,visual.cache,false,&t,float(i)*.83f,&visual.cachedPose,adventure::armed(t,i)?adventure::Sword:adventure::Empty,adventure::Empty,visual.lod<=1,customNPCs.contains(i)?&customNPCs.at(i).second.extra:nullptr,visual.lod);
   visual.meshOrigin=pose.player;visual.meshYaw=m.yaw;visual.meshLod=visual.lod;visual.nextMesh=visual.animationClock+renderOptions.interval(visual.lod);
   }else{++adaptiveFrame.actors;++adaptiveFrame.hits;}
   float top=m.y+1.8f*visual.profile.look.morph[appearance::Height];
   float a=m.yaw-visual.meshYaw,c=std::cos(a),si=std::sin(a);
   for(auto q:visual.mesh){float x=q.x-visual.meshOrigin.x,z=q.z-visual.meshOrigin.z;q.x=m.x+x*c+z*si;q.z=m.z-x*si+z*c;q.y+=m.y-visual.meshOrigin.y;top=std::max(top,q.y);v.push_back(q);}
   visual.labelY=npc::nameplateHeight(top);
 }
}
static const char* npcName(size_t i){return i<npcVisuals.size()?npcVisuals[i].profile.name.c_str():adventure::mobName(i,false);}
static bool leftAimHeld=false,rightAimHeld=false;static adventure::HandGesture handLeft,handRight;static adventure::MiningStroke miningLeft,miningRight;static bool fireLeft=false,fireRight=false;static bool mouseDownLeft=false,mouseDownRight=false,mouseUpLeft=false,mouseUpRight=false;static void cancelHands(){bowDraw.cancel();handLeft.cancel();handRight.cancel();miningLeft.stop();miningRight.stop();fireLeft=fireRight=false;mouseDownLeft=mouseDownRight=mouseUpLeft=mouseUpRight=false;}
static float leftAimPulse=0,rightAimPulse=0;
static bool toolToggle=false,mineHeld=false,placeRequest=false,combatMode=false,microToggle=false,inventoryOpen=false,mapOpen=false,interactRequest=false,eatRequest=false;
static int hotSelect=-1,hotDelta=0,microDelta=0;static float modeFlash=0;
static combat::Guard playerGuard;static combat::Random combatRandom;static bool guarding=false;
static status::State playerStatus;
static rpg::Progression playerRpg;static rpg::SpiritualCore spiritual;static bool meditateRequest=false;static bool resetWorldRequest=false,rpgDirty=false;
static adventure::Bag bag;static camp::Camp playerCamp;static int campMenu=0,campAction=0,radialPage=0,brushMode=0,brushBuildSize=1,brushDestroySize=1;static voxel::PrecisionBrush precisionBrush{4,true};static bool sphereBrush=false,spectator=false,commandOpen=false;static std::string commandLine,commandPending;static bool enterBuildRequest=false;static bool dropRequest=false;
static size_t commandChoice=0,commandCaret=0;
static chat::History chatHistory;
static commands::Editor worldEdit;
static int wandPick=0;
struct PreviewParticle{Vec p,velocity;float life,maxLife;int type;};
static std::vector<PreviewParticle> previewParticles;
static constexpr Color particleColors[]={{1,.30f,.055f},{.52f,.56f,.60f},{.24f,.68f,1},{.43f,.35f,1},{1,.85f,.25f},{.38f,.95f,.18f},{.91f,.07f,.18f},{.20f,1,.65f},{.58f,.17f,.80f},{.68f,.55f,.35f}};

static bool placeHeld=false;static float placeCooldown=0;
struct BagHit{float x,y,w,h;int type,value;};
static std::vector<BagHit> bagHits;
static rpg::FloatingBag floatingBag;static int rpgMouseX=0,rpgMouseY=0;
static bool creativeShelf=false;
static int creativePage=0;
static int pendingDrop=0,dragStartX=0,dragStartY=0;
static int rpgPage=0,rpgBag=0,rpgDragKind=-1,rpgDragIndex=-1;static std::string rpgNotice;
static bool rpgPressed=false;static int rpgPressKind=-1,rpgPressIndex=-1;
static int gearPage=0,lastPicked=0;
static ULONGLONG lastPickTime=0;
static void resetRpg(){gearPage=lastPicked=0;creativeShelf=false;creativePage=0;floatingBag.close();rpgPage=rpgBag=0;rpgDragKind=rpgDragIndex=-1;rpgPressed=false;rpgNotice.clear();bagHits.clear();}

static bool keys[256]{},jumpRequest=false,debug=false,focused=true,captured=false,minimized=false;
static enum class Mode{Menu,Playing,Paused,Creator,Library,Build,Tailor} mode=Mode::Menu;
static UINT width=1280,height=720;static float yaw=0,pitch=.24f;static bool magicRequest=false,slashRequest=false,rollRequest=false,dodgeRequest=false;
static int bagAt(int x,int y,int type){
 float a=2.f*x/std::max(1u,width)-1.f,b=1.f-2.f*y/std::max(1u,height);
 for(auto r:bagHits)if(r.type==type&&a>=r.x&&a<=r.x+r.w&&b<=r.y&&b>=r.y-r.h)return r.value;return -1;
}

struct GameCamera{Vec eye,target;};
#include "SpatialInventory.inl"
static fluid::CameraZoom cameraZoom;
static fluid::CameraRig cameraRig;static fluid::CameraMode cameraMode=fluid::CameraMode::Behind;
static std::vector<fluid::MagicBolt> magicBolts;
static float ruptureManual=0,ruptureTime=0,ruptureRange=0;static voxel::I ruptureCell{};static voxel::AssistPoint rupturePoint{};
static Vec aimOrigin(const World& world){
 if(!spectator&&playerAvatarCache.eyeBody==(playerExtra.chibi?lowpoly::bodyCount:look.body))
     return blank::add(world.player,playerAvatarCache.eyeOffset);
 float h=playerExtra.chibi?1.19f:(31.2f+16*surface::facialHeight(0,look.body))*blank::modelScale*appearance::stature(look);
 return {world.player.x,world.player.y+std::min(world.bodyHeight()-.08f,h-.45f*world.crouchBlend-world.lowProfile*.6f),world.player.z};
}
static void requestRupture(const World& w,voxel::I cell,float range){
 if(ruptureManual>0)return;auto o=aimOrigin(w);auto a=w.terrain->ruptureAssist(cell,o.x,o.y,o.z,yaw,pitch,range);
 ruptureTime=0;if(a){ruptureCell=cell;rupturePoint=*a;ruptureRange=range;ruptureTime=.15f;}
}
static void updateRupture(const World& w,float dt){
 ruptureManual=std::max(0.f,ruptureManual-dt);if(ruptureTime<=0)return;
 auto o=aimOrigin(w);float dx=ruptureCell.x+(rupturePoint.micro.x+.5f)/16-o.x,dy=ruptureCell.y+(rupturePoint.micro.y+.5f)/16-o.y,dz=ruptureCell.z+(rupturePoint.micro.z+.5f)/16-o.z;
 float len=std::sqrt(dx*dx+dy*dy+dz*dz);if(len<.06f||len>ruptureRange){ruptureTime=0;return;}
 auto h=w.terrain->ray(o.x,o.y,o.z,dx/len,dy/len,dz/len,ruptureRange,false);
 if(!h.hit||h.cell!=ruptureCell||h.micro!=rupturePoint.micro){ruptureTime=0;return;}
 float targetYaw=std::atan2(dx,dz),targetPitch=-std::asin(std::clamp(dy/len,-1.f,1.f));
 float a=std::remainder(targetYaw-yaw,6.2831853f),b=targetPitch-pitch;
 if(std::hypot(a,b)>.35f){ruptureTime=0;return;}
 float cap=dt*1.65f,f=1-std::exp(-dt*22.f);
 yaw+=std::clamp(a*f,-cap,cap);pitch=std::clamp(pitch+std::clamp(b*f,-cap,cap),-.75f,1.1f);ruptureTime-=dt;
}

static void updateGameCamera(const World& world,float dt){
    cameraRig.update(world,aimOrigin(world).y,fluid::cameraDirection(cameraMode,yaw,pitch),dt,cameraZoom.wanted(cameraMode));
}
static float arrowHeight(const World& world){
    return aimOrigin(world).y-world.player.y;
}
static GameCamera gameCamera(const World& world){
    Vec origin=aimOrigin(world),dir=fluid::cameraDirection(cameraMode,yaw,pitch);
    if(cameraMode==fluid::CameraMode::First)return {origin,blank::add(origin,dir)};
    float distance=cameraRig.obstruction(world,origin,dir,cameraRig.distance);
    return {blank::sub(origin,blank::mul(dir,distance)),origin};
}
static voxel::Hit aimHit(const World& world,bool includeLiquids=true){
    Vec o=aimOrigin(world),d=fluid::lookDirection(yaw,pitch);
    return world.terrain->ray(o.x,o.y,o.z,d.x,d.y,d.z,7.f,includeLiquids);
}
static bool canBuild(const World& w,const voxel::Terrain::Placement& p){
 if(!p.valid||adventure::overlaps(p,w.player,.32f,w.bodyHeight()))return false;
 for(auto& m:w.terrain->mobs)if(m.hp>0&&adventure::overlaps(p,{m.x,m.y,m.z},.28f,1.7f))return false;return true;
}
static void outline(std::vector<Vertex>& v,const voxel::Terrain::Placement& p,Color color){
 float s=p.size/16.f,x=p.cell.x+p.start.x/16.f,y=p.cell.y+p.start.y/16.f,z=p.cell.z+p.start.z/16.f,t=.018f;
 for(float a:{0.f,s})for(float b:{0.f,s}){
 box(v,{x+s*.5f,y+a-t*.5f,z+b},{s+t,t,t},color);
 box(v,{x+a,y+s*0.f-t*.5f,z+b},{t,s+t,t},color);
 box(v,{x+a,y+b-t*.5f,z+s*.5f},{t,t,s+t},color);
 }
}
static void destructionPreview(std::vector<Vertex>& v,const voxel::Hit& h){
 if(!h.hit||h.type==voxel::Bedrock||voxel::liquid(h.type))return;
 const Color c{1.f,.55f,.22f};auto a=precisionBrush.start(h);float r=precisionBrush.size/32.f;
 outline(v,{h.cell,{},16,true},{.85f,.31f,.20f});
 if(!precisionBrush.sphere){outline(v,{h.cell,a,precisionBrush.size,true},c);return;}
 Vec center{h.cell.x+a.x/16.f+r,h.cell.y+a.y/16.f+r,h.cell.z+a.z/16.f+r};
 // Three wire circles show the entire spherical brush; solid terrain occludes its interior.
 constexpr int steps=36;float t=.012f;
 for(int axis=0;axis<3;++axis)for(int j=0;j<steps;++j){float angle=j*6.2831853f/steps,cs=std::cos(angle)*r,sn=std::sin(angle)*r;Vec p=center;
   if(axis==0){p.y+=cs;p.z+=sn;}else if(axis==1){p.x+=cs;p.z+=sn;}else{p.x+=cs;p.y+=sn;}
   box(v,{p.x,p.y-t*.5f,p.z},{t,t,t},c);}
}
static architecture::Editor architect;
static std::optional<architecture::Piece> stamp;
static architecture::Piece positioned(architecture::Piece piece,voxel::I target){
    auto base=piece.boxes.front().lo;
    for(auto q:piece.boxes){base.x=std::min(base.x,q.lo.x);base.y=std::min(base.y,q.lo.y);base.z=std::min(base.z,q.lo.z);}
    auto translate=[&](architecture::Prism& q){for(auto p:{&q.lo,&q.hi}){p->x+=target.x-base.x;p->y+=target.y-base.y;p->z+=target.z-base.z;}};
    for(auto& b:piece.boxes)translate(b);
    for(auto& u:piece.portals)translate(u.hole);
    return piece;
}
static bool loadScenePiece(const std::filesystem::path& file,architecture::Piece& piece){
    std::ifstream in(file);architecture::Editor model;auto scratch=std::make_unique<voxel::Terrain>();
    if(!model.load(in,*scratch)||model.pieces.size()!=1||model.pieces[0].boxes.empty())return false;
    piece=std::move(model.pieces[0]);return true;
}
static architecture::Tool buildTool=architecture::Select;
static voxel::Block buildMaterial=voxel::Stone;
static int buildLevel=0,buildGrid=4,buildSelected=-1;
static bool buildGridVisible=true,buildRotating=false,buildInit=false;
static Vec buildEye;
static float buildYaw=0,buildPitch=.70f;
static int buildMouseX=0,buildMouseY=0,buildDownX=0,buildDownY=0;
static std::optional<voxel::I> buildAnchor;
struct BuildEvent{int type,x,y;};static std::vector<BuildEvent> buildEvents;
static int buildAction=0;
static std::optional<voxel::I> brushAnchor;
static constexpr voxel::Block buildMaterials[]={voxel::Stone,voxel::Brick,voxel::Planks,voxel::Wood,voxel::Clay,voxel::Glass};
static void setBuildTool(architecture::Tool t){stamp.reset();brushMode=0;brushAnchor.reset();buildTool=t;buildAnchor.reset();buildSelected=-1;architect.message=t==architecture::Select?"SELECCIONA UNA PIEZA":"MARCA EL INICIO Y ARRASTRA O USA DOS CLICS";}
static GameCamera buildCamera(){
 Vec f{std::sin(buildYaw)*std::cos(buildPitch),-std::sin(buildPitch),std::cos(buildYaw)*std::cos(buildPitch)};
 return {buildEye,{buildEye.x+f.x,buildEye.y+f.y,buildEye.z+f.z}};
}
static Vec buildRay(int x,int y){
 auto c=buildCamera();Vec f{c.target.x-c.eye.x,c.target.y-c.eye.y,c.target.z-c.eye.z};
 Vec r{std::cos(buildYaw),0,-std::sin(buildYaw)},u{std::sin(buildYaw)*std::sin(buildPitch),std::cos(buildPitch),std::cos(buildYaw)*std::sin(buildPitch)};
 float sx=(2.f*x/std::max(1u,width)-1.f)*float(width)/std::max(1u,height)*.63707f,sy=(1.f-2.f*y/std::max(1u,height))*.63707f;
 return procedural::unit(blank::add(f,blank::add(blank::mul(r,sx),blank::mul(u,sy))),f);
}
static std::optional<voxel::I> buildPoint(int x,int y){
 if(1.f-2.f*y/std::max(1u,height)<-.62f)return {};
 Vec d=buildRay(x,y);float h=(architecture::Base+architecture::Storey*buildLevel)/16.f;
 if(std::abs(d.y)<.0001f)return {};float t=(h-buildEye.y)/d.y;if(t<0||t>120)return {};
 int bx=architecture::snap(buildEye.x+d.x*t,buildGrid),bz=architecture::snap(buildEye.z+d.z*t,buildGrid);
 if(bx<voxel::Min*16||bx>voxel::Max*16||bz<voxel::Min*16||bz>voxel::Max*16)return {};
 // Snap wall endpoints and T joints, as in the reference editor.
 float best=.35f*16;for(auto& p:architect.pieces)if(p.type==architecture::Wall||p.type==architecture::Room)for(auto q:p.boxes)if(q.lo.y>=int(h*16)&&q.lo.y<=int(h*16)+2&&q.hi.y-q.lo.y>=44){
   bool along=q.hi.x-q.lo.x>q.hi.z-q.lo.z;int cx=(q.lo.x+q.hi.x)/2,cz=(q.lo.z+q.hi.z)/2;
   int nx=along?std::clamp(bx,q.lo.x,q.hi.x):cx,nz=along?cz:std::clamp(bz,q.lo.z,q.hi.z);
   float dist=std::hypot(float(nx-bx),float(nz-bz));if(dist<best){best=dist;bx=nx;bz=nz;}
 }
 return voxel::I{bx,int(h*16),bz};
}
static voxel::Hit buildTarget(const World& w,int x,int y){
 if(1.f-2.f*y/std::max(1u,height)<-.62f)return {};
 auto d=buildRay(x,y);return w.terrain->ray(buildEye.x,buildEye.y,buildEye.z,d.x,d.y,d.z,110);
}
static voxel::I globalMicro(const voxel::Hit& h){return {h.cell.x*16+h.micro.x,h.cell.y*16+h.micro.y,h.cell.z*16+h.micro.z};}
static void buildWire(std::vector<Vertex>& v,architecture::Prism p,Color c){
 float x=p.lo.x/16.f,y=p.lo.y/16.f,z=p.lo.z/16.f,X=p.hi.x/16.f,Y=p.hi.y/16.f,Z=p.hi.z/16.f,t=.024f;
 for(float a:{x,X})for(float b:{z,Z})box(v,{a,y-t*.5f,b},{t,Y-y+t,t},c);
 for(float a:{y,Y})for(float b:{z,Z})box(v,{(x+X)*.5f,a-t*.5f,b},{X-x+t,t,t},c);
 for(float a:{x,X})for(float b:{y,Y})box(v,{a,b-t*.5f,(z+Z)*.5f},{t,t,Z-z+t},c);
}
static bool hitBox(float x,float y,float a,float b,float w,float h){return x>=a&&x<=a+w&&y<=b&&y>=b-h;}
static bool buildToolbar(int px,int py){
 float x=2.f*px/std::max(1u,width)-1.f,y=1.f-2.f*py/std::max(1u,height);
 if(y>-.62f)return false;
 for(int i=0;i<architecture::ToolCount;++i)if(hitBox(x,y,-.97f+i*.215f,-.65f,.205f,.10f)){setBuildTool(architecture::Tool(i));return true;}
 for(int i=0;i<6;++i)if(hitBox(x,y,-.97f+i*.158f,-.77f,.148f,.10f)){buildMaterial=buildMaterials[i];if(stamp)stamp->material=buildMaterial;return true;}
 for(int i=0;i<5;++i)if(hitBox(x,y,.005f+i*.195f,-.77f,.185f,.10f)){
   if(i==0){buildGrid=buildGrid==16?1:buildGrid*2;buildAnchor.reset();}
   if(i==1){buildLevel=(buildLevel+1)%4;buildAnchor.reset();}
   if(i==2)buildAction=1;if(i==3)buildAction=2;if(i==4)buildAction=3;return true;
 }
 return true;
}
static void buildCommit(World& w,voxel::I end){
 if(!buildAnchor)return;auto p=architecture::plan(buildTool,*buildAnchor,end,buildLevel,buildMaterial);
 if(architect.append(*w.terrain,std::move(p),w.player))buildAnchor.reset();
}
static std::optional<voxel::I> brushPoint(const World& w,int x,int y){auto h=buildTarget(w,x,y);if(!h.hit)return {};auto p=brushMode==1?h.previous:h.cell;if(!voxel::inside(p))return {};return p;}
static bool brushApply(World& w,voxel::I end,bool dry=false){if(!brushAnchor)return false;auto q=camp::volume(*brushAnchor,end,brushMode==1?brushBuildSize:brushDestroySize);return camp::brush(*w.terrain,architect,q,buildMaterial,brushMode==2,sphereBrush,w.player,dry);}
static void updateBuild(World& w,float dt){
 auto& t=*w.terrain;
 if(buildInit){buildInit=false;buildYaw=yaw;buildPitch=.70f;buildEye={w.player.x-std::sin(yaw)*7,w.player.y+8,w.player.z-std::cos(yaw)*7};buildLevel=std::clamp(int((w.player.y-5.f)/3),0,3);brushAnchor.reset();if(!brushMode)setBuildTool(architecture::Select);architect.undo.clear();architect.redo.clear();buildEvents.clear();}
 auto camera=buildCamera();Vec f=blank::sub(camera.target,camera.eye),r{std::cos(buildYaw),0,-std::sin(buildYaw)};
 Vec movement=blank::add(blank::mul(f,float(keys['W'])-float(keys['S'])),blank::mul(r,float(keys['D'])-float(keys['A'])));movement.y+=float(keys['E'])-float(keys['Q']);
 if(procedural::length(movement)>.01f)buildEye=blank::add(buildEye,blank::mul(procedural::unit(movement),dt*(keys[VK_SHIFT]?16.f:7.f)));
 buildEye.x=std::clamp(buildEye.x,float(voxel::Min-8),float(voxel::Max+8));buildEye.z=std::clamp(buildEye.z,float(voxel::Min-8),float(voxel::Max+8));buildEye.y=std::clamp(buildEye.y,float(voxel::Bottom+1),48.f);buildEye=playerCamp.clampFlight(buildEye);
 for(auto e:buildEvents){if(e.type==0){
    buildDownX=e.x;buildDownY=e.y;if(buildToolbar(e.x,e.y)){buildDownY=-10000;continue;}
    if(stamp){
        if(auto p=buildPoint(e.x,e.y))if(architect.append(t,positioned(*stamp,*p),w.player))stamp.reset();
        buildDownY=-10000;continue;
    }
    if(brushMode){if(auto p=brushPoint(w,e.x,e.y)){if(brushAnchor){bool ok=brushApply(w,*p);architect.message=ok?"VOLUMEN APLICADO":"VOLUMEN NO VALIDO";brushAnchor.reset();buildDownY=-10000;}else brushAnchor=*p;}continue;}
    if(buildTool==architecture::Select||buildTool==architecture::Doorway||buildTool==architecture::Window){
      auto h=buildTarget(w,e.x,e.y);buildSelected=h.hit?architect.select(globalMicro(h)):-1;
      if(buildTool!=architecture::Select&&buildSelected>=0){auto hole=architecture::opening(architect.pieces[buildSelected],globalMicro(h),buildTool==architecture::Window);if(hole)architect.cut(t,buildSelected,*hole,w.player,buildTool==architecture::Window);else architect.message="ELIGE UNA PARED CON ESPACIO";}
      continue;
    }
    auto a=buildPoint(e.x,e.y);if(a){if(buildAnchor){buildCommit(w,*a);buildDownY=-10000;}else{buildAnchor=*a;architect.message="ELIGE EL EXTREMO OPUESTO";}}
 }else if(e.type==1&&brushMode&&brushAnchor&&buildDownY!=-10000&&std::hypot(float(e.x-buildDownX),float(e.y-buildDownY))>7){if(auto p=brushPoint(w,e.x,e.y)){bool ok=brushApply(w,*p);architect.message=ok?"VOLUMEN APLICADO":"VOLUMEN NO VALIDO";brushAnchor.reset();}}else if(e.type==1&&buildAnchor&&buildDownY!=-10000&&std::hypot(float(e.x-buildDownX),float(e.y-buildDownY))>7){if(auto a=buildPoint(e.x,e.y))buildCommit(w,*a);}}
 buildEvents.clear();if(buildAction){if(buildAction==1)architect.history(t,false,w.player);else if(buildAction==2)architect.history(t,true,w.player);else if(buildAction==3)architect.erase(t,buildSelected,w.player);buildAction=0;buildSelected=-1;buildAnchor.reset();}
}
static void drawPortals(std::vector<Vertex>& v){
 for(auto& p:architect.pieces)for(auto& u:p.portals){
   if(v.size()>470000)return;auto q=u.hole;bool along=q.hi.x-q.lo.x>q.hi.z-q.lo.z;float x=(q.lo.x+q.hi.x)/32.f,z=(q.lo.z+q.hi.z)/32.f,y=q.lo.y/16.f,h=(q.hi.y-q.lo.y)/16.f,w=(along?q.hi.x-q.lo.x:q.hi.z-q.lo.z)/16.f,d=(along?q.hi.z-q.lo.z:q.hi.x-q.lo.x)/16.f;
   float angle=along?0.f:1.5707963f;Color frame{.36f,.23f,.13f};
   for(float side:{-1.f,1.f})box(v,{x+side*(along?w*.5f:0),y,z+side*(along?0:w*.5f)},{.06f,h,d+.04f},frame,angle);
   box(v,{x,y+h-.045f,z},{w,.06f,d+.04f},frame,angle);
   if(u.window)box(v,{x,y,z},{w,.06f,d+.04f},frame,angle);
   for(auto b:architecture::panels(u,u.progress)){Color c=u.window?Color{.37f,.68f,.74f}:Color{.52f,.33f,.17f};
     size_t start=v.size();box(v,{b.x,b.y,b.z},{b.w,b.h,b.d},c,b.yaw);if(u.window)for(size_t j=start;j<v.size();++j)v[j].material=float(1+int(voxel::Glass)*8);
     for(float side:{-1.f,1.f})box(v,{b.x+side*b.w*.47f*std::cos(b.yaw),b.y,b.z-side*b.w*.47f*std::sin(b.yaw)},{.035f,b.h,b.d+.015f},frame,b.yaw);
     box(v,{b.x,b.y+b.h*.48f,b.z},{b.w,.035f,b.d+.02f},frame,b.yaw);
   }
 }
}
static void drawBuildWorld(std::vector<Vertex>& v,World& w){
 if(stamp)if(auto p=buildPoint(buildMouseX,buildMouseY)){
    auto placed=positioned(*stamp,*p);
    for(auto b:placed.boxes)buildWire(v,b,{.36f,.97f,.76f});
 }
 float y=(architecture::Base+architecture::Storey*buildLevel)/16.f+.013f;
 if(buildGridVisible){int loX=std::max(voxel::Min,int(std::floor(buildEye.x))-15),hiX=std::min(voxel::Max,int(std::ceil(buildEye.x))+15),loZ=std::max(voxel::Min,int(std::floor(buildEye.z))-15),hiZ=std::min(voxel::Max,int(std::ceil(buildEye.z))+15);
  float g=std::max(.25f,buildGrid/16.f);for(float x=loX;x<=hiX;x+=g)box(v,{x,y,(loZ+hiZ)*.5f},{.009f,.008f,float(hiZ-loZ)},{.19f,.42f,.35f});
  for(float z=loZ;z<=hiZ;z+=g)box(v,{(loX+hiX)*.5f,y,z},{float(hiX-loX),.008f,.009f},{.19f,.42f,.35f});}
 if(buildSelected>=0&&buildSelected<int(architect.pieces.size()))for(auto b:architect.pieces[buildSelected].boxes)buildWire(v,b,{.35f,.82f,.94f});
 if(brushMode){if(auto p=brushPoint(w,buildMouseX,buildMouseY)){auto q=camp::volume(brushAnchor.value_or(*p),*p,brushMode==1?brushBuildSize:brushDestroySize);Color color=brushMode==2?Color{1,.35f,.3f}:Color{.3f,.95f,.62f};if(brushMode==2&&sphereBrush){Vec c{(q.lo.x+q.hi.x)/32.f,(q.lo.y+q.hi.y)/32.f,(q.lo.z+q.hi.z)/32.f},r{(q.hi.x-q.lo.x)/32.f,(q.hi.y-q.lo.y)/32.f,(q.hi.z-q.lo.z)/32.f};for(int axis=0;axis<3;++axis)for(int i=0;i<64;++i){float a=6.2831853f*i/64;Vec p=c;if(axis==0){p.y+=r.y*std::cos(a);p.z+=r.z*std::sin(a);}else if(axis==1){p.x+=r.x*std::cos(a);p.z+=r.z*std::sin(a);}else{p.x+=r.x*std::cos(a);p.y+=r.y*std::sin(a);}box(v,p,{.06f,.06f,.06f},color);}}else buildWire(v,q,color);}return;}
 if(buildTool==architecture::Doorway||buildTool==architecture::Window){auto h=buildTarget(w,buildMouseX,buildMouseY);if(h.hit){int i=architect.select(globalMicro(h));if(i>=0){auto hole=architecture::opening(architect.pieces[i],globalMicro(h),buildTool==architecture::Window);if(hole)buildWire(v,*hole,{.34f,.96f,.62f});}}}
 else if(buildTool!=architecture::Select){if(auto b=buildPoint(buildMouseX,buildMouseY)){
   if(buildAnchor){auto p=architecture::plan(buildTool,*buildAnchor,*b,buildLevel,buildMaterial);static std::vector<architecture::Prism> prev;static voxel::Block prevMat=voxel::Air;static int prevType=-1;static size_t prevCount=0;static bool ok=false;
       if(prev!=p.boxes||prevMat!=p.material||prevType!=int(p.type)||prevCount!=architect.pieces.size()){prev=p.boxes;prevMat=p.material;prevType=int(p.type);prevCount=architect.pieces.size();auto msg=architect.message;ok=architect.append(*w.terrain,p,w.player,true);architect.message=msg;}
       for(auto q:p.boxes)buildWire(v,q,ok?Color{.30f,.95f,.62f}:Color{1,.25f,.35f});}
   else box(v,{b->x/16.f,y,b->z/16.f},{.16f,.09f,.16f},{.30f,.95f,.62f});
 }}
}
static float mouseX=-2,mouseY=-2;
static int rosterOffset=0;
static Color uiLight(Color base,bool hot,bool selected=false){
    if(!hot&&!selected)return base;
    float glow=selected?.38f+.38f*eas::pulse(identityClock):.46f;
    return {base.r+.15f*glow,base.g+.38f*glow,base.b+.40f*glow};
}
static Color menuLight(Color base,float x,float y,float w,float h,bool selected=false){
    return uiLight(base,hitBox(mouseX,mouseY,x,y,w,h),selected);
}
static void buildHud(std::vector<Vertex>& v,float aspect){
 Color bg{.035f,.075f,.085f},mint{.64f,.91f,.75f},white{.90f,.94f,.92f},line{.14f,.26f,.25f};
 rect(v,-1,-.62f,2,.38f,bg);
 auto button=[&](const char* label,float x,float y,float w,float h,bool active){rect(v,x,y,w,h,menuLight(line,x,y,w,h,active));float size=std::min(.010f,w*aspect/(6.f*std::max<size_t>(1,strlen(label))));text(v,label,x+.008f,y-.025f,size,aspect,white);};
 for(int i=0;i<architecture::ToolCount;++i)button(architecture::labels[i],-.97f+i*.215f,-.65f,.205f,.10f,!brushMode&&buildTool==i);
 for(int i=0;i<6;++i)button(voxel::names[buildMaterials[i]],-.97f+i*.158f,-.77f,.148f,.10f,buildMaterial==buildMaterials[i]);
 char grid[24],level[24];std::snprintf(grid,sizeof grid,"AJUSTE %.2f M",buildGrid/16.f);std::snprintf(level,sizeof level,"NIVEL %d",buildLevel+1);
 const char* ctrl[]={grid,level,"DESHACER","REHACER","ELIMINAR"};for(int i=0;i<5;++i)button(ctrl[i],.005f+i*.195f,-.77f,.185f,.10f,false);
 text(v,"WASD / Q E ALTURA / CLIC DERECHO GIRAR / F4 SALIR / C CUADRICULA",-.96f,.95f,.008f,aspect,mint);
 if(brushMode){char msg[80];std::snprintf(msg,sizeof msg,"%s %d X %d X %d / %s",brushMode==1?"CONSTRUIR":"DESTRUIR",brushMode==1?brushBuildSize:brushDestroySize,brushMode==1?brushBuildSize:brushDestroySize,brushMode==1?brushBuildSize:brushDestroySize,brushMode==2&&sphereBrush?"ESFERA":"CUBO");centered(v,msg,.87f,.009f,aspect,mint);}
 text(v,stamp?"CLIC COLOCAR / ESC CANCELAR":buildSelected>=0?"CTRL S GUARDAR PIEZA / F11 MODELOS":architect.message.c_str(),-.96f,-.91f,.008f,aspect,mint);
 if(buildAnchor){auto end=buildPoint(buildMouseX,buildMouseY);if(end){char d[64];std::snprintf(d,sizeof d,"%.2f X %.2f M",std::abs(end->x-buildAnchor->x)/16.f,std::abs(end->z-buildAnchor->z)/16.f);centered(v,d,.83f,.012f,aspect,white);}}
}
static void drawCamp(std::vector<Vertex>& v,float time){
 if(!playerCamp.active)return;float x=playerCamp.fire.x+.5f,z=playerCamp.fire.z+.5f,y=float(playerCamp.fire.y);
 if(playerCamp.firePlaced){for(int i=0;i<5;++i){float a=i*6.28318f/5;box(v,{x+.09f*std::cos(a),y+.025f,z+.09f*std::sin(a)},{.48f,.13f,.13f},{.35f,.21f,.12f},a);}
 for(int j=0;j<4;++j){float a=time*2+j*1.57f;float h=.23f+.11f*std::sin(a);box(v,{x+.09f*std::cos(a),y+.12f,z+.09f*std::sin(a)},{.13f,h,.13f},{1,.37f+.09f*j,.09f},a);}
 }x=playerCamp.center.x+.5f;z=playerCamp.center.z+.5f;y=float(playerCamp.center.y);
 if(playerCamp.visible)for(int i=0;i<128;++i){float a=(i+.5f)*6.283185f/128;float dx=std::cos(a)*16,dz=std::sin(a)*16;box(v,{x+dx,y+.025f,z+dz},{.80f,.035f,.045f},{.24f,.88f,.66f},-a-1.570796f);if(i%8==0)box(v,{x+dx,y,z+dz},{.055f,.85f,.055f},{.24f,.88f,.66f});}
}
namespace gameControls {static std::string label(int action);}
#include "ToolWheel.inl"
static void overlayHud(std::vector<Vertex>& v,float aspect){
 Color bg{.035f,.075f,.09f},edge{.20f,.37f,.37f},mint{.61f,.95f,.78f},white{.92f,.94f,.95f};
 if(onlinePanel){
    bool active=onlineGame.active();
    rect(v,-.54f,.34f,1.08f,.68f,bg);
    rect(v,-.54f,.34f,1.08f,.008f,mint);
    centered(v,"ONLINE  /  SERVIDOR ENE",.275f,.012f,aspect,mint);
    centered(v,active?onlineGame.status().c_str():"DIRECCION Y PUERTO UDP",.15f,.008f,aspect,white);
    rect(v,-.49f,.075f,.98f,.12f,!active&&replaceAddress?edge:Color{.017f,.03f,.05f});
    size_t limit=std::max<size_t>(1,size_t(.91f*aspect/.054f));
    auto label=serverAddress.substr(serverAddress.size()>limit?serverAddress.size()-limit:0);
    if(!active&&!replaceAddress)label+="_";
    centered(v,label.c_str(),.047f,.009f,aspect,white);
    rect(v,-.49f,-.092f,.58f,.11f,menuLight(edge,-.49f,-.092f,.58f,.11f));
    rect(v,.11f,-.092f,.38f,.11f,menuLight({.12f,.16f,.21f},.11f,-.092f,.38f,.11f));
    const char* action=active?"DESCONECTAR":"CONECTAR";
    text(v,action,-.20f-float(strlen(action))*3*.009f/aspect,-.116f,.009f,aspect,mint);
    text(v,"CERRAR",.30f-18*.009f/aspect,-.116f,.009f,aspect,white);
    centered(v,"ENTER CONFIRMAR  /  ESC VOLVER",-.247f,.007f,aspect,mint);
    return;
 }
 // EDW chat stays over the game; its command selector never consumes history arrows.
 if(commandOpen||(!chatHistory.messages.empty()&&chatHistory.messages.back().age<9.f)){
  auto panel=[&](float x,float y,float w,float h,Color c,float mat){size_t start=v.size();rect(v,x,y,w,h,c);for(size_t i=start;i<v.size();++i)v[i].material=mat;};
  const float left=-.98f, w=std::min(.91f,1.42f/aspect), topY=.95f, row=.056f, scale=.0062f;
  const size_t cols=std::max<size_t>(12,size_t((w-.045f)*aspect/(6*scale)));
  struct ChatRow{std::string text;bool system;};std::vector<ChatRow> lines;
  for(auto& m:chatHistory.messages){if(!commandOpen&&m.age>=9.f)continue;for(size_t at=0;at<m.text.size();at+=cols)lines.push_back({m.text.substr(at,cols),m.system});}
  size_t count=commandOpen?7:4;size_t skip=commandOpen?std::min(chatHistory.scroll,lines.size()>count?lines.size()-count:0):0;
  size_t rows=std::min(count,lines.size()-skip);
  float input=topY-row*count-.018f;
  if(commandOpen)panel(left,topY,w,row*count+.012f,{.021f,.033f,.052f},-10);
  for(size_t i=0;i<rows;++i){
    auto& l=lines[lines.size()-rows-skip+i];
    float y=topY-.012f-row*i;
    if(!commandOpen)text(v,l.text.c_str(),left+.021f,y-.004f,scale,aspect,{.01f,.015f,.025f});
    text(v,l.text.c_str(),left+.019f,y,scale,aspect,l.system?mint:white);
  }
  if(commandOpen){
   panel(left,input,w,.083f,{.025f,.035f,.063f},-11);
   rect(v,left,input,w,.004f,mint);
   text(v,">",left+.014f,input-.019f,.007f,aspect,mint);
   size_t visible=std::max<size_t>(1,size_t((w-.072f)*aspect/(6*.007f)));
   commandCaret=std::min(commandCaret,commandLine.size());size_t start=commandLine.size()>visible?std::min(commandCaret,commandLine.size()-visible):0;if(commandCaret>=start+visible)start=commandCaret-visible+1;auto tail=commandLine.substr(start,visible);
   text(v,tail.c_str(),left+.05f,input-.019f,.007f,aspect,white);
   float cx=left+.05f+float(commandCaret-start)*6*.007f/aspect;rect(v,cx,input-.019f,.004f,.050f,mint);
   auto opts=commands::suggestAt(commandLine,commandCaret);
   if(!opts.empty()){
    size_t selected=std::min(commandChoice,opts.size()-1),start=selected>=6?selected-5:0,n=std::min<size_t>(6,opts.size()-start);
    float top=input-.088f, sx=left, sw=w;
    panel(sx,top,sw,float(n)*row,{.023f,.023f,.065f},-11);
    for(size_t j=0;j<n;++j){float y=top-j*row;if(start+j==selected)rect(v,sx,y,sw,row-.002f,uiLight({.16f,.10f,.26f},false,true));text(v,opts[start+j].c_str(),sx+.019f,y-.012f,scale,aspect,start+j==selected?mint:white);}
   }
  }
 }

 if(campMenu){rect(v,-.42f,.45f,.84f,.90f,bg);centered(v,"C.A.M.P.",.36f,.019f,aspect,mint);const char* rows[]={ "COLOCAR HOGUERA", "RETIRAR Y GUARDAR",playerCamp.visible?"OCULTAR RADIO":"MOSTRAR RADIO"};for(int i=0;i<3;++i){float y=.14f-i*.18f;rect(v,-.36f,y,.72f,.14f,menuLight(edge,-.36f,y,.72f,.14f));centered(v,rows[i],y-.045f,.010f,aspect,white);}centered(v,playerCamp.active?"RADIO 16 M / ACTIVO":"RADIO 16 M / RETIRADO",-.39f,.009f,aspect,mint);}
 if(!radialPage&&soilMode&&!commandOpen){
    std::string label=soilMode==2?"APLANAR TERRENO":soilMode<0?"CREAR TERRENO":"EXCAVAR";
    centered(v,(label+" / RADIO "+std::to_string(int(soilRadius*100))+" CM").c_str(),.81f,.012f,aspect,mint);
    centered(v,"CLIC IZQ APLICAR / RUEDA RADIO / CLIC DER SALIR",.75f,.007f,aspect,white);
 }
 if(!radialPage&&selectedPlan>=0){centered(v,(std::string("CONSTRUCCION / ")+building::recipes[selectedPlan].name).c_str(),.81f,.012f,aspect,mint);centered(v,selectedPlan==building::Trim?(planValid?"CLIC IZQ COLOCAR / CLIC DER CANCELAR":"APUNTA AL EXTREMO O ESQUINA"):planValid?"CLIC IZQ COLOCAR / R ROTAR / CLIC DER CANCELAR":"BUSCA APOYO LIBRE / R ROTAR / CLIC DER CANCELAR",.69f,.007f,aspect,white);}
 if(!radialPage&&!soilMode&&selectedPlan<0&&aimedPlan>=0&&size_t(aimedPlan)<buildingSite.plans.size()){auto& p=buildingSite.plans[size_t(aimedPlan)];if(!p.complete()){auto r=p.required();std::string a=std::string(building::recipes[p.type].name)+" / TRONCOS "+std::to_string(p.paid[0])+"/"+std::to_string(r[0])+"  PIEDRA "+std::to_string(p.paid[1])+"/"+std::to_string(r[1])+"  FIBRA "+std::to_string(p.paid[2])+"/"+std::to_string(r[2]);centered(v,a.c_str(),.78f,.008f,aspect,mint);centered(v,activeWorld&&activeWorld->terrain->creative?"E CONSTRUIR / Q RETIRAR":"E APORTAR / MANTEN E CONSTRUIR / Q RETIRAR",.70f,.008f,aspect,white);}}

}

#include "Controls.inl"
static void drawRenderPanel(std::vector<Vertex>& v,float aspect){
 if(gameControls::open){gameControls::draw(v,aspect);return;}
 Color bg{.045f,.055f,.09f},edge{.16f,.24f,.30f},mint{.55f,.89f,.80f},white{.9f,.93f,.96f};
 rect(v,-.74f,.83f,1.48f,1.66f,bg);centered(v,"RENDERIZADO Y RENDIMIENTO",.73f,.016f,aspect,mint);
 const char* labels[]={"DISTANCIA TERRENO","RADIO ENTIDADES","DETALLE NPC","FRECUENCIA NPC","EFECTOS","NOMBRES NPC","MINIMAPA"};
 const char* quality[]={"ECO","EQUILIBRADO","ALTO"};const char* rates[]={"BAJA","MEDIA","ALTA"};
 std::string val[]={std::to_string(renderOptions.distance)+" M",std::to_string(renderOptions.entities)+" M",quality[renderOptions.quality],rates[renderOptions.animation],renderOptions.effects?"SI":"NO",renderOptions.labels?"SI":"NO",renderOptions.map?"SI":"NO"};
 for(int i=0;i<7;++i){float y=.55f-i*.165f;rect(v,-.65f,y,1.3f,.13f,edge);text(v,labels[i],-.61f,y-.046f,.009f,aspect,white);
 rect(v,.12f,y-.012f,.085f,.106f,menuLight(bg,.12f,y-.012f,.085f,.106f));rect(v,.535f,y-.012f,.085f,.106f,menuLight(bg,.535f,y-.012f,.085f,.106f));text(v,"-",.15f,y-.041f,.012f,aspect,mint);text(v,"+",.56f,y-.041f,.012f,aspect,mint);text(v,val[i].c_str(),.23f,y-.043f,.008f,aspect,white);}
 rect(v,-.65f,-.68f,.63f,.10f,menuLight(edge,-.65f,-.68f,.63f,.10f));text(v,"CONTROLES",-.49f,-.706f,.010f,aspect,mint);
 rect(v,.02f,-.68f,.63f,.10f,menuLight(edge,.02f,-.68f,.63f,.10f));text(v,"VOLVER",.23f,-.706f,.010f,aspect,mint);
}
static void persistRenderOptions(){if(!renderOptionsFile.empty()){try{std::filesystem::create_directories(renderOptionsFile.parent_path());accounts::replace(renderOptionsFile,clientConfig::save(renderOptions));}catch(...){OutputDebugStringA("EDW: edw-client.toml write failed");}}}
static void capture(HWND hwnd,bool on);
using ECCCommand=std::function<void(HWND)>;
struct Hit{float x,y,w,h;ECCCommand run;int owner=-1;std::function<void(int)> applyColor{};
    std::function<void(int)> scrub{};
    std::function<void(creator::Snapshot&)> tryOn{};
    int colorAt(float px,float py)const{return colorwheel::pick(px,py,x,y,w,h);}
};
static std::vector<Hit> hits;
static bool wheelDragging=false;
static int scrubRow=-1,scrubX=0;
enum class EC{Race,Sex,Eyes,Hair,Iris,Head,Legs,Face,Tattoo,Marks,Skin,Shape,Clothes,Motion,Ears,Horns,Tail,Wings,Back,Items,Body,Voice,Base,Rig,Armor,Lashes,Portrait,Makeup};
static const char* sections[]={"RAZA","SEXO","OJOS","CABELLO","IRIS","CRANEO","PIERNAS","ROSTRO","TATUAJES","MARCAS","TONO DE PIEL","FORMA","ROPA","ANIMACIONES","OREJAS","CUERNOS","COLA","ALAS","MOCHILAS","ACCESORIOS","CUERPO","VOZ","MODELO BASE","TRANSFORMAR","ARMADURA","PESTANAS","ROSTRO","MAQUILLAJE"};
static bool legAdjust=false,showLayers=true,secondaryColor=false;
static size_t layerPage=0;
static constexpr EC chapters[][8]={
    {EC::Race,EC::Base,EC::Sex,EC::Skin,EC::Voice},
    {EC::Shape,EC::Body,EC::Head,EC::Legs,EC::Rig},
    {EC::Portrait,EC::Portrait,EC::Portrait,EC::Portrait,EC::Portrait,EC::Portrait,EC::Hair,EC::Makeup},
    {EC::Eyes,EC::Iris,EC::Lashes,EC::Face,EC::Ears},
    {EC::Tattoo,EC::Marks,EC::Horns,EC::Wings,EC::Tail},
    {EC::Clothes,EC::Armor,EC::Items,EC::Back,EC::Motion}
};
static constexpr const char* chapterNames[]={"ORIGEN","ANATOMIA","ROSTRO","ROSTRO 2","RASGOS","EQUIPO Y ACCION"};
static constexpr int chapterRows[]={5,5,8,5,5,5};
static constexpr const char* portraitPages[]={"CEJAS / PESTANAS","OJOS / IRIS","NARIZ","OREJAS","BOCA","BARBILLA"};
static int portraitPage=0;
static int portraitChannel=0,makeupTab=0;
static bool shadowEdit=false;
static int chapterOf(EC id){
    for(int i=0;i<int(std::size(chapters));++i)for(int j=0;j<chapterRows[i];++j)if(chapters[i][j]==id)return i;
    return 0;
}
static void focusSection(EC id);
static EC section=EC::Skin;
static size_t regionIndex=2,subIndex=0,eccPage=0;
static float panX=0,panY=0;
static bool rotatingECC=false;
static void switchECC(EC id){
    bool keepEye=(section==EC::Eyes||section==EC::Iris)&&(id==EC::Eyes||id==EC::Iris);
    shadowEdit=false;direct.clear();section=id;subIndex=0;layerPanel=false;secondaryColor=false;
    if(id==EC::Head)direct.nativeSelection=gizmo::HeadZone;
    if(!keepEye)layerIndex=0;
    if(workshop::modern)focusSection(id);
    legAdjust=false;
    eccPage=id==EC::Motion?identityLook.motion/8:0;
    if(id==EC::Hair){
        auto ids=creator::instances(modelExtra,false,4);
        eccPage=(ids.empty()?look.hair:lowpoly::hairCount+modelExtra.layers[ids.front()].choice)/8;
    }
}
static size_t splitEyes(size_t index);
static void importPrimary(){
    auto& m=modelExtra.layers;
    for(size_t i=0;i<identity::faceSlots&&m.size()<256;++i)if(identityLook.face[i]){
        m.insert(m.begin(),creator::Layer{true,i,identityLook.face[i]});identityLook.face[i]=0;
    }
    // Adopt legacy standalone irises when a matching socket is available.
    for(size_t i=m.size();i-->0;){
        auto pupil=m[i];if(!pupil.face||pupil.slot!=1)continue;
        for(auto& eye:m)if(eye.face&&!eye.slot&&!eye.iris&&eye.eyePart!=2&&eye.side==pupil.side&&eye.mirror==pupil.mirror&&eye.anchor==pupil.anchor){
            eye.iris=pupil.choice;eye.irisRGB=pupil.customRGB;
            eye.irisPose={std::clamp(pupil.x-eye.x,-4.f,4.f),std::clamp(pupil.y-eye.y,-4.f,4.f),
                std::clamp(pupil.z-eye.z,-4.f,4.f),std::clamp(pupil.rx-eye.rx,-360.f,360.f),
                std::clamp(pupil.ry-eye.ry,-360.f,360.f),std::clamp(pupil.angle-eye.angle,-360.f,360.f),
                std::clamp(pupil.scale/eye.scale,.05f,5.f)};
            m.erase(m.begin()+i);break;
        }
    }
    look.eyes=false;
    for(size_t i=0,n=m.size();i<n&&m.size()<256;++i)
        if(m[i].face&&m[i].slot<2&&!m[i].side)splitEyes(i);
    for(size_t i=0;i<identity::partSlots&&m.size()<256;++i)if(identityLook.part[i]){
        m.insert(m.begin(),creator::Layer{false,i,identityLook.part[i],identityLook.partColor[i]});identityLook.part[i]=0;
    }
}
static Mode creatorReturn=Mode::Menu,priorLibraryReturn=Mode::Menu;

static creator::History history;
static size_t catalogCount=0;

static int animalPreview=-1;

static bool faceFocus=false,previewDrag=false;
static int dragX=0,dragY=0,dragSlider=-1;
static std::filesystem::path appearanceFile;
static std::string saveError;
static void easRecord();
#include "EASAudio.inl"
static bool easLooking=false;
static POINT easRestore{},easAnchor{};
static void stopEasLook(){
    if(!easLooking)return;
    easLooking=false;ClipCursor(nullptr);ShowCursor(TRUE);
    if(GetCapture())ReleaseCapture();
    SetCursorPos(easRestore.x,easRestore.y);
}
static void beginEasLook(HWND hwnd){
    if(easLooking||GetCapture())return;
    auto r=dock::layout.get(dock::Viewport);
    RECT bounds{LONG(r.x*width/1366),LONG((r.y+26)*height/744),
                LONG((r.x+r.w)*width/1366),LONG((r.y+r.h-32)*height/744)};
    POINT origin{};ClientToScreen(hwnd,&origin);
    OffsetRect(&bounds,origin.x,origin.y);
    easAnchor={(bounds.left+bounds.right)/2,(bounds.top+bounds.bottom)/2};
    GetCursorPos(&easRestore);SetCapture(hwnd);easLooking=true;
    eas::camera.keyboard=true;ClipCursor(&bounds);ShowCursor(FALSE);
    SetCursorPos(easAnchor.x,easAnchor.y);
}
static void prepareLab();
static void stopLab();
static void animationWorkspace(bool enable,bool lab=false){
    auto& a=eas::state;
    if(eal::studio()==enable&&(!enable||lab==eal::active))return;
    if(enable&&!lab&&animalPreview>=0){saveError="EAS / SELECCIONA UN HUMANO";return;}
    if(enable&&eal::studio())animationWorkspace(false);
    static eas::Camera labCamera;
    if(eal::active){stopLab();std::swap(eas::camera,labCamera);}
    if(enable&&lab)std::swap(eas::camera,labCamera);

    static float oldYaw,oldPitch;
    if(enable){oldYaw=previewYaw;oldPitch=previewPitch;}
    else{previewYaw=oldYaw;previewPitch=oldPitch;}
    static dock::Layout previous;
    static std::filesystem::path file;
    static bool modern;
    studioAudio::stop();stopEasLook();dock::persist();hits.clear();direct.clear();direct.points.clear();layerPanel=false;
    a.active=enable&&!lab;eal::active=enable&&lab;a.playing=a.scrubbing=false;
    if(enable){
        eas::camera.selected=false;eas::camera.frame(appearance::stature(look));
        previous=dock::layout;file=dock::file;modern=workshop::modern;
        workshop::modern=true;
        dock::file=workshop::root/(lab?"eal-layout.ini":"eas-layout.ini");dock::layout=lab?eal::defaults():eas::defaults();
        std::ifstream in(dock::file);
        if(in)dock::layout.read(in);
        dock::layout.panels[dock::Settings].hidden=true;
        if(dock::layout.full==dock::Settings)dock::layout.full=-1;
        if(lab){prepareLab();return;}
        selectEasClip(identityLook.motion?int(identityLook.motion)-1:a.clip);
        a.tree();
    }else{
        eas::edit.release();
        dock::layout=previous;dock::file=file;workshop::modern=modern;
    }
}

static std::mt19937 creatorRng(std::random_device{}());
static library::Catalog assetLibrary;
namespace gallery {static void inspect(HWND hwnd);static void visit(HWND hwnd);}
static library::View libraryView;
static std::filesystem::path libraryGameDirectory;
static Mode libraryReturn=Mode::Menu;
enum class LibraryAction{Category,Select,Search,Clear,Prev,Next,Refresh,Folder,SourceFolder,CreateModel,Rename,Play,Stop,Close};
struct LibraryHit{float x,y,w,h;LibraryAction action;size_t value;};
static std::vector<LibraryHit> libraryHits;
static library::AudioPreview libraryAudio;
static size_t libraryRevision=0;
static unsigned libraryOpeningScan=0;
static const library::Entry* selectedLibraryEntry(){return libraryView.selected<assetLibrary.entries.size()?&assetLibrary.entries[libraryView.selected]:nullptr;}
static bool librarySound(const library::Entry& e){auto ext=library::lower(library::nameOf(e.path.extension()));return e.preview==library::Preview::Voice||ext==".ogg"||ext==".wav";}
static void playLibrarySound(const library::Entry* e){if(e&&librarySound(*e)){if(e->preview==library::Preview::Voice)libraryAudio.wave(identityCatalog->voices[e->index].sounds[e->slot]);else libraryAudio.play(e->path);}}
static void playLibraryEntry(){playLibrarySound(selectedLibraryEntry());}
static void refreshLibrary(){++libraryRevision;libraryAudio.stop();assetLibrary.refresh(libraryGameDirectory,*identityCatalog);libraryView.update(assetLibrary);libraryHits.clear();}
struct LibraryPrompt{std::wstring caption,value;bool account=false,password=false;};
#include "EternalDialog.inl"
static bool libraryPrompt(HWND owner,std::wstring caption,std::string& name){
    LibraryPrompt data{caption,library::Catalog::utf(name).wstring()};
    if(!promptDialog(owner,data))return false;
    name=library::nameOf(std::filesystem::path(data.value));return true;
}
static void revealResource(std::filesystem::path path,std::string id={}){
    libraryView.query.clear();refreshLibrary();
    for(size_t i=0;i<libraryView.filtered.size();++i){
        auto& e=assetLibrary.entries[libraryView.filtered[i]];
        if(id.empty()?e.path==path:(e.id==id&&!library::Catalog::editable(e))){
            libraryView.page=i/library::View::pageSize;libraryView.select(i);break;
        }
    }
}
static void startLibraryRename(HWND hwnd){
    auto entry=selectedLibraryEntry();if(!entry)return;
    auto e=*entry;libraryAudio.stop();
    bool physical=library::Catalog::editable(e);
    auto name=physical?library::nameOf(e.path.stem()):e.name;
    auto caption=physical?L"Renombrar archivo  |  "+e.path.extension().wstring():std::wstring(L"Renombrar en la biblioteca");
    while(libraryPrompt(hwnd,caption,name)){
        std::filesystem::path dest;
        if(assetLibrary.renameFile(e,name,dest)){revealResource(dest,physical?"":e.id);return;}
        gameNotice(hwnd,library::Catalog::utf(assetLibrary.status).c_str(),L"Renombrar",MB_ICONWARNING);
    }
}
static void closeLibrary(HWND hwnd){libraryAudio.stop();mode=libraryReturn;libraryHits.clear();hits.clear();capture(hwnd,mode==Mode::Playing&&focused&&!inventoryOpen);}
static void openLibrary(HWND hwnd){
    if(mode==Mode::Creator)animationWorkspace(false);
    libraryReturn=mode;
    previewDrag=false;dragSlider=-1;wheelDragging=false;ReleaseCapture();capture(hwnd,false);
    jumpRequest=magicRequest=slashRequest=rollRequest=dodgeRequest=mineHeld=placeRequest=false;mode=Mode::Library;refreshLibrary();
}
static void openFolder(HWND hwnd,const std::filesystem::path& p){
    if(reinterpret_cast<INT_PTR>(ShellExecuteW(hwnd,L"open",p.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
       assetLibrary.status="NO SE PUDO ABRIR LA CARPETA";
}
static void openCreator(HWND hwnd);
static bool readTemplate(const std::filesystem::path& path,creator::Snapshot& model){
    std::ifstream in(path);return creator::readModel(in,model,*identityCatalog);
}
static void modelAction(HWND hwnd,const library::Entry& e,UINT action){
    auto& c=assetLibrary;
    if(action==24){c.status="CONSTRUCCION RETIRADA";return;}
    creator::Snapshot m;
    if(!readTemplate(e.path,m)){c.status="MODELO INVALIDO";return;}
    if(action==20||action==21){
        libraryAudio.stop();openCreator(hwnd);
        if(action==20)modelPath=e.path;
        look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);importPrimary();return;
    }
    if(!activeWorld||!activeWorld->terrain)return;
    auto& w=*activeWorld;auto& t=*w.terrain;
    if(!races::saved(raceList,m.extra.race)){c.status="GUARDA LA RAZA EN ECC ANTES DE CREAR NPC";return;}
    const auto& base=raceList[races::find(raceList,m.extra.race)].model;
    m.look.body=base.look.body;m.extra.body=base.extra.body;m.extra.legs=base.extra.legs;
    for(size_t i=0;i<appearance::MorphCount;++i)m.look.morph[i]=std::clamp(m.look.morph[i],std::max(appearance::low[i],base.look.morph[i]*.95f),std::min(appearance::high[i],base.look.morph[i]*1.05f));
    if(t.mobs.size()>=6){c.status="LIMITE DE NPC";return;}
    float x=w.player.x+std::sin(yaw)*3,z=w.player.z+std::cos(yaw)*3;
    if(!t.surfaceField.inside(x,z,1)){c.status="FUERA DEL MAPA";return;}
    float y=t.floorBelow(x,w.player.y+2,z);
    if(y<=surfaceworld::Terrain::bottom||y>=voxel::Top||w.collides(x,y,z,1.95f)){c.status="BUSCA UN LUGAR DESPEJADO";return;}
    for(auto& npc:t.mobs)if(npc.hp>0&&std::hypot(npc.x-x,npc.z-z)<.7f&&std::abs(npc.y-y)<2){c.status="ESPACIO OCUPADO";return;}
    size_t id=t.mobs.size();t.mobs.push_back({x,y,z,float(id),20,uint8_t(action==23?3:0)});
    customNPCs[id]={library::nameOf(e.path.stem()),std::move(m)};npcVisuals.clear();
    closeLibrary(hwnd);
}
static void exportPiece(HWND hwnd){
    if(buildSelected<0||size_t(buildSelected)>=architect.pieces.size()){architect.message="SELECCIONA UNA PIEZA";return;}
    std::string name="Pieza";
    if(!libraryPrompt(hwnd,L"Guardar en Modelos / Escenario",name))return;
    if(!assetLibrary.validName(name)){architect.message="NOMBRE INVALIDO";return;}
    auto dir=libraryGameDirectory/"assets"/"library"/"modelos";std::error_code ec;
    std::filesystem::create_directories(dir,ec);
    auto dest=dir/library::Catalog::utf(name+".edscene");
    if(ec||std::filesystem::exists(dest,ec)){architect.message="ELIGE OTRO NOMBRE";return;}
    architecture::Editor model;model.pieces.push_back(architect.pieces[buildSelected]);
    auto tmp=dest;tmp+=L".tmp";std::ofstream out(tmp);
    bool ok=model.save(out);out.close();
    architect.message=ok&&out&&MoveFileW(tmp.c_str(),dest.c_str())?"PIEZA GUARDADA EN MODELOS":"ERROR DE GUARDADO";
    buildSelected=-1;
}
static void libraryContext(HWND hwnd,int mx,int my){
    namespace fs=std::filesystem;
    using Cat=library::Catalog;
    auto& c=assetLibrary;
    static fs::path copied;
    static std::string reference;
    float x=2.f*mx/std::max(1u,width)-1.f,y=1.f-2.f*my/std::max(1u,height);
    bool item=false,folderButton=false;
    auto cat=libraryView.category;
    for(auto h:libraryHits)if(x>=h.x&&x<=h.x+h.w&&y<=h.y&&y>=h.y-h.h){
        if(h.action==LibraryAction::Category)cat=library::Category(h.value);
        else if(h.action==LibraryAction::Select){libraryView.select(h.value);item=true;}
        else if(h.action==LibraryAction::SourceFolder)folderButton=true;
        else if(h.action!=LibraryAction::Folder)return;
        break;
    }
    libraryAudio.stop();c.status.clear();
    auto selected=selectedLibraryEntry();
    if(item&&!selected)return;
    library::Entry e{};if(selected)e=*selected;
    bool real=Cat::editable(e);
    if(item)cat=e.category;
    fs::path dir=(item||folderButton)&&real?e.path.parent_path():c.folder(cat);
    if(folderButton&&!real&&!e.path.empty()){openFolder(hwnd,e.path.parent_path());return;}
    POINT pt{mx,my};ClientToScreen(hwnd,&pt);
    std::error_code ec;
    for(;;){
        if(dir!=c.root&&!c.local(dir)){c.status="CARPETA NO DISPONIBLE";return;}
        bool root=dir==c.root,category=dir==c.folder(cat);
        auto menu=CreatePopupMenu();
        auto add=[&](UINT id,const wchar_t* label,bool enabled=true){AppendMenuW(menu,MF_STRING|(enabled?MF_ENABLED:MF_GRAYED),id,label);};
        auto sep=[&](){AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
        auto target=item?e.path:dir;
        add(0,(item?Cat::utf(e.name).wstring():dir.filename().wstring()).c_str(),false);sep();
        add(1,item?L"Abrir vista previa":L"Abrir en el Explorador");
        if(item&&e.path.extension()==".edmodel"&&libraryReturn!=Mode::Creator){
            add(20,L"Editar modelo");add(21,L"Crear variante");
            add(22,L"Crear NPC neutral",libraryReturn==Mode::Playing);
            add(23,L"Crear NPC hostil",libraryReturn==Mode::Playing);
        }
        if(item&&e.path.extension()==".edscene"){
            add(24,L"Colocar en modo construccion",libraryReturn==Mode::Build);
            auto materials=CreatePopupMenu();
            for(size_t i=0;i<6;++i)AppendMenuW(materials,MF_STRING,30+i,Cat::utf(voxel::names[buildMaterials[i]]).c_str());
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(materials),L"Crear variante con material");
        }
        if(!item&&cat==library::Models&&libraryReturn!=Mode::Creator)add(25,L"Nuevo modelo de personaje");
        if(item&&!e.path.empty())add(2,L"Abrir carpeta del archivo");
        if(!item&&category)add(3,L"Ver en F11");
        sep();
        if(item||!root)add(4,item&&!real?L"Copiar referencia":L"Copiar");
        add(5,L"Pegar en esta carpeta",!copied.empty()||!reference.empty());
        if(item||!root)add(6,item?L"Renombrar\tF2":category?L"Renombrar en F11":L"Renombrar carpeta");
        if(!item)add(7,L"Nueva carpeta");
        if(item||!root)add(8,item&&!real?L"Quitar de F11":category?L"Vaciar carpeta de archivos":L"Eliminar a la papelera");
        if(!item&&!c.hidden.empty())add(9,L"Restaurar recursos integrados ocultos");
        if(!item)add(10,L"Abrir papelera de la biblioteca");
        std::vector<fs::path> children;
        if(!item&&!root){
            for(fs::directory_iterator it(dir,ec),end;!ec&&it!=end;it.increment(ec))
                if(it->is_directory(ec)&&c.local(it->path()))children.push_back(it->path());
            if(!children.empty()){
                auto sub=CreatePopupMenu();
                for(size_t i=0;i<children.size();++i)AppendMenuW(sub,MF_STRING,100+i,children[i].filename().c_str());
                AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),L"Administrar subcarpeta");
            }
        }
        UINT id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);
        DestroyMenu(menu);
        if(id>=100&&id-100<children.size()){dir=children[id-100];continue;}
        if(!id)return;
        if(id>=30&&id<36){
            architecture::Piece piece;
            if(!loadScenePiece(e.path,piece)){c.status="PIEZA INVALIDA";return;}
            piece.material=buildMaterials[id-30];
            auto name=library::nameOf(e.path.stem())+" "+voxel::names[piece.material];
            if(!libraryPrompt(hwnd,L"Nombre de la variante",name)||!c.validName(name))return;
            auto dest=e.path.parent_path()/Cat::utf(name+".edscene");
            if(fs::exists(dest,ec)||ec){c.status="ELIGE OTRO NOMBRE";return;}
            architecture::Editor scene;scene.pieces.push_back(std::move(piece));
            auto tmp=dest;tmp+=L".tmp";std::ofstream out(tmp);bool ok=scene.save(out);out.close();
            if(!ok||!out||!MoveFileW(tmp.c_str(),dest.c_str())){c.status="ERROR DE GUARDADO";return;}
            revealResource(dest);return;
        }
        if(id==25){openCreator(hwnd);return;}
        if(id>=20&&id<=24){modelAction(hwnd,e,id);return;}
        if(id==1){if(item){playLibraryEntry();c.status="VISTA PREVIA";}else openFolder(hwnd,dir);return;}
        if(id==2){openFolder(hwnd,e.path.parent_path());return;}
        if(id==3){libraryView.category=cat;libraryView.query.clear();refreshLibrary();return;}
        if(id==4){
            copied.clear();reference.clear();
            if(item&&!real)reference=e.id;else copied=target;
            c.status="COPIADO / CLIC DERECHO EN DESTINO PARA PEGAR";return;
        }
        if(id==5){
            fs::path dest;
            if(!reference.empty()){
                if(!c.customizeCopy(reference,dir,dest))return;
            }else if(!c.paste(copied,dir,dest))return;
            libraryView.category=cat;revealResource(dest);c.status="COPIA CREADA";return;
        }
        if(id==6&&item){startLibraryRename(hwnd);return;}
        if(id==6||id==7){
            auto value=id==7?std::string("Nueva carpeta"):category?c.title(cat):library::nameOf(dir.filename());
            if(!libraryPrompt(hwnd,id==7?L"Nueva carpeta":L"Renombrar carpeta",value))return;
            if(!c.validName(value))return;
            if(id==7){
                if(!fs::create_directory(dir/Cat::utf(value),ec)){c.status="NO SE PUDO CREAR LA CARPETA";return;}
            }else if(category){if(!c.customize("category-"+std::to_string(cat),value))return;}
            else if(!c.moveResource(dir,dir.parent_path()/Cat::utf(value)))return;
        }
        if(id==8){
            auto prompt=item&&!real?L"Quitar de F11 sin borrar el recurso del juego?\n"+Cat::utf(e.name).wstring():
                L"Mover a la papelera de la biblioteca? Incluye todo el contenido de las carpetas.\n"+target.wstring();
            if(gameNotice(hwnd,prompt.c_str(),L"Confirmar",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;
            if(item&&!real){if(!c.customize(e.id,"",true))return;}
            else if(!c.discard(target))return;
        }
        if(id==9&&!c.customize("","",false,true))return;
        if(id==10){fs::create_directories(c.trash(),ec);openFolder(hwnd,c.trash());return;}
        refreshLibrary();return;
    }
}
static void libraryClick(HWND hwnd,int mx,int my){
    float x=2.f*mx/std::max(1u,width)-1.f,y=1.f-2.f*my/std::max(1u,height);
    for(const auto& h:libraryHits){if(x<h.x||x>h.x+h.w||y>h.y||y<h.y-h.h)continue;
        switch(h.action){
        case LibraryAction::Category:libraryAudio.stop();libraryView.category=library::Category(h.value);libraryView.update(assetLibrary);break;
        case LibraryAction::Select:libraryAudio.stop();libraryView.select(h.value);playLibraryEntry();break;
        case LibraryAction::Search:break;
        case LibraryAction::Clear:libraryAudio.stop();libraryView.query.clear();libraryView.update(assetLibrary);break;
        case LibraryAction::Prev:libraryAudio.stop();libraryView.move(-1);break;
        case LibraryAction::Next:libraryAudio.stop();libraryView.move(1);break;
        case LibraryAction::Refresh:refreshLibrary();return;
        case LibraryAction::Folder:openFolder(hwnd,assetLibrary.folder(libraryView.category));break;
        case LibraryAction::SourceFolder:if(libraryView.selected<assetLibrary.entries.size()){
            const auto& p=assetLibrary.entries[libraryView.selected].path;if(!p.empty())openFolder(hwnd,p.parent_path());}break;
        case LibraryAction::CreateModel:openCreator(hwnd);return;
        case LibraryAction::Rename:startLibraryRename(hwnd);return;
        case LibraryAction::Play:playLibraryEntry();return;
        case LibraryAction::Stop:libraryAudio.stop();return;
        case LibraryAction::Close:closeLibrary(hwnd);return;
        }libraryHits.clear();return;
    }
}
static void resetCamera(){previewYaw=panX=panY=0;previewPitch=.03f;previewZoom=2.85f;faceFocus=false;}
static void focusSection(EC id){
    bool close=chapterOf(id)==2||chapterOf(id)==3||id==EC::Head;
    if(close!=faceFocus){resetCamera();faceFocus=close;}
    if(id==EC::Rig||id==EC::Head||id==EC::Body||id==EC::Legs)showLayers=false;
    else if(chapterOf(id)>=2)showLayers=true;
}
static bool hornChoice(size_t choice){
    auto name=library::lower(identityCatalog->parts[9][choice-1].name);
    return name.find("cuern")!=std::string::npos||name.find("horn")!=std::string::npos||name.find("asta ")!=std::string::npos;
}

static void selectInstalled(size_t index){
    if(sewing.installed(index)){
        switchECC(EC::Clothes);
        auto ids=sewing.installedIds();
        layerPage=(modelExtra.layers.size()+size_t(std::find(ids.begin(),ids.end(),index)-ids.begin()))/6;
        direct.selected=index;direct.nativeSelection=20040+index-tailor::Inventory::pickBase;direct.tool=gizmo::Select;layerPanel=showLayers=true;
        dock::layout.show(dock::Inspector);saveError.clear();return;
    }
    if(index>=modelExtra.layers.size())return;
    auto& p=modelExtra.layers[index];
    static constexpr EC faces[]={EC::Eyes,EC::Iris,EC::Face,EC::Face,EC::Tattoo,EC::Marks,EC::Face};
    static constexpr EC parts[]={EC::Clothes,EC::Clothes,EC::Clothes,EC::Clothes,EC::Hair,EC::Ears,EC::Tail,EC::Wings,EC::Items,EC::Items,EC::Items,EC::Back,EC::Items,EC::Items,EC::Items,EC::Items};
    static constexpr int fs[]={0,1,0,1,0,0,2},ps[]={0,1,2,3,0,0,0,0,0,1,2,0,3,4,5,6};
    bool horn=!p.face&&p.slot==9&&hornChoice(p.choice);
    bool legModel=!p.face&&p.slot==1&&mpm::alternative(*identityCatalog,p.choice);
    bool armor=!p.face&&identity::armor(identityCatalog->parts[p.slot][p.choice-1]);
    switchECC(p.eyePart==2?EC::Lashes:armor?EC::Armor:legModel?EC::Legs:p.face?faces[p.slot]:horn?EC::Horns:parts[p.slot]);
    subIndex=armor?identity::armorSocket(p.slot,identityCatalog->parts[p.slot][p.choice-1]):p.face?fs[p.slot]:horn?0:ps[p.slot];
    auto eligible=[&](size_t c){
        if(!p.face&&identity::armor(identityCatalog->parts[p.slot][c-1])!=armor)return false;
        if(armor)return identity::armorSocket(p.slot,identityCatalog->parts[p.slot][c-1])==subIndex;
        if(!p.face&&p.slot==1)return mpm::alternative(*identityCatalog,c)==legModel;
        return p.face||p.slot!=9||hornChoice(c)==horn;
    };
    layerIndex=workshop::ordinal(modelExtra,index,eligible);
    if(p.face&&!p.slot){
        layerIndex=0;
        for(size_t k=0;k<index;++k){
            auto& item=modelExtra.layers[k];
            if(item.face&&!item.slot&&(item.eyePart==2)==(p.eyePart==2))++layerIndex;
        }
    }
    size_t position=0;
    for(size_t i=1;i<p.choice;++i)if(eligible(i))++position;
    direct.selected=index;layerPage=index/6;eccPage=(position+(!p.face&&p.slot==4?lowpoly::hairCount+1:0))/8;layerPanel=true;dock::layout.show(dock::Inspector);
}
static void remember();
static size_t splitEyes(size_t index){
    auto& p=modelExtra.layers[index];
    if(p.side||!p.face||p.slot>1||modelExtra.layers.size()>=256)return index;
    // Bake the old paired offsets into each new transform.
    p.y=std::clamp(p.y+modelExtra.eyeY*.01f,-4.f,4.f);
    p.scale=std::clamp(p.scale*(1.f+modelExtra.eyeSize*.08f),.05f,5.f);
    auto other=p;p.side=-1;other.side=1;
    for(auto piece:{&p,&other}){
        float pivot=piece->side*.0558f,a=piece->angle*.01745329252f;
        piece->x=std::clamp(piece->x+piece->side*modelExtra.eyeGap*.008f+pivot*(piece->scale*std::cos(a)-1),-4.f,4.f);
        piece->y=std::clamp(piece->y+pivot*piece->scale*std::sin(a),-4.f,4.f);
    }
    modelExtra.layers.push_back(other);return modelExtra.layers.size()-1;
}
static void selectViewportPiece(size_t id){
    bool iris=editableHit(id)&&(id&irisHit);
    if(editableHit(id)){
        auto index=id%256;auto& eye=modelExtra.layers[index];
        if(eye.face&&eye.slot<2&&!eye.side){
            remember();auto right=splitEyes(index);
            if(id&rightHit)index=right;
        }
        id=index;
    }
    auto oldZoom=previewZoom,oldX=panX,oldY=panY,oldPitch=previewPitch,oldYaw=previewYaw;
    bool close=faceFocus;
    if(gizmo::native(id)){
        using namespace gizmo;
        if(gizmo::panel(id)>=0){
            switchECC((id==HeadZone||id==FaceZone||id==ScalpZone)?EC::Head:id==TorsoZone?EC::Body:EC::Rig);
            regionIndex=id<=LeftLegZone?id-HeadZone+1:2;
        }else if(id==LidZone||id==EarInkZone){
            switchECC(EC::Portrait);portraitPage=id==LidZone?1:3;portraitChannel=0;
            shadowEdit=true;
        }else if(id==HairZone||id==ClothZone||id==LinerZone){
            switchECC(id==HairZone?EC::Hair:id==ClothZone?EC::Clothes:EC::Makeup);
            if(id==LinerZone)makeupTab=0;
        }else{
            switchECC(EC::Portrait);
            portraitPage=id<=LashZone?0:id<=IrisZone?1:id==NoseZone?2:id==EarZone?3:id==MouthZone?4:5;
            portraitChannel=id==LashZone||id==IrisZone?1:0;
        }
        direct.nativeSelection=id;
        dock::layout.show(dock::Inspector);saveError.clear();
    }else{selectInstalled(id);if(iris)section=EC::Iris;}
    hits.clear();
    previewZoom=oldZoom;panX=oldX;panY=oldY;previewPitch=oldPitch;previewYaw=oldYaw;faceFocus=close;
}
static void pageECC(int d){
    size_t count=(catalogCount+7)/8;
    if(count)eccPage=(eccPage+count+d)%count;
    hits.clear();
}
namespace atelier {static bool save();static void resetUndo();}
static creator::Snapshot editorSnapshot(){
    return {look,identityLook,modelExtra,std::vector<int>(sewing.worn.begin(),sewing.worn.end())};
}
static void remember(){history.record(editorSnapshot());}
static void restoreHistory(bool redo){
    direct.clear();layerPanel=false;
    auto current=editorSnapshot();
    if(redo?history.redo(current):history.undo(current)){look=current.look;identityLook=current.identity;modelExtra=current.extra;
        if(current.wornHistory.size()==sewing.worn.size()&&!std::equal(sewing.worn.begin(),sewing.worn.end(),current.wornHistory.begin())){
            std::copy(current.wornHistory.begin(),current.wornHistory.end(),sewing.worn.begin());
            saveError=atelier::save()?"":"ERROR AL GUARDAR SASTRERIA";
        }
        PlaySoundA(nullptr,nullptr,0);}
}
static void openCreator(HWND hwnd){direct.tool=gizmo::Select;if(mode==Mode::Library&&libraryReturn==Mode::Creator){closeLibrary(hwnd);return;}animalPreview=-1;libraryAudio.stop();mineHeld=placeRequest=false;inventoryOpen=false;previousLook=look;previousIdentity=identityLook;modelExtra=playerExtra;modelPath.clear();layerIndex=0;importPrimary();history.clear();creatorReturn=mode;priorLibraryReturn=libraryReturn;mode=Mode::Creator;capture(hwnd,false);switchECC(workshop::modern?EC::Race:EC::Skin);regionIndex=2;resetCamera();layerPage=0;showLayers=true;saveError.clear();}
static bool saveLook(){
    auto temp=appearanceFile;temp+=L".tmp";
    {std::ofstream f(temp,std::ios::trunc);if(!creator::writeModel(f,{look,identityLook,playerExtra}))return false;f.close();if(!f)return false;}
    return MoveFileExW(temp.c_str(),appearanceFile.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
// Armor and clothing can share a model bank while occupying different sockets.
static constexpr int armorStart=32;
static int gearSocket(int id){
    if(!adventure::gear(id))return -1;
    int bank=adventure::gearSlot(id),variant=adventure::gearVariant(id);
    if(bank==16)return variant<=3?16:-1;
    if(!identityCatalog||size_t(variant)>identityCatalog->parts[bank].size())return -1;
    auto socket=identity::armorSocket(bank,identityCatalog->parts[bank][variant-1]);
    return socket==identity::ArmorSocketCount?bank:armorStart+int(socket);
}
static int layerGear(const creator::Layer& l){
    if(l.face||l.slot>=16||!l.choice||l.choice>512)return 0;
    return adventure::gearId(int(l.slot),int(l.choice),int(l.tint%9));
}
static int wornGear(int socket){
    if(socket==16)return look.cloth?adventure::gearId(16,int(look.cloth),int(look.clothColor)):0;
    for(auto it=playerExtra.layers.rbegin();it!=playerExtra.layers.rend();++it){
        int id=layerGear(*it);if(id&&gearSocket(id)==socket)return id;
    }
    for(int n=0;n<16;++n)if(identityLook.part[n]){
        int id=adventure::gearId(n,int(identityLook.part[n]),int(identityLook.partColor[n])%9);
        if(gearSocket(id)==socket)return id;
    }
    return 0;
}
static void detachGear(int id){
    if(adventure::gearSlot(id)==16){look.cloth=0;return;}
    auto& layers=playerExtra.layers;
    for(size_t i=layers.size();i>0;--i)if(layerGear(layers[i-1])==id){
        layers.erase(layers.begin()+i-1);return;
    }
    identityLook.part[adventure::gearSlot(id)]=0;
}
static bool equipClothing(int id){
    using namespace adventure;
    int socket=gearSocket(id);
    if(socket<0||!activeWorld||!activeWorld->terrain)return false;
    auto trial=bag;int old=wornGear(socket);
    if(!trial.replaceClothing(id,old))return false;
    std::vector<int> removeIds;
    if(old)removeIds.push_back(old);
    auto displace=[&](int n){if(int prior=wornGear(n)){removeIds.push_back(prior);trial.collect(prior);}};
    if(socket==16){for(int n=0;n<4;++n)displace(n);}
    else if(socket<4)displace(16);
    if(socket!=16&&playerExtra.layers.size()>=256&&!std::any_of(playerExtra.layers.begin(),playerExtra.layers.end(),[&](auto& l){
        return std::find(removeIds.begin(),removeIds.end(),layerGear(l))!=removeIds.end();
    })){rpgNotice="LIMITE DE PIEZAS";return false;}
    trial.syncStorage(*activeWorld->terrain);
    for(auto [key,qty]:trial.equipment)if(qty>0){
        int idx=trial.storageIndex(key);
        if(idx<0||!trial.loadAt(idx/Bag::BagSize).fits()){rpgNotice="SIN ESPACIO PARA LA ROPA";return false;}
    }
    bag=std::move(trial);
    for(int prior:removeIds)detachGear(prior);
    if(socket==16){look.cloth=gearVariant(id);look.clothColor=gearColor(id)%8;}
    else playerExtra.layers.push_back(creator::Layer{false,size_t(gearSlot(id)),size_t(gearVariant(id)),size_t(gearColor(id))});
    for(auto& h:bag.hot)if(h==id&&!bag.equipment.contains(id))h=0;
    rpgDirty=true;rpgNotice=saveLook()?"EQUIPO COLOCADO":"ERROR AL GUARDAR EQUIPO";return true;
}
static int rpgGear(int slot){
    if(slot>=100&&slot<100+items::SlotCount)return bag.rpgItems.worn[slot-100];
    return wornGear(slot);
}
static bool acceptsGear(int target,int id){
    return target>=100?items::accepts(target-100,id):target==gearSocket(id);
}
static void rpgClose(HWND hwnd,bool all=false){
    if(!all&&creativeShelf){creativeShelf=false;bagHits.clear();return;}
    if(!all&&floatingBag.open){floatingBag.close();rpgDragKind=rpgDragIndex=-1;bagHits.clear();return;}
    if(!all&&rpgPage!=0){rpgPage=0;bagHits.clear();return;}
    inventoryOpen=false;resetRpg();capture(hwnd,true);
}
static std::pair<int,int> rpgAt(int x,int y){float a=2.f*x/std::max(1u,width)-1.f,b=1.f-2.f*y/std::max(1u,height);
    for(auto it=bagHits.rbegin();it!=bagHits.rend();++it)if(a>=it->x&&a<=it->x+it->w&&b<=it->y&&b>=it->y-it->h)return {it->type,it->value};return {-1,-1};
}
static int rpgSource(int kind,int index){if(kind==1&&bag.validStorage(index))return bag.storage[index];if(kind==2&&index>=0&&index<adventure::Bag::Slots)return bag.hot[index];if(kind==3)return rpgGear(index);return 0;}
static bool rpgMove(int kind,int index){
    int id=rpgSource(rpgDragKind,rpgDragIndex);if(!id)return false;
    if(kind==3){if(!acceptsGear(index,id)){rpgNotice="PRENDA INCOMPATIBLE";return false;}if(index>=100){if(!bag.rpgItems.equip(index-100,id))return false;for(auto& h:bag.hot)if(h==id)h=0;rpgNotice="RELIQUIA EQUIPADA";return true;}return equipClothing(id);}
    if(kind==1&&bag.validStorage(index)){
       if(rpgDragKind==1){
           if(bag.swapStorage(rpgDragIndex,index))return true;
           rpgNotice="SIN CAPACIDAD / PESO O VOLUMEN";return false;
       }
       if(rpgDragKind==3&&(!bag.room(id,1)||bag.storage[index]||!(bag.loadAt(index/adventure::Bag::BagSize)+adventure::physical(id)).fits())){
           rpgNotice="BUSCA ESPACIO EN OTRA BOLSA";return false;
       }
       if(rpgDragKind==2){int src=bag.storageIndex(id);if(src>=0&&bag.swapStorage(src,index)){bag.hot[rpgDragIndex]=0;return true;}}
       if(rpgDragKind==3&&rpgDragIndex>=100){if(!bag.rpgItems.unequip(rpgDragIndex-100))return false;if(!bag.storage[index])bag.storage[index]=id;return true;}
       if(rpgDragKind==3&&adventure::gear(id)){detachGear(id);bag.collect(id);if(!bag.storage[index])bag.storage[index]=id;saveLook();return true;}
    }
    if(kind==2&&index>=0&&index<adventure::Bag::Slots){if(rpgDragKind==3)return false;if(rpgDragKind==2)std::swap(bag.hot[index],bag.hot[rpgDragIndex]);else if(rpgDragKind==1)bag.equipShortcut(index,id);else return false;return true;}
    return false;
}
static void rpgDown(int x,int y){spatial::cursor(x,y);rpgMouseX=x;rpgMouseY=y;auto [k,i]=rpgAt(x,y);dragStartX=x;dragStartY=y;rpgPressed=true;rpgPressKind=k;rpgPressIndex=i;
    if(k==6&&i==1){floatingBag.start(rpg::FloatingBag::localX(x,width),rpg::FloatingBag::localY(y,height));return;}
    if(k>=1&&k<=3&&rpgDragKind<0&&rpgSource(k,i)){rpgDragKind=k;rpgDragIndex=i;}
}
static void creativePick(int id){
    if(!activeWorld||!activeWorld->terrain||spectator)return;
    auto& t=*activeWorld->terrain;if(!t.creative)return;
    bool ok=true;
    if(adventure::block(id)&&t.smooth){rpgNotice="SOLO EN TERRENO VOXEL";return;}
    if(id==adventure::Campfire&&t.smooth){rpgNotice="SOLO EN TERRENO VOXEL";return;}
    if(items::get(id)){
        int serial=bag.rpgItems.serial;
        ok=bag.grantRpg(t,id,id==items::Arrow?16:1);
        if(ok&&bag.rpgItems.serial>serial)id=items::InstanceBase+serial*items::Count+items::index(id);
    }else if(adventure::gear(id)){
        ok=bag.room(id,1);if(ok)bag.collect(id);
    }else if(adventure::Bag::tool(id))bag.missingTools&=~(1<<(id-adventure::Pick));
    else if(id==adventure::Berries){ok=bag.room(id,1);if(ok)++t.food;}
    else if(id==adventure::Campfire)t.campfireAvailable=true;
    if(ok){
        bag.syncStorage(t);
        if(id!=items::Yen&&bag.usable(t,id))bag.equipShortcut(bag.selected,id);
        rpgNotice=adventure::name(id);rpgDirty=true;
    }else rpgNotice="SIN ESPACIO O LIMITE";
}
static bool quickEquip(int id){
    if(adventure::gear(id)){
        if(!equipClothing(id))return false;
        int slot=gearSocket(id);gearPage=slot>=armorStart?int(slot-armorStart)/8:slot>=8?1:0;
        return true;
    }
    for(int n=0;n<items::SlotCount;++n)if(items::accepts(n,id)&&(!bag.rpgItems.worn[n]||!n)){
        if(!bag.rpgItems.equip(n,id))return false;
        for(auto& h:bag.hot)if(h==id)h=0;
        rpgNotice="RELIQUIA EQUIPADA";return true;
    }
    rpgNotice="NO EQUIPABLE O SIN RANURA";return false;
}
static void rpgUp(HWND hwnd,int x,int y){spatial::cursor(x,y);
    if(!rpgPressed)return;rpgPressed=false;if(floatingBag.dragging){floatingBag.dragging=false;return;}auto [k,i]=rpgAt(x,y);
    if(k==10&&rpgPressKind==10){gearPage=1-gearPage;bagHits.clear();return;}
    if((rpgPressKind==1||rpgPressKind==2)&&rpgDragKind==rpgPressKind&&rpgDragIndex==rpgPressIndex){
        int id=rpgSource(rpgDragKind,rpgDragIndex);
        auto now=GetTickCount64();
        bool click=k==rpgPressKind&&i==rpgPressIndex&&std::hypot(x-dragStartX,y-dragStartY)<7;
        if(id&&(k==9||(click&&id==lastPicked&&now-lastPickTime<=GetDoubleClickTime()))){
            if(quickEquip(id))rpgDirty=true;
            lastPicked=0;rpgDragKind=rpgDragIndex=-1;return;
        }
        lastPicked=click?id:0;lastPickTime=now;
    }else lastPicked=0;
    if(k==8&&rpgPressKind==8&&i==rpgPressIndex){bag.select(i);rpgNotice.clear();return;}
    if(k==7&&rpgPressKind==7&&i==rpgPressIndex){
        if(i==-1){creativeShelf=!creativeShelf;floatingBag.close();creativePage=0;}
        else if(i<0)creativePage=std::max(0,creativePage+(i==-2?-1:1));
        else creativePick(i);
        bagHits.clear();rpgDragKind=rpgDragIndex=-1;return;
    }
    if(floatingBag.open&&rpgPressKind==1&&rpgDragKind==1&&rpgPressIndex==rpgDragIndex&&
       (k<0||k==6)&&std::hypot(x-dragStartX,y-dragStartY)>6){
        float px=rpg::FloatingBag::localX(x,width)-floatingBag.x,py=rpg::FloatingBag::localY(y,height)-floatingBag.y;
        if(px<0||py<0||px>rpg::FloatingBag::Width||py>rpg::FloatingBag::Height){
            pendingDrop=rpgSource(1,rpgDragIndex);rpgDragKind=rpgDragIndex=-1;return;
        }
    }
    if(k==6&&rpgPressKind==6&&i==2){floatingBag.close();bagHits.clear();rpgDragKind=rpgDragIndex=-1;return;}
    if(k==0&&rpgPressKind==0){if(i==-1){rpgClose(hwnd);return;}if(i==1){floatingBag.open=!floatingBag.open;rpgPage=0;bagHits.clear();return;}if(i>=0&&i<=6){floatingBag.close();rpgPage=i;bagHits.clear();return;}rpgNotice="EN DESARROLLO";return;}
    if(k==5&&rpgPressKind==5&&i==rpgPressIndex){
        if(i==10){meditateRequest=true;rpgClose(hwnd,true);return;}
        bool ok=playerRpg.allocate(i/2,i%2?-1:1);
        if(ok){rpgDirty=true;rpgNotice="ATRIBUTOS ACTUALIZADOS";}
        else rpgNotice="SIN PUNTOS / VALOR MINIMO";return;
    }
    if(k==4&&rpgPressKind==4){if(i==bag.backpacks&&bag.addBackpack()){rpgBag=i;rpgDirty=true;}else if(i<bag.backpacks)rpgBag=i;bagHits.clear();return;}
    if(k>=1&&k<=3&&rpgDragKind>=0&&(k!=rpgDragKind||i!=rpgDragIndex)){if(rpgMove(k,i)){rpgDirty=true;rpgNotice.clear();}rpgDragKind=rpgDragIndex=-1;return;}
    if(k<0){rpgDragKind=rpgDragIndex=-1;}
}
static void rpgRight(int x,int y){spatial::cursor(x,y);auto [k,i]=rpgAt(x,y);int id=rpgSource(k,i);
    if(k==3&&id&&!bag.room(id,1)){rpgNotice="BOLSA LLENA";return;}
    if(k==1&&adventure::gear(id))quickEquip(id);
    else if(k==1&&items::get(id)){for(int slot=0;slot<items::SlotCount;++slot){if(items::accepts(slot,id)&&(!bag.rpgItems.worn[slot]||slot==0)){if(bag.rpgItems.equip(slot,id)){for(auto& h:bag.hot)if(h==id)h=0;rpgNotice="RELIQUIA EQUIPADA";}break;}}}
    else if(k==3&&i>=100){if(bag.rpgItems.unequip(i-100))rpgNotice="RELIQUIA GUARDADA";}
    else if(k==3&&adventure::gear(id)){detachGear(id);bag.collect(id);saveLook();rpgNotice="PRENDA GUARDADA";}
    else if(k==2){bag.hot[i]=0;}
    rpgDirty=true;rpgDragKind=rpgDragIndex=-1;
}
// Layout coordinates match the supplied 1672x941 reference artwork.
static float rpgX(float x){return x/836.f-1.f;}static float rpgY(float y){return 1.f-y/470.5f;}
static void rpgRect(std::vector<Vertex>& v,float x,float y,float w,float h,Color c){rect(v,rpgX(x),rpgY(y),w/836.f,h/470.5f,c);}
static void rpgText(std::vector<Vertex>& v,const std::string& s,float x,float y,float px,float aspect,Color c={.88f,.92f,1.f}){
    text(v,s.c_str(),rpgX(x),rpgY(y),px/470.5f,aspect,c);
}
static void rpgValue(std::vector<Vertex>& v,float x,float y,float w,float h,const std::string& s,float aspect){
    float px=std::min(3.6f,w*aspect*470.5f/(836.f*6.f*std::max<size_t>(1,s.size()))*.85f);
    rpgText(v,s,x+8,y+(h-px*7)*.5f,px,aspect);
}
static void rpgHit(float x,float y,float w,float h,int type,int val){bagHits.push_back({rpgX(x),rpgY(y),w/836.f,h/470.5f,type,val});}
static void rpgImage(std::vector<Vertex>& v,int page){
    float mat=-1.f-float(page);
    Vertex a{-1,1,0,0,0,.94f,1,mat},b{1,1,0,1,0,.94f,1,mat},c{1,-1,0,1,1,.94f,1,mat},d{-1,-1,0,0,1,.94f,1,mat};
    v.insert(v.end(),{a,b,c,a,c,d});
}
static void statusIcon(std::vector<Vertex>& v,status::Id id,float x,float y,float w,float h){
    int cell=commands::atlasCells[id];if(!statusArtReady){rect(v,x,y,w,h,status::definitions[id].group==status::Group::Buff?Color{.2f,.85f,.55f}:Color{.87f,.25f,.37f});return;}
    float u=(cell%5*96+.5f)/1280.f, vv=(cell/5*96+.5f)/720.f, u2=(cell%5*96+95.5f)/1280.f,v2=(cell/5*96+95.5f)/720.f;
    Vertex a{x,y,0,u,vv,1,1,-9},b{x+w,y,0,u2,vv,1,1,-9},c{x+w,y-h,0,u2,v2,1,1,-9},d{x,y-h,0,u,v2,1,1,-9};v.insert(v.end(),{a,b,c,a,c,d});
}
static void statusList(std::vector<Vertex>& v,const status::State& st,float x,float y,float aspect){
    int count=0;for(int i=0;i<status::Count;++i)if(st.has(status::Id(i)))++count;
    constexpr int cols=7;float h=.069f,w=h/aspect;int n=0;for(int i=0;i<status::Count;++i)if(st.has(status::Id(i))){int row=n/cols,col=n%cols,items=std::min(cols,count-row*cols);float sx=x+(col-items*.5f)*w,sy=y+row*(h+.008f);
      statusIcon(v,status::Id(i),sx,sy,w,h);
      if(st.effects[i].stacks>1){char stack[8];std::snprintf(stack,sizeof stack,"%d",st.effects[i].stacks);text(v,stack,sx+w*.70f,sy-h*.70f,.006f,aspect,{1,1,1});}++n;}
}
static void rpgPortrait(std::vector<Vertex>& v,const lowpoly::Catalog& catalog,bool account=false,size_t body=0,float aspect=1){
    static World portrait;static AvatarCache cache;portrait.player={0,0,0};portrait.facing=0.f;
    static std::vector<Vertex> mesh;mesh.clear();
    auto appearanceCopy=look;
    if(account){appearanceCopy.body=body;appearanceCopy.cloth=0;}
    auto portraitIdentity=identityLook;
    if(account)portraitIdentity.part.fill(0);
    renderAvatar(mesh,portrait,false,catalog,appearanceCopy,portraitIdentity,cache,true,nullptr,0,nullptr,adventure::Empty,adventure::Empty,true,account?nullptr:&playerExtra,0,account?nullptr:&sewing,false,!account);
    if(mesh.empty())return;float minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;for(auto& p:mesh){minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);}
    float scale=std::min(385.f/std::max(.01f,maxX-minX),490.f/std::max(.01f,maxY-minY));static std::vector<size_t> order;order.clear();for(size_t i=0;i+2<mesh.size();i+=3)order.push_back(i);
    std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return mesh[a].z+mesh[a+1].z+mesh[a+2].z<mesh[b].z+mesh[b+1].z+mesh[b+2].z;});
    if(account)scale=std::min(.52f*aspect/std::max(.01f,maxX-minX),.80f/std::max(.01f,maxY-minY));
    for(auto i:order)for(size_t j=0;j<3;++j){auto p=mesh[i+j];
        if(account){p.x=-.37f+(p.x-(minX+maxX)*.5f)*scale/aspect;p.y=-.46f+(p.y-minY)*scale;}
        else{p.x=rpgX(804+(p.x-(minX+maxX)*.5f)*scale);p.y=rpgY(664-(p.y-minY)*scale);}p.z=0;p.ui=1;if(!(p.material>=4096&&p.material<8192)&&p.material!=1223.f&&p.material!=1224.f&&(p.material<1230||p.material>1240)&&(p.material<1300||p.material>=1430)&&(p.material<1450||(p.material>1520&&(p.material<1800||p.material>=1930))))p.material=0;v.push_back(p);}
}
static void drawRpg(std::vector<Vertex>& v,const World& world,const lowpoly::Catalog& catalog,float aspect,bool art){
    const size_t firstVertex=v.size();
    auto& t=*world.terrain;bag.syncStorage(t);rpgBag=std::clamp(rpgBag,0,bag.backpacks-1);bagHits.clear();
    const Color navy{.018f,.033f,.085f},gold{1.f,.72f,.24f},light{.82f,.87f,1.f},vio{.56f,.30f,.94f};
    if(rpgPage&&art)rpgImage(v,rpgPage);else if(rpgPage){rpgRect(v,0,0,1672,941,navy);rpgText(v,rpgPage==0?"PERSONAJE":rpgPage==1?"MOCHILA RPG":"ESTADISTICAS",620,22,7,aspect);rpgText(v,"X",1195,23,6,aspect);}
    auto stats=bag.rpgItems.stats(playerRpg.stats());
    auto number=[](float n){char str[32];std::snprintf(str,sizeof str,"%.2f",n);return std::string(str);};
    auto block=[&](float x,float y,float w,float h,const std::string& label,int k,int i,bool active=false){rpgRect(v,x,y,w,h,active?gold:vio);rpgRect(v,x+2,y+2,w-4,h-4,navy);rpgValue(v,x+4,y,w-8,h,label,aspect);rpgHit(x,y,w,h,k,i);};
    auto item=[&](int id,float x,float y,float w,float h,int k,int i){
       if(id){if(k==3)rpgRect(v,x+3,y+3,w-6,h-6,navy);float size=std::min(w,h)*.70f;itemIcon(v,id,rpgX(x+(w-size)*.5f),rpgY(y+(h-size)*.5f),size/836.f,size/470.5f);}
       if(rpgDragKind==k&&rpgDragIndex==i){rpgRect(v,x,y,w,3,gold);rpgRect(v,x,y+h-3,w,3,gold);}
       rpgHit(x,y,w,h,k,i);
    };
    if(!t.creative||spectator)creativeShelf=false;
    if(creativeShelf){
#include "CreativeShelf.inl"
    }else if(rpgPage==0){
#include "CharacterInventory.inl"
    }else{
       rpgHit(1179,10,90,70,0,-1);const char* tabs[]={"FISICO","CHI KUNG","RECURSOS","ELEMENTAL","AVANZADO"};for(int i=0;i<5;++i){if(!art)block(180+i*263.f,91,251,65,tabs[i],0,i+2,rpgPage==i+2);else rpgHit(180+i*263.f,91,251,65,0,i+2);}if(!art)block(312,746,320,84,"PERSONAJE",0,0);rpgHit(312,746,320,84,0,0);rpgHit(640,746,330,84,0,rpgPage);
       auto rows=[&](float x,float y,float w,float step,std::initializer_list<float> list){
           int j=0;for(float n:list)rpgValue(v,x,y+step*j++,w,std::min(step-2,40.f),number(n),aspect);
       };
       if(rpgPage==2){
          rows(611,246,120,49,{adventure::meleeDamage(bag.right(t))+stats.damage-1,100,100,stats.attack,stats.accuracy,stats.attackSpeed,stats.range,stats.defense,stats.physicalResist});
          rows(1214,228,115,32.5f,{stats.criticalRate,stats.criticalDamage,100,stats.dodge,stats.dodgeRate,100});
          rows(1214,494,115,35.6f,{stats.block,stats.blockRate,100,stats.parry,stats.penetration,stats.penetration>0?100.f:0.f,100});
       }else if(rpgPage==3){
          rows(687,268,118,58,{stats.chiDamage,stats.chiDamage>0?100.f:0.f,100,stats.chiAttack,stats.chiAttack>0?100.f:0.f,100,stats.chiDefense,stats.chiResist});
          rows(1215,288,112,60,{stats.chiCriticalRate,stats.chiCriticalDamage,100});
          rows(1215,515,112,65,{stats.chiDodge,stats.chiDodgeRate,100});
       }else if(rpgPage==4){
          rows(695,266,112,54.5f,{stats.healthMax,stats.lifeRegen,stats.chiMax,stats.chiRegen,stats.staminaMax,stats.staminaRegen,rpg::SpiritualCore::RageMax,0});
          rows(1216,279,112,62,{rpg::SpiritualCore::RagePower,rpg::SpiritualCore::RageResist,rpg::SpiritualCore::RageDuration});rows(1216,504,112,61,{stats.lifeSteal,stats.movePercent,0});
          rpgRect(v,458,367,228,43,navy);rpgText(v,"ENERGIA CHI MAX.",464,379,3,aspect);
          rpgRect(v,458,422,228,43,navy);rpgText(v,"REGEN. ENERGIA CHI",464,434,2.7f,aspect);
       }else if(rpgPage==5){
          rows(686,266,114,59.5f,{0,0,0,0,0,0,0});rows(1216,267,111,59.5f,{stats.elementResist,0,0,0,0,0,0});
       }else if(rpgPage==6){
          rows(654,268,110,64,{stats.bowDamage,stats.bowCriticalRate,stats.bowCriticalDamage,100,0,0});rows(1225,268,110,64,{0,stats.knockbackResist,0,0,0,0});
       }
       if(!art)rpgText(v,"ESTADISTICAS BASE / MODIFICADORES RPG",75,700,3,aspect);
       for(int i=0;i<9;++i)rpgHit(20+i*182,825,176,67,0,100);
    }
    if(floatingBag.open&&rpgPage==0){
       float bx=floatingBag.x,by=floatingBag.y,bw=rpg::FloatingBag::Width,bh=rpg::FloatingBag::Height;
       rpgRect(v,bx+7,by+9,bw,bh,{.006f,.009f,.023f});rpgRect(v,bx,by,bw,bh,vio);rpgRect(v,bx+3,by+3,bw-6,bh-6,navy);
       rpgHit(bx,by,bw,bh,6,0); // Opaque window intercepts clicks over the character panel.
       rpgRect(v,bx+4,by+4,bw-8,52,{.09f,.08f,.23f});auto load=bag.loadAt(rpgBag);
       rpgText(v,"BOLSA "+std::to_string(rpgBag+1),bx+18,by+19,3.5f,aspect,gold);
       rpgValue(v,bx+185,by+12,358,37,number(load.kg)+"/24 KG  "+number(load.litres)+"/36 L",aspect);
       rpgHit(bx,by,bw-55,54,6,1);block(bx+bw-50,by+8,42,40,"X",6,2,true);
       for(int i=0;i<5;++i){std::string label=i<bag.backpacks?"BOLSA "+std::to_string(i+1):i==bag.backpacks?"+ BOLSA":"---";block(bx+12+i*119,by+65,113,33,label,4,i,i==rpgBag);}
       for(int i=0;i<18;++i){int idx=rpgBag*18+i,id=bag.storage[idx];float x=bx+12+(i/9)*300,y=by+110+(i%9)*49;
          rpgRect(v,x,y,294,45,rpgDragKind==1&&rpgDragIndex==idx?gold:vio);rpgRect(v,x+2,y+2,290,41,navy);
          if(id){itemIcon(v,id,rpgX(x+6),rpgY(y+5),34/836.f,34/470.5f);std::string name=adventure::name(id);if(adventure::gear(id))name+=" "+std::to_string(adventure::gearVariant(id));if(auto def=items::get(id)){rpgText(v,name,x+43,y+4,std::min(2.5f,191.f*aspect*470.5f/(836.f*6.f*std::max<size_t>(1,name.size()))),aspect,rarityColor(id));rpgText(v,items::rarityName(def->rarity),x+43,y+25,2.f,aspect,rarityColor(id));}else rpgValue(v,x+40,y,191,43,name,aspect);
             std::string count=(adventure::gear(id)||items::get(id))?std::to_string(bag.units(t,id)):t.creative&&adventure::block(id)?"INF":number(float(adventure::count(t,id)));rpgValue(v,x+230,y,61,43,count,aspect);}
          rpgHit(x,y,294,45,1,idx);
       }
       for(int i=0;i<9;++i){float x=bx+12+i*66;block(x,by+563,61,57,"",2,i);item(bag.hot[i],x,by+563,61,57,2,i);rpgText(v,std::to_string(i+1),x+3,by+565,2.1f,aspect);}
       std::string detail="ARRASTRA FUERA PARA SOLTAR / "+gameControls::label('U')+" EN MANO";
       if(rpgDragKind>=0){
           int selected=rpgSource(rpgDragKind,rpgDragIndex);auto unit=adventure::physical(selected);
           detail=unit.kg?number(unit.kg)+" KG / "+number(unit.litres)+" L POR UNIDAD":
                  selected==adventure::Magic?"HABILIDAD / SIN PESO":"RESERVA DE CONSTRUCCION";
       }
       rpgText(v,detail,bx+16,by+633,2.65f,aspect,light);
    }
    if(rpgDragKind>=0){int id=rpgSource(rpgDragKind,rpgDragIndex);if(id){// Selected item is kept across backpack tabs.
        if(rpgPressed&&!floatingBag.dragging){float x=rpg::FloatingBag::localX(rpgMouseX,width),y=rpg::FloatingBag::localY(rpgMouseY,height);itemIcon(v,id,rpgX(x-18),rpgY(y-18),38/836.f,38/470.5f);}
        auto cls=adventure::classify(id);
        rpgRect(v,24,906,1624,34,navy);
        rpgText(v,cls.label()+(cls.transferable()?"":" / INTRANSFERIBLE"),586,914,2.3f,aspect,light);rpgText(v,std::string("SELECCION: ")+adventure::name(id),38,914,2.5f,aspect,gold);
        if(auto def=items::get(id)){std::string detail=items::rarityName(def->rarity);if(id>=items::InstanceBase)detail+=" / #"+std::to_string((id-items::InstanceBase)/items::Count);switch(def->kind){case items::Kind::Health:detail+=" / VIDA +"+std::to_string(def->power);break;case items::Kind::Chi:detail+=" / CHI +"+std::to_string(def->power);break;case items::Kind::Stamina:detail+=" / ESTAMINA +"+std::to_string(def->power);break;case items::Kind::Ring:detail+=" / CRITICO Y CHI";break;case items::Kind::Rune:detail+=" / DANO Y REGEN CHI";break;case items::Kind::Talisman:detail+=" / DEFENSA Y RESIST.";break;default:detail+=" / OBJETO RPG";break;}rpgText(v,detail,1130,914,2.3f,aspect,rarityColor(id));}}}
    if(rpgDragKind<0&&!rpgNotice.empty()){rpgRect(v,610,910,465,27,navy);rpgText(v,rpgNotice,620,912,3,aspect,gold);}
    // Scale art, text, item sprites and hit rectangles together around screen center.
    for(size_t i=firstVertex;i<v.size();++i){v[i].x*=rpg::FloatingBag::Scale;v[i].y*=rpg::FloatingBag::Scale;}
    auto [hoverX,hoverY]=spatial::local(mouseX,mouseY);
    for(auto& hit:bagHits){hit.x*=rpg::FloatingBag::Scale;hit.y*=rpg::FloatingBag::Scale;hit.w*=rpg::FloatingBag::Scale;hit.h*=rpg::FloatingBag::Scale;
        if((hit.type==6&&hit.value==0)||(hit.type==9&&rpgDragKind<0))continue;
        bool active=(rpgPressed&&hit.type==rpgPressKind&&hit.value==rpgPressIndex)||
            (hit.type==4&&hit.value==rpgBag)||(hit.type==0&&hit.value==rpgPage);
        if(!active&&!hitBox(hoverX,hoverY,hit.x,hit.y,hit.w,hit.h))continue;
        auto c=active?shade(gold,.65f+.35f*eas::pulse(identityClock)):Color{.41f,1,.92f};
        rect(v,hit.x,hit.y,hit.w,.005f,c);rect(v,hit.x,hit.y-hit.h+.005f,hit.w,.005f,c);
        rect(v,hit.x,hit.y,.003f,hit.h,c);rect(v,hit.x+hit.w-.003f,hit.y,.003f,hit.h,c);
    }
}
static void finishCreator(HWND hwnd,bool save,bool variant=false){
    if(save&&animalPreview>=0){saveError="MODELO ANIMAL BASE / SOLO VISTA";return;}
    auto dest=modelPath;
    if(save){
        bool fresh=dest.empty()||variant;
        if(fresh){
            std::string name=dest.empty()?"Nuevo modelo":library::nameOf(dest.stem())+" variante";
            if(!libraryPrompt(hwnd,L"Guardar modelo en F11 / Modelos",name))return;
            if(!assetLibrary.validName(name)){saveError="NOMBRE INVALIDO";return;}
            auto dir=libraryGameDirectory/"assets"/"library"/"modelos";std::error_code ec;
            std::filesystem::create_directories(dir,ec);dest=dir/library::Catalog::utf(name+".edmodel");
            if(ec||std::filesystem::exists(dest,ec)){saveError="ELIGE OTRO NOMBRE";return;}
        }
        auto temp=dest;temp+=L".tmp";
        std::ofstream out(temp);
        bool ok=creator::writeModel(out,{look,identityLook,modelExtra});out.close();
        if(!ok||!out||!MoveFileExW(temp.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH|(fresh?0:MOVEFILE_REPLACE_EXISTING))){saveError="NO SE PUDO GUARDAR";return;}
    }
    animationWorkspace(false);
    look=previousLook;identityLook=previousIdentity;modelExtra={};modelPath.clear();
    PlaySoundA(nullptr,nullptr,0);
    previewDrag=false;dragSlider=-1;wheelDragging=false;ReleaseCapture();
    mode=creatorReturn;libraryReturn=priorLibraryReturn;
    if(save&&mode!=Mode::Library){libraryReturn=mode;mode=Mode::Library;}
    if(mode==Mode::Library){if(save){libraryView.category=library::Models;revealResource(dest);}else refreshLibrary();}
    capture(hwnd,mode==Mode::Playing);
    hits.clear();
}
static bool raceReadOnly=false;
static bool saveRaces(races::List next){
    if(raceReadOnly||next.size()>4096){saveError="CATALOGO NO DISPONIBLE";return false;}
    auto file=libraryGameDirectory/"races.edw",tmp=libraryGameDirectory/"races.edw.tmp";
    std::ofstream out(tmp);bool ok=races::write(out,next);out.close();
    if(!ok||!out||!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        saveError="ERROR AL GUARDAR RAZAS";return false;
    }
    raceList=std::move(next);if(activeWorld&&activeWorld->terrain){reconcileRaceActors(*activeWorld->terrain);rpgDirty=true;}return true;
}
static void loadRaces(){
    raceList=races::defaults();
    auto path=libraryGameDirectory/"races.edw";
    if(std::filesystem::exists(path)){
        std::ifstream file(path);raceReadOnly=!races::read(file,raceList,*identityCatalog);return;
    }
    // One-time migration. A deleted race must not come back from old templates.
    std::error_code ec;
    auto dir=libraryGameDirectory/"assets"/"library"/"modelos";
    for(std::filesystem::recursive_directory_iterator it(dir,std::filesystem::directory_options::skip_permission_denied,ec),end;!ec&&it!=end;it.increment(ec)){
        if(it->path().extension()!=".edmodel")continue;
        creator::Snapshot m;
        if(readTemplate(it->path(),m)&&!m.extra.race.empty()&&races::find(raceList,m.extra.race)==raceList.size())
            raceList.push_back({std::move(m),true});
    }
    saveRaces(raceList);
}
static void changeRace(HWND hwnd,int op){
    auto next=raceList;
    size_t i=races::find(next,modelExtra.race);
    std::string name=modelExtra.race;
    if(op==0||op==1){
        if(op==0&&i<next.size())name.clear();
        if(!libraryPrompt(hwnd,op?L"Renombrar raza":L"Guardar como nueva raza",name))return;
        if(!assetLibrary.validName(name)){saveError="NOMBRE INVALIDO";return;}
        size_t other=races::find(next,name);
        if(other<next.size()&&(!op||other!=i)){saveError="RAZA EXISTENTE";return;}
    }
    if(op==0){i=next.size();next.push_back({{look,identityLook,modelExtra},true});}
    else if(i==next.size())return;
    if(op==3){
        if(gameNotice(hwnd,L"Eliminar la raza del catalogo? Tus modelos guardados se conservan.",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
        next.erase(next.begin()+i);name.clear();
    }else{
        if(op==2)next[i]={{look,identityLook,modelExtra},true};
        next[i].model.extra.race=name;
    }
    if(saveRaces(std::move(next))){
        remember();modelExtra.race=name;eccPage=i/8;saveError=op==3?"RAZA ELIMINADA":"RAZA GUARDADA";
    }
}
static void applyCharacter(HWND hwnd){
    if(animalPreview>=0){saveError="SOLO PERSONAJES";return;}
    auto backup=playerExtra;playerExtra=modelExtra;
    auto previewMotion=identityLook.motion;identityLook.motion=0;
    if(!saveLook()){playerExtra=std::move(backup);identityLook.motion=previewMotion;saveError="ERROR AL APLICAR";return;}
    previousLook=look;previousIdentity=identityLook;playerAvatarCache={};
    if(creatorReturn==Mode::Library)creatorReturn=priorLibraryReturn;
    finishCreator(hwnd,false);
}
static bool inECC(float x,float y){
    auto r=dock::layout.get(dock::Viewport);float px=(x+1)*683,py=(1-y)*372;
    return !r.folded&&dock::layout.at(px,py)==dock::Viewport&&py>=r.y+26&&py<r.y+r.h-32;
}
static size_t viewportTarget(float x,float y){
    auto inverse=XMMatrixInverse(nullptr,XMLoadFloat4x4(&direct.vp));
    auto unproject=[&](float z){
        XMFLOAT3 p;XMStoreFloat3(&p,XMVector3TransformCoord(XMVectorSet(x,y,z,1),inverse));
        return Vec{p.x,p.y,p.z};
    };
    auto origin=unproject(0);
    size_t index=0;Vec bary{};
    auto id=gizmo::pick(direct.points,direct.ranges,origin,lowpoly::unit(blank::sub(unproject(1),origin)),&direct.eyes,&index,&bary);
    if(id==gizmo::IrisZone&&gizmo::hidden(modelExtra,id))id=gizmo::WhiteZone;
    if(id==gizmo::WhiteZone&&gizmo::hidden(modelExtra,id))return gizmo::none;
    if(!gizmo::native(id))return id;
    auto it=std::lower_bound(direct.samples.begin(),direct.samples.end(),index,[](const auto& item,size_t key){return item.first<key;});
    if(it==direct.samples.end()||it->first!=index)return id;
    auto& t=*it->face;
    bool skin=id==gizmo::HeadZone||id==gizmo::FaceZone||id==gizmo::SocketL||id==gizmo::SocketR;
    if(skin||id==gizmo::EarZone||id==gizmo::MouthZone||id==gizmo::NoseZone||id==gizmo::ChinZone){
        if(t.feature==portrait::Oral)return id;
        if((id==gizmo::EarZone||skin)&&portraitInk.size()==2048*2048&&index+2<direct.texels.size()){
            auto* uv=direct.texels.data()+index;
            int u=int((uv[0].u*bary.x+uv[1].u*bary.y+uv[2].u*bary.z)/32);
            int v=int((uv[0].v*bary.x+uv[1].v*bary.y+uv[2].v*bary.z)/32);
            if(portraitInk[std::clamp(v,0,2047)*2048+std::clamp(u,0,2047)]){
                if(id==gizmo::EarZone&&modelExtra.facial.earLines&&modelExtra.facial.opacity[portrait::Style::EarInk])return gizmo::EarInkZone;
                if(skin&&modelExtra.facial.linerStrength)return gizmo::LinerZone;
            }
        }
        if(id!=gizmo::EarZone){
            auto rest=edw::anatomy::rest(t.bone,blank::add(blank::mul(t.points[0],bary.x),blank::add(blank::mul(t.points[1],bary.y),blank::mul(t.points[2],bary.z))));
            for(auto part:{gizmo::NoseZone,gizmo::MouthZone,gizmo::ChinZone})if(gizmo::mask(part,rest,look.body)>.5f)return part;
            return gizmo::byPanel[edw::lowpoly::panelIndex(edw::lowpoly::panelKey(t.bone,rest,look.body))];
        }
    }
    return id;
}
static void lightViewport(std::vector<Vertex>& v){
    if(direct.points.empty()||direct.trial||eal::studio()||animalPreview>=0)return;
    size_t hover=!direct.dragging&&inECC(mouseX,mouseY)?viewportTarget(mouseX,mouseY):gizmo::none;
    size_t selected=direct.nativeSelection;
    if(layerPanel&&direct.selected!=gizmo::none){
        selected=direct.selected;
        if(selected<modelExtra.layers.size()&&section==EC::Iris&&modelExtra.layers[selected].iris)selected+=irisHit;
    }
    if(hover==gizmo::none&&selected==gizmo::none)return;
    float pulse=.34f+.16f*std::sin(identityClock*6.28f);
    auto glow=[&](size_t id){return (id<1024?id&~rightHit:id)==selected?pulse:id==hover?(selected==gizmo::none?.26f:.11f):0.f;};
    for(auto& r:direct.ranges){
        if(r.last>direct.points.size())continue;
        float strength=glow(r.id);
        if(r.id==gizmo::WhiteZone){
            // Encode separate iris and white strengths on their shared surface.
            float iris=glow(gizmo::IrisZone);
            if(iris>0||strength>0)strength=1+std::round(strength*255)*256+std::round(iris*255);
        }
        if(strength>0)for(size_t j=r.first;j<r.last;++j)v[direct.base+j].ui=-strength;
    }
    for(auto& sample:direct.samples){
        auto id=sample.target;
        auto& t=*sample.face;
        if(id==gizmo::EarZone||id==gizmo::LidZone){
            float line=glow(id==gizmo::EarZone?gizmo::EarInkZone:gizmo::LidZone);
            if(line>0)for(int i=0;i<3;++i)v[direct.base+sample.first+i].ui=-1-line;
            continue;
        }
        bool skin=id==gizmo::HeadZone||id==gizmo::FaceZone||id==gizmo::SocketL||id==gizmo::SocketR;
        if(t.feature==portrait::Oral||!(skin||id==gizmo::NoseZone||id==gizmo::ChinZone||id==gizmo::MouthZone))continue;
        for(int i=0;i<3;++i){
            auto& a=v[direct.base+sample.first+i];
            auto bind=anatomy::rest(t.bone,t.points[i]);
            float value=0;
            for(auto z:{gizmo::HeadZone,gizmo::NoseZone,gizmo::MouthZone,gizmo::ChinZone})
                value=std::max(value,glow(z==gizmo::HeadZone&&skin?id:size_t(z))*gizmo::mask(z,bind,look.body));
            if(skin&&glow(gizmo::LinerZone)>0)value=1+glow(gizmo::LinerZone);
            a.ui=-value;
        }
    }
}
static void endDock(){
    if(dock::layout.drag>=0){dock::layout.drag=-1;dock::persist();}
}
static void tryAvatar(std::vector<Vertex>& v,const World& mannequin,const lowpoly::Catalog& catalog){
    direct.base=v.size();direct.trial=false;
    if(!direct.dragging&&dock::layout.at((mouseX+1)*683,(1-mouseY)*372)==dock::Inspector){
        for(auto& hit:hits)if(hit.owner==dock::Inspector&&hit.tryOn&&mouseX>=hit.x&&mouseX<=hit.x+hit.w&&mouseY<=hit.y&&mouseY>=hit.y-hit.h){
            creator::Snapshot sample{look,identityLook,modelExtra};hit.tryOn(sample);
            direct.trial=true;
            renderAvatar(v,mannequin,false,catalog,sample.look,sample.identity,playerAvatarCache,true,nullptr,0,nullptr,adventure::Empty,adventure::Empty,true,&sample.extra);
            return;
        }
    }
    direct.samples.clear();direct.eyes.clear();
    direct.collecting=workshop::modern&&!eal::studio();
    avatar(v,mannequin,false,catalog,true);
    direct.collecting=false;
    if(eal::studio())return;
    direct.texels.resize(v.size()-direct.base);
    for(auto& sample:direct.samples)for(int j=0;j<3;++j){
        auto& a=v[direct.base+sample.first+j];
        direct.texels[sample.first+j]={uint16_t(std::clamp(a.fabricU,0.f,1.f)*65535),uint16_t(std::clamp(a.fabricV,0.f,1.f)*65535)};
    }
    direct.points.reserve(v.size()-direct.base);
    for(size_t i=direct.base;i<v.size();++i)direct.points.push_back({v[i].x,v[i].y,v[i].z});
}
static void removeFeature(size_t index,bool iris){
    if(index>=modelExtra.layers.size())return;
    auto& item=modelExtra.layers[index];
    if(iris&&!item.slot&&!item.iris)return;
    if(iris&&item.iris&&item.eyePart!=3){item.iris=0;item.irisPose=creator::Layer{}.irisPose;return;}
    if(!iris&&item.eyePart==1&&item.iris){item.eyePart=3;return;}
    modelExtra.layers.erase(modelExtra.layers.begin()+index);
}
static void eraseSelected(){
    if(gizmo::native(direct.nativeSelection)&&(direct.nativeSelection<20040||direct.nativeSelection>=20046)&&!direct.dragging){
        remember();auto id=direct.nativeSelection;
        if(id==gizmo::LidZone)modelExtra.facial.opacity[portrait::Style::LidInk]=0;
        else if(id==gizmo::EarInkZone)modelExtra.facial.earLines=false;
        else if(id==gizmo::LinerZone)modelExtra.facial.linerStrength=0;
        else if(id==gizmo::EarZone)modelExtra.facial.type[portrait::EarKind]=4;
        else if(id==gizmo::HairZone)look.hair=0;
        else if(id==gizmo::ClothZone)look.cloth=0;
        else gizmo::setHidden(modelExtra,id,true);
        direct.clear();direct.points.clear();hits.clear();saveError="ZONA QUITADA / CTRL Z";return;
    }
    if(layerPanel&&animalPreview<0&&sewing.installed(direct.selected)){
        remember();modelExtra.zones.erase(direct.nativeSelection);sewing.detach(direct.selected);
        saveError=atelier::save()?"PRENDA RETIRADA / CTRL Z":"ERROR AL GUARDAR SASTRERIA";
        layerPanel=false;direct.clear();direct.points.clear();hits.clear();return;
    }
    if(!layerPanel||direct.selected>=modelExtra.layers.size()||direct.dragging||animalPreview>=0)return;
    remember();removeFeature(direct.selected,section==EC::Iris);
    layerPanel=false;direct.clear();direct.points.clear();hits.clear();saveError="PIEZA ELIMINADA / CTRL Z";
}
#include "EASInput.inl"
#include "AssetScene.inl"
#define EDW_LIENZO_WINDOW
#include "Lienzo.h"
static void labRigFile(HWND hwnd,bool save);
static void creatorClick(HWND hwnd,int mx,int my){
    float x=2.f*mx/std::max(1u,width)-1.f,y=1.f-2.f*my/std::max(1u,height);
    float px=(x+1)*683,py=(1-y)*372;auto& layout=dock::layout;
    int i=layout.at(px,py);
    if(eal::studio())eas::camera.keyboard=i==dock::Viewport;
    if(i>=0){
        auto r=layout.get(i);layout.raise(i);
        if(py<r.y+26){
            float right=r.x+r.w-px;
            if(right<24){layout.panels[i].hidden=true;layout.full=-1;}
            else if(right<48)layout.toggleFull(i);
            else if(right<72){layout.full=-1;layout.panels[i].folded=!r.folded;}
            else{layout.begin(i,px,py,false);SetCapture(hwnd);}
            dock::persist();hits.clear();return;
        }
        if(px>r.x+r.w-15&&py>r.y+r.h-15&&layout.full<0){
            layout.begin(i,px,py,true);SetCapture(hwnd);return;
        }
    }
    if(eal::active&&i==dock::Parts){
        int card=labCard(px,py);
        if(card>=0){labDrag=card;SetCapture(hwnd);return;}
    }
    if(eal::active&&i==dock::Library&&eas::edit.left!=1&&py>layout.get(i).y+60&&eal::selected>=0)labPick(-1);
    if(eas::state.active&&i==dock::Parts){
        auto r=layout.get(i);
        float u=(px-r.x)*756/r.w,v=(py-r.y-26)*193/(r.h-26);
        if(u>=106&&u<=742&&v>=40&&v<=188){
            if(easTimelineDown(hwnd,u,v))return;
            eas::state.seek(eas::edit.at(eas::state.cursor(px,r))*easDuration(),easDuration());
            eas::state.scrubbing=true;SetCapture(hwnd);return;
        }
    }
    for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->owner==i&&x>=it->x&&x<=it->x+it->w&&y<=it->y&&y>=it->y-it->h){
        if(it->scrub){
            remember();scrubRow=int(std::distance(it,hits.rend()))-1;scrubX=mx;SetCapture(hwnd);return;
        }
        if(it->applyColor){
            int c=it->colorAt(x,y);
            if(c<0)continue;
            remember();wheelDragging=true;SetCapture(hwnd);saveError.clear();it->applyColor(c);return;
        }
        auto fn=it->run;hits.clear();saveError.clear();fn(hwnd);return;
    }
    if(inECC(x,y)){
        if(eal::active){
            if(labHandleDown(hwnd,px,py))return;
            if(eal::hot==-1&&eal::rigged){
                if(eal::selected>=0)labPick(-1);
                easViewportDown(hwnd,px,py);
            }else labPick(eal::hot);
            return;
        }
        if(eas::state.active){easViewportDown(hwnd,px,py);return;}
        if(animalPreview<0&&!direct.trial){
            if(gizmo::transforms(direct.tool)&&(gizmo::native(direct.nativeSelection)||(layerPanel&&direct.selected<modelExtra.layers.size()))){
                float best=81;const gizmo::Handle* handle=nullptr;
                for(auto& h:direct.handles){
                    float d=gizmo::distance2(h,px,py);
                    if(d<best){best=d;handle=&h;}
                }
                if(handle){
                    auto target=*handle;
                    if(gizmo::native(direct.nativeSelection)){
                        remember();direct.handle=target;direct.x=px;direct.y=py;direct.dragging=true;
                        direct.before=modelExtra.zones[direct.nativeSelection];SetCapture(hwnd);return;
                    }
                    if(target.owner!=gizmo::none&&(target.owner%256!=direct.selected||(target.owner&rightHit)||(!modelExtra.layers[direct.selected].side&&modelExtra.layers[direct.selected].face&&modelExtra.layers[direct.selected].slot<2))){
                        auto tool=direct.tool;selectViewportPiece(target.owner);direct.tool=tool;
                    }
                    direct.handle=target;direct.x=px;direct.y=py;direct.cx=target.cx;direct.cy=target.cy;
                    direct.iris=section==EC::Iris&&modelExtra.layers[direct.selected].iris;
                    direct.other=eyeMirror?otherEye(direct.selected):gizmo::none;
                    if(direct.other!=gizmo::none)direct.otherInitial=modelExtra.layers[direct.other];
                    direct.lastAngle=std::atan2(py-direct.cy,px-direct.cx);direct.angle=0;
                    direct.initial=modelExtra.layers[direct.selected];direct.dragging=true;
                    remember();SetCapture(hwnd);return;
                }
            }
            if(!direct.points.empty()){
                auto id=viewportTarget(x,y);
                if(gizmo::native(id)||editableHit(id)||sewing.installed(id)){
                    if(gizmo::native(id)||direct.tool==gizmo::Select){
                        direct.pendingPick=id;direct.pickGesture=true;direct.pickX=mx;direct.pickY=my;
                    }else{selectViewportPiece(id);return;}
                }
            }
        }
        previewDrag=true;rotatingECC=false;dragX=mx;dragY=my;SetCapture(hwnd);}
}
static void capture(HWND hwnd,bool on){
    if(!on){cancelHands();placeRequest=false;rollRequest=dodgeRequest=magicRequest=slashRequest=false;leftAimHeld=rightAimHeld=mineHeld=placeHeld=false;leftAimPulse=rightAimPulse=0;}
    if(on==captured)return;captured=on;
    if(on){RECT r;GetClientRect(hwnd,&r);POINT a{r.left,r.top},b{r.right,r.bottom};ClientToScreen(hwnd,&a);ClientToScreen(hwnd,&b);RECT clip{a.x,a.y,b.x,b.y};ClipCursor(&clip);SetCapture(hwnd);ShowCursor(FALSE);SetCursorPos((a.x+b.x)/2,(a.y+b.y)/2);}
    else{ClipCursor(nullptr);ReleaseCapture();ShowCursor(TRUE);}
}
#include "MainMenu.inl"
#include "OnlineHud.inl"
static void closeOnline(HWND hwnd,bool confirm){
    if(confirm){
        if(!onlineGame.active()&&serverAddress.empty())return;
        if(mode==Mode::Menu){
            titleScreen::endpoint=serverAddress;titleScreen::chosen.clear();mode=Mode::Playing;
        }else commandPending=onlineGame.active()?"/online leave":"/online join "+serverAddress;
    }
    onlinePanel=commandOpen=false;
    std::fill(std::begin(keys),std::end(keys),false);
    capture(hwnd,mode==Mode::Playing&&activeWorld);
}
#include "TailorStudio.inl"
namespace atelier {static void resetUndo(){undo.clear();}}
static LRESULT CALLBACK wnd(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(gameControls::route(msg,wp,lp))return 0;
    if(easLooking){
        if(msg==WM_MOUSEMOVE){
            POINT p{};GetCursorPos(&p);
            if(p.x!=easAnchor.x||p.y!=easAnchor.y){
                eas::camera.rotate(float(p.x-easAnchor.x),float(p.y-easAnchor.y));
                SetCursorPos(easAnchor.x,easAnchor.y);
            }
            return 0;
        }
        if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP)return 0;
        if(msg==WM_RBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||
           msg==WM_DESTROY||msg==WM_KILLFOCUS||msg==WM_SIZE||msg==WM_MOVE)stopEasLook();
    }
    if(msg==WM_MOUSEMOVE&&mode==Mode::Tailor){
        mouseX=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f;
        mouseY=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height);
    }
    if(mode==Mode::Tailor&&atelier::input(hwnd,msg,wp,lp))return 0;
    switch(msg){
    case WM_DROPFILES:{
        auto files=reinterpret_cast<HDROP>(wp);
        if(mode==Mode::Creator&&!eas::state.active&&!eal::active&&section==EC::Portrait&&portraitPage==1&&
           !modelExtra.chibi&&lowpoly::femaleBody(look.body)){
            wchar_t path[32768]{};
            if(DragQueryFileW(files,0,path,32768)&&_wcsicmp(std::filesystem::path(path).extension().c_str(),L".png")==0)
                pendingIris=path;
            else saveError="SELECCIONA UN PNG";
            DragFinish(files);
        }else if(mode==Mode::Creator)easFiles(files);else DragFinish(files);
        return 0;
    }
    case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lp);info->ptMinTrackSize.x=900;info->ptMinTrackSize.y=600;return 0;}
    case WM_SIZE:minimized=wp==SIZE_MINIMIZED;if(!minimized){width=LOWORD(lp);height=HIWORD(lp);if(captured){capture(hwnd,false);capture(hwnd,true);}}return 0;
    case WM_SETFOCUS:focused=true;if(mode==Mode::Playing&&!inventoryOpen&&!mapOpen&&!commandOpen&&!onlinePanel&&!radialPage&&!campMenu)capture(hwnd,true);return 0;
    case WM_KILLFOCUS:rightAltHeld=false;onlinePanel=commandOpen=false;radialPage=campMenu=0;if(mode==Mode::Creator){previewDrag=false;dragSlider=-1;wheelDragging=false;ReleaseCapture();}focused=false;std::fill(std::begin(keys),std::end(keys),false);jumpRequest=magicRequest=slashRequest=rollRequest=dodgeRequest=mineHeld=placeRequest=false;if(mode==Mode::Playing||mode==Mode::Build){if(activeWorld){activeWorld->leftAttack.cancel();activeWorld->rightAttack.cancel();}buildRotating=false;buildAnchor.reset();buildEvents.clear();ReleaseCapture();}capture(hwnd,false);return 0;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:{
        bool fresh=(lp&(1LL<<30))==0;
        if(fresh)libraryOpeningScan=0;
        if(fresh&&wp==VK_F9&&mode==Mode::Playing&&!commandOpen&&!onlinePanel){efeNativeRequested=!efeNativeRequested;return 0;}
        if(onlinePanel){
            if(fresh&&(wp==VK_RETURN||wp==VK_ESCAPE||wp==VK_F2))closeOnline(hwnd,wp==VK_RETURN);
            else if(wp=='A'&&(GetKeyState(VK_CONTROL)&0x8000))replaceAddress=true;
            return 0;
        }
        if(mode==Mode::Menu){
            if(msg==WM_SYSKEYDOWN)return DefWindowProcW(hwnd,msg,wp,lp);
            if(fresh)titleScreen::key(hwnd,wp);
            return 0;
        }
        // Handle before radial menus consume function keys. Preserve editor rename shortcuts.
        if(fresh&&wp==VK_F2&&!commandOpen&&(mode==Mode::Playing||
            mode==Mode::Build||(mode==Mode::Paused&&!renderPanel))){
            if(titleScreen::user.empty()){
                gameNotice(hwnd,L"Inicia sesion en Menu principal > Cuenta.",L"EDW",MB_OK);
                return 0;
            }
            if(inventoryOpen)rpgClose(hwnd,true);
            if(mode!=Mode::Build)mode=Mode::Playing;
            radialPage=campMenu=0;mapOpen=false;buildRotating=false;
            onlinePanel=commandOpen=replaceAddress=true;
            std::fill(std::begin(keys),std::end(keys),false);
            capture(hwnd,false);return 0;
        }
        bool extended=(lp&(1LL<<24))!=0;
        if(graphics::rightAlt(unsigned(wp),extended)){rightAltHeld=true;keys[VK_CONTROL]=keys[VK_LCONTROL]=keys[VK_RCONTROL]=false;
            if(fresh&&mode==Mode::Playing&&!inventoryOpen&&!commandOpen&&!radialPage&&!campMenu){cancelHands();capture(hwnd,!captured);}return 0;}

        if(rightAltHeld&&(wp==VK_CONTROL||wp==VK_LCONTROL||wp==VK_RCONTROL))return 0;
        if(wp<256)keys[wp]=true;
        if(!fresh&&commandOpen){if(wp==VK_LEFT&&commandCaret){--commandCaret;commandChoice=0;}else if(wp==VK_RIGHT&&commandCaret<commandLine.size()){++commandCaret;commandChoice=0;}else if(wp==VK_DELETE&&commandCaret<commandLine.size()){commandLine.erase(commandCaret,1);chatHistory.edit();commandChoice=0;}return 0;}
        if(fresh){
            if(inventoryOpen&&mode==Mode::Playing){if(wp==VK_ESCAPE||wp=='I'){rpgClose(hwnd,wp=='I');return 0;}if(wp!=VK_F5&&wp!=VK_INSERT&&wp!=VK_F11&&wp!=VK_F3)return 0;}
            if(commandOpen){if(wp==VK_LEFT){if(commandCaret)--commandCaret;commandChoice=0;}else if(wp==VK_RIGHT){commandCaret=std::min(commandLine.size(),commandCaret+1);commandChoice=0;}else if(wp==VK_HOME){commandCaret=0;commandChoice=0;}else if(wp==VK_END){commandCaret=commandLine.size();commandChoice=0;}else if(wp==VK_DELETE){if(commandCaret<commandLine.size()){commandLine.erase(commandCaret,1);chatHistory.edit();}commandChoice=0;}else if(wp==VK_TAB){auto options=commands::suggestAt(commandLine,commandCaret);if(!options.empty())commandChoice=(std::min(commandChoice,options.size()-1)+((GetKeyState(VK_SHIFT)&0x8000)?options.size()-1:1))%options.size();}else if(wp==VK_UP||wp==VK_DOWN){chatHistory.browse(commandLine,wp==VK_UP?-1:1);commandCaret=commandLine.size();commandChoice=0;}else if(wp==VK_ESCAPE){commandOpen=false;commandLine.clear();std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,mode==Mode::Playing&&!inventoryOpen);}else if(wp==VK_RETURN){if(chatHistory.submit(commandLine,onlineGame.ready()))commandPending=commandLine;commandOpen=false;std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,mode==Mode::Playing&&!inventoryOpen);}return 0;}
            if(mode==Mode::Paused&&renderPanel){if(wp==VK_ESCAPE||wp==VK_RETURN)renderPanel=false;return 0;}
            if(mode==Mode::Playing&&atelier::choice>=0&&wp==VK_ESCAPE){atelier::choice=-1;atelier::confirmPlace=false;return 0;}
            if(mode==Mode::Playing&&soilMode&&!inventoryOpen&&!radialPage&&wp==VK_ESCAPE){soilMode=0;soilPress=soilHeld=false;return 0;}
            if(mode==Mode::Playing&&selectedPlan>=0&&!inventoryOpen&&!radialPage){if(wp=='R'){planRotation=(planRotation+1)%4;return 0;}if(wp==VK_ESCAPE){selectedPlan=-1;planPreview.reset();return 0;}}
            if((mode==Mode::Playing||mode==Mode::Build)&&!inventoryOpen){
                if(wp==VK_RETURN&&!radialPage&&!campMenu){commandOpen=true;chatHistory.begin();commandChoice=0;commandCaret=0;commandLine.clear();std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,false);return 0;}
                if(wp=='V'&&mode==Mode::Playing&&activeWorld&&activeWorld->terrain->surfaceField.rules.debug()){
                    cancelHands();openLibrary(hwnd);libraryOpeningScan=(lp>>16)&255;return 0;
                }
                if(wp=='V'){soilPress=soilHeld=false;soilHit={};mapOpen=false;cancelHands();bowDraw.cancel();radialPage=radialPage?0:1;campMenu=0;brushAnchor.reset();buildAnchor.reset();std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,!radialPage&&mode==Mode::Playing);return 0;}
                if(wp=='P'&&mode==Mode::Build){campMenu=!campMenu;radialPage=0;std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,!campMenu&&mode==Mode::Playing);return 0;}
                if(radialPage||campMenu){if(wp==VK_ESCAPE){radialPage=campMenu=0;capture(hwnd,mode==Mode::Playing);}return 0;}
            }
            if(mode==Mode::Build){
                if(wp==VK_F11){openLibrary(hwnd);libraryView.category=library::Models;libraryView.query.clear();libraryView.update(assetLibrary);return 0;}
                if(wp=='S'&&keys[VK_CONTROL]){exportPiece(hwnd);return 0;}
                if(wp==VK_ESCAPE&&stamp){stamp.reset();return 0;}
                if(wp==VK_F4&&(lp&(1LL<<29)))return DefWindowProcW(hwnd,msg,wp,lp);
                if(wp==VK_F4||(wp==VK_ESCAPE&&!buildAnchor&&!brushAnchor)){stamp.reset();mode=Mode::Playing;buildRotating=false;buildAnchor.reset();buildEvents.clear();std::fill(std::begin(keys),std::end(keys),false);ReleaseCapture();capture(hwnd,true);}
                else if(wp==VK_ESCAPE){buildAnchor.reset();brushAnchor.reset();}
                else if(wp=='Z'&&keys[VK_CONTROL])buildAction=1;
                else if(wp=='Y'&&keys[VK_CONTROL])buildAction=2;
                else if(wp==VK_DELETE)buildAction=3;
                else if(wp=='C')buildGridVisible=!buildGridVisible;
                else if(wp>='1'&&wp<='9'){bag.select(int(wp-'1'));if(adventure::block(bag.item()))buildMaterial=voxel::Block(bag.item());}
                else if(wp==VK_PRIOR||wp==VK_NEXT){buildLevel=std::clamp(buildLevel+(wp==VK_PRIOR?1:-1),0,3);buildAnchor.reset();}
                return 0;
            }
            if(wp==VK_F4&&mode==Mode::Playing&&!(lp&(1LL<<29)))return 0;
            if(mode==Mode::Creator&&eal::active&&wp!=VK_F11){
                if(keys[VK_CONTROL]&&(wp=='Z'||wp=='X'))labUndo(wp=='X');
                else if(keys[VK_CONTROL]&&(wp=='S'||wp=='O')&&eal::rigged)labRigFile(hwnd,wp=='S');
                else if(wp==VK_ESCAPE&&labDrag>=0){labClearGhost();ReleaseCapture();}
                else if(wp==VK_ESCAPE||wp==VK_INSERT)animationWorkspace(false);
                else if(wp=='F'){labRecord();eas::camera.focus(eal::rigged?appearance::stature(labSample.look):1.f);}
                else if(wp=='G'){labRecord();eas::camera.grid=!eas::camera.grid;}
                else if(wp==VK_DELETE){if(eal::selected>=0)labRemove();else easDelete();}
                else if(eal::rigged||eal::selected>=0){
                    if(wp=='H'){labRecord();eas::camera.bones=!eas::camera.bones;}
                    if(wp==VK_F2&&eas::camera.selected)easRename(hwnd,eas::state.bone);
                    if(wp=='R'||wp=='T'||wp=='Y'||wp=='U'){labRecord();easTool(wp=='R'?0:wp=='T'?1:wp=='Y'?2:3);}
                }
                return 0;
            }
            if(mode==Mode::Creator&&eas::state.active&&wp!=VK_F11){
                auto& a=eas::state;
                if(eas::edit.dragSound){
                    if(wp==VK_ESCAPE){eas::edit.release();ReleaseCapture();}
                    return 0;
                }
                if(keys[VK_CONTROL]&&(wp=='Z'||wp=='X'))easUndo(wp=='X');
                else if(wp==VK_F2&&eas::camera.selected&&eas::edit.left==0)easRename(hwnd,a.bone);
                else if(wp==VK_ESCAPE||wp==VK_INSERT)animationWorkspace(false);
                else if(wp==VK_SPACE)a.toggle(easDuration());
                else if(wp==VK_HOME)a.seek(0,easDuration());
                else if(wp==VK_LEFT||wp==VK_RIGHT)a.seek(a.time+(wp==VK_LEFT?-1.f:1.f)/a.fps,easDuration());
                else if(wp=='F')eas::camera.focus(appearance::stature(look));
                else if(wp=='G')eas::camera.grid=!eas::camera.grid;
                else if(wp=='H')eas::camera.bones=!eas::camera.bones;
                else if(wp=='R'||wp=='T'||wp=='Y'||wp=='U')easTool(wp=='R'?0:wp=='T'?1:wp=='Y'?2:3);
                else if(wp==VK_DELETE)easDelete();
                else if(wp=='S'&&keys[VK_CONTROL])saveEasClip(hwnd);
                return 0;
            }
            if(wp==VK_F11){if(mode==Mode::Library)closeLibrary(hwnd);else openLibrary(hwnd);}
            else if(mode==Mode::Library){
                if(wp==VK_ESCAPE||(wp==VK_INSERT&&libraryReturn==Mode::Creator))closeLibrary(hwnd);
                else if(wp==VK_F6){
                    if(auto e=selectedLibraryEntry();e&&e->preview==library::Preview::Face&&e->slot==5){
                        woundDesign=e->index+1;
                        try{accounts::replace(renderOptionsFile.parent_path()/"wound.edw",std::to_string(woundDesign));}
                        catch(...){OutputDebugStringA("Cannot save wound preference");}
                    }
                }
                else if(wp==VK_F2)startLibraryRename(hwnd);
                else if(wp==VK_F7&&libraryReturn==Mode::Playing&&activeWorld&&activeWorld->terrain->surfaceField.rules.debug())gallery::visit(hwnd);
                else if(wp==VK_RETURN)playLibraryEntry();
                else if(wp==VK_TAB){libraryAudio.stop();libraryView.category=library::Category((libraryView.category+(keys[VK_SHIFT]?library::Count-1:1))%library::Count);libraryView.update(assetLibrary);libraryHits.clear();}
                else if(wp==VK_LEFT||wp==VK_RIGHT){libraryAudio.stop();libraryView.move(wp==VK_LEFT?-1:1);libraryHits.clear();}
            }
            else if(mode==Mode::Creator&&direct.dragging){
                if(wp==VK_ESCAPE&&gizmo::native(direct.nativeSelection)){
                    modelExtra.zones[direct.nativeSelection]=direct.before;direct.dragging=false;ReleaseCapture();
                }else if(wp==VK_ESCAPE&&direct.selected<modelExtra.layers.size()){
                    modelExtra.layers[direct.selected]=direct.initial;if(direct.other<modelExtra.layers.size())modelExtra.layers[direct.other]=direct.otherInitial;direct.dragging=false;ReleaseCapture();
                }
            }
            else if(mode==Mode::Creator&&wp==VK_DELETE)eraseSelected();
            else if(mode==Mode::Creator&&(layerPanel||gizmo::native(direct.nativeSelection))&&!keys[VK_CONTROL]&&(wp=='W'||wp=='E'||wp=='R'||wp=='Q')){
                direct.tool=wp=='Q'?gizmo::Select:wp=='W'?gizmo::Move:wp=='E'?gizmo::Rotate:gizmo::Scale;direct.handles.clear();
            }
            else if(wp==VK_RETURN&&mode==Mode::Creator)finishCreator(hwnd,true);
            else if(wp==VK_RETURN&&mode==Mode::Paused){mode=Mode::Playing;capture(hwnd,true);}
            else if(wp==VK_INSERT&&mode!=Mode::Creator)openCreator(hwnd);
            else if(wp==VK_ESCAPE){if(mode==Mode::Playing&&inventoryOpen){inventoryOpen=false;bag.pending=0;capture(hwnd,true);}else if(mode==Mode::Creator&&layerPanel)layerPanel=false;else if(mode==Mode::Creator&&section==EC::Iris)switchECC(EC::Eyes);else if(mode==Mode::Creator)finishCreator(hwnd,false);else if(mode==Mode::Menu){DestroyWindow(hwnd);}else if(mode==Mode::Playing){mineHeld=placeHeld=placeRequest=false;mode=Mode::Paused;rosterOffset=0;capture(hwnd,false);}else{mode=Mode::Playing;capture(hwnd,true);}}
            else if(mode==Mode::Creator&&wp==VK_TAB)switchECC(EC((int(section)+(keys[VK_SHIFT]?23:1))%24));
            else if(mode==Mode::Creator&&wp=='Z'&&keys[VK_CONTROL]){restoreHistory(false);hits.clear();}
            else if(mode==Mode::Creator&&wp=='Y'&&keys[VK_CONTROL]){restoreHistory(true);hits.clear();}
            else if(mode==Mode::Creator&&(wp==VK_LEFT||wp==VK_RIGHT)&&catalogCount){pageECC(wp==VK_LEFT?-1:1);}
            else if(wp==VK_F1&&mode==Mode::Playing)showHud=!showHud;
            else if(wp==VK_F5&&mode==Mode::Playing){cameraZoom.remainder=0;cameraMode=fluid::nextCamera(cameraMode);cameraRig.ready=false;}
            else if(mode==Mode::Playing&&!inventoryOpen&&wp=='X')rollRequest=true;
            else if(mode==Mode::Playing&&!inventoryOpen&&wp=='C')dodgeRequest=true;
            else if(mode==Mode::Playing&&!inventoryOpen&&wp==VK_TAB){combatMode=!combatMode;modeFlash=1.15f;if(!combatMode)magicBolts.clear();cancelHands();mineHeld=placeHeld=placeRequest=magicRequest=slashRequest=leftAimHeld=rightAimHeld=interactRequest=false;leftAimPulse=rightAimPulse=0;}
            else if(mode==Mode::Playing&&wp=='T')toolToggle=true;
            else if(mode==Mode::Playing&&inventoryOpen&&wp==VK_DELETE)bag.clearSelected();
            else if(mode==Mode::Playing&&wp=='N')return 0;
            
            
            else if(mode==Mode::Playing&&wp=='M')mapOpen=!mapOpen;
            else if(mode==Mode::Playing&&wp=='I'){inventoryOpen=!inventoryOpen;mineHeld=placeHeld=placeRequest=false;bag.pending=0;resetRpg();capture(hwnd,!inventoryOpen);}
            else if(mode==Mode::Playing&&!inventoryOpen&&wp=='K')meditateRequest=true;
            else if(mode==Mode::Playing&&!combatMode&&!spectator&&!inventoryOpen&&wp=='J'){
                selectedPlan=selectedPlan<building::Table?int(building::Table):selectedPlan==building::ManB?-1:selectedPlan+1;
                planRotation=soilMode=0;planPreview.reset();planPlace=false;cancelHands();
            }else if(mode==Mode::Playing&&!combatMode&&!inventoryOpen&&wp==VK_DELETE)atelier::removeRequest=true;
            else if(mode==Mode::Playing&&wp=='E'&&aimedPlan<0&&atelier::aimed<0&&activeWorld&&activeWorld->terrain->surfaceField.rules.debug()){
                gallery::inspect(hwnd);if(mode==Mode::Library)libraryOpeningScan=(lp>>16)&255;return 0;
            }
            else if(mode==Mode::Playing&&wp=='E'&&(!combatMode||aimedPlan>=0))interactRequest=true;
            
            else if(mode==Mode::Playing&&wp=='Q'&&!inventoryOpen){if(selectedPlan>=building::Table)planPlace=true;
                else if(selectedPlan<0&&!soilMode&&!spectator&&aimedPlan>=0)removePlan=true;
                return 0;}
            else if(mode==Mode::Playing&&wp=='U'&&!inventoryOpen)dropRequest=true;
            else if(mode==Mode::Playing&&wp>='1'&&wp<='9')hotSelect=int(wp-'1');
            else if(mode==Mode::Playing&&(wp==VK_OEM_PLUS||wp==VK_ADD))++microDelta;
            else if(mode==Mode::Playing&&(wp==VK_OEM_MINUS||wp==VK_SUBTRACT))--microDelta;
            else if(mode==Mode::Playing&&wp==VK_PRIOR)hotDelta+=1;
            else if(mode==Mode::Playing&&wp==VK_NEXT)hotDelta-=1;
            else if(wp==VK_F3)debug=!debug;
            
            else if(wp==VK_SPACE&&mode==Mode::Playing&&!inventoryOpen)jumpRequest=true;
        }
        if(msg==WM_SYSKEYDOWN&&wp==VK_F4)return DefWindowProcW(hwnd,msg,wp,lp);return 0;}
    case WM_CHAR:
    if(libraryOpeningScan){
        if(mode==Mode::Library&&libraryOpeningScan==((lp>>16)&255))return 0;
        libraryOpeningScan=0;
    }
    if(onlinePanel){
        if(onlineGame.active())return 0;
        if(wp==8){
            if(replaceAddress)serverAddress.clear();
            else if(!serverAddress.empty())serverAddress.pop_back();
            replaceAddress=false;
        }else if((wp>='0'&&wp<='9')||(wp>='a'&&wp<='z')||(wp>='A'&&wp<='Z')||wp=='.'||wp=='-'||wp==':'){
            if(replaceAddress)serverAddress.clear();
            replaceAddress=false;
            if(serverAddress.size()<164)serverAddress+=char(wp);
        }
        return 0;
    }
    if(commandOpen){commandCaret=std::min(commandCaret,commandLine.size());if(wp==8&&commandCaret){commandLine.erase(--commandCaret,1);}else if(wp==32){if(!commands::completeAt(commandLine,commandCaret,commandChoice,chat::History::MaxInput)&&commandLine.size()<chat::History::MaxInput){commandLine.insert(commandCaret++,1,' ');}}else if(wp>=33&&wp<127&&commandLine.size()<chat::History::MaxInput){commandLine.insert(commandCaret++,1,char(wp));}else return 0;chatHistory.edit();commandChoice=0;return 0;}
    if(wp=='/'&&(mode==Mode::Playing||mode==Mode::Build)&&!inventoryOpen&&!radialPage&&!campMenu){commandOpen=true;chatHistory.begin();commandChoice=0;commandLine="/";commandCaret=1;std::fill(std::begin(keys),std::end(keys),false);capture(hwnd,false);return 0;}
    if(mode==Mode::Library){
        if(wp<32&&wp!=8)return 0;
        if(wp==8&&!libraryView.query.empty())libraryView.query.pop_back();
        else if(wp>=32&&wp<127&&libraryView.query.size()<64)libraryView.query+=char(wp);
        else return 0;
        libraryAudio.stop();libraryView.update(assetLibrary);libraryHits.clear();return 0;
    }return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_KEYUP:case WM_SYSKEYUP:if(graphics::rightAlt(unsigned(wp),(lp&(1LL<<24))!=0)){rightAltHeld=false;keys[VK_CONTROL]=keys[VK_LCONTROL]=keys[VK_RCONTROL]=false;}if(wp<256)keys[wp]=false;return 0;
    case WM_LBUTTONDOWN:
    if(onlinePanel){
        float x=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f,y=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height);
        if(hitBox(x,y,-.49f,-.092f,.58f,.11f))closeOnline(hwnd,true);
        else if(hitBox(x,y,.11f,-.092f,.38f,.11f))closeOnline(hwnd,false);
        else if(hitBox(x,y,-.49f,.075f,.98f,.12f))replaceAddress=true;
        return 0;
    }
    if(commandOpen)return 0;
    if(mode==Mode::Playing&&soilMode&&!inventoryOpen&&!campMenu&&!radialPage&&!mapOpen){
        levelHeight.reset();if(captured)soilHeld=soilPress=true;else capture(hwnd,true);return 0;}
    if(mode==Mode::Playing&&!inventoryOpen&&!campMenu&&!radialPage&&worldEdit.wand){wandPick=1;return 0;}
    if(campMenu||radialPage){float x=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f,y=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height),aspect=float(width)/std::max(1u,height);
      if(campMenu){for(int j=0;j<3;++j)if(hitBox(x,y,-.36f,.14f-j*.18f,.72f,.14f)){campAction=j+1;campMenu=0;capture(hwnd,mode==Mode::Playing);break;}}
      else{
          int j=wheelHit(x,y);if(j<0)return 0;
          if(radialPage==1&&j==0){radialPage=2;return 0;}
          if(radialPage==2||j!=5){
              soilMode=radialPage==1?(j==1?-1:j==2?2:j==3?1:0):0;
              soilHeld=soilPress=false;soilHit={};soilWait=0;
              selectedPlan=radialPage==2?j:-1;planRotation=0;planPreview.reset();planPlace=false;
              atelier::choice=-1;atelier::confirmPlace=false;worldEdit.wand=false;
          }
          radialPage=0;capture(hwnd,mode==Mode::Playing);
      }return 0;}

    if(mode==Mode::Menu||mode==Mode::Paused){float x=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f,y=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height);
      if(renderPanel){
      if(hitBox(x,y,-.65f,-.68f,.63f,.10f)){gameControls::open=true;gameControls::waiting=-1;return 0;}
      if(hitBox(x,y,.02f,-.68f,.63f,.10f)){renderPanel=false;return 0;}
      for(int i=0;i<7;++i){float top=.55f-i*.165f;if(hitBox(x,y,.12f,top-.012f,.085f,.106f)||hitBox(x,y,.535f,top-.012f,.085f,.106f)){renderOptions.change(i,x>.4f?1:-1);persistRenderOptions();break;}}return 0;}
      if(mode==Mode::Menu){int hit=titleScreen::hit(x,y);
          static DWORD lastClick=0;static int row=-1;static POINT point{};
          POINT here{};GetCursorPos(&here);DWORD now=GetTickCount();
          bool valid=titleScreen::browsing()&&hit>=0&&hit<4&&titleScreen::first+hit<int(titleScreen::entries.size());
          bool join=valid&&row==hit&&now-lastClick<=GetDoubleClickTime()&&std::abs(here.x-point.x)<=GetSystemMetrics(SM_CXDOUBLECLK)&&std::abs(here.y-point.y)<=GetSystemMetrics(SM_CYDOUBLECLK);
          row=valid&&!join?hit:-1;point=here;lastClick=now;
          titleScreen::activate(hwnd,hit);if(join)titleScreen::activate(hwnd,7);return 0;}
      if(hitBox(x,y,-.36f,onlineGame.active()?-.13f:-.29f,.72f,.12f)){
          mode=Mode::Menu;titleScreen::reset();capture(hwnd,false);
          std::fill(std::begin(keys),std::end(keys),false);return 0;
      }
      if(hitBox(x,y,-.36f,.19f,.72f,.12f)){mode=Mode::Playing;capture(hwnd,true);}
      else if(hitBox(x,y,-.36f,.03f,.72f,.12f)){renderPanel=true;}
      else if(!onlineGame.active()&&hitBox(x,y,-.36f,-.13f,.72f,.12f)){
        if(gameNotice(hwnd,L"Se borraran el mundo, personaje, inventario, progreso y C.A.M.P. de esta partida. No se pueden recuperar.\n\nQuieres reiniciar todo?",L"Reiniciar partida",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES)resetWorldRequest=true;
      }return 0;}
    if(mode==Mode::Build){buildEvents.push_back({0,GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});SetCapture(hwnd);return 0;}if(mode==Mode::Library){libraryClick(hwnd,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}if(mode==Mode::Creator){creatorClick(hwnd,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}if(mode==Mode::Playing){if(selectedPlan>=0&&!inventoryOpen){if(captured)planPlace=true;else capture(hwnd,true);return 0;}if(inventoryOpen){rpgDown(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));SetCapture(hwnd);}else{if(!captured)capture(hwnd,true);leftAimHeld=true;leftAimPulse=.24f;mouseDownLeft=true;}}return 0;
    case WM_LBUTTONUP:
        soilHeld=false;
        if(mode==Mode::Playing&&soilMode&&!inventoryOpen&&!radialPage&&!campMenu&&!commandOpen&&!onlinePanel)return 0;
        if(mode==Mode::Creator&&eal::active&&labRelease(1366.f*GET_X_LPARAM(lp)/std::max(1u,width),744.f*GET_Y_LPARAM(lp)/std::max(1u,height))){ReleaseCapture();return 0;}
        if(mode==Mode::Creator&&eal::editing()&&easRelease(1366.f*GET_X_LPARAM(lp)/std::max(1u,width),744.f*GET_Y_LPARAM(lp)/std::max(1u,height))){ReleaseCapture();return 0;}
        eas::state.scrubbing=false;direct.dragging=false;scrubRow=-1;if(dock::layout.drag>=0){endDock();ReleaseCapture();return 0;}if(commandOpen||campMenu||radialPage||(worldEdit.wand&&mode==Mode::Playing&&!inventoryOpen))return 0;if(mode==Mode::Build){buildEvents.push_back({1,GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});ReleaseCapture();return 0;}mineHeld=leftAimHeld=false;if(mode==Mode::Playing&&!inventoryOpen)mouseUpLeft=true;if(mode==Mode::Playing&&inventoryOpen){rpgUp(hwnd,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(!captured)ReleaseCapture();return 0;}if(mode==Mode::Creator){
        if(direct.pickGesture&&gizmo::clickGesture(GET_X_LPARAM(lp),GET_Y_LPARAM(lp),direct.pickX,direct.pickY)&&(gizmo::native(direct.pendingPick)||editableHit(direct.pendingPick)||sewing.installed(direct.pendingPick))){auto id=direct.pendingPick;selectViewportPiece(id);}
        direct.pickGesture=false;direct.pendingPick=gizmo::none;previewDrag=false;dragSlider=-1;wheelDragging=false;ReleaseCapture();}return 0;
    case WM_CAPTURECHANGED:labRow=labAxis=labDrag=-1;eas::edit.release();eas::state.scrubbing=false;direct.dragging=false;direct.pickGesture=false;direct.pendingPick=gizmo::none;scrubRow=-1;endDock();cancelHands();if(inventoryOpen){floatingBag.dragging=false;rpgPressed=false;}if(mode==Mode::Build)buildRotating=false;if(mode==Mode::Playing){leftAimHeld=rightAimHeld=mineHeld=placeHeld=false;leftAimPulse=rightAimPulse=0;}if(mode==Mode::Creator){previewDrag=false;dragSlider=-1;wheelDragging=false;}return 0;
    case WM_MOUSEWHEEL:
    if(mode==Mode::Paused&&!renderPanel&&onlineGame.ready()){
        rosterOffset=std::max(0,rosterOffset+(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1));return 0;
    }
    if(commandOpen){if(GET_WHEEL_DELTA_WPARAM(wp)>0)chatHistory.scroll=std::min<size_t>(600,chatHistory.scroll+3);else chatHistory.scroll=chatHistory.scroll>3?chatHistory.scroll-3:0;return 0;}if(campMenu||radialPage)return 0;
        if(mode==Mode::Playing){
            int delta=GET_WHEEL_DELTA_WPARAM(wp);
            if(radialPage)return 0;
            if(soilMode&&!inventoryOpen){soilRadius=std::clamp(soilRadius+(delta>0?.25f:-.25f),.5f,3.f);return 0;}
            if(!inventoryOpen||!floatingBag.open){
                auto next=cameraZoom.wheel(cameraMode,delta);
                if(next!=cameraMode){cameraMode=next;cameraRig.ready=false;}
            }else if(floatingBag.open){
                rpgBag=std::clamp(rpgBag+(delta>0?-1:1),0,bag.backpacks-1);
                bagHits.clear();
            }
            return 0;
        }
        if(mode==Mode::Library){libraryAudio.stop();libraryView.move(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1);libraryHits.clear();return 0;}if(mode==Mode::Creator){
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&pt);
        float x=2.f*pt.x/std::max(1u,width)-1.f;int delta=GET_WHEEL_DELTA_WPARAM(wp);
        int hover=dock::layout.at((x+1)*683,744.f*pt.y/std::max(1u,height));
        if(eal::studio()&&(easLooking||inECC(x,1.f-2.f*pt.y/std::max(1u,height))))eas::camera.wheel(delta/120.f);
        else if(eal::active){
            if(hover==dock::Parts)labPage(delta>0?-1:1);
            if(hover==dock::Library&&eas::edit.left==1)labFirst=std::clamp(labFirst+(delta>0?-1:1),0,std::max(0,int(labObjects.size())-7));
            else if(hover==dock::Library){eas::state.scroll+=delta>0?-3:3;eas::state.tree();}
            if(hover==dock::Inspector)labScroll=std::clamp(labScroll+(delta>0?-1:1),0,std::max(0,int(labObjects.size())-6));
        }
        else if(eas::state.active&&hover==dock::Library){eas::state.scroll+=delta>0?-3:3;eas::state.tree();}
        else if(eas::state.active&&hover==dock::Inspector){
            if(eas::edit.right==1)eas::edit.libraryPage+=delta>0?-1:1;
            if(eas::edit.right==2)eas::state.page+=delta>0?-1:1;
        }else if(eas::state.active&&hover==dock::Parts){
            auto& e=eas::edit;
            if(keys[VK_SHIFT])e.offset=std::clamp(e.offset-(delta>0?.15f:-.15f)/e.zoom,0.f,1-1/e.zoom);
            else e.magnify(delta>0?1.35f:1/1.35f,eas::state.cursor((x+1)*683,dock::layout.get(hover)));
        }
        else if(hover==dock::Inspector&&catalogCount){pageECC(delta>0?-1:1);}
        else if(inECC(x,1.f-2.f*pt.y/std::max(1u,height)))previewZoom=std::clamp(previewZoom-delta/120.f*.18f,.48f,8.f);
        return 0;}return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_RBUTTONDOWN:if(mode==Mode::Playing&&soilMode&&!inventoryOpen&&!radialPage&&!commandOpen&&!onlinePanel){soilMode=0;soilHeld=soilPress=false;return 0;}
    if(mode==Mode::Playing&&selectedPlan>=0&&!inventoryOpen&&!radialPage){selectedPlan=-1;planPreview.reset();return 0;}if(mode==Mode::Creator){
        dragX=GET_X_LPARAM(lp);dragY=GET_Y_LPARAM(lp);
        if(eal::editing()&&(eas::edit.dragSound||easContext(hwnd,dragX,dragY)))return 0;
        if(inECC(2.f*dragX/std::max(1u,width)-1.f,1.f-2.f*dragY/std::max(1u,height))){if(eal::studio())beginEasLook(hwnd);else{rotatingECC=previewDrag=true;SetCapture(hwnd);}}return 0;}
    if(mode==Mode::Library){libraryContext(hwnd,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}if(commandOpen||campMenu||radialPage)return 0;if(mode==Mode::Playing&&!inventoryOpen&&worldEdit.wand){wandPick=2;return 0;}if(mode==Mode::Playing&&inventoryOpen){rpgRight(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}if(mode==Mode::Build){buildRotating=true;buildMouseX=GET_X_LPARAM(lp);buildMouseY=GET_Y_LPARAM(lp);SetCapture(hwnd);return 0;}if(mode==Mode::Playing&&!inventoryOpen){if(!captured)capture(hwnd,true);rightAimHeld=true;rightAimPulse=.24f;mouseDownRight=true;}return 0;
    case WM_RBUTTONUP:if(mode==Mode::Creator){previewDrag=rotatingECC=false;ReleaseCapture();return 0;}if(worldEdit.wand&&mode==Mode::Playing&&!inventoryOpen)return 0;if(mode==Mode::Build){buildRotating=false;ReleaseCapture();return 0;}rightAimHeld=placeHeld=false;if(mode==Mode::Playing&&!inventoryOpen)mouseUpRight=true;return 0;
    case WM_MOUSEMOVE:
    mouseX=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f;
    mouseY=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height);
    if(mode==Mode::Menu){
        titleScreen::hover=titleScreen::hit(2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f,1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height));
        return 0;
    }
    if(commandOpen||campMenu||radialPage)return 0;if(mode==Mode::Playing&&inventoryOpen){rpgMouseX=GET_X_LPARAM(lp);rpgMouseY=GET_Y_LPARAM(lp);spatial::cursor(rpgMouseX,rpgMouseY);floatingBag.move(rpg::FloatingBag::localX(rpgMouseX,width),rpg::FloatingBag::localY(rpgMouseY,height));return 0;}if(mode==Mode::Build){int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);if(buildRotating){buildYaw+=(x-buildMouseX)*.004f;buildPitch=std::clamp(buildPitch+(y-buildMouseY)*.004f,-1.45f,1.45f);}buildMouseX=x;buildMouseY=y;return 0;}if(mode==Mode::Library){mouseX=2.f*GET_X_LPARAM(lp)/std::max(1u,width)-1.f;mouseY=1.f-2.f*GET_Y_LPARAM(lp)/std::max(1u,height);return 0;}if(mode==Mode::Creator){
        int mx=GET_X_LPARAM(lp),my=GET_Y_LPARAM(lp);
        mouseX=2.f*mx/std::max(1u,width)-1.f;mouseY=1.f-2.f*my/std::max(1u,height);
        if(eal::active&&labMove((mouseX+1)*683,(1-mouseY)*372))return 0;
        if(eal::editing()&&easDrag((mouseX+1)*683,(1-mouseY)*372))return 0;
        if(eas::state.scrubbing){
            auto& a=eas::state;
            a.seek(eas::edit.at(a.cursor((mouseX+1)*683,dock::layout.get(dock::Parts)))*easDuration(),easDuration());
            return 0;
        }
        if(direct.dragging){
            if((wp&MK_LBUTTON)&&gizmo::native(direct.nativeSelection)){
                auto h=direct.handle;
                float dx=(mouseX+1)*683-direct.x,dy=(1-mouseY)*372-direct.y;
                float amt=(dx*h.dx+dy*h.dy)/std::max(.01f,std::hypot(h.dx,h.dy))*(keys[VK_SHIFT]?.2f:1.f);
                auto& zone=modelExtra.zones[direct.nativeSelection];zone=direct.before;auto& a=zone.values;
                if(direct.tool==gizmo::Move)a[h.axis]=std::clamp(a[h.axis]+amt*h.units,-2.f,2.f);
                if(direct.tool==gizmo::Rotate)a[3+h.axis]=std::remainder(a[3+h.axis]+amt*1.15f,360.f);
                if(direct.tool==gizmo::Scale)a[6+h.axis]=std::clamp(a[6+h.axis]*std::exp(amt*.012f),.15f,4.f);
                return 0;
            }
            if(!(wp&MK_LBUTTON)||direct.selected>=modelExtra.layers.size()){direct.dragging=false;ReleaseCapture();return 0;}
            float px=(mouseX+1)*683,py=(1-mouseY)*372;
            float dx=px-direct.x,dy=py-direct.y;
            auto h=direct.handle;
            if(direct.tool==gizmo::Rotate){
                float angle=std::atan2(py-direct.cy,px-direct.cx);
                direct.angle+=std::remainder(angle-direct.lastAngle,XM_2PI);direct.lastAngle=angle;
                h.dx=1;h.dy=0;dx=direct.angle*57.29578f/1.25f;
            }
            auto next=gizmo::transform(creator::poseOf(direct.initial,direct.iris),direct.tool,h,dx,dy,keys[VK_SHIFT]);
            if(!next.face&&direct.tool!=gizmo::Move&&direct.selected<playerAvatarCache.layers.size()){
                Vec pivot=playerAvatarCache.layers[direct.selected].pivot;
                auto at=[&](const creator::Layer& p){return blank::rotate(blank::mul(pivot,p.scale),{p.rx,p.ry,-p.angle});};
                Vec delta=blank::sub(at(direct.initial),at(next));
                next.x=std::clamp(next.x+delta.x,-4.f,4.f);
                next.y=std::clamp(next.y+delta.y,-4.f,4.f);
                next.z=std::clamp(next.z-delta.z,-4.f,4.f);
            }
            if(next.face&&next.slot<2)setEyePose(direct.selected,next,direct.iris);
            else modelExtra.layers[direct.selected]=next;
            return 0;
        }
        if(scrubRow>=0){
            if(!(wp&MK_LBUTTON)||size_t(scrubRow)>=hits.size()||!hits[scrubRow].scrub){
                scrubRow=-1;ReleaseCapture();return 0;
            }
            int d=(mx-scrubX)/7;
            if(d){scrubX+=d*7;hits[scrubRow].scrub(d);}
            return 0;
        }
        if(wheelDragging){
            if(!(wp&MK_LBUTTON)){wheelDragging=false;ReleaseCapture();return 0;}
            int owner=dock::layout.at((mouseX+1)*683,(1-mouseY)*372);
            for(const auto& hit:hits)if(hit.applyColor&&hit.owner==owner){
                int c=hit.colorAt(mouseX,mouseY);
                if(c>=0){hit.applyColor(c);break;}
            }
            return 0;
        }

        if(dock::layout.drag>=0){dock::layout.move((mouseX+1)*683,(1-mouseY)*372);return 0;}
        if(previewDrag){
            if(direct.pickGesture){if(gizmo::clickGesture(mx,my,direct.pickX,direct.pickY))return 0;direct.pickGesture=false;direct.pendingPick=gizmo::none;}
            if(rotatingECC){previewYaw+=(mx-dragX)*.009f;previewPitch=std::clamp(previewPitch+(my-dragY)*.006f,-1.45f,1.45f);}
            else{panX=std::clamp(panX+2.f*(mx-dragX)/std::max(1u,width),-.53f,.53f);panY=std::clamp(panY-2.f*(my-dragY)/std::max(1u,height),-.68f,.68f);}
            dragX=mx;dragY=my;
        }return 0;
    }if(captured&&focused&&mode==Mode::Playing){
        RECT r;GetClientRect(hwnd,&r);int cx=r.right/2,cy=r.bottom/2;int dx=GET_X_LPARAM(lp)-cx,dy=GET_Y_LPARAM(lp)-cy;
        if(dx||dy){ruptureTime=0;ruptureManual=.12f;yaw+=dx*.003f*(clientConfig::sensitivity*.01f);pitch=std::clamp(pitch+dy*.0025f*(clientConfig::sensitivity*.01f),-.75f,1.1f);POINT c{cx,cy};ClientToScreen(hwnd,&c);SetCursorPos(c.x,c.y);}
    }return 0;
    case WM_DESTROY:studioAudio::stop();libraryAudio.stop();capture(hwnd,false);PostQuitMessage(0);return 0;
    default:return DefWindowProcW(hwnd,msg,wp,lp);
    }
}
static void loadECC(HWND hwnd){
        wchar_t file[32768]{};auto dir=libraryGameDirectory/L"assets/library/modelos";
        OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=hwnd;of.lpstrFile=file;of.nMaxFile=32768;
        of.lpstrInitialDir=dir.c_str();of.lpstrFilter=L"Modelos EDW\0*.edmodel\0\0";of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&of))return;
        creator::Snapshot m;if(!readTemplate(file,m)){saveError="MODELO INVALIDO";return;}
        if(gameNotice(hwnd,L"Cargar este modelo y descartar los cambios actuales?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
        animalPreview=-1;modelPath=file;look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);importPrimary();
        history.clear();switchECC(EC::Skin);resetCamera();
    }
#include "RigMenu.inl"
static void eccMenu(HWND hwnd,int which){
    auto menu=CreatePopupMenu();
    auto item=[&](int id,const wchar_t* s,bool checked=false){AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,s);};
    auto& layout=dock::layout;
    if(which==0){
        item(1,L"Nuevo");item(2,L"Cargar modelo...");item(3,L"Guardar\tEnter");item(4,L"Guardar variante...");item(5,L"Cerrar ECC\tEsc");
    }else if(which==1){
        item(6,L"Deshacer\tCtrl+Z");item(7,L"Rehacer\tCtrl+Y");item(8,L"Centrar vista");item(9,L"Transformar parte");item(10,L"Ajustar a bordes",layout.snap);
    }else{
        item(13,workshop::modern?L"Usar menu clasico":L"Usar taller RPG");
        const wchar_t* names[]={L"Vista 3D",L"Partes del cuerpo",L"Ajustes",L"Biblioteca",L"Personalizacion"};
        auto windows=CreatePopupMenu();
        for(int i=0;i<dock::Count;++i){auto r=layout.get(i);AppendMenuW(windows,MF_STRING|(!r.hidden&&!r.folded?MF_CHECKED:0),20+i,names[i]);}
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(windows),L"Ventanas");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);item(11,L"Mostrar todas");item(12,L"Restaurar distribucion");
    }
    POINT p{LONG((which==0?8:which==1?124:298)*width/1366),LONG(37*height/744)};ClientToScreen(hwnd,&p);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,p.x,p.y,0,hwnd,nullptr);DestroyMenu(menu);
    switch(id){
        case 1:if(gameNotice(hwnd,L"Descartar el borrador y crear otro modelo?",L"ECC",MB_YESNO|MB_DEFBUTTON2)==IDYES){
            animalPreview=-1;modelPath.clear();look={};identityLook={};modelExtra={};importPrimary();history.clear();switchECC(EC::Skin);resetCamera();}break;
        case 2:loadECC(hwnd);break;
        case 3:case 4:finishCreator(hwnd,true,id==4);break;
        case 5:finishCreator(hwnd,false);break;
        case 6:case 7:restoreHistory(id==7);break;
        case 8:resetCamera();layout.show(dock::Viewport);break;
        case 9:switchECC(EC::Rig);layout.show(dock::Inspector);break;
        case 10:layout.snap=!layout.snap;break;
        case 11:for(int i=0;i<dock::Count;++i)layout.show(i);break;
        case 13:workshop::toggle();hits.clear();break;
        case 12:layout=workshop::defaults();resetCamera();break;
        default:if(id>=20&&id<20+dock::Count){
            int i=id-20;auto r=layout.get(i);if(r.hidden||r.folded)layout.show(i);
            else{layout.panels[i].hidden=true;layout.full=-1;}
        }
    }
    dock::persist();
}
static void drawDirectTools(std::vector<Vertex>& v,dock::Box r){
    bool native=gizmo::native(direct.nativeSelection);
    if(!gizmo::transforms(direct.tool)||direct.trial||animalPreview>=0||(!native&&(!layerPanel||direct.selected>=modelExtra.layers.size())))return;
    size_t other=native?gizmo::none:otherEye(direct.selected);
    auto draw=[&](gizmo::Range range,Vec center){
        auto project=[](Vec p){
            XMFLOAT3 out;XMStoreFloat3(&out,XMVector3TransformCoord(XMVectorSet(p.x,p.y,p.z,1),XMLoadFloat4x4(&direct.vp)));
            return Vec{(out.x+1)*683,(1-out.y)*372,out.z};
        };
        auto c=project(center);
        if(!direct.dragging){direct.cx=c.x;direct.cy=c.y;}
        if(!(c.z>=0&&c.z<=1&&c.x>=r.x&&c.x<r.x+r.w&&c.y>r.y+26&&c.y<r.y+r.h-32))return;
        auto point=[](float x,float y){return Vec{x/683-1,1-y/372,0};};
        auto segment=[&](float x,float y,float a,float b,Color color,float size){
            float len=std::max(.001f,std::hypot(a,b)),u=-b*size/len,w=a*size/len;
            quad(v,point(x+u,y+w),point(x-u,y-w),point(x+a-u,y+b-w),point(x+a+u,y+b+w),color,1);
        };
        auto inside=[&](float x,float y){return x>r.x+10&&x<r.x+r.w-10&&y>r.y+37&&y<r.y+r.h-43;};
        const Color colors[]={{1,.29f,.25f},{.28f,1,.50f},{.28f,.64f,1}};
        for(int i=0;i<3;++i){
            auto col=direct.dragging&&direct.handle.axis==i?Color{1,.88f,.35f}:colors[i];
            if(direct.tool==gizmo::Rotate){
                float radius=39+15.f*i;
                for(int j=0;j<64;++j){
                    float t=XM_2PI*j/64.f,u=XM_2PI*(j+1)/64.f;
                    float x=c.x+radius*std::cos(t),y=c.y+radius*std::sin(t);
                    float a=c.x+radius*std::cos(u)-x,b=c.y+radius*std::sin(u)-y;
                    if(!inside(x,y)||!inside(x+a,y+b))continue;
                    segment(x,y,a,b,col,1.8f);
                    direct.handles.push_back({x,y,a,b,i,1,range.id,c.x,c.y});
                }
                if(inside(c.x+radius,c.y))text(v,i==0?"X":i==1?"Y":"Z",(c.x+radius-4)/683-1,1-(c.y-7)/372,1.6f/372,1366.f/744,col);
            }else{
                auto diff=blank::sub(project(blank::add(center,range.axes[i])),c);
                float pixels=std::hypot(diff.x,diff.y);
                float unit=(native?.075f:.1f)/std::max(1.f,pixels);
                if(pixels<3.f||pixels<.25f*std::abs(range.axes[i].z)*372.f){
                    diff={-.72f,.72f,0};unit=.002f;
                }
                float len=std::max(.001f,std::hypot(diff.x,diff.y));
                float x=diff.x/len,y=diff.y/len;
                float arm=direct.tool==gizmo::Scale?63.f:78.f;
                if(!inside(c.x+arm*x,c.y+arm*y)){
                    x=-x;y=-y;unit=-unit;
                    if(!inside(c.x+arm*x,c.y+arm*y))continue;
                }
                float ex=c.x+arm*x,ey=c.y+arm*y;
                segment(c.x,c.y,arm*x,arm*y,{.03f,.04f,.06f},3.4f);
                segment(c.x,c.y,arm*x,arm*y,col,1.8f);
                if(direct.tool==gizmo::Scale)rect(v,(ex-6)/683-1,1-(ey-6)/372,12.f/683,12.f/372,col);
                else tri(v,point(ex+5*x,ey+5*y),point(ex-11*x+6*y,ey-11*y-6*x),point(ex-11*x-6*y,ey-11*y+6*x),col,1);
                text(v,i==0?"X":i==1?"Y":"Z",(ex-19*x-10*y-4)/683-1,1-(ey-19*y+10*x-6)/372,1.6f/372,1366.f/744,col);
                direct.handles.push_back({c.x+9*x,c.y+9*y,(arm-9)*x,(arm-9)*y,i,unit,range.id,c.x,c.y});
            }
        }
        rect(v,(c.x-4)/683-1,1-(c.y-4)/372,8.f/683,8.f/372,{1,.87f,.54f});
    };
    auto key=direct.nativeSelection;
    if(sewing.installed(direct.selected))key=direct.selected;
    if(key==gizmo::IrisZone)key=gizmo::WhiteZone;
    if(key==gizmo::EarInkZone)key=gizmo::EarZone;
    if(key==gizmo::LinerZone)key=gizmo::WhiteZone;
    Vec sum{};int count=0;
    for(auto& range:direct.ranges)if(range.last<=direct.points.size()&&range.first<range.last){
        if(native){
            if(range.id==key)for(size_t i=range.first;i<range.last;++i){sum=blank::add(sum,direct.points[i]);++count;}
            continue;
        }
        if(range.id>=1024)continue;
        size_t owner=range.id%256;
        if(owner!=direct.selected&&owner!=other)continue;
        bool iris=section==EC::Iris&&modelExtra.layers[owner].iris;
        if(bool(range.id&irisHit)!=iris)continue;
        Vec lo=direct.points[range.first],hi=lo;
        for(size_t i=range.first;i<range.last;++i){
            auto p=direct.points[i];
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        draw(range,blank::mix(lo,hi,.5f));
    }
    if(count){
        gizmo::Range range{0,0,direct.nativeSelection,{}};
        range.axes={Vec{.075f,0,0},Vec{0,.075f,0},Vec{0,0,-.075f}};
        draw(range,blank::mul(sum,1.f/count));
    }
}
static float labDistance=1e9f;
static void easHoverSkin(std::vector<Vertex>& v){
    auto& e=eas::edit;
    e.hoverPart=e.hoverBone=-1;
    if(!eas::draft||easLooking)return;
    float x=(mouseX+1)*683,y=(1-mouseY)*372;
    if(dock::layout.at(x,y)==dock::Library){
        auto r=dock::layout.get(dock::Library);
        if(r.folded)return;
        float row=(y-r.y-26)*666/(r.h-26);
        if(e.left==1&&eal::active){int b=labBodyRow(x,y);if(b>=0)e.hoverPart=b;}
        else if(e.left==1&&row>=44&&row<44+29*std::size(eas::parts))e.hoverPart=eas::parts[int((row-44)/29)];
        if(e.left==0&&row>=40&&row<572){
            auto& a=eas::state;int index=int((row-40)/28)+a.scroll;
            if(index>=0&&index<a.count)e.hoverBone=a.order[index];
        }
    }else if(inECC(mouseX,mouseY)){
        auto r=dock::layout.get(dock::Viewport);
        if(y<=r.y+63||y>=r.y+r.h-39)return;
        auto inv=XMMatrixInverse(nullptr,XMLoadFloat4x4(&direct.vp));
        auto unproject=[&](float z){
            XMFLOAT3 p;XMStoreFloat3(&p,XMVector3TransformCoord(XMVectorSet(mouseX,mouseY,z,1),inv));
            return Vec{p.x,p.y,p.z};
        };
        auto origin=unproject(0),dir=lowpoly::unit(blank::sub(unproject(1),origin));
        float best=eal::active?labDistance:1e9f;
        auto point=[&](size_t i){return Vec{v[i].x,v[i].y,v[i].z};};
        for(auto [i,part]:easSkinFaces){
            if(i+2>=v.size())continue;
            float d=eas::rayFace(origin,dir,point(i),point(i+1),point(i+2));
            if(d>0&&d<best){best=d;e.hoverPart=part;if(eal::active)eal::hot=-1;}
        }
    }
    if(e.hoverPart<0&&e.hoverBone<0)return;
    int part=e.hoverPart>=0?e.hoverPart:eas::partOf(e.hoverBone);
    if(eas::camera.selected&&e.part==part)return;
    for(auto [i,b]:easSkinFaces)if(b==part&&i+2<v.size()){
        for(int k=0;k<3;++k){auto& p=v[i+k];p.r+=.06f;p.g+=.18f;p.b+=.19f;}
    }
}
static void drawEasBones(std::vector<Vertex>& v,dock::Box r){
    auto& edit=eas::edit;
    for(auto& h:edit.handles)h.z=-1;
    bool object=eal::active&&eal::selected>=0;
    if(!object&&(!eas::camera.bones||!eas::draft))return;
    auto& points=edit.screen;
    auto screen=[](float x,float y){return Vec{x/683-1,1-y/372,0};};
    auto inside=[&](Vec q){return q.z>=0&&q.z<=1&&q.x>r.x+6&&q.x<r.x+r.w-6&&q.y>r.y+63&&q.y<r.y+r.h-39;};
    auto segment=[&](Vec a,Vec b,Color color,float thickness){
        float dx=a.x-b.x,dy=a.y-b.y,k=thickness/std::max(.01f,std::hypot(dx,dy));
        quad(v,screen(b.x-dy*k,b.y+dx*k),screen(b.x+dy*k,b.y-dx*k),screen(a.x+dy*k,a.y-dx*k),screen(a.x-dy*k,a.y+dx*k),color,1);
    };
    auto project=[&](Vec p){
        XMFLOAT3 q;
        XMStoreFloat3(&q,XMVector3TransformCoord(XMVectorSet(p.x,p.y,p.z,1),XMLoadFloat4x4(&direct.vp)));
        return Vec{(q.x+1)*683,(1-q.y)*372,q.z};
    };
    auto depth=[](Vec p){return lowpoly::dot(blank::sub(p,eas::camera.eye),eas::camera.forward());};
    int count=eas::camera.bones&&eas::draft?eas::draft->rig.count:0;
    for(int b=0;b<count;++b){
        points[b]={0,0,-1};eal::visible[b]=false;
        if(eas::draft->rig.deleted[b])continue;
        Vec a=eas::camera.joints[b];float da=depth(a);
        if(da>=.013f)points[b]=project(a);
        int parent=eas::draft->rig.parent[b];
        if(parent<0||eas::draft->rig.deleted[parent])continue;
        Vec d=eas::camera.joints[parent];float dd=depth(d);
        if(da<.013f&&dd<.013f)continue;
        if(da<.013f)a=blank::mix(a,d,(.013f-da)/(dd-da));
        else if(dd<.013f)d=blank::mix(d,a,(.013f-dd)/(da-dd));
        auto& start=eal::lineA[b];auto& end=eal::lineB[b];
        start=project(a);end=project(d);
        eal::visible[b]=eal::clipLine(start,end,r.x+5,r.y+62,r.x+r.w-5,r.y+r.h-37);
    }
    float mx=(mouseX+1)*683,my=(1-mouseY)*372;
    bool onView=inECC(mouseX,mouseY)&&!easLooking;
    if(onView&&count)edit.hoverBone=easHitBone(mx,my);
    for(int b=0;b<count;++b){
        Vec a=points[b];
        bool selected=eas::camera.selected&&b==eas::state.bone;
        bool hot=b==edit.hoverBone;
        Color c=selected?shade({.36f,1,.96f},.65f+.55f*eas::pulse(identityClock)):hot?Color{.45f,1,1}:Color{1,.69f,.23f};
        if(eal::visible[b])segment(eal::lineA[b],eal::lineB[b],c,(selected||hot)?1.8f:.75f);
        if(!inside(a))continue;
        float size=(selected||hot)?5.f:2.f;
        quad(v,screen(a.x-size,a.y),screen(a.x,a.y-size),screen(a.x+size,a.y),screen(a.x,a.y+size),c,1);
    }
    auto origin=object?project(labObjects[eal::selected].world.t):points[eas::state.bone];
    if(!edit.tool||(!object&&!eas::camera.selected)||!inside(origin))return;
    int activeAxis=object?labAxis:edit.axis;
    constexpr Color axes[]={{1,.33f,.28f},{.42f,1,.42f},{.33f,.67f,1}};
    for(int k=0;k<3;++k){
        float dx=k==0?65.f:k==1?0.f:-47.f,dy=k==0?0.f:k==1?-65.f:47.f;
        auto x=std::clamp(origin.x+dx,r.x+14,r.x+r.w-14);
        auto y=std::clamp(origin.y+dy,r.y+75,r.y+r.h-48);
        Vec h=edit.handles[k]={x,y,1};
        bool hot=onView&&std::hypot(x-mx,y-my)<13;
        Color ink=activeAxis==k?shade({1,.93f,.57f},.7f+.55f*eas::pulse(identityClock)):hot?Color{1,1,.8f}:axes[k];
        segment(origin,h,ink,hot||activeAxis==k?2.2f:1.4f);
        rect(v,x/683-1-11.f/683,1-y/372+11.f/372,22.f/683,22.f/372,ink);
        text(v,k==0?"X":k==1?"Y":"Z",(x-5)/683-1,1-(y-6)/372,1.7f/372,float(width)/height,{.03f,.04f,.07f});
    }
}
static void creatorUI(std::vector<Vertex>& v,float aspect,const lowpoly::Catalog& easCatalog){
    hits.clear();catalogCount=0;direct.handles.clear();
    if(!layerPanel){direct.selected=gizmo::none;direct.handles.clear();}
    Color panel{.123f,.133f,.17f},head{.195f,.211f,.255f},black{.045f,.05f,.065f},white{.96f,.97f,.99f},muted{.68f,.71f,.76f},cyan{.31f,.94f,.94f},gold{.98f,.84f,.54f};
    if(workshop::modern){
        panel={.048f,.072f,.106f};head={.097f,.151f,.19f};
        gold={.99f,.80f,.46f};cyan={.40f,.91f,.86f};muted={.62f,.72f,.78f};
    }
    auto X=[](float x){return x/683.f-1;};auto Y=[](float y){return 1-y/372.f;};
    auto fill=[&](float x,float y,float w,float h,Color c){rect(v,X(x),Y(y),w/683.f,h/372.f,c);};
    auto label=[&](float x,float y,float w,float h,std::string s,Color c,bool mid=false,float size=2.f){
        if(s.empty())return;
        size_t cap=size_t(std::max(2.f,w/683.f*aspect*372.f/7.2f));
        if(s.size()>cap)s=s.substr(0,cap-2)+"..";
        float sc=std::min({size/372.f,h/2976.f,w/683.f*aspect/(6.f*s.size())});
        text(v,s.c_str(),X(x)+(mid?(w/683.f-sc*6*s.size()/aspect)*.5f:0),Y(y)-(h/372.f-sc*7)*.5f,sc,aspect,c);
    };
    int current=-1;
    auto button=[&](float x,float y,float w,float h,std::string title,ECCCommand run,bool active=false){
        float a=X(x),b=Y(y),cw=w/683.f,ch=h/372.f;
        float px=(mouseX+1)*683,py=(1-mouseY)*372;
        bool top=current<0||dock::layout.at(px,py)==current;
        if(current>=0){auto dest=dock::layout.get(current);auto src=eal::active?eal::canvas(current):eas::state.active?eas::canvas(current):workshop::canvas(current);px=src.x+(px-dest.x)*src.w/dest.w;py=src.y+25+(py-dest.y-26)*(src.h-25)/(dest.h-26);}
        bool over=top&&px>=x&&px<x+w&&py>=y&&py<y+h;
        if(workshop::modern){
            fill(x,y,w,h,uiLight({.085f,.124f,.171f},over,active));
            fill(x,y+h-1,w,1,active?gold:over?cyan:head);
            if(active)fill(x,y,3,h,gold);
            label(x+6,y,w-12,h,title,active?gold:over?cyan:white,true,1.75f);
            hits.push_back({a,b,cw,ch,std::move(run),current});return;
        }
        fill(x,y,w,h,active?cyan:black);
        fill(x+2,y+2,w-4,h-4,over?Color{.61f,.67f,.71f}:Color{.48f,.49f,.51f});
        fill(x+3,y+4,w-6,h-7,uiLight({.265f,.273f,.30f},over,active));
        fill(x+3,y+h-4,w-6,2,black);
        label(x+5,y,w-10,h,title,active?cyan:white,true,1.85f);
        hits.push_back({a,b,cw,ch,std::move(run),current});
    };
    auto num=[](float f){char b[32];std::snprintf(b,sizeof b,"%.2f",f);return std::string(b);};
    auto step=[&](float y,std::string title,std::string value,std::function<void(int)> change){
        label(1008,y,135,25,title,white);
        button(1146,y,34,25,"-",[change](HWND){remember();change(-1);});
        if(workshop::modern&&(section==EC::Portrait||section==EC::Shape||section==EC::Sex||section==EC::Eyes||section==EC::Rig||section==EC::Head||section==EC::Body||section==EC::Legs||layerPanel)
           &&value.find_first_not_of("0123456789.-")==std::string::npos&&title!="COLOR"){
            fill(1184,y,122,25,black);fill(1184,y+24,122,1,cyan);
            label(1188,y,12,25,"<",muted,true);label(1290,y,12,25,">",muted,true);
            hits.push_back({X(1184),Y(y),122/683.f,25/372.f,{},current,{},change});
        }
        label(1183,y,121,25,value,cyan,true);
        button(1312,y,34,25,"+",[change](HWND){remember();change(1);});
    };
    auto reset=[](HWND){resetCamera();};
    auto wheel=[&](float cx,float cy,float rad,std::function<void(int)> apply){
        for(float y=-rad;y<rad;y+=5)for(float x=-rad;x<rad;x+=5){
            float u=(x+2.5f)/rad,w=(y+2.5f)/rad;if(u*u+w*w>1)continue;
            auto c=colorwheel::sample(u,-w);fill(cx+x,cy+y,5.1f,5.1f,{c.r,c.g,c.b});
        }
        hits.push_back({X(cx-rad),Y(cy-rad),2*rad/683.f,2*rad/372.f,{},current,std::move(apply)});
    };
    auto drawContent=[&](int id){
    if(eal::active&&(id==dock::Parts||id==dock::Inspector)){
#include "AssetPanels.inl"
        return;
    }
    if(eal::studio()&&id!=dock::Viewport){
#include "AnimationPanels.inl"
    }
    if(!eal::studio()&&id==dock::Viewport&&animalPreview<0){
        if(direct.trial){
            fill(390,69,410,29,panel);label(390,69,410,29,"VISTA PREVIA / CLIC PARA APLICAR",gold,true);
        }else if(gizmo::native(direct.nativeSelection)||(layerPanel&&direct.selected<modelExtra.layers.size())){
            const char* tools[]={"W  MOVER","E  ROTAR","R  ESCALAR"};
            for(int i=0;i<3;++i)button(222+143*i,68,139,27,tools[i],[i](HWND){direct.tool=gizmo::Tool(i);direct.handles.clear();},int(direct.tool)==i);
            button(651,68,141,27,"DEL BORRAR",[](HWND){eraseSelected();});
            button(796,68,166,27,"Q SELECCIONAR",[](HWND){direct.tool=gizmo::Select;direct.handles.clear();},direct.tool==gizmo::Select);
        }
    }
    if(workshop::modern&&id==dock::Library){
        int active=chapterOf(section);
        label(21,76,223,24,modelExtra.race.empty()?"SIN RAZA":modelExtra.race,gold,true,2.3f);
        float y=106;
        for(int group=0;group<int(std::size(chapters));++group){
            bool expanded=active==group;
            button(18,y,230,28,std::string(expanded?"- ":"+ ")+chapterNames[group],[group](HWND){
                switchECC(chapters[group][0]);dock::layout.show(dock::Inspector);
            },expanded);
            y+=31;
            if(expanded){
                int rows=chapterRows[group];
                if(rows==1)continue;
                fill(24,y,2,144,gold);
                for(int j=0;j<rows;++j){
                    EC page=chapters[group][j];
                    button(33,y,214,rows==8?17:27,page==EC::Portrait?portraitPages[j]:sections[int(page)],[page,j](HWND){
                        if(page==EC::Portrait){portraitPage=j;portraitChannel=0;}
                        if(page==EC::Base)refreshLibrary();
                        switchECC(page);dock::layout.show(dock::Inspector);
                    },section==page&&(page!=EC::Portrait||portraitPage==j));
                    y+=145/rows;
                }
                y+=4;
            }
        }
        label(18,450,230,25,std::to_string(modelExtra.layers.size()+(animalPreview<0?sewing.installedIds().size():0))+" PIEZAS INSTALADAS",muted,true);
        return;
    }
    if(workshop::modern&&id==dock::Settings){
        button(18,529,230,34,"APLICAR AL JUGADOR",applyCharacter);
        button(18,569,112,30,"CARGAR",loadECC);
        button(136,569,112,30,"GUARDAR",[](HWND h){finishCreator(h,true);});
        button(18,605,112,30,"VARIANTE",[](HWND h){finishCreator(h,true,true);});
        button(136,605,112,30,"MODELOS",[](HWND){refreshLibrary();switchECC(EC::Base);dock::layout.show(dock::Inspector);});
        button(18,641,112,30,"ALEATORIO",[](HWND){remember();modelExtra={};identityLook={};appearance::randomize(look,creatorRng);randomIdentity(creatorRng);importPrimary();switchECC(EC::Race);resetCamera();});
        button(136,641,112,30,"REINICIAR",[](HWND){remember();look={};modelExtra={};identityLook={};importPrimary();resetCamera();switchECC(EC::Race);});
        fill(20,683,226,1,head);
        button(18,694,230,30,"MENU CLASICO",[](HWND){workshop::toggle();hits.clear();});
        return;
    }
    if(workshop::modern&&id==dock::Parts){
        button(276,625,120,29,"MIS PIEZAS",[](HWND){showLayers=true;},showLayers);
        button(402,625,120,29,"ESQUELETO",[](HWND){showLayers=false;},!showLayers);
        if(showLayers){
            auto garments=animalPreview<0?sewing.installedIds():std::vector<size_t>{};
            size_t total=modelExtra.layers.size()+garments.size(),pages=std::max(size_t(1),(total+5)/6);
            layerPage=std::min(layerPage,pages-1);
            if(!total)label(282,669,636,38,"ELIGE UN DISENO PARA EMPEZAR",muted,true);
            else{
                label(526,625,231,29,"CLIC PARA EDITAR",muted,true);
                button(762,625,37,29,"<",[pages](HWND){layerPage=(layerPage+pages-1)%pages;});
                label(803,625,82,29,std::to_string(layerPage+1)+" / "+std::to_string(pages),gold,true);
                button(890,625,37,29,">",[pages](HWND){layerPage=(layerPage+1)%pages;});
            }
            for(size_t i=layerPage*6;i<std::min(layerPage*6+6,total);++i){
                if(i>=modelExtra.layers.size()){
                    size_t pick=garments[i-modelExtra.layers.size()];
                    button(276+218*(i%3),661+34*((i%6)/3),213,30,std::string("SASTRE / ")+tailor::labels[pick-tailor::Inventory::pickBase],
                        [pick](HWND){selectInstalled(pick);},direct.selected==pick);
                    continue;
                }
                auto& p=modelExtra.layers[i];
                auto name=p.face?identityCatalog->faces[p.slot][p.choice-1].name:identityCatalog->parts[p.slot][p.choice-1].name;
                if(p.eyePart)name=std::string(p.eyePart==2?"PESTANAS":p.eyePart==3?"IRIS":"ESCLEROTICA")+(p.side<0?" A":p.side>0?" B":" PAR");
                button(276+218*(i%3),661+34*((i%6)/3),213,30,std::to_string(i+1)+"  "+name,[i](HWND){selectInstalled(i);});
            }
        }else{
            label(530,625,390,29,creator::anatomy[regionIndex],gold,true);
            for(size_t k=0;k<7;++k)button(276+164*(k%4),661+34*(k/4),158,30,creator::anatomy[k],[k](HWND){regionIndex=k;switchECC(EC::Rig);dock::layout.show(dock::Inspector);},regionIndex==k);
        }
        return;
    }
    if(eal::studio()&&id==dock::Viewport){
        for(int i=0;i<3;++i)button(218+i*118,550,113,29,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",
            [i](HWND){labRecord();eas::camera.frame((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)),i);});
        button(572,550,138,29,"CUADRICULA",[](HWND){labRecord();eas::camera.grid=!eas::camera.grid;},eas::camera.grid);
        button(715,550,133,29,"ORBITA  F",[](HWND){labRecord();eas::camera.focus((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)));},eas::camera.orbit);
        button(853,550,115,29,"CENTRAR",[](HWND){labRecord();eas::camera.selected=false;eas::camera.frame((eal::active?(eal::rigged?appearance::stature(labSample.look):1.f):appearance::stature(look)));});
        if(eal::active&&!eal::rigged&&eal::selected<0)return;
        button(214,66,122,30,"HUESOS H",[](HWND){labRecord();eas::camera.bones=!eas::camera.bones;},eas::camera.bones);
        constexpr const char* tools[]={"SELECCIONAR R","MOVER T","ROTAR Y","ESCALAR U"};
        for(int i=0;i<4;++i)button(341+i*157,66,152,30,tools[i],[i](HWND){labRecord();easTool(i);},eas::edit.tool==i);
        if(eal::active){
            if(eas::camera.selected&&eas::camera.bones&&eas::edit.tool&&eal::selected<0){
                int tool=eas::edit.tool;
                auto q=eas::component(eal::rigEditor.current()[eas::state.bone],tool==1?1:tool==2?0:2);
                fill(343,510,506,28,panel);
                label(345,510,502,28,std::string(eal::rigEditor.mirror?"ESPEJO   ":"")+"X "+num(q.x)+"   Y "+num(q.y)+"   Z "+num(q.z),cyan,true,1.5f);
            }
            return;
        }
        if(!studioAudio::track.sounds.empty()&&eas::state.playing){
            fill(228,110,116,50,panel);
            for(int i=0;i<13;++i){
                float h=4+39*studioAudio::track.meter(eas::state.time,i);
                fill(235+8*i,135-h*.5f,5,h,cyan);
            }
        }
        if(!easNotice.empty()&&identityClock<easNoticeEnd){fill(225,510,735,30,panel);label(225,510,735,30,easNotice,gold,true);}
        else if(eas::edit.sound>=0&&eas::edit.sound<int(studioAudio::track.sounds.size())){
            auto& event=studioAudio::settings(eas::edit.sound);
            fill(225,480,735,60,panel);
            auto title=library::nameOf(event.path.stem()).substr(0,32);
            label(225,480,735,28,"FX "+std::to_string(eas::edit.sound+1)+"  /  "+title+"  /  "+num(event.start)+" S",gold,true);
            label(225,508,735,30,"VEL "+num(event.speed)+"X   VOL "+num(event.gainDb)+" DB   GRAVES "+num(event.bassDb)+" DB",cyan,true);
        }
        else if(eas::edit.axis>=0||eas::edit.dragBone>=0||eas::edit.dragAsset>=0){
            fill(225,510,735,30,panel);label(225,510,735,30,eas::edit.dragAsset>=0?(librarySound(assetLibrary.entries[eas::edit.dragAsset])?"SUELTA EN LA PISTA DE SONIDO":"SUELTA EN LA VISTA 3D"):eas::edit.dragBone>=0?"SUELTA SOBRE EL PADRE O EN DESEMPARENTAR":"ARRASTRA PARA AJUSTAR / SHIFT PRECISION",cyan,true);
        }
        return;
    }
    if(workshop::modern&&id==dock::Viewport){
        for(int i=0;i<3;++i)button(224+i*131,550,126,29,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",[i](HWND){previewYaw=i*XM_PIDIV2;previewPitch=0;});
        button(617,550,163,29,faceFocus?"VER CUERPO":"VER ROSTRO",[](HWND){bool next=!faceFocus;resetCamera();faceFocus=next;},faceFocus);
        button(786,550,175,29,"CENTRAR",reset);
        if(playerAvatarCache.overBudget&&animalPreview<0){fill(260,504,661,32,panel);label(265,504,650,32,"LIMITE DE GEOMETRIA / REDUCE LAS CAPAS",gold,true);}
        else if(!saveError.empty()){fill(260,504,661,32,panel);label(265,504,650,32,saveError,gold,true);}
        else{fill(261,518,660,24,panel);label(266,518,650,24,layerPanel&&gizmo::transforms(direct.tool)?"ARRASTRA UN EJE   /   SHIFT PRECISION   /   ESC VOLVER":"CLIC SELECCIONA   /   ARRASTRA MUEVE   /   DERECHO GIRA",muted,true,1.5f);}
        return;
    }
    if(id==dock::Parts){
    label(14,192,173,22,"PARTE SELECCIONADA",muted);
    label(14,214,173,24,creator::anatomy[regionIndex],cyan);
    for(size_t i=0;i<7;++i){
        size_t k=i==1?2:i==2?1:i;
        button(13,244+i*33,176,28,creator::anatomy[k],[k](HWND){regionIndex=k;switchECC(EC::Rig);},regionIndex==k);
    }
        return;
    }
    if(id==dock::Settings){
        button(21,524,164,26,"APLICAR MODELO",applyCharacter);
        button(21,554,164,26,"CARGAR",loadECC);
    button(21,584,164,26,"GUARDAR",[](HWND hwnd){finishCreator(hwnd,true);});
    button(21,614,164,26,"CAMBIAR MODELO",[](HWND){refreshLibrary();switchECC(EC::Base);});
    button(21,644,164,26,"VARIANTE",[](HWND hwnd){finishCreator(hwnd,true,true);});
    button(21,674,164,26,"ALEATORIO",[](HWND){remember();modelExtra={};identityLook={};appearance::randomize(look,creatorRng);randomIdentity(creatorRng);importPrimary();switchECC(EC::Skin);});
    button(21,704,164,26,"REINICIAR",[](HWND){remember();look={};modelExtra={};identityLook={};importPrimary();resetCamera();switchECC(EC::Skin);});
        return;
    }
    if(id==dock::Viewport){
    for(int i=0;i<3;++i)button(271+i*164,555,157,27,i==0?"FRENTE":i==1?"PERFIL":"ESPALDA",[i](HWND){previewYaw=i*XM_PIDIV2;previewPitch=0;});
    button(763,555,157,27,"CENTRAR VISTA",reset);
    if(!saveError.empty()){fill(270,514,649,30,panel);label(280,514,630,30,saveError,gold,true);}
        return;
    }
    if(id==dock::Library){
    for(int i=0;i<int(std::size(sections));++i)button(220+(i%7)*148,622+(i/7)*28,143,25,sections[i],[i](HWND){switchECC(EC(i));},section==EC(i));
        return;
    }
    if(id==dock::Inspector&&layerPanel&&sewing.installed(direct.selected)){
        size_t slot=direct.selected-tailor::Inventory::pickBase;
        int which=sewing.worn[slot];
        label(1010,55,330,30,"SASTRERIA",gold,true);
        label(1010,105,330,30,std::string(tailor::labels[slot])+" / "+std::to_string(which+1),cyan,true);
        button(1010,163,330,35,"QUITAR Y CONSERVAR",[](HWND){eraseSelected();});
        button(1010,220,330,35,"ELIMINAR DEL INVENTARIO",[](HWND hwnd){
            if(!sewing.installed(direct.selected))return;
            if(gameNotice(hwnd,L"Eliminar esta prenda del inventario de sastreria? No se puede deshacer.",L"Sastreria",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
            auto previous=sewing;
            sewing.remove(sewing.worn[direct.selected-tailor::Inventory::pickBase]);
            if(sewing.stock.empty())sewing.add(0,0);
            if(!atelier::save()){sewing=std::move(previous);saveError="ERROR AL GUARDAR";return;}
            atelier::resetUndo();history.clear();layerPanel=false;direct.clear();hits.clear();saveError="PRENDA ELIMINADA";
        });
        return;
    }
    if(workshop::modern){
        fill(1007,51,3,19,gold);
        label(1016,48,330,26,layerPanel?"EDITAR  /  "+std::string(sections[int(section)]):std::string(sections[int(section)]),gold,false,2.2f);
    }else label(1006,48,338,26,sections[int(section)],cyan,false,2.2f);
    auto pick=[&](float y,size_t i,std::string title,ECCCommand fn,bool active=false){
        button(1006+(i%2)*172,y+(i/2)*31,168,28,title,std::move(fn),active);
    };
    auto pages=[&](size_t count,float y){
        catalogCount=count;size_t n=std::max(size_t(1),(count+7)/8);eccPage=std::min(eccPage,n-1);
        if(n>1){
            button(1006,y,110,25,"< ANTERIOR",[](HWND){pageECC(-1);});
            label(1117,y,118,25,std::to_string(eccPage+1)+" / "+std::to_string(n),muted,true);
            button(1236,y,110,25,"SIGUIENTE >",[](HWND){pageECC(1);});
        }
    };
    if(section==EC::Portrait||section==EC::Makeup){

        int page=section==EC::Makeup?6+makeupTab:portraitPage;
        if(section==EC::Makeup){
            static const char* tabs[]={"DELINEADO","LABIAL","RUBOR","PECAS"};
            for(int j=0;j<4;++j)button(1006+85*j,76,84,26,tabs[j],[j](HWND){makeupTab=j;portraitChannel=0;direct.clear();},j==makeupTab);
        }else label(1006,78,340,24,portraitPages[page],gold,true);
        if(modelExtra.chibi||!lowpoly::femaleBody(look.body)){
            label(1006,123,340,25,"REQUIERE CABEZA PORTRAIT",muted,true);
            button(1006,161,340,29,"MODELO BASE",[](HWND){switchECC(EC::Base);});
            return;
        }
        if(modelExtra.portraitMode==2){
            label(1006,127,340,24,"ACTIVA EL MODELO ORIGINAL",muted,true);
            button(1006,156,340,28,"MODELO BASE",[](HWND){refreshLibrary();switchECC(EC::Base);});
            return;
        }
        using namespace portrait;
        if(page>=8||(shadowEdit&&(page==1||page==3))){
            int paint=page==1?Style::LidInk:page==3?Style::EarInk:page==8?Style::Blush:Style::Freckles;
            auto& face=modelExtra.facial;
            bool ear=paint==Style::EarInk;
            if(page<6)label(1006,110,340,25,ear?"SOMBRA DE OREJA":"SOMBRA DE PARPADO",cyan,true);
            step(151,"OPACIDAD",std::to_string(ear&&!face.earLines?0:face.opacity[paint]*10)+"%",[paint,ear](int d){
                auto& f=modelExtra.facial;int& a=f.opacity[paint];
                if(ear&&!f.earLines){f.earLines=true;a=0;}
                a=std::clamp(a+d,0,10);
            });
            fill(1006,204,160,27,material(creator::rgb(face.tint[paint])));
            wheel(1260,274,77,[paint,ear](int color){
                auto& f=modelExtra.facial;f.tint[paint]=color;
                if(ear)f.earLines=true;
                if(!f.opacity[paint])f.opacity[paint]=7;
            });
            button(1006,253,160,27,"QUITAR",[paint](HWND){remember();modelExtra.facial.opacity[paint]=0;});
            button(1006,385,340,28,"RESTABLECER",[paint,ear](HWND){
                remember();auto& f=modelExtra.facial;f.tint[paint]=Style{}.tint[paint];f.opacity[paint]=Style{}.opacity[paint];
                if(ear)f.earLines=true;
            });
            if(page<6)button(1006,436,340,28,"< VOLVER",[](HWND){shadowEdit=false;direct.clear();});
            return;
        }
        static constexpr int controls[8][6]={
            {BrowHeight,BrowTilt,BrowGap,BrowThickness,LashLength,LashGap},
            {EyeWidth,EyeHeight,EyeGap,EyeTilt,IrisSize,IrisAspect},
            {NoseWidth,NoseLength,NoseTip,NoseHeight,NoseBridge,-1},
            {EarWidth,EarHeight,EarPoint,EarGap,EarTilt,EarLift},
            {LipWidth,LipHeight,Smile,MouthHeight,LipDepth,-1},
            {JawWidth,ChinLength,ChinWidth,JawDepth,ChinTip,-1},
            {-1,-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1,-1}
        };
        static constexpr const char* fields[]={"ALTURA CEJA","GIRO CEJA","PESTANAS","ANCHO OJO","ALTO OJO","TAMANO IRIS","FORMA IRIS",
            "ANCHO","LARGO","PUNTA","ANCHO","ALTURA","PUNTA","ANCHO","GROSOR","SONRISA","MANDIBULA","LARGO","ANCHO",
            "SEP. CEJAS","GROSOR","SEP. PEST.","SEPARACION","INCLINAR","ALTURA","PUENTE","SEPARACION","INCLINAR","SUBIR",
            "SUBIR","VOLUMEN","PERFIL","MENTON"};
        static constexpr int kinds[8][2]={{BrowKind,LashKind},{EyeKind,-1},{NoseKind,-1},{EarKind,-1},{MouthKind,-1},{JawKind,-1},{-1,-1},{PaintKind,-1}};
        static constexpr const char* titles[]={"CEJA","PESTANA","OJO","NARIZ","OREJA","BOCA","LABIAL","MANDIBULA"};
        static constexpr const char* names[][9]={
            {"NATURAL","RECTA","ARCO","ANGULAR"},
            {"NATURAL","CORTA","LARGA","FELINA"},
            {"NATURAL","ALMENDRA","REDONDO","FELINO"},
            {"NATURAL","RESPINGADA","REDONDA","RECTA"},
            {"NATURAL","ELFO","ELFO LARGO","REDONDA","SIN OREJAS","DUENDE","PUNTIAGUDA","CAIDA","HADA"},
            {"NATURAL","ANCHA","PEQUENA","SONRIENTE"},
            {"CLASICO","CUPIDO","REDONDO","CORAZON","FINO"},
            {"NATURAL","CUADRADA","EN V","REDONDA"}
        };
        auto& style=modelExtra.facial;
        int row=106;
        for(int family:kinds[page])if(family>=0){
            step(row,titles[family],names[family][style.type[family]],[family](int d){
                auto& n=modelExtra.facial.type[family];
                int count=portrait::options[family];n=(n+(d<0?count-1:1))%count;
            });
            row+=29;
        }
        for(int j:controls[page])if(j>=0){
            step(row,fields[j],std::to_string(style.shape[j]),[j](int d){
                auto& value=modelExtra.facial.shape[j];value=std::clamp(value+d,-10,10);
            });
            row+=29;
        }
        if(page==1){
            int slot=style.texture;
            std::string name=slot==0?"ORIGINAL":slot>48?"PNG "+std::to_string(slot-48):"IRIS "+std::to_string(slot);
            step(row,"TEXTURA",irisAvailable[slot]?name:"NO LOCAL",[](int d){
                auto& n=modelExtra.facial.texture;
                do{n=(n+(d<0?64:1))%65;}while(!irisAvailable[n]);
            });
            label(1006,450,179,22,"ARRASTRA PNG",cyan,true);
            button(1006,480,174,28,"SOMBRA PARPADO",[](HWND){selectViewportPiece(gizmo::LidZone);});
        }
        if(page==3){
            button(1006,327,340,29,style.earLines?"LINEAS DE SOMBRA / SI":"LINEAS DE SOMBRA / NO",[](HWND){
                remember();auto& lines=modelExtra.facial.earLines;lines=!lines;
            },style.earLines);
            button(1006,366,340,29,"EDITAR SOMBRA",[](HWND){selectViewportPiece(gizmo::EarInkZone);});
        }
        static constexpr int channels[][3]={{Brows,Lashes,-1},{Whites,Irises,-1},{-1,-1,-1},{-1,-1,-1},
                                              {-1,-1,-1},{-1,-1,-1},{-1,-1,-1},{Lips,LowerLip,LipEdge}};
        static constexpr const char* colors[]={"CEJAS","PESTANAS","ESCLEROTICA","IRIS","SUPERIOR","","INFERIOR","BORDE"};
        if(page==6){
            step(119,"OPACIDAD",std::to_string(style.linerStrength*10)+"%",[](int d){
                auto& n=modelExtra.facial.linerStrength;n=std::clamp(n+d,0,10);
            });
            button(1006,175,176,28,"COLOR ORIGINAL",[](HWND){remember();modelExtra.facial.liner=-1;});
            fill(1006,211,176,23,material(creator::rgb(style.liner<0?0x6a2313:style.liner)));
            wheel(1265,243,68,[](int color){modelExtra.facial.liner=color;});
        }
        if(page==7)step(147,"OPACIDAD",std::to_string(style.opacity[Style::LipAlpha]*10)+"%",[](int d){
            int& a=modelExtra.facial.opacity[Style::LipAlpha];a=std::clamp(a+d,0,10);
        });
        if(channels[page][0]>=0){
            int count=page==7?3:2;
            portraitChannel=std::clamp(portraitChannel,0,count-1);
            int dye=channels[page][portraitChannel];
            for(int j=0;j<count;++j)
                button(1006+j*(342/count),343,342/count-3,26,colors[channels[page][j]],[j](HWND){portraitChannel=j;},j==portraitChannel);
            button(1006,379,176,28,"COLOR ORIGINAL",[dye](HWND){remember();modelExtra.facial.color[dye]=-1;});
            if(style.color[dye]>=0)fill(1006,414,176,23,material(creator::rgb(style.color[dye])));
            wheel(1265,446,68,[dye](int color){modelExtra.facial.color[dye]=color;});
        }
        button(1006,526,340,29,"RESTABLECER ZONA",[page](HWND){
            remember();auto& face=modelExtra.facial;
            for(int i:controls[page])if(i>=0)face.shape[i]=0;
            for(int i:kinds[page])if(i>=0)face.type[i]=0;
            for(int i:channels[page])if(i>=0)face.color[i]=-1;
            if(page==1)face.texture=0;
            if(page==3)face.earLines=true;
            if(page==7)face.opacity[Style::LipAlpha]=10;
            if(page==6){face.liner=-1;face.linerStrength=10;}
        });
        button(1006,563,340,29,"TONO DE PIEL",[](HWND){switchECC(EC::Skin);});
        return;
    }
    if(modelExtra.chibi&&section!=EC::Skin&&section!=EC::Base&&section!=EC::Sex&&
       section!=EC::Race&&section!=EC::Motion&&section!=EC::Voice){
        label(1006,90,340,24,"CHIBI / 9 ANOS",gold,true);
        label(1006,123,340,24,"VESTUARIO BASE INTEGRADO",muted,true);
        button(1006,165,340,26,"TONO DE PIEL",[](HWND){switchECC(EC::Skin);});
        button(1006,199,340,26,"MODELO BASE",[](HWND){switchECC(EC::Base);});
        return;
    }
    if(section==EC::Skin){
        auto skin=creator::skinColor(modelExtra,look);
        int rgb=(int(skin.x*255+.5f)<<16)|(int(skin.y*255+.5f)<<8)|int(skin.z*255+.5f);
        button(1006,79,340,26,"RESTAURAR BLANCO",[](HWND){remember();modelExtra.rgb=0xffffff;});
        char hex[24];std::snprintf(hex,sizeof hex,"COLOR #%06X",unsigned(rgb));
        label(1008,109,230,22,hex,white);fill(1258,111,85,19,material(skin));
        for(int i=0;i<3;++i){int shift=16-i*8,c=(rgb>>shift)&255;
            step(136+29*i,i==0?"ROJO":i==1?"VERDE":"AZUL",std::to_string(c),[=](int d){modelExtra.rgb=(rgb&~(255<<shift))|(std::clamp(c+d*5,0,255)<<shift);});
        }
        step(224,"MATERIAL",materials::get(modelExtra.skinMaterial).name,[](int d){
            modelExtra.skinMaterial=(modelExtra.skinMaterial+materials::count+d)%materials::count;
        });
        static const int tones[]={0xffeee5,0xf3d7bb,0xe7be9b,0xe0b895,0xd69d66,0xc98c57,0xbc7f58,0xab6947,0x925735,0x72442f,0x582f25,0x38221c,0xffffff,0xb92b25,0x438634,0x858b92,0x548cca,0x7638a6};
        static const char* toneNames[]={"PORCELANA","CLARO","ARENA","BEIGE","DORADO","MIEL","CANELA","COBRE","CASTANO","MARRON","CAOBA","EBANO","BLANCO","DEMONIO","ORCO","GRIS","AZUL","VIOLETA"};
        for(int i=0;i<18;++i){
            int col=i%6,row=i/6;
            float x=1008+col*56.f,y=251+row*25.f;
            auto c=creator::rgb(tones[i]);fill(x,y,51,21,material(c));
            hits.push_back({X(x),Y(y),51/683.f,21/372.f,[i](HWND){remember();modelExtra.rgb=tones[i];},current});
            hits.back().tryOn=[i](creator::Snapshot& sample){sample.extra.rgb=tones[i];};
        }
        wheel(1176,447,112,[](int c){modelExtra.rgb=c;});
        button(1008,562,164,26,"PIEL",[](HWND){remember();modelExtra.skinMaterial=creator::naturalSkin;},modelExtra.skinMaterial==creator::naturalSkin);
        button(1180,562,164,26,"ORIGINAL",[](HWND){remember();modelExtra.skinMaterial=0;},!modelExtra.skinMaterial);return;
    }
    if(section==EC::Rig||section==EC::Head||section==EC::Body||(section==EC::Legs&&legAdjust)){
        size_t k=section==EC::Head?1:section==EC::Body?2:section==EC::Legs?(regionIndex==6?6:5):regionIndex;
        size_t zone=direct.nativeSelection;
        if(!gizmo::native(zone)&&k==1)zone=gizmo::HeadZone;
        int panelIndex=gizmo::panel(zone);
        if(panelIndex>=0){
            step(79,"ZONA",lowpoly::panelNames[panelIndex],[panelIndex](int d){
                constexpr int count=int(std::size(gizmo::byPanel));
                if(section==EC::Head){
                    constexpr size_t keys[]={gizmo::HeadZone,gizmo::FaceZone,gizmo::ScalpZone};
                    int j=gizmo::byPanel[panelIndex]==keys[1]?1:gizmo::byPanel[panelIndex]==keys[2]?2:0;
                    selectViewportPiece(keys[(j+(d<0?2:1))%3]);return;
                }
                int next=(panelIndex+count+(d<0?-1:1))%count;selectViewportPiece(gizmo::byPanel[next]);
            });
            auto edit=modelExtra.zones.count(zone)?modelExtra.zones.at(zone):creator::Transform{};
            static const char* axes[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ANCHO X","ALTO Y","PROF. Z"};
            for(int j=0;j<9;++j)step(114+j*35,axes[j],num(edit.values[j]),[j,zone](int d){
                auto& a=modelExtra.zones[zone].values[j];
                a=std::clamp(a+d*(j<3?.005f:j<6?3.f:.025f),j<3?-2.f:j<6?-360.f:.15f,j<3?2.f:j<6?360.f:4.f);
            });
            button(1006,439,340,28,"RESTABLECER ZONA",[zone](HWND){
                remember();modelExtra.zones.erase(zone);gizmo::setHidden(modelExtra,zone,false);
            });
            button(1006,479,340,28,"MOSTRAR ZONAS OCULTAS",[](HWND){remember();modelExtra.hiddenZones=modelExtra.hiddenDigits=0;});
            return;
        }
        if(section==EC::Legs)button(1006,79,340,27,"< TIPOS DE PIERNAS",[](HWND){legAdjust=false;});
        else label(1007,79,330,28,creator::anatomy[k],white);
        const char* fields[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ANCHO X","ALTO Y","PROF. Z"};
        for(int j=0;j<9;++j)step(114+j*35,fields[j],num(modelExtra.body[k].values[j]),[k,j](int d){
            auto& val=modelExtra.body[k].values[j];val=std::clamp(val+d*(j<3?.01f:j<6?15.f:.05f),j<3?-4.f:j<6?-360.f:.1f,j<3?4.f:j<6?360.f:4.f);
        });
        button(1006,439,340,28,"RESTABLECER AJUSTE",[k](HWND){remember();modelExtra.body[k]={};});
        if(section==EC::Legs){
            static const char* legs[]={"AMBAS","IZQUIERDA","DERECHA","NINGUNA"};
            step(551,"PIERNAS",legs[modelExtra.legs],[](int d){modelExtra.legs=(modelExtra.legs+4+d)%4;});
            for(int i=0;i<2;++i)pick(478,i,i?"IZQUIERDA":"DERECHA",[i](HWND){regionIndex=5+i;},k==5+i);
            button(1006,517,340,28,"COPIAR A OTRA PIERNA",[k](HWND){remember();modelExtra.body[11-k]=modelExtra.body[k];});
        }else button(1006,478,340,28,"PROPORCIONES",[](HWND){switchECC(EC::Shape);});
        return;
    }
    if(section==EC::Shape){
        button(1006,551,340,26,"FORMA Y SEPARACION DEL PECHO >",[](HWND){switchECC(EC::Sex);});
        for(size_t j=0;j<appearance::EyeSize;++j)step(84+j*36,appearance::morphLabels[j],num(look.morph[j]),[j](int d){
            look.morph[j]=std::clamp(look.morph[j]+d*.05f,appearance::low[j],appearance::high[j]);
        });
        step(372,"MUSCULATURA",std::to_string(modelExtra.muscle),[](int d){modelExtra.muscle=std::clamp(modelExtra.muscle+d,-10,10);});
        step(408,"GRASA",std::to_string(modelExtra.fat),[](int d){modelExtra.fat=std::clamp(modelExtra.fat+d,-10,10);});
        step(448,"NARIZ",num(identityLook.nose),[](int d){identityLook.nose=std::clamp(identityLook.nose+d*.05f,.7f,1.3f);});
        if(look.body==lowpoly::age16)return;
        step(484,"PECHOS",std::to_string(modelExtra.chest),[](int d){modelExtra.chest=std::clamp(modelExtra.chest+d,0,6);});
        step(520,"GLUTEOS",std::to_string(modelExtra.glutes),[](int d){modelExtra.glutes=std::clamp(modelExtra.glutes+d,0,6);});
        return;
    }
    if(section==EC::Race){
        label(1006,496,340,24,"EDITA EL MODELO EN LA BIBLIOTECA",muted,true);
        label(1006,523,340,24,"VUELVE A RAZA PARA GUARDAR",cyan,true);
        if(raceReadOnly)label(1006,460,338,26,"ERROR AL LEER RACES.EDW",gold);
        pages(raceList.size(),222);
        for(size_t i=eccPage*8;i<std::min(raceList.size(),eccPage*8+8);++i){
            auto& entry=raceList[i];
            pick(90,i%8,entry.model.extra.race,[i](HWND){
                remember();auto& r=raceList[i];animalPreview=-1;
                if(r.preset){
                    look=r.model.look;identityLook=r.model.identity;modelExtra=r.model.extra;
                    importPrimary();modelPath.clear();resetCamera();
                }else modelExtra.race=r.model.extra.race;
            },entry.model.extra.race==modelExtra.race);
        }
        label(1008,260,332,28,"ACTUAL / "+modelExtra.race,cyan);
        button(1006,297,340,28,"GUARDAR COMO NUEVA RAZA",[](HWND h){changeRace(h,0);});
        if(races::find(raceList,modelExtra.race)<raceList.size()){
            pick(335,0,"EDITAR FORMA",[](HWND){switchECC(EC::Shape);});
            pick(335,1,"RENOMBRAR",[](HWND h){changeRace(h,1);});
            button(1006,373,340,28,"GUARDAR CAMBIOS DE RAZA",[](HWND h){changeRace(h,2);});
            button(1006,410,340,28,"ELIMINAR RAZA",[](HWND h){changeRace(h,3);});
        }
        return;
    }
    auto chooseBody=[](size_t id,bool child){
        remember();
        if(child!=modelExtra.chibi){
            int rgb=modelExtra.rgb,skin=modelExtra.skin,finish=modelExtra.skinMaterial;
            size_t tone=look.skin;
            modelExtra={};identityLook={};look={};modelPath.clear();
            modelExtra.rgb=rgb;modelExtra.skin=skin;modelExtra.skinMaterial=finish;look.skin=tone;
            modelExtra.chibi=child;modelExtra.eyesConfigured=child;
            animalPreview=-1;direct.clear();layerIndex=0;layerPanel=false;resetCamera();
        }
        look.body=id;
        if(!child)importPrimary();
    };
    if(section==EC::Base){
        if(lowpoly::femaleBody(look.body)&&!modelExtra.chibi){
            label(1006,264,340,23,"ROSTRO",gold,true);
        static constexpr const char* modes[]={"AMBOS","ORIGINAL","CAPAS"};
        for(int j=0;j<3;++j)button(1006+j*115,294,110,27,modes[j],[j](HWND){
            remember();modelExtra.portraitMode=j;direct.clear();
        },modelExtra.portraitMode==j);
        }
        std::vector<std::filesystem::path> models;
        for(const auto& e:assetLibrary.entries)if(e.path.extension()==".edmodel"&&std::find(models.begin(),models.end(),e.path)==models.end())models.push_back(e.path);
        const size_t count=lowpoly::familyCount+3+models.size();
        pages(count,219);
        for(size_t i=eccPage*8;i<std::min(count,eccPage*8+8);++i){
            if(i<lowpoly::familyCount){
                pick(89,i%8,lowpoly::bodyLabels[i],[i](HWND hwnd){
                    if(gameNotice(hwnd,L"Cambiar a un modelo base nuevo?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=-1;modelPath.clear();look={};identityLook={};modelExtra={};look.body=i;importPrimary();history.clear();saveError.clear();resetCamera();
                },!modelExtra.chibi&&animalPreview<0&&modelPath.empty()&&size_t(lowpoly::femaleBody(look.body))==i);
            }else if(i<lowpoly::familyCount+2){
                int animal=int(i-lowpoly::familyCount);
                pick(89,i%8,animal==0?"LOBO":"CERDO",[animal](HWND hwnd){
                    if(gameNotice(hwnd,L"Ver modelo animal y descartar el borrador?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=animal;modelPath.clear();history.clear();saveError.clear();resetCamera();
                },animalPreview==animal);
            }else if(i==lowpoly::familyCount+2){
                pick(89,i%8,"CHIBI 9 ANOS",[chooseBody](HWND){
                    chooseBody(lowpoly::age25,true);modelExtra.rgb=0xffffff;
                },animalPreview<0&&modelExtra.chibi);
            }else{
                auto path=models[i-lowpoly::familyCount-3];
                pick(89,i%8,library::nameOf(path.stem()),[path](HWND hwnd){
                    creator::Snapshot m;if(!readTemplate(path,m)){saveError="MODELO INVALIDO";return;}
                    if(gameNotice(hwnd,L"Cargar este modelo y descartar los cambios actuales?",L"ECC",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                    animalPreview=-1;modelPath=path;look=m.look;identityLook=m.identity;modelExtra=std::move(m.extra);importPrimary();history.clear();saveError.clear();resetCamera();
                },modelPath==path);
            }
        }
        return;
    }
    if(section==EC::Sex){
        bool female=lowpoly::femaleBody(look.body);
        pick(80,0,"HOMBRE",[chooseBody](HWND){chooseBody(0,false);},!female);
        pick(80,1,"MUJER",[chooseBody](HWND){if(!look.body)chooseBody(lowpoly::age25,false);},female);
        if(female){
            constexpr size_t ages[]={lowpoly::age25,lowpoly::age16,lowpoly::age25,lowpoly::age35};
            for(int i=0;i<4;++i){
                size_t id=ages[i];
                button(1006+i*86,111,83,25,i==0?"9 ANOS":i==1?"16 ANOS":i==2?"25 ANOS":"35 ANOS",
                    [chooseBody,id,i](HWND){chooseBody(id,i==0);},i==0?modelExtra.chibi:!modelExtra.chibi&&look.body==id);
            }
        }
        if(modelExtra.chibi||look.body==lowpoly::age16)return;
        label(1006,140,340,24,"FORMA DEL PECHO",gold);
        for(int i=0;i<morphology::count;++i){
            pick(171,i,morphology::profiles[i].name,[i](HWND){remember();modelExtra.chestType=i;},modelExtra.chestType==i);
            if(modelExtra.chestType!=i)hits.back().tryOn=[i](creator::Snapshot& sample){sample.extra.chestType=i;};
        }
        step(315,"SEPARACION",std::to_string(modelExtra.chestGap),[](int d){modelExtra.chestGap=std::clamp(modelExtra.chestGap+d,-8,8);});
        step(351,"TAMANO",std::to_string(modelExtra.chest),[](int d){modelExtra.chest=std::clamp(modelExtra.chest+d,0,6);});
        label(1006,390,340,25,"MISMO TAMANO QUE EN FORMA",muted,true);
        button(1006,427,340,28,"RESTABLECER PERFIL Y SEPARACION",[](HWND){remember();modelExtra.chestType=modelExtra.chestGap=0;});
        button(1006,466,340,28,"QUITAR VOLUMEN",[](HWND){remember();modelExtra.chest=0;});
        button(1006,521,340,29,"< FORMA CORPORAL",[](HWND){switchECC(EC::Shape);});
        return;
    }
    if(section==EC::Motion||section==EC::Voice){
        bool voice=section==EC::Voice;
        size_t count=1+(voice?identityCatalog->voices.size():identityCatalog->motions.size());
        pages(count,219);
        for(size_t i=eccPage*8;i<std::min(count,eccPage*8+8);++i){
            std::string name=i?(voice?identityCatalog->voices[i-1].name:identityCatalog->motions[i-1].name):(voice?"NINGUNO":"POR DEFECTO");
            if(!voice&&i){
                auto split=name.find(' ');
                if(split!=std::string::npos)name.erase(0,split+1);
                name=std::to_string(i)+" "+name;
            }
            pick(86,i%8,name,[i,voice](HWND){
                remember();if(voice){identityLook.voice=i;if(i)voiceSound(2);}else identityLook.motion=i;
            },i==(voice?identityLook.voice:std::max<size_t>(1,identityLook.motion)));
        }
        if(!voice){
            const auto& motions=identityCatalog->motions;
            if(!motions.empty()&&identityLook.motion<=motions.size()){
                const auto& selected=motions[identityLook.motion?identityLook.motion-1:0];
                label(1006,255,340,25,selected.name,cyan);
                label(1006,282,340,25,num(selected.length)+" S / "+selected.category(),white);
            }
            step(313,"ESTADO",states::labels[actionChoice],[](int d){
                actionChoice=(actionChoice+states::Count+d)%states::Count;
                identityLook.motion=modelExtra.actions[actionChoice];eccPage=identityLook.motion/8;
            });
            auto chosen=modelExtra.actions[actionChoice];
            label(1007,344,339,24,chosen?"USO / "+motions[chosen-1].name:actionChoice==states::Idle?"USO / GIRL IDLE":"USO / POR DEFECTO",cyan);
            pick(375,0,"ASIGNAR",[](HWND){
                if(!identityLook.motion)identityLook.motion=1;
                remember();modelExtra.actions[actionChoice]=identityLook.motion;saveError="ASIGNADA";
            });
            pick(375,1,"POR DEFECTO",[](HWND){remember();modelExtra.actions[actionChoice]=0;identityLook.motion=0;});
            label(1006,406,340,21,"BIBLIOTECAS",muted);
            pick(428,0,"INICIO",[](HWND){eccPage=0;});
            const char* groups[]={"Studio2","base_blank","default_girl","MPM","kimetsu","epicfight","parcool","YSM"};
            for(size_t k=0;k<std::size(groups);++k){
                auto it=std::find_if(motions.begin(),motions.end(),[&](const auto& m){return m.name.starts_with(groups[k]);});
                if(it==motions.end())continue;
                size_t page=(size_t(it-motions.begin())+1)/8;
                pick(428,k+1,groups[k],[page](HWND){eccPage=page;});
            }
        }
        if(voice&&identityLook.voice)for(size_t i=0;i<3;++i)pick(260,i,i==0?"MAGIA":i==1?"ATAQUE":"PROBAR VOZ",[i](HWND){voiceSound(i);});
        return;
    }
    bool irisTab=section==EC::Iris;
    bool lashes=section==EC::Lashes;
    bool eyes=section==EC::Eyes||irisTab||lashes;
    bool face=eyes||section==EC::Face||section==EC::Tattoo||section==EC::Marks;
    std::vector<size_t> slots;
    switch(section){
        case EC::Eyes:case EC::Iris:case EC::Lashes:
            slots={0};
            if(!lashes&&!creator::instances(modelExtra,true,1).empty())slots.push_back(1);
            break;
        case EC::Face:slots={2,3,6};break;
        case EC::Tattoo:slots={4};break;
        case EC::Marks:slots={5,6};break;
        case EC::Hair:slots={4};break;
        case EC::Legs:slots={1};break;
        case EC::Ears:slots={5};break;
        case EC::Tail:slots={6};break;
        case EC::Wings:slots={7};break;
        case EC::Horns:slots={9};break;
        case EC::Back:slots={11};break;
        case EC::Clothes:slots={0,1,2,3};break;
        case EC::Armor:slots.assign(std::begin(identity::armorBanks),std::end(identity::armorBanks));break;
        default:slots={8,9,10,12,13,14,15};break;
    }
    subIndex=std::min(subIndex,slots.size()-1);
    size_t slot=slots[subIndex];
    bool linked=irisTab&&slot==0;
    size_t resource=linked?1:slot;
    auto ids=creator::instances(modelExtra,face,slot);
    auto eligible=[&](size_t choice){
        if(!face&&identity::armor(identityCatalog->parts[slot][choice-1])!=(section==EC::Armor))return false;
        if(section==EC::Armor)return identity::armorSocket(slot,identityCatalog->parts[slot][choice-1])==subIndex;
        if(!face&&slot==1)return mpm::alternative(*identityCatalog,choice)==(section==EC::Legs);
        if(face||slot!=9)return true;
        auto name=library::lower(identityCatalog->parts[slot][choice-1].name);
        bool horn=name.find("cuern")!=std::string::npos||name.find("horn")!=std::string::npos||name.find("asta ")!=std::string::npos;
        return horn==(section==EC::Horns);
    };
    std::erase_if(ids,[&](size_t i){auto& part=modelExtra.layers[i];return (eyes&&!slot&&((part.eyePart==2)!=lashes))||!eligible(part.choice);});
    layerIndex=ids.empty()?0:std::min(layerIndex,ids.size()-1);
    bool equipped=!ids.empty();size_t index=equipped?ids[layerIndex]:0;
    auto labelAt=[&](size_t i){return std::string(face?identity::faceLabels[i]:identity::partLabels[i]);};
    auto nameAt=[&](size_t i){return face?identityCatalog->faces[resource][i-1].name:identityCatalog->parts[slot][i-1].name;};
    bool dual=!face&&equipped&&identity::dualColor(slot,identityCatalog->parts[slot][modelExtra.layers[index].choice-1]);
    if(layerPanel&&equipped){
        auto& l=modelExtra.layers[index];
        direct.selected=index;
        bool irisOnly=linked&&l.iris;
        step(77,irisOnly?"IRIS "+std::to_string(index+1):workshop::modern?"ID "+std::to_string(index+1):"PIEZA",std::to_string(layerIndex+1)+" / "+std::to_string(ids.size()),[n=ids.size()](int d){layerIndex=(layerIndex+n+d)%n;});
        const char* names[]={"POS X","POS Y","POS Z","ROT X","ROT Y","ROT Z","ESCALA"};
        if(l.face){names[2]="CONTORNO Z";names[3]="INCLINAR";names[4]="GIRO PIEL";}
        auto pose=creator::poseOf(l,irisOnly);
        float val[]={pose.x,pose.y,pose.z,pose.rx,pose.ry,pose.angle,pose.scale};
        for(int j=0;j<7;++j)step(108+j*30,names[j],num(val[j]),[index,j,irisOnly](int d){
            auto p=creator::poseOf(modelExtra.layers[index],irisOnly);float* fields[]={&p.x,&p.y,&p.z,&p.rx,&p.ry,&p.angle,&p.scale};
            float& f=*fields[j];float speed=j<3?(p.face?.005f:.025f):j<6?15.f:.1f;
            f=std::clamp(f+d*speed*(keys[VK_SHIFT]?5.f:1.f),j<3?-4.f:j<6?-360.f:.05f,j<3?4.f:j<6?360.f:5.f);
            setEyePose(index,p,irisOnly);
        });
        if(eyes){
            if(lashes)label(1006,318,340,25,"PESTANAS",gold,true);
            else {
            pick(318,0,"ESCLEROTICA",[index](HWND){section=EC::Eyes;},!irisTab);
            pick(318,1,"IRIS",[](HWND){section=EC::Iris;},irisTab);
            }
            pick(349,0,eyeMirror?"ESPEJO SI":"ESPEJO NO",[](HWND){eyeMirror=!eyeMirror;},eyeMirror);
            pick(349,1,"RESTABLECER",[index,irisOnly](HWND){
                remember();auto p=modelExtra.layers[index];p.reset();setEyePose(index,p,irisOnly);
            });
            pick(381,0,irisOnly?"QUITAR IRIS":"QUITAR PIEZA",[index,irisOnly](HWND){
                remember();removeFeature(index,irisOnly);
                layerPanel=false;
            });
            pick(381,1,"< VOLVER",[](HWND){layerPanel=false;});
            button(1006,416,180,28,"COLOR ORIGINAL",[index,irisOnly](HWND){
                remember();auto& p=modelExtra.layers[index];if(irisOnly)p.irisRGB=-1;else{p.customRGB=-1;p.tint=0;}
            });
            wheel(1268,509,62,[index,irisOnly](int c){auto paint=[&](size_t i){auto& p=modelExtra.layers[i];if(irisOnly)p.irisRGB=c;else{p.customRGB=c;p.skin=false;}};
                paint(index);auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)paint(other);});
            return;
        }
        if(dual){
            pick(318,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
            pick(318,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
        }else step(318,"COLOR",l.customRGB>=0?"RGB":l.tint?std::to_string(l.tint):"ORIGINAL",[index](int d){auto& p=modelExtra.layers[index];p.customRGB=-1;p.skin=false;p.tint=(p.tint+9+d)%9;});
        auto changeAnchor=[index](int d){
            remember();auto& p=modelExtra.layers[index];p.anchor=(p.anchor+7+d)%7;
            if(p.face){p.x=p.side&&p.slot<=2?-p.side*.0558f:0.f;p.y=p.z=p.rx=p.ry=0;}
        };
        button(1006,349,34,27,"<",[changeAnchor](HWND){changeAnchor(-1);});
        label(1043,349,266,27,std::string("ANCLA / ")+(l.anchor?creator::anatomy[l.anchor]:"ORIGINAL"),cyan,true);
        button(1312,349,34,27,">",[changeAnchor](HWND){changeAnchor(1);});
        pick(381,0,l.skin?"COLOR PIEL / SI":"COLOR PIEL / NO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.skin=!p.skin;},l.skin);
        if(l.face)label(1006,445,190,17,"AJUSTE AUTOMATICO",cyan,true);
        pick(381,1,"RESTABLECER",[index](HWND){remember();modelExtra.layers[index].reset();});
        pick(413,0,eyes?"QUITAR OJO":"QUITAR",[index](HWND){remember();modelExtra.layers.erase(modelExtra.layers.begin()+index);layerPanel=false;});
        pick(413,1,"< VOLVER",[](HWND){layerPanel=false;});
        if(dual){
            int selected=secondaryColor?l.secondaryMaterial:l.primaryMaterial;
            const auto& garment=identityCatalog->parts[slot][l.choice-1];
            identity::Triangle sample{};sample.channel=secondaryColor?1:0;sample.color=garment.garmentColor;
            auto preset=original::fabric(garment,sample);
            int actual=selected?selected:(preset==original::Plain?0:int(preset)-1000);
            step(447,"MATERIAL",original::fabricNames[actual],[index](int d){
                auto& p=modelExtra.layers[index];int& value=secondaryColor?p.secondaryMaterial:p.primaryMaterial;
                value=(value+original::fabricCount+d)%original::fabricCount;
            });
            if(selected==0)label(1008,476,340,18,"MATERIAL DE LA PRENDA",muted,true,1.3f);
        }
        static constexpr int colors[]={0xffffff,0x202028,0xb92b38,0xff9536,0xffd452,0x42cd84,0x409bff,0x9856d8};
        for(int k=0;k<8;++k){
            float x=1008+(k%4)*45.f,y=(dual?498:464)+(k/4)*32.f;fill(x,y,41,27,material(creator::rgb(colors[k])));
            hits.push_back({X(x),Y(y),41/683.f,27/372.f,[index,k,dual](HWND){
                remember();auto& part=modelExtra.layers[index];if(dual&&secondaryColor)part.secondaryRGB=colors[k];else part.customRGB=colors[k];part.skin=false;
            },current});
        }
        if(dual)button(1008,563,180,24,"COLOR ORIGINAL",[index](HWND){
            remember();auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=-1;else{p.customRGB=-1;p.tint=0;}p.skin=false;
        });
        int swatch=dual&&secondaryColor?l.secondaryRGB:l.customRGB;
        if(swatch>=0){
            char code[12];std::snprintf(code,sizeof code,"#%06X",unsigned(swatch));
            fill(1008,dual?593:536,40,24,material(creator::rgb(swatch)));
            label(1054,dual?593:536,133,24,code,white);
        }
        wheel(1268,dual?544:510,62,[index,dual](int c){auto& part=modelExtra.layers[index];if(dual&&secondaryColor)part.secondaryRGB=c;else part.customRGB=c;part.skin=false;});
        return;
    }
    layerPanel=false;
    if(section==EC::Legs){
        button(1006,77,340,27,"AJUSTAR PIERNAS Y VISIBILIDAD",[](HWND){legAdjust=true;});
    }else if(section==EC::Hair){
        label(1006,77,340,25,"TODOS LOS PEINADOS",gold,true);
    }else if(section==EC::Tail){
        const auto& list=identityCatalog->parts[6];
        auto first=std::find_if(list.begin(),list.end(),[](const auto& p){return p.ysmTail!=0;});
        if(first!=list.end()){
            const size_t page=size_t(first-list.begin())/8;
            button(1006,77,340,26,"IR A COLAS YSM",[page](HWND){eccPage=page;});
        }
    }else if(lashes)label(1006,77,340,26,"PESTANAS",gold,true);
    else if(eyes&&slots.size()==1){
        pick(77,0,"ESCLEROTICA",[](HWND){section=EC::Eyes;eccPage=0;},!irisTab);
        pick(77,1,"IRIS",[](HWND){section=EC::Iris;eccPage=0;},irisTab);
    }else if(slots.size()>1)step(79,"SECCION",section==EC::Armor?identity::armorLabels[subIndex]:eyes?(slot?"IRIS SUELTO":"VINCULADO"):labelAt(slot),[n=slots.size()](int d){subIndex=(subIndex+n+d)%n;eccPage=layerIndex=0;});
    size_t count=face?identityCatalog->faces[resource].size():identityCatalog->parts[slot].size();
    std::vector<size_t> options;
    for(size_t choice=1;choice<=count;++choice)if(eligible(choice))options.push_back(choice);
    const size_t prefix=section==EC::Hair?lowpoly::hairCount+1:section==EC::Legs?1:0;
    count=prefix+options.size();pages(count,236);
    size_t selected=equipped?(linked?modelExtra.layers[index].iris:modelExtra.layers[index].choice):0;
    for(size_t j=eccPage*8;j<std::min(count,eccPage*8+8);++j){
        if(j<prefix){
            bool hair=section==EC::Hair;
            auto applyBase=[hair,j](auto& app,auto& identity,auto& extra){
                if(hair){app.hair=j;identity.part[4]=0;}
                else if(mpm::alternative(*identityCatalog,identity.part[1]))identity.part[1]=0;
                std::erase_if(extra.layers,[hair](const auto& p){
                    return !p.face&&(hair?p.slot==4:p.slot==1&&mpm::alternative(*identityCatalog,p.choice));
                });
            };
            bool currentBase=!equipped&&(!hair||j==look.hair);
            pick(110,j%8,hair?(j?lowpoly::hairLabels[j-1]:"NINGUNO"):"BASE BLANK",[applyBase](HWND){
                remember();applyBase(look,identityLook,modelExtra);layerIndex=0;direct.clear();
            },currentBase);
            if(!currentBase)hits.back().tryOn=[applyBase](creator::Snapshot& sample){applyBase(sample.look,sample.identity,sample.extra);};
            continue;
        }
        size_t choice=options[j-prefix];
        bool armorSection=section==EC::Armor;
        auto apply=[face,slot,linked,choice,eyes,equipped,index,armorSection,lashes](auto& app,auto& identity,auto& extra){
            if(!face&&slot==4){app.hair=0;identity.part[4]=0;}
            if(!equipped){
                creator::Layer piece{face,slot,linked?size_t(1):choice};
                if(eyes){
                    piece.side=-1;
                    if(!slot)piece.eyePart=lashes?2:1;
                }
                extra.layers.push_back(piece);
            }
            if(equipped&&index>=extra.layers.size())return;
            auto& target=equipped?extra.layers[index]:extra.layers.back();
            if(linked){
                if(!target.iris)target.irisPose=creator::Layer{}.irisPose;
                target.iris=choice;
            }
            else{
                if(!face&&slot==10){
                    auto& parts=identityCatalog->parts[slot];
                    if(parts[choice-1].useSkin||parts[target.choice-1].useSkin)target.skin=parts[choice-1].useSkin;
                }
                if(target.eyePart==3)target.eyePart=1;
                creator::replacePiece(target,choice);
                if(armorSection)creator::exclusiveArmor(extra,*identityCatalog,equipped?index:extra.layers.size()-1);
            }
            if(eyes&&!equipped&&extra.layers.size()<256){
                auto right=target;right.side=1;extra.layers.push_back(right);
            }else if(eyes&&equipped&&eyeMirror){
                size_t other=otherEye(index);
                if(other<extra.layers.size()){
                    if(linked)extra.layers[other].iris=choice;
                    else{extra.layers[other].choice=choice;if(extra.layers[other].eyePart==3)extra.layers[other].eyePart=1;}
                }
            }
        };
        pick(110,j%8,lashes?"PESTANAS "+std::to_string(choice):section==EC::Eyes&&!slot?"ESCLERA "+std::to_string(choice):nameAt(choice),[apply,equipped](HWND){
            if(!equipped&&modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();apply(look,identityLook,modelExtra);
            if(!equipped){showLayers=true;layerPage=(modelExtra.layers.size()-1)/6;}
        },selected==choice);
        if(selected!=choice)hits.back().tryOn=[apply](creator::Snapshot& sample){apply(sample.look,sample.identity,sample.extra);};
    }
    if(!count)label(1008,148,334,26,"SIN MODELOS DISPONIBLES",muted);
    if(section==EC::Hair&&!equipped){
        static const char* colors[]={"NEGRO","CAFE OSCURO","CASTANO","CAFE CLARO","RUBIO","RUBIO CLARO","ROJO","COBRIZO","BLANCO","GRIS","MORADO","AZUL"};
        step(265,"COLOR",modelExtra.hairRGB>=0?"RGB":modelExtra.hairTone<0?"BASE":colors[modelExtra.hairTone],[](int d){modelExtra.hairRGB=-1;auto& t=modelExtra.hairTone;t=t<0?(d<0?11:0):(t+12+d)%12;});
        fill(1008,301,335,25,material(modelExtra.hairRGB>=0?creator::rgb(modelExtra.hairRGB):modelExtra.hairTone<0?appearance::hairPalette[look.hairColor]:creator::rgb(creator::hairColors[modelExtra.hairTone])));
        button(1006,344,340,27,"QUITAR PEINADO",[](HWND){remember();look.hair=0;identityLook.part[4]=0;std::erase_if(modelExtra.layers,[](const auto& l){return !l.face&&l.slot==4;});});
        wheel(1176,470,88,[](int c){modelExtra.hairRGB=c;});
        if(modelExtra.hairRGB>=0){
            char hex[16];std::snprintf(hex,sizeof hex,"#%06X",unsigned(modelExtra.hairRGB));
            label(1006,563,340,23,hex,cyan,true);
        }
        return;
    }
    bool pair=section!=EC::Armor&&creator::pairedSlot(face,slot)&&(face||slot!=9||section==EC::Horns);
    if(pair&&count){
        size_t choice=options[std::min(eccPage*8,options.size()-1)];
        auto makePiece=[=](bool single){
            creator::Layer part=equipped?modelExtra.layers[index]:creator::Layer{face,slot,linked?size_t(1):choice};
            if(!equipped&&eyes&&!slot){part.eyePart=lashes?2:1;if(linked)part.iris=choice;}
            if(linked&&!part.iris)part.iris=choice;
            size_t occupied=ids.size();
            auto added=single?workshop::nextIndividual(part,modelExtra,ids):workshop::place(part,occupied,false);
            if(!face&&occupied){
                added.y=std::clamp(part.y+.045f,-4.f,4.f);
                added.x=part.x;added.z=part.z;
            }
            return added;
        };
        auto add=[makePiece,n=ids.size()](bool single){
            if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();modelExtra.layers.push_back(makePiece(single));layerIndex=n;
            layerPage=(modelExtra.layers.size()-1)/6;showLayers=true;
        };
        button(1006,264,207,26,"AGREGAR INDIVIDUAL",[add](HWND){add(true);});
        hits.back().tryOn=[makePiece](creator::Snapshot& sample){sample.extra.layers.push_back(makePiece(true));};
        button(1217,264,129,26,"AGREGAR PAR",[add](HWND){add(false);});
        hits.back().tryOn=[makePiece](creator::Snapshot& sample){sample.extra.layers.push_back(makePiece(false));};
    }else label(1008,264,338,24,selected?"ACTUAL / "+nameAt(selected):equipped?"SIN IRIS":linked?"ELIGE IRIS PARA CREAR UN OJO":"ELIGE UNA PIEZA",cyan);
    if(equipped){
        auto& layer=modelExtra.layers[index];
        step(292,workshop::modern?"ID "+std::to_string(index+1):eyes?"OJO":"PIEZA",std::to_string(layerIndex+1)+" / "+std::to_string(ids.size()),[n=ids.size()](int d){layerIndex=(layerIndex+n+d)%n;});
        auto duplicate=[index,n=ids.size()](bool reflect){
            if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
            remember();auto copy=modelExtra.layers[index];
            if(reflect)copy.mirror=!copy.mirror;
            else copy.y=std::clamp(copy.y+(copy.face?.03f:.05f),-4.f,4.f);
            modelExtra.layers.push_back(copy);layerIndex=n;
        };
        if(section==EC::Legs)pick(321,0,"AJUSTAR",[](HWND){legAdjust=true;});
        else if(section==EC::Armor)label(1006,321,164,27,"1 POR ESPACIO",muted,true);
        else pick(321,0,"DUPLICAR",[duplicate](HWND){duplicate(false);});
        pick(321,1,linked?"QUITAR IRIS":"QUITAR",[index,linked](HWND){
            remember();
            removeFeature(index,linked);layerIndex=0;
        });
        if(eyes)pick(351,0,eyeMirror?"ESPEJO SI":"ESPEJO NO",[](HWND){eyeMirror=!eyeMirror;},eyeMirror);
        else pick(351,0,"ESPEJO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.mirror=!p.mirror;},layer.mirror);
        if(section==EC::Legs)pick(351,1,"BASE BLANK",[index](HWND){remember();modelExtra.layers.erase(modelExtra.layers.begin()+index);layerIndex=0;});
        else if(pair&&!layer.side){
            pick(351,1,"SEPARAR PAR",[index,n=ids.size()](HWND){
                if(modelExtra.layers.size()>=256){saveError="LIMITE DE PIEZAS";return;}
                remember();auto& p=modelExtra.layers[index];
                if(!p.face||p.slot>1){
                    p.side=-1;auto other=p;other.side=1;modelExtra.layers.push_back(other);layerIndex=n;return;
                }
                splitEyes(index);layerIndex=n;

            });
        }else if(section!=EC::Armor)pick(351,1,"COPIA ESPEJO",[duplicate](HWND){duplicate(true);});
        pick(381,0,"RESTABLECER",[index](HWND){remember();modelExtra.layers[index].reset();});
        pick(381,1,eyes?"EDITAR OJO":"TRANSFORMAR",[](HWND){layerPanel=true;});
        if(section==EC::Hair||section==EC::Tail){
            button(1006,415,340,26,section==EC::Tail?"COLOR ORIGINAL":"BLANCO / SIN TINTE",[index](HWND){
                remember();auto& piece=modelExtra.layers[index];piece.customRGB=-1;piece.tint=0;piece.skin=false;
            });
            wheel(1176,501,55,[index](int c){auto& piece=modelExtra.layers[index];piece.customRGB=c;piece.skin=false;});
            label(1007,558,338,23,layer.customRGB>=0?"COLOR RGB":layer.tint?"PALETA":"SIN TINTE",cyan,true);
        }else if(lashes||(section==EC::Eyes&&!slot)){
            button(1006,416,180,28,"COLOR ORIGINAL",[index](HWND){
                remember();auto& part=modelExtra.layers[index];part.customRGB=-1;part.tint=0;part.skin=false;
            });
            wheel(1268,441,46,[index](int c){
                auto& part=modelExtra.layers[index];part.customRGB=c;part.skin=false;
                auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)modelExtra.layers[other].customRGB=c;
            });
            button(1006,451,180,28,"PARPADEO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.blink=!p.blink;},layer.blink);
            if(!lashes&&layer.eyePart!=3){
                step(491,"TAMANO OJO",num(layer.scale),[index](int d){
                    auto& p=modelExtra.layers[index];p.scale=std::clamp(p.scale+.05f*d,.05f,5.f);setEyePose(index,p,false);
                });
                step(522,"SEPARACION",std::to_string(layer.eyeDistance),[index](int d){
                    auto& p=modelExtra.layers[index];p.eyeDistance=std::clamp(p.eyeDistance+d,-10,10);setEyePose(index,p,false);
                });
            }
            if(layer.eyePart==3)button(1006,486,180,28,"RESTAURAR",[index](HWND){remember();modelExtra.layers[index].eyePart=1;});
        }else if(eyes&&!slot){
            if(layer.side){
                button(1006,414,162,26,layer.side<0?"MITAD 1 / 2":"MITAD 2 / 2",[index](HWND){
                    remember();auto& p=modelExtra.layers[index];p.side=-p.side;
                });
            }else label(1006,414,162,26,"PAR ORIGINAL",muted,true);
            button(1173,414,173,26,linked?"< VOLVER A OJOS":"ELEGIR IRIS >",[linked](HWND){section=linked?EC::Eyes:EC::Iris;eccPage=0;});
            if(layer.iris){
                bool closed=identity::closedLid(layer.choice,layer.side);
                label(1006,447,190,25,closed?"PARPADO CERRADO":identityCatalog->faces[1][layer.iris-1].name,closed?gold:cyan);
                button(1006,477,190,26,"COLOR ORIGINAL",[index](HWND){remember();modelExtra.layers[index].irisRGB=-1;});
                wheel(1274,510,62,[index](int c){
                    modelExtra.layers[index].irisRGB=c;
                    auto other=otherEye(index);if(eyeMirror&&other!=gizmo::none)modelExtra.layers[other].irisRGB=c;
                });
            }
            button(1006,508,190,26,"PARPADEO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.blink=!p.blink;},layer.blink);
            button(1006,539,190,26,"BRILLO",[index](HWND){remember();auto& p=modelExtra.layers[index];p.glint=!p.glint;},layer.glint);
        }else if(dual){
            pick(414,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
            pick(414,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
            int selected=secondaryColor?layer.secondaryMaterial:layer.primaryMaterial;
            const auto& garment=identityCatalog->parts[slot][layer.choice-1];
            identity::Triangle sample{};sample.channel=secondaryColor?1:0;sample.color=garment.garmentColor;
            auto preset=original::fabric(garment,sample);
            int actual=selected?selected:(preset==original::Plain?0:int(preset)-1000);
            step(447,"MATERIAL",original::fabricNames[actual],[index](int d){
                auto& p=modelExtra.layers[index];int& value=secondaryColor?p.secondaryMaterial:p.primaryMaterial;
                value=(value+original::fabricCount+d)%original::fabricCount;
            });
            button(1006,480,174,26,"COLOR ORIGINAL",[index](HWND){
                remember();auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=-1;else{p.customRGB=-1;p.tint=0;}p.skin=false;
            });
            int c=secondaryColor?layer.secondaryRGB:layer.customRGB;
            if(c>=0){fill(1010,513,165,25,material(creator::rgb(c)));}else label(1006,513,174,25,"ORIGINAL",cyan,true);
            wheel(1268,531,53,[index](int c){auto& p=modelExtra.layers[index];if(secondaryColor)p.secondaryRGB=c;else p.customRGB=c;p.skin=false;});
        }else if(section!=EC::Clothes){
            label(1006,430,340,25,nameAt(layer.choice),gold,true);
            label(1006,456,340,25,"SOLO CAMBIA LA PIEZA ACTIVA",cyan,true);
        }
    }else if(eyes){
        button(1006,308,340,28,"OJOS BASE",[](HWND){
            if(modelExtra.layers.size()>250||identityCatalog->faces[0].empty())return;
            remember();auto base=creator::defaultEye(look,modelExtra);
            modelExtra.layers.push_back(base);importPrimary();switchECC(EC::Eyes);
        });
        for(size_t j=appearance::EyeSize;j<=appearance::EyeSpacing;++j)
            step(350+32*(j-appearance::EyeSize),appearance::morphLabels[j],num(look.morph[j]),[j](int d){
                look.eyes=true;
                look.morph[j]=std::clamp(look.morph[j]+d*.05f,appearance::low[j],appearance::high[j]);
            });
        step(420,"COLOR BASE",std::to_string(look.eyeColor+1),[](int d){look.eyeColor=(look.eyeColor+8+d)%8;modelExtra.eyeRGB=-1;});
        step(454,"SUBIR",std::to_string(modelExtra.eyeY),[](int d){modelExtra.eyeY=std::clamp(modelExtra.eyeY+d,-3,3);});
        button(1006,490,340,26,"RESTABLECER PROPORCIONES",[](HWND){
            remember();modelExtra.eyeY=modelExtra.eyeGap=modelExtra.eyeSize=0;
            look.morph[appearance::EyeSize]=look.morph[appearance::EyeSpacing]=1.f;
        });
        button(1006,531,112,26,"PARPADEO",[](HWND){remember();modelExtra.blink=!modelExtra.blink;},modelExtra.blink);
        button(1123,531,99,26,"BRILLO",[](HWND){remember();modelExtra.glint=!modelExtra.glint;},modelExtra.glint);
        wheel(1282,554,25,[](int c){modelExtra.eyeRGB=c;modelExtra.eyeTint=true;look.eyes=true;});
    }
    if(section==EC::Clothes&&!equipped){
        step(413,"CONJUNTO",look.cloth?std::to_string(look.cloth):"NINGUNO",[](int d){look.cloth=(look.cloth+4+d)%4;});
        pick(445,0,"COLOR PRINCIPAL",[](HWND){secondaryColor=false;},!secondaryColor);
        pick(445,1,"COLOR SECUNDARIO",[](HWND){secondaryColor=true;},secondaryColor);
        button(1006,479,174,26,"COLOR ORIGINAL",[](HWND){remember();if(secondaryColor)modelExtra.clothSecondaryRGB=-1;else modelExtra.clothRGB=-1;});
        wheel(1268,524,49,[](int c){if(secondaryColor)modelExtra.clothSecondaryRGB=c;else modelExtra.clothRGB=c;});
    }
    };
    for(int id:dock::layout.order){
        auto r=dock::layout.get(id);if(r.hidden)continue;
        auto src=eal::active?eal::canvas(id):eas::state.active?eas::canvas(id):workshop::canvas(id);
        if(!r.folded){
            if(id!=dock::Viewport)fill(r.x,r.y+26,r.w,r.h-26,panel);
            size_t first=v.size(),begin=hits.size();current=id;
            drawContent(id);current=-1;
            float sx=r.w/src.w,sy=(r.h-26)/(src.h-25);
            auto dx=[&](float x){return X(r.x)+sx*(x-X(src.x));};
            auto dy=[&](float y){return Y(r.y+26)+sy*(y-Y(src.y+25));};
            for(size_t j=first;j<v.size();++j){v[j].x=dx(v[j].x);v[j].y=dy(v[j].y);}
            for(size_t j=begin;j<hits.size();++j){auto& hit=hits[j];hit.x=dx(hit.x);hit.y=dy(hit.y);hit.w*=sx;hit.h*=sy;}
            if(id==dock::Viewport){if(eal::editing()||(eal::active&&eal::selected>=0))drawEasBones(v,r);else if(!eal::active)drawDirectTools(v,r);}
            if(dock::layout.full<0)for(int j=0;j<3;++j)fill(r.x+r.w-4-4*j,r.y+r.h-4,3,3+4*j,cyan);
        }
        fill(r.x,r.y,r.w,26,head);fill(r.x,r.y+25,r.w,1,cyan);
        static const char* workshopTitles[]={"VISTA","DETALLE","PERSONAJE","CREACION","PERSONALIZAR"};
        auto title=std::string(eal::active?eal::titles[id]:eas::state.active?eas::titles[id]:workshop::modern?workshopTitles[id]:dock::titles[id]);
        if(id==dock::Library&&!workshop::modern)title+="  /  "+std::string(sections[int(section)]);
        if(id==dock::Viewport&&eal::active&&eal::rigged)title=eal::rigEditor.posing?"POSAR":"EDITAR ESQUELETO";
        if(id==dock::Viewport)title+="  /  "+(eal::active?labName:modelPath.empty()?std::string("NUEVO MODELO"):library::nameOf(modelPath.stem()));
        label(r.x+6,r.y,r.w-83,25,title,white,false,1.8f);
        for(int k=0;k<3;++k){
            float x=r.x+r.w-72+k*24;
            bool hot=eal::studio()&&dock::layout.at((mouseX+1)*683,(1-mouseY)*372)==id&&
                (mouseX+1)*683>=x&&(mouseX+1)*683<x+24&&(1-mouseY)*372<r.y+26;
            bool active=eal::studio()&&((k==0&&r.folded)||(k==1&&dock::layout.full==id));
            fill(x+1,r.y+2,22,21,active?shade({.20f,.41f,.44f},.8f+.5f*eas::pulse(identityClock)):
                k==2?(hot?Color{.8f,.3f,.3f}:Color{.44f,.19f,.22f}):hot?Color{.20f,.41f,.44f}:black);
            label(x,r.y,24,25,k==0?(r.folded?"+":"-"):k==1?(dock::layout.full==id?"<>":"O"):"X",white,true);
        }
    }
    fill(0,0,1366,39,panel);
    if(eal::studio()){
        if(eal::active){
            button(7,5,114,29,"ARCHIVO",[](HWND hwnd){labMenu(hwnd,0);});
            button(124,5,171,29,"HERRAMIENTAS",[](HWND hwnd){labMenu(hwnd,1);});
            button(298,5,126,29,"VISTA",[](HWND hwnd){labMenu(hwnd,2);});
        }else{
        label(12,5,273,29,"ETERNAL ANIMATION STUDIO",gold,false,1.8f);
        button(298,5,126,29,"VENTANAS",[](HWND hwnd){
            auto menu=CreatePopupMenu();
            for(int i=0;i<dock::Count;++i)if(i!=dock::Settings){
                auto r=dock::layout.get(i);
                const wchar_t* names[]={L"Vista 3D",L"Linea de tiempo",L"",L"Jerarquia de huesos",L"Ajustes"};
                AppendMenuW(menu,MF_STRING|(!r.hidden&&!r.folded?MF_CHECKED:0),i+1,names[i]);
            }
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,10,L"Restaurar distribucion");
            POINT pt{};GetCursorPos(&pt);
            int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
            DestroyMenu(menu);
            if(choice==10)dock::layout=eas::defaults();
            else if(choice>0&&choice<=dock::Count)dock::layout.show(choice-1);
            dock::persist();
        });
        }
        button(498,5,114,29,"ECC",[](HWND){animationWorkspace(false);});
        button(622,5,114,29,"EAL",[](HWND){animationWorkspace(true,true);},eal::active);
        button(746,5,114,29,"EAS",[](HWND){animationWorkspace(true);},!eal::active);
        if(eal::active){
            button(895,5,162,29,"DESHACER",[](HWND){labUndo(false);});
            button(1064,5,175,29,"REHACER",[](HWND){labUndo(true);});
            button(1252,5,106,29,"CERRAR",[](HWND){animationWorkspace(false);});
            return;
        }
        button(895,5,162,29,eas::draft&&eas::draft->dirty?"GUARDAR *":"GUARDAR",[](HWND hwnd){saveEasClip(hwnd);});
        button(1064,5,175,29,"RESTAURAR",[](HWND hwnd){restoreEasClip(hwnd);});
        button(1252,5,106,29,"CERRAR",[](HWND){animationWorkspace(false);});
        return;
    }
    button(7,5,114,29,"ARCHIVO",[](HWND hwnd){eccMenu(hwnd,0);});
    button(124,5,171,29,"HERRAMIENTAS",[](HWND hwnd){eccMenu(hwnd,1);});
    button(298,5,126,29,"VISTA",[](HWND hwnd){eccMenu(hwnd,2);});
    button(498,5,114,29,"ECC",[](HWND){},true);
    button(622,5,114,29,"EAL",[](HWND){animationWorkspace(true,true);},eal::active);
    button(746,5,114,29,"EAS",[](HWND){animationWorkspace(true);});
    button(905,5,115,29,"DESHACER",[](HWND){restoreHistory(false);});
    button(1023,5,111,29,"REHACER",[](HWND){restoreHistory(true);});
    button(1137,5,112,29,"GUARDAR",[](HWND hwnd){finishCreator(hwnd,true);});
    button(1252,5,106,29,"CERRAR",[](HWND hwnd){finishCreator(hwnd,false);});
}

static void materialPreview(std::vector<Vertex>& v,int id,float aspect,bool scene=false){
    auto p=materials::get(id);std::vector<Vertex> mesh;
    auto sample=craft::valid(id)?&craft::get(id):nullptr;
    if(sample){p.shape=materials::Block;p.color=craft::tint(*sample);p.roughness=sample->roughness;p.shine=sample->shine;}
    float angle=scene?0.f:identityClock*.42f;
    auto emit=[&](Vec a,Vec b,Vec c){
        auto rot=[&](Vec q){if(scene)return q;float x=q.x*std::cos(angle)+q.z*std::sin(angle),z=q.z*std::cos(angle)-q.x*std::sin(angle);return Vec{x,q.y*.87f-z*.50f,q.y*.50f+z*.87f};};
        Vec q[3]={rot(a),rot(b),rot(c)};
        Vec n=lowpoly::unit(lowpoly::cross(blank::sub(q[1],q[0]),blank::sub(q[2],q[0])));
        Vec lamp=lowpoly::unit(Vec{-.4f,.8f,.65f});float diffuse=std::abs(lowpoly::dot(n,lamp));
        float spec=std::pow(std::abs(lowpoly::dot(n,lowpoly::unit(Vec{-.2f,.48f,1}))),5+36*(1-p.roughness))*p.shine;
        Vec col=blank::add(blank::mul(p.color,.45f+.55f*diffuse),{spec,spec,spec});
        Vec bind[3]={a,b,c};for(int k=0;k<3;++k)mesh.push_back({q[k].x,q[k].y,q[k].z,std::min(1.f,col.x),std::min(1.f,col.y),std::min(1.f,col.z),1,float(1000+id),bind[k].x*.5f,bind[k].y*.5f+bind[k].z*.3f});
    };
    auto quad=[&](Vec a,Vec b,Vec c,Vec d){emit(a,b,c);emit(a,c,d);};
    if(sample&& (sample->surface.form==craft::F::Log||sample->surface.form==craft::F::Pillar||sample->surface.form==craft::F::Cane||sample->surface.form==craft::F::Stake||sample->surface.form==craft::F::Rope)){
        bool stake=sample->surface.form==craft::F::Stake;
        auto ring=[](int i,float y){float a=i*6.2831853f/16;return Vec{.43f*std::cos(a),y,.43f*std::sin(a)};};
        float top=stake?.57f:1.f;
        for(int i=0;i<16;++i){
            quad(ring(i,-1),ring(i+1,-1),ring(i+1,top),ring(i,top));
            emit(ring(i,top),ring(i+1,top),{0,1,0});emit(ring(i+1,-1),ring(i,-1),{0,-1,0});
        }
    }else if(sample&&sample->surface.form==craft::F::Tile){
        for(int i=0;i<16;++i){
            auto pt=[](int j,float z){float a=j*3.141593f/16;return Vec{.68f*std::cos(a),.47f*std::sin(a)-.2f,z};};
            quad(pt(i,-1),pt(i+1,-1),pt(i+1,1),pt(i,1));
        }
    }else if(p.shape==materials::Cloth){

        auto pt=[&](int x,int y){float u=x/20.f*2-1,w=y/20.f*2-1;
            return Vec{u,.14f*std::cos(u*5+w*2)*(.5f+p.flexibility)*std::cos(identityClock*.7f+w)+.07f*std::sin(w*6),w};};
        for(int y=0;y<20;++y)for(int x=0;x<20;++x)quad(pt(x,y),pt(x+1,y),pt(x+1,y+1),pt(x,y+1));
    }else if(p.shape==materials::Gem){
        auto ring=[](int i,float r,float y){float a=i*6.2831853f/10;return Vec{r*std::cos(a),y,r*std::sin(a)};};
        for(int i=0;i<10;++i){quad(ring(i,.52f,.65f),ring(i+1,.52f,.65f),ring(i+1,.92f,.10f),ring(i,.92f,.10f));
            emit(ring(i,.92f,.10f),ring(i+1,.92f,.10f),{0,-.83f,0});emit(ring(i,.52f,.65f),ring(i+1,.52f,.65f),{0,.65f,0});}
    }else{
        float h=p.shape==materials::Plate?.095f:.32f;Vec q[8];for(int i=0;i<8;++i)q[i]={i&1?1.f:-1.f,i&2?h:-h,i&4?1.f:-1.f};
        int f[6][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};
        for(auto& face:f)quad(q[face[0]],q[face[1]],q[face[2]],q[face[3]]);
    }
    if(scene){v=std::move(mesh);return;}
    std::vector<size_t> order;for(size_t i=0;i+2<mesh.size();i+=3)order.push_back(i);
    std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return mesh[a].z+mesh[a+1].z+mesh[a+2].z<mesh[b].z+mesh[b+1].z+mesh[b+2].z;});
    for(auto i:order)for(int k=0;k<3;++k){auto q=mesh[i+k];q.x=.70f+q.x*.27f/aspect;q.y=.25f+q.y*.27f;q.z=0;v.push_back(q);}
}
#include "AssetRender.inl"
static void libraryModel(std::vector<Vertex>& v,const library::Entry& e,const lowpoly::Catalog& catalog,float aspect,bool exhibit=false){
 using library::Preview;appearance::Appearance app;identity::Selection selection;bool face=false;
 static creator::Snapshot templateData;static architecture::Piece scenePiece;
 static std::filesystem::path cachedPath;static size_t revision=size_t(-1);static bool valid=false;
 bool custom=e.path.extension()==".edmodel",scene=e.path.extension()==".edscene";
 if(e.preview==Preview::Face&&e.slot<identity::faceSlots&&e.index<identityCatalog->faces[e.slot].size()){
    const auto& artwork=identityCatalog->faces[e.slot][e.index];
    float x0=1e6f,y0=1e6f,x1=-1e6f,y1=-1e6f;
    for(int pass=0;pass<2;++pass){
        float scale=std::min(.45f*aspect/std::max(.001f,x1-x0),.56f/std::max(.001f,y1-y0));
        for(auto& l:artwork.layers)if(l.cols&&l.rows){
            float w=l.w/l.cols,h=l.h/l.rows;
            for(unsigned j=0;j<l.rows;++j)for(unsigned i=0;i<l.cols;++i){
                auto k=4*(j*l.cols+i);if(l.rgba[k+3]<110)continue;
                float x=l.x+i*w,y=l.y+j*h;
                if(!pass){x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x+w);y1=std::max(y1,y+h);}
                else rect(v,.70f+(x-(x0+x1)*.5f)*scale/aspect,.24f-(y-(y0+y1)*.5f)*scale,w*scale/aspect,h*scale,{l.rgba[k]/255.f,l.rgba[k+1]/255.f,l.rgba[k+2]/255.f});
            }
        }
    }
    if(!exhibit&&e.slot==5)text(v,woundDesign==e.index+1?"HERIDA ACTIVA":"F6 USAR COMO HERIDA",.46f,-.045f,.006f,aspect,{1,.77f,.4f});
    return;
 }
 if(custom||scene){
    if(cachedPath!=e.path||revision!=libraryRevision){
        cachedPath=e.path;revision=libraryRevision;
        valid=custom?readTemplate(e.path,templateData):loadScenePiece(e.path,scenePiece);
    }
    if(!valid){text(v,"MODELO INVALIDO",.46f,.28f,.006f,aspect,{1,.5f,.3f});return;}
    if(custom){app=templateData.look;selection=templateData.identity;}
 }else switch(e.preview){case Preview::Body:app.body=e.index;break;case Preview::Hair:app.hair=e.index;break;case Preview::Cloth:app.body=e.slot;app.cloth=e.index;break;case Preview::Part:selection.part[e.slot]=e.index+1;break;case Preview::Face:selection.face[e.slot]=e.index+1;face=true;break;case Preview::Motion:selection.motion=e.index+1;break;default:return;}
 static World mannequin;static AvatarCache cache;static std::vector<Vertex> mesh;mesh.clear();mannequin.player={0,0,0};mannequin.facing=(face?0.f:std::sin(identityClock*.65f)*.35f);
 if(e.preview==Preview::Part){
    bool rear=e.slot==6||e.slot==7||e.slot==11;
    mannequin.facing=(rear?3.14159f:0.f)+.45f*std::sin(identityClock*.65f);
    if(e.slot==1&&mpm::alternative(*identityCatalog,e.index+1))mannequin.facing+=.95f;
 }
 if(scene){
    float a=identityClock*.35f;
    for(auto& q:scenePiece.boxes){
        float x=(q.lo.x+q.hi.x)/32.f,z=(q.lo.z+q.hi.z)/32.f;
        box(mesh,{x*cosf(a)+z*sinf(a),(q.lo.y+q.hi.y)/32.f,z*cosf(a)-x*sinf(a)},
            {(q.hi.x-q.lo.x)/16.f,(q.hi.y-q.lo.y)/16.f,(q.hi.z-q.lo.z)/16.f},voxelColor(scenePiece.material),a);
    }
    for(auto& p:mesh){float y=p.y;p.y=.9f*y-.435f*p.z;p.z=.435f*y+.9f*p.z;}
 }else renderAvatar(mesh,mannequin,false,catalog,app,selection,cache,true,nullptr,0,nullptr,adventure::Empty,adventure::Empty,true,custom?&templateData.extra:nullptr,0,nullptr,
    !custom&&(e.preview==Preview::Part||e.preview==Preview::Cloth||e.preview==Preview::Hair));
 if(mesh.empty())return;
 if(exhibit){v.insert(v.end(),mesh.begin(),mesh.end());return;}
 float loX=1e6f,hiX=-1e6f,loY=1e6f,hiY=-1e6f;
 if(face){loX=-.22f;hiX=.22f;loY=1.34f;hiY=1.8f;}else for(auto& p:mesh){loX=std::min(loX,p.x);hiX=std::max(hiX,p.x);loY=std::min(loY,p.y);hiY=std::max(hiY,p.y);}
 float scale=std::min(.47f*aspect/std::max(.01f,hiX-loX),.59f/std::max(.01f,hiY-loY));
 static std::vector<size_t> order;order.clear();for(size_t i=0;i+2<mesh.size();i+=3){if(face&&(mesh[i].y<loY||mesh[i+1].y<loY||mesh[i+2].y<loY))continue;order.push_back(i);}
 std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return mesh[a].z+mesh[a+1].z+mesh[a+2].z<mesh[b].z+mesh[b+1].z+mesh[b+2].z;});
 for(auto i:order)for(size_t j=0;j<3;++j){auto p=mesh[i+j];p.x=.70f+(p.x-(loX+hiX)*.5f)*scale/aspect;p.y=.20f+(p.y-(loY+hiY)*.5f)*scale;p.z=0;p.ui=1;if(!(p.material>=4096&&p.material<8192)&&p.material!=1223.f&&p.material!=1224.f&&(p.material<1230||p.material>1240)&&(p.material<1300||p.material>=1430)&&(p.material<1450||(p.material>1520&&(p.material<1800||p.material>=1930))))p.material=0;v.push_back(p);}
}
#include "DebugGallery.inl"
static void libraryUI(std::vector<Vertex>& v,float aspect,Renderer& renderer,const lowpoly::Catalog& catalog){
 using namespace library;libraryHits.clear();
 const Color bg{.031f,.037f,.066f},panel{.055f,.065f,.105f},card{.081f,.097f,.15f},line{.23f,.24f,.38f},gold{.92f,.73f,.43f},jade{.43f,.85f,.81f},white{.92f,.94f,.99f},muted{.57f,.63f,.75f},active{.19f,.14f,.32f};
 auto label=[&](std::string s,float x,float y,float w,float sc,Color c){
  for(char& ch:s)if(static_cast<unsigned char>(ch)>127)ch='?';
  size_t limit=size_t(std::max(1.f,w*aspect/(6.f*sc)));if(s.size()>limit)s=s.substr(0,limit>3?limit-3:limit)+(limit>3?"...":"");text(v,s.c_str(),x,y,sc,aspect,c);
 };
 auto button=[&](const std::string& s,float x,float y,float w,float h,LibraryAction a,size_t value=0,bool chosen=false){
  bool hover=mouseX>=x&&mouseX<=x+w&&mouseY<=y&&mouseY>=y-h;
  rect(v,x,y,w,h,chosen?gold:hover?jade:line);rect(v,x+.002f,y-.003f,w-.004f,h-.006f,uiLight(chosen?active:card,hover,chosen));
  float sc=std::min(.0075f,std::min(h/10.f,(w-.016f)*aspect/(6.f*float(std::max(size_t(1),s.size())))));
  label(s,x+.008f,y-(h-7*sc)*.5f,w-.016f,sc,chosen?gold:white);libraryHits.push_back({x,y,w,h,a,value});
 };
 rect(v,-1,1,2,2,bg);rect(v,-.985f,.98f,1.97f,.15f,panel);rect(v,-.985f,.83f,1.97f,.004f,gold);
 label("BIBLIOTECA ETERNAL",-.96f,.95f,.85f,.0115f,gold);
 label("FX V2 "+std::to_string(assetLibrary.fxReady)+" / "+std::to_string(assetLibrary.package.size())+" INSTALADOS",-.96f,.865f,.90f,.005f,jade);
 if(libraryView.category==Models)button("NUEVO MODELO",.19f,.95f,.27f,.10f,LibraryAction::CreateModel);else if(selectedLibraryEntry())button("RENOMBRAR",.19f,.95f,.27f,.10f,LibraryAction::Rename,0,true);
 button("ACTUALIZAR",.48f,.95f,.23f,.10f,LibraryAction::Refresh);button("VOLVER",.73f,.95f,.24f,.10f,LibraryAction::Close);
 rect(v,-.985f,.81f,.37f,1.68f,panel);rect(v,-.60f,.81f,1.00f,1.68f,panel);rect(v,.415f,.81f,.57f,1.68f,panel);
 std::array<size_t,Count> counts{};for(const auto& e:assetLibrary.entries){++counts[All];++counts[e.category];}
 for(size_t i=0;i<Count;++i){float spacing=1.64f/float(Count);float yy=.785f-float(i)*spacing;button(assetLibrary.title(i)+" / "+std::to_string(counts[i]),-.968f,yy,.336f,spacing-.006f,LibraryAction::Category,i,libraryView.category==i);}
 button(libraryView.query.empty()?"BUSCAR...":libraryView.query,-.58f,.785f,.82f,.09f,LibraryAction::Search,0,true);button("X",.26f,.785f,.12f,.09f,LibraryAction::Clear);
 label(assetLibrary.title(libraryView.category)+" / "+std::to_string(libraryView.filtered.size()),-.58f,.665f,.94f,.008f,jade);
 for(size_t row=0;row<View::pageSize;++row){
  size_t n=libraryView.page*View::pageSize+row;if(n>=libraryView.filtered.size())break;
  auto idx=libraryView.filtered[n];const auto& e=assetLibrary.entries[idx];float yy=.585f-float(row)*.129f;bool sel=idx==libraryView.selected;
  rect(v,-.58f,yy,.96f,.119f,sel?gold:line);rect(v,-.578f,yy-.003f,.956f,.113f,menuLight(sel?active:card,-.58f,yy,.96f,.119f,sel));
  label(e.name,-.562f,yy-.013f,.92f,.008f,white);
  label(e.group,-.562f,yy-.078f,.59f,.0048f,muted);label(e.origin,.07f,yy-.078f,.29f,.0048f,jade);
  libraryHits.push_back({-.58f,yy,.96f,.119f,LibraryAction::Select,n});
 }
 if(libraryView.filtered.empty())label("NO HAY RECURSOS",-.56f,.49f,.90f,.008f,muted);
 button("<",-.58f,-.74f,.12f,.10f,LibraryAction::Prev);label("PAG "+std::to_string(libraryView.page+1)+" / "+std::to_string(libraryView.pages()),-.42f,-.767f,.62f,.008f,white);button(">",.26f,-.74f,.12f,.10f,LibraryAction::Next);
 label("VISTA PREVIA",.435f,.785f,.53f,.009f,gold);
 rect(v,.435f,.64f,.53f,.77f,{.026f,.032f,.054f});
 if(auto e=selectedLibraryEntry()){
  const auto& previewFile=e->previewPath.empty()?e->path:e->previewPath;const auto ext=lower(nameOf(previewFile.extension()));static std::filesystem::path lastImage;static UINT iw=0,ih=0;static bool loaded=false;static size_t imageRevision=size_t(-1);
  bool image=ext==".png"||ext==".jpg"||ext==".jpeg"||ext==".bmp"||ext==".gif"||ext==".webp"||ext==".tiff";
  if(e->preview==Preview::Emitter){
      text(v,"EMISOR DE DISCO",.46f,.26f,.007f,aspect,{.3f,1,.85f});
      text(v,"EDITAR EN EAL / PARTICULAS",.46f,.15f,.005f,aspect,{.85f,.9f,1});
  }else if(e->preview==Preview::Material){materialPreview(v,int(e->index),aspect);}
  else if(e->preview==Preview::Item){float w=std::min(.42f,.66f/aspect);itemIcon(v,int(e->index),.70f-w*.5f,.245f+w*aspect*.5f,w,w*aspect);}
  else if(image){
   if(lastImage!=e->path||imageRevision!=libraryRevision){lastImage=e->path;imageRevision=libraryRevision;easBackdrop.displayed=-1;loaded=renderer.loadLibraryImage(previewFile,iw,ih);}
   if(loaded){float h=.71f,w=h*float(iw)/std::max(1u,ih)/aspect;if(w>.49f){h*=.49f/w;w=.49f;}float x=.70f-w*.5f,y=.255f+h*.5f;
    for(int xx=0;xx<10;++xx)for(int yy=0;yy<10;++yy)rect(v,x+xx*w/10,y-yy*h/10,w/10,h/10,(xx+yy)%2?Color{.15f,.16f,.21f}:Color{.085f,.095f,.14f});
    Vertex a{x,y,0,0,0,1,1,-12},b{x+w,y,0,1,0,1,1,-12},c{x+w,y-h,0,1,1,1,1,-12},d{x,y-h,0,0,1,1,1,-12};v.insert(v.end(),{a,b,c,a,c,d});
   }else label("FORMATO NO COMPATIBLE",.46f,.28f,.48f,.006f,muted);
  }else if(librarySound(*e)){
   // A playback indicator, not a simulated or mislabeled waveform.
   auto state=libraryAudio.status();for(int i=0;i<13;++i){float h=state==2?.09f+.18f*std::abs(std::sin(identityClock*8+i*.7f)):.045f;rect(v,.475f+i*.034f,.38f+h*.5f,.018f,h,state==2?jade:line);}
   label(state==2?"REPRODUCIENDO":state==1?"CARGANDO":state<0?"ERROR DE AUDIO":"SONIDO",.46f,.22f,.48f,.0065f,state<0?gold:jade);
   button("REPRODUCIR",.45f,.10f,.245f,.14f,LibraryAction::Play);button("DETENER",.715f,.10f,.235f,.14f,LibraryAction::Stop);
  }else if(e->preview!=Preview::None||ext==".edmodel"||ext==".edscene")libraryModel(v,*e,catalog,aspect);
  else label("SIN VISTA PREVIA",.46f,.28f,.48f,.007f,muted);
  label(e->name,.435f,-.17f,.53f,.007f,white);label(e->group,.435f,-.25f,.53f,.006f,muted);
  label(assetLibrary.title(e->category)+" / "+e->resourceId,.435f,-.33f,.53f,.005f,jade);
  if(e->preview==Preview::Material){
   if(craft::valid(int(e->index))){
    auto& m=craft::get(int(e->index));char values[96];
    label(m.surface.paint>=0?"CON PIGMENTO":"COLOR BASE",.435f,-.41f,.53f,.0057f,muted);
    std::snprintf(values,sizeof values,"RUGOSIDAD %d%%  BRILLO %d%%",int(m.roughness*100),int(m.shine*100));
    label(values,.435f,-.49f,.53f,.0057f,muted);
   }else{
   const auto& p=materials::get(int(e->index));char info[128];
   std::snprintf(info,sizeof info,"MASA %.2f  FLEX %d%%",p.mass,int(p.flexibility*100));label(info,.435f,-.41f,.53f,.0057f,muted);
   std::snprintf(info,sizeof info,"AIRE %d%%  RUGOSIDAD %d%%",int(p.wind*100),int(p.roughness*100));label(info,.435f,-.49f,.53f,.0057f,muted);
   std::snprintf(info,sizeof info,"BRILLO %d%%  AMORT. %d%%",int(p.shine*100),int(p.damping*100));label(info,.435f,-.57f,.53f,.0057f,muted);
   }
  }
  if(e->file)label(std::to_string(e->bytes)+" BYTES",.435f,-.41f,.53f,.0057f,muted);
  if(image&&loaded&&lastImage==e->path)label(std::to_string(iw)+" X "+std::to_string(ih),.435f,-.49f,.53f,.006f,muted);
  if(!e->path.empty()&&e->preview!=Preview::Material)button("CARPETA DEL ARCHIVO",.435f,-.57f,.53f,.105f,LibraryAction::SourceFolder);
 }
 button("CARPETA DE CATEGORIA",.435f,-.74f,.53f,.10f,LibraryAction::Folder);
 rect(v,-.985f,-.89f,1.97f,.09f,panel);
 label(assetLibrary.status.empty()?(activeWorld&&activeWorld->terrain->surfaceField.rules.debug()?"F7 IR A ESTACION / ENTER AUDIO / F2 RENOMBRAR":"F2 RENOMBRAR / CLIC DERECHO PARA OPCIONES"):assetLibrary.status,-.96f,-.88f,1.92f,.0063f,assetLibrary.status.empty()?muted:gold);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    try{
        wchar_t exePath[32768]{};
        DWORD pathLength=GetModuleFileNameW(nullptr,exePath,32768);
        if(!pathLength||pathLength>=32768)throw std::runtime_error("Could not locate game executable");
        auto gameDirectory=std::filesystem::path(exePath).parent_path();
        appearanceFile=gameDirectory/L"character.edw";
        renderOptionsFile=gameDirectory/L"config"/L"edw-client.toml";
        gameControls::load();
        try{
            auto startup=renderOptionsFile.parent_path()/"edw.toml";
            if(!std::filesystem::exists(startup)){
                std::filesystem::create_directories(startup.parent_path());
                accounts::replace(startup,"[window]\nwidth = 1280\nheight = 720\nmaximized = false\n");
            }
            std::ifstream ini(startup);auto window=clientConfig::parse(ini,"window");
            width=packs::number(window["width"],1280,800,3840);
            height=packs::number(window["height"],720,540,2160);
            if(window["maximized"]=="true")show=SW_SHOWMAXIMIZED;
            std::ifstream input(renderOptionsFile);
            if(input)clientConfig::load(input,renderOptions);
            else{
                auto legacy=gameDirectory/"render.edw";
                std::ifstream old(legacy);bool migrate=renderOptions.load(old);old.close();
                persistRenderOptions();
                if(migrate&&std::filesystem::exists(renderOptionsFile)&&!std::filesystem::exists(gameDirectory/"render.edw.bak"))
                    std::filesystem::rename(legacy,gameDirectory/"render.edw.bak");
            }
        }catch(...){OutputDebugStringA("EDW: config unavailable");}
        commands::smoothCommands=true;
        WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.lpszClassName=L"EDWGenesis";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);if(!RegisterClassW(&wc))throw std::runtime_error("Window registration failed");
        RECT r{0,0,LONG(width),LONG(height)};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
        HWND hwnd=CreateWindowW(wc.lpszClassName,L"Eternal Darkness World | 0.1.44 Seam",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
        if(!hwnd)throw std::runtime_error("Window creation failed");
        identityCatalog=std::make_unique<identity::Catalog>(gameDirectory/L"assets"/L"identity");chooseWound();
        assetLibrary.rememberBank(*identityCatalog);
        original::append(*identityCatalog);
        mpm::append(*identityCatalog,gameDirectory/L"assets"/L"identity"/L"mpm.edb");
        tails::append(*identityCatalog,gameDirectory/L"assets"/L"identity");
        original::appendExpansion(*identityCatalog);
        original::appendHeraldry(*identityCatalog);
        original::appendTailoring(*identityCatalog);
        for(size_t i=0;i<identity::partSlots;++i)for(auto& part:identityCatalog->parts[i])
            if(identity::dualColor(i,part))original::assignChannels(part);
        libraryGameDirectory=gameDirectory;
        workshop::init(gameDirectory);loadSavedClips();
        {std::ifstream saved(appearanceFile);creator::Snapshot active;
            if(creator::readModel(saved,active,*identityCatalog)){
                look=active.look;identityLook=active.identity;playerExtra=std::move(active.extra);
            }else{
                saved.clear();saved.seekg(0);
                if(appearance::read(saved,look))identity::read(saved,identityLook,*identityCatalog);
            }
        }
        loadRaces();
        lowpoly::Catalog catalog(gameDirectory/L"assets"/L"lowpoly");
        atelier::models=&catalog;
        DragAcceptFiles(hwnd,TRUE);ShowWindow(hwnd,show);Renderer renderer(hwnd,width,height);
        renderer.loadSurfaces(gameDirectory/L"assets"/L"surfaces.edw");
        renderer.loadDetail(gameDirectory/L"assets"/L"detail.edw");
        UINT faceWidth=0,faceHeight=0;
        if(!renderer.loadLibraryImage(gameDirectory/L"assets"/L"lowpoly"/L"portrait.png",faceWidth,faceHeight,true))
            throw std::runtime_error("Cannot load portrait.png");
        auto irisDir=gameDirectory/L"assets"/L"iris";
        renderer.loadIrises(*identityCatalog,irisDir);
        bool rpgArtReady=renderer.loadRpg(gameDirectory/L"assets"/L"rpg");
        titleScreen::root=gameDirectory;titleScreen::load(gameDirectory);titleScreen::resumeLast();
        std::vector<Vertex> v;v.reserve(200000);
        using Clock=std::chrono::steady_clock;
        bool running=true;MSG msg{};
        auto pump=[&](){
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT){running=false;break;}
                if(gameControls::translate(msg))TranslateMessage(&msg);DispatchMessageW(&msg);
            }
        };
        std::string pendingServer;
        while(running){
            activeWorld=nullptr;capture(hwnd,false);
            mode=Mode::Menu;titleScreen::reset();
            titleScreen::chosen.clear();titleScreen::endpoint.clear();
            if(!pendingServer.empty()){
                titleScreen::endpoint=std::move(pendingServer);pendingServer.clear();mode=Mode::Playing;
            }
            auto menuTime=Clock::now();
            while(running&&mode==Mode::Menu){
                pump();if(!running||mode!=Mode::Menu)break;
                if(minimized||!width||!height){Sleep(20);continue;}
                auto now=Clock::now();identityClock+=std::min(.1f,std::chrono::duration<float>(now-menuTime).count());menuTime=now;
                renderer.resize(width,height);v.clear();adaptiveFrame={};
                titleScreen::draw(v,float(width)/height,catalog);
                renderer.draw(v,0,XMMatrixIdentity(),{},false);
            }
            if(!running)break;
            bool network=!titleScreen::endpoint.empty();
            auto dir=network?database::profile(titleScreen::activeIdentity.uuid)/L"Online":titleScreen::chosen;
            if(dir.empty())continue;
            auto loading=[&](float progress,const char* task){titleScreen::loading(renderer,v,progress,task);};
            loading(.06f,network?"CONECTANDO CON ENE":"ABRIENDO MUNDO");
            std::error_code dirError;
            std::filesystem::create_directories(dir,dirError);
            struct WorldLock {
                HANDLE handle=INVALID_HANDLE_VALUE;
                ~WorldLock(){if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}
            } lock;
            if(!network)lock.handle=CreateFileW((dir/L"world.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(dirError||(!network&&lock.handle==INVALID_HANDLE_VALUE)){
                gameNotice(hwnd,L"Mundo en uso o carpeta no disponible.",L"EDW",MB_ICONERROR);continue;
            }
            if(network){
                if(titleScreen::user.empty()){gameNotice(hwnd,L"Inicia sesion en Cuenta.",L"EDW",MB_OK);continue;}
                onlineGame.identify(library::nameOf(std::filesystem::path(titleScreen::tag)));
                onlineGame.command("join",titleScreen::endpoint);
                while(running&&onlineGame.active()&&!onlineGame.ready()){
                    pump();if(!running||mode!=Mode::Playing)break;
                    onlineGame.tick({.5f,5,.5f},-1.f);
                    constexpr const char* stages[]={"CONECTANDO CON ENE","VERIFICANDO SESION","AUTENTICANDO CUENTA","SINCRONIZANDO MUNDO"};
                    loading(.07f+.05f*onlineGame.stage,stages[onlineGame.stage]);Sleep(5);
                }
                if(!running||!onlineGame.ready()||mode!=Mode::Playing){
                    onlineGame.command("leave");
                    if(running&&mode==Mode::Playing)gameNotice(hwnd,L"No se pudo cargar el mundo. Revisa ENE for EDW, la cuenta y el gamertag duplicado.",L"EDW",MB_ICONWARNING);
                    continue;
                }
            }
            // Keep the profile and all local overrides out of the server save.
            struct RestoreProfile {
                creator::Snapshot original;
                std::filesystem::path path;
                bool online;
                ~RestoreProfile(){
                    packs::active={};
                    if(online){
                        look=original.look;identityLook=original.identity;playerExtra=std::move(original.extra);
                        appearanceFile=path;playerAvatarCache={};
                    }
                }
            } restoreProfile{{look,identityLook,playerExtra},appearanceFile,network};
            try{
                auto personal=gameDirectory/L"Profiles"/(titleScreen::user.empty()?std::string("Guest"):titleScreen::activeIdentity.uuid);
                packs::setup(personal,false);
                packs::active=packs::resolve(personal,network?&onlineGame.content:nullptr);
                if(network){
                    dir/=onlineGame.scope.empty()?"legacy-"+std::to_string(onlineGame.seed()):onlineGame.scope;
                    std::filesystem::create_directories(dir);
                    appearanceFile=dir/L"character.edw";
                    look.cloth=0;identityLook.part.fill(0);playerExtra={};
                    creator::Snapshot loaded;std::istringstream model(onlineGame.dress);
                    if(!onlineGame.dress.empty()&&creator::readModel(model,loaded,*identityCatalog)){
                        auto body=look.body;look=loaded.look;look.body=body;
                        identityLook=loaded.identity;playerExtra=std::move(loaded.extra);
                    }
                    playerAvatarCache={};
                }
            }catch(...){
                onlineGame.command("leave");gameNotice(hwnd,L"No se pudo preparar la carpeta del perfil.",L"EDW",MB_ICONWARNING);continue;
            }
            loading(.25f,"PREPARANDO TERRENO");
            ++worldEpoch;stamp.reset();customNPCs.clear();buildingSite={};removePlan=false;buildHoldTarget=-1;soilMode=0;soilHeld=soilPress=false;soilHit={};selectedPlan=aimedPlan=-1;planPreview.reset();planPlace=false;
            architect=architecture::Editor{};playerCamp=camp::Camp{};bag=adventure::Bag{};playerRpg=rpg::Progression{};
            spiritual={};playerStatus.clear();playerGuard={};combatRandom={};guarding=meditateRequest=false;
            npcVisuals.clear();magicBolts.clear();arrows.clear();bowDraw.cancel();cancelHands();worldEdit={};wandPick=0;previewParticles.clear();
            combatMode=spectator=inventoryOpen=mapOpen=onlinePanel=commandOpen=false;campMenu=radialPage=campAction=0;
            commandPending.clear();commandLine.clear();brushAnchor.reset();buildAnchor.reset();buildEvents.clear();
            buildSelected=-1;buildAction=0;enterBuildRequest=false;buildInit=false;
            mineHeld=placeHeld=placeRequest=jumpRequest=magicRequest=slashRequest=rollRequest=dodgeRequest=interactRequest=eatRequest=dropRequest=false;
            hotSelect=-1;hotDelta=microDelta=0;placeCooldown=0;std::fill(std::begin(keys),std::end(keys),false);
            yaw=0;pitch=.24f;cameraZoom={};cameraMode=fluid::CameraMode::Behind;cameraRig.ready=false;resetRpg();rpgDirty=false;
            atelier::resetFixtures();atelier::resetUndo();showHud=true;
            atelier::layoutPath=dir/L"fixtures.edw";
            if(network){atelier::layout=onlineGame.layout;onlineGame.layoutChanged=false;}
            else if(!atelier::layout.load(atelier::layoutPath)){
                gameNotice(hwnd,L"No se pudo leer fixtures.edw. Se conserva el archivo original.",L"SASTRERIA",MB_ICONERROR);continue;
            }
            std::map<size_t,ULONGLONG> npcCombat;
            atelier::file=dir/L"tailoring.edw";sewing=tailor::Inventory{};
            {std::ifstream input(atelier::file);if(!sewing.read(input))sewing.start();}
            if(network&&!onlineGame.scope.empty()){
                sewing.worn.fill(-1);
                auto& data=onlineGame.sewn;
                for(size_t i=0;i+tailor::N+2<=data.size();i+=tailor::N+2){
                    tailor::Piece piece;piece.shape=(unsigned char)data[i];piece.easeCm=(unsigned char)data[i+1];
                    std::memcpy(piece.cells.data(),data.data()+i+2,tailor::N);
                    if(!piece.area()||piece.shape>=tailor::Shapes)continue;
                    size_t j=0;
                    for(;j<sewing.stock.size();++j){
                        auto& p=sewing.stock[j];if(p.shape==piece.shape&&p.easeCm==piece.easeCm&&p.cells==piece.cells)break;
                    }
                    if(j==sewing.stock.size()&&j<tailor::limit)sewing.stock.push_back(piece);
                    if(j<sewing.stock.size())sewing.worn[piece.shape]=int(j);
                }
            }
            chatHistory={};auto chatFile=dir/L"chat.edw";{std::ifstream in(chatFile);if(in)chatHistory.load(in);}
            World world(true,true);auto& terrain=*world.terrain;
            auto rules=network?worlds::Rules{}:titleScreen::chosenRules;
            auto configureWorld=[&](){
                terrain.surfaceField.rules=rules;
                if(rules.type!=worlds::Type::Legacy)terrain.seed=rules.seed;
                if(rules.debug()){terrain.creative=true;refreshLibrary();}
            };
            configureWorld();
            double solarOffset=0;
            auto worldFile=dir/L"world-surface.edw";
            size_t applied=0;
            auto syncTerrain=[&](){
                auto& edits=onlineGame.terrainEdits();
                while(applied<edits.size()){
                    auto& b=edits[applied++];
                    terrain.surfaceField.carve({b[0],b[1],b[2]},b[3]);
                }
            };
            if(network){
                terrain.seed=onlineGame.seed();syncTerrain();
                auto spawn=onlineGame.position();
                world.player={spawn[0],spawn[1],spawn[2]};
                if(!onlineGame.inventory().empty()){
                    net::BagRecord saved;
                    if(!saved.read(onlineGame.inventory())){onlineGame.command("leave");gameNotice(hwnd,L"Inventario no valido.",L"EDW",MB_ICONWARNING);continue;}
                    bag=std::move(saved.bag);terrain.stock=saved.stock;terrain.food=saved.food;
                    buildingSite.starter=true;
                }
            }
            else
        {std::ifstream in(worldFile);
            if(in&&terrain.load(in)){
                Vec pos;std::string tag;int gm;float speed;
                if(in>>pos.x>>pos.y>>pos.z&&std::isfinite(pos.x)&&std::isfinite(pos.y)&&std::isfinite(pos.z)&&!world.collides(pos.x,pos.y,pos.z))world.player=pos;
                if(world.vitals.load(in)&&in>>tag>>gm>>speed&&tag=="EDW_MODE_1"&&gm>=1&&gm<=3&&std::isfinite(speed)){
                    world.flySpeed=std::clamp(speed,1.f,30.f);
                    if(playerRpg.load(in)&&spiritual.load(in)&&adventure::loadActors(in,terrain,playerStatus)){
                        size_t count;if(in>>tag>>count&&tag=="EDW_TEMPLATES_1"&&count<=terrain.mobs.size())for(size_t j=0;j<count;++j){
                            size_t id;std::string name;creator::Snapshot m;
                            if(!(in>>id>>std::quoted(name))||id>=terrain.mobs.size()||!creator::readModel(in,m,*identityCatalog))break;
                            customNPCs[id]={name,std::move(m)};
                        }
                        buildingSite.load(in);
                        double offset=0;
                        if(in>>tag>>offset&&tag=="EDW_SUN_1"&&std::isfinite(offset))solarOffset=std::fmod(offset,1200.);
                    }
                }
            }else if(!std::filesystem::exists(worldFile)){
                // Migrate player progression only, never legacy blocks,
                // construction, camps or non-race actor data.
                std::ifstream old(dir/L"world.edw");std::string line,tag;
                if(std::getline(old,line)){std::istringstream row(line);uint32_t seed;float time,hp,hn,xp;bool creative;int food;size_t count;
                    if(row>>tag>>seed>>time>>creative>>hp>>hn>>xp>>food>>count&&tag.starts_with("EDW_FLAT_")&&std::isfinite(xp)&&std::isfinite(hp)&&std::isfinite(hn)){
                        terrain.seed=seed;terrain.xp=std::max(0.f,xp);terrain.health=std::clamp(hp,0.f,10000.f);terrain.hunger=std::clamp(hn,0.f,20.f);terrain.food=std::max(0,food);
                    }
                    while(std::getline(old,line))if(line.starts_with("EDW_RPG_1 ")){std::istringstream r(line);playerRpg.load(r);spiritual.load(old);break;}
                }
            }else{
                gameNotice(hwnd,L"Archivo de mundo no valido. Se conserva sin cambios.",L"EDW",MB_ICONERROR);
                continue;
            }
        }
        activeWorld=&world;loading(.46f,"CARGANDO PERSONAJE E INVENTARIO");
        playerRpg.sync(terrain.xp);
        auto applyRpg=[&](){auto st=bag.rpgItems.stats(playerRpg.stats());world.vitals.configure(st.chiMax,st.staminaMax,st.chiRegen*(packs::active.chi*.01f),st.staminaRegen);world.movementMultiplier=st.movePercent/100.f;terrain.health=std::clamp(terrain.health,0.f,st.healthMax);};
        applyRpg();
        terrain.creative=rules.debug();spectator=false;world.flying=false;reconcileRaceActors(terrain);std::vector<adventure::Drop> drops;injuries={};bool liftPressed=false;fluid::ProjectileCharge throwCharge;atelier::liftId=0;auto bagFile=dir/L"inventory.edw";{std::ifstream in(bagFile);if(!network)bag.load(in);bag.rpgItems.init();if(!network||onlineGame.inventory().empty())for(auto& id:bag.hot)if(adventure::block(id)||id==adventure::Campfire)id=adventure::Empty;if(!buildingSite.starter){if(!network||onlineGame.inventory().empty()){bag.grantRpg(terrain,items::Bow);bag.grantRpg(terrain,items::Arrow,16);}bag.rpgItems.grant(building::materialIds[0],64);bag.rpgItems.grant(building::materialIds[1],36);bag.rpgItems.grant(building::materialIds[2],32);buildingSite.starter=true;}bag.syncStorage(terrain);}atelier::rebuild(terrain);applyRpg();
        auto defeatMob=[&](size_t id){auto& m=terrain.mobs[id];
                    if(m.hp<=0){m.statuses.clear();terrain.xp+=2;drops.push_back({items::Yen,m.kind==3?12:4,{m.x+.15f,m.y+.3f,m.z},0,1.2f});if(m.kind==3){int loot[]={210,207,206,202,230,229,218,225};int pick=int(combatRandom.next()*8);drops.push_back({loot[std::clamp(pick,0,7)],1,{m.x-.25f,m.y+.35f,m.z},0,1.2f});}drops.push_back({adventure::Berries,1,{m.x,m.y+.3f,m.z},0,1.2f});
                        auto it=customNPCs.find(id);if(it==customNPCs.end())return;const auto& profile=it->second.second;auto dropGear=[&](int item,int offset){float a=offset*2.39996f;drops.push_back({item,1,{m.x+.45f*std::cos(a),m.y+.35f,m.z+.45f*std::sin(a)},0,1.2f});};
                        bool outfit=false;for(int k=0;k<int(identity::partSlots);++k){if(k==4||!profile.identity.part[k])continue;dropGear(adventure::gearId(k,int(profile.identity.part[k]),int(profile.identity.partColor[k])),k);if(k<4)outfit=true;}
                        for(auto& layer:profile.extra.layers)if(!layer.face&&layer.slot<identity::partSlots&&layer.slot!=4&&layer.choice){dropGear(adventure::gearId(int(layer.slot),int(layer.choice),int(layer.tint)),int(layer.slot));if(layer.slot<4)outfit=true;}
                        if(!outfit&&profile.look.cloth)dropGear(adventure::gearId(16,int(profile.look.cloth),int(profile.look.clothColor)),0);
                        if(drops.size()>512)drops.erase(drops.begin(),drops.begin()+int(drops.size()-512));}
        };
        std::string previousBag;
        auto sendBag=[&](){
            auto data=net::pack(bag,terrain);
            if(data!=previousBag){onlineGame.inventory(data);previousBag=std::move(data);}
        };
        auto saveWorld=[&]()->bool{if(network){sendBag();return true;}playerRpg.sync(terrain.xp);applyRpg();
            auto btmp=bagFile;btmp+=L".tmp";{std::ofstream b(btmp);bag.save(b);b.close();if(!b)return false;}
            auto tmp=worldFile;tmp+=L".tmp";{std::ofstream out(tmp);if(!terrain.save(out))return false;out<<world.player.x<<' '<<world.player.y<<' '<<world.player.z<<'\n';world.vitals.save(out);out<<"EDW_MODE_1 "<<(spectator?3:terrain.creative?2:1)<<' '<<world.flySpeed<<'\n';playerRpg.save(out);spiritual.save(out);if(!adventure::saveActors(out,terrain,playerStatus))return false;
            out<<"EDW_TEMPLATES_1 "<<customNPCs.size()<<'\n';
            for(auto& [id,data]:customNPCs){out<<id<<' '<<std::quoted(data.first)<<'\n';if(!creator::writeModel(out,data.second))return false;}
            if(!buildingSite.save(out))return false;
            out<<"\nEDW_SUN_1 "<<solarOffset<<'\n';
            out.close();if(!out)return false;}
            bool b=MoveFileExW(btmp.c_str(),bagFile.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
            bool w=MoveFileExW(tmp.c_str(),worldFile.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;return b&&w;
        };
        if(network){
            loading(.54f,"CARGANDO PERSONAJES Y NPC");
            while(terrain.mobs.size()<6)terrain.mobs.push_back({});
            for(size_t i=0;i<6;i++){
                if(!customNPCs.contains(i))customNPCs[i].first=adventure::mobName(i,i>=3);
                terrain.mobs[i].kind=i>=3?3:0;
            }
            auto waitStart=GetTickCount64();
            while(running&&onlineGame.ready()&&!onlineGame.receivedMobs&&GetTickCount64()-waitStart<6000){
                pump();onlineGame.tick({world.player.x,world.player.y,world.player.z},-1.f);Sleep(5);
            }
            if(!running||!onlineGame.receivedMobs||!onlineGame.ready()){
                onlineGame.command("leave");
                if(running)gameNotice(hwnd,L"No se recibieron los NPC. Actualiza el servidor a 0.1.17.",L"EDW",MB_ICONWARNING);
                continue;
            }
        }
        loading(.66f,"PREPARANDO MALLAS CERCANAS");
        updateGameCamera(world,.016f);
        // Keep generated meshes in the terrain's existing tile cache.
        auto& field=terrain.surfaceField;
        std::vector<std::pair<int,int>> nearTiles;
        for(auto& [key,tile]:field.changed){
            float dx=(key.first+.5f)*field.tileSize-world.player.x,dz=(key.second+.5f)*field.tileSize-world.player.z;
            if(dx*dx+dz*dz<24*24)nearTiles.push_back(key);
        }
        for(size_t i=0;i<nearTiles.size();++i){
            field.mesh(nearTiles[i].first,nearTiles[i].second);
            if(i%8==7){
                loading(.66f+.24f*float(i+1)/nearTiles.size(),"PREPARANDO MALLAS CERCANAS");
                if(network)onlineGame.tick({world.player.x,world.player.y,world.player.z},-1.f);
            }
        }
        loading(.94f,"PREPARANDO ESCENA");
        v.clear();auto initialCam=gameCamera(world);
        terrainScene(v,world,initialCam.eye,procedural::unit(blank::sub(initialCam.target,initialCam.eye)),float(width)/std::max(1u,height));
        loading(1.f,"MUNDO LISTO");
        float mineCooldown=0,simulationClock=0,saveClock=0,noticeTime=0,mapClock=2;std::array<voxel::Block,48*48> mapTiles{};std::string worldNotice;
        struct PendingPlacement{voxel::Hit hit;voxel::Block type;bool micro;int size;float remaining;};
        std::optional<PendingPlacement> pendingPlacement;
        float bagTimer=1;bool wasAdmin=false;
        int pendingStation=-1;
        std::array<int,3> reserved{};
        onlineGame.placementReply=0;
        int previousHeld=bag.right(terrain),previousLeft=bag.left(terrain);mode=Mode::Playing;capture(hwnd,focused);
        auto last=Clock::now();float accumulator=0,fpsTime=0,fps=0,efeGenFps=0;unsigned frames=0;UINT64 efeGenPrevious=renderer.nativeGeneratedTotal();
        float lifeClock=1,styleClock=1;
        int lastRight=-1,lastLeft=-1;
        std::string sentStyle,sentFabric;
        std::vector<fluid::MagicBolt> remoteBolts;
        auto respawn=[&](){
            injuries={};atelier::liftId=0;throwCharge.reset();for(auto& obj:drops)obj.lifted=false;
            worldNotice=terrain.hunger<=0?"HAS MUERTO DE HAMBRE":"HAS MUERTO";noticeTime=3;
            terrain.health=bag.rpgItems.stats(playerRpg.stats()).healthMax;
            terrain.hunger=20;terrain.hazardTime=0;terrain.hazardType=voxel::Air;
            world.player={.5f,terrain.floorBelow(.5f,float(voxel::Top),.5f),.5f};world.resetJump();
            world.vx=world.vz=world.vy=0;world.vitals.refill();spiritual.reset();playerStatus.clear();
            playerGuard={};guarding=false;magicBolts.clear();arrows.clear();bowDraw.cancel();world.flying=false;pendingPlacement.reset();cancelHands();
            world.leftAttack.cancel();world.rightAttack.cancel();cameraRig.ready=false;
            if(network){onlineGame.vitals(terrain.health,terrain.health,terrain.creative||spectator);lifeClock=0;}
        };
        while(running){
            pump();if(!running||mode==Mode::Menu)break;
            if(!pendingIris.empty()){
                auto path=pendingIris;pendingIris.clear();
                try{
                    std::vector<BYTE> decoded;UINT iw,ih;
                    if(!renderer.loadLibraryImage(path,iw,ih,false,&decoded))saveError="PNG INVALIDO";
                    else{
                        std::filesystem::create_directories(irisDir);
                        saveError="SIN ESPACIO / 16 PNG";
                        for(int n=1;n<=16;++n){
                            auto dest=irisDir/(std::to_string(n)+".png");
                            if(std::filesystem::exists(dest))continue;
                            std::filesystem::copy_file(path,dest);
                            renderer.loadIrises(*identityCatalog,irisDir);
                            remember();modelExtra.facial.texture=48+n;modelExtra.facial.color[portrait::Irises]=-1;
                            if(modelExtra.portraitMode==2)modelExtra.portraitMode=0;
                            saveError="IRIS IMPORTADO";break;
                        }
                    }
                }catch(const std::exception&){saveError="ERROR AL IMPORTAR IRIS";}
            }
            auto now=Clock::now();float elapsed=std::chrono::duration<float>(now-last).count();last=now;chatHistory.tick(elapsed);
            const auto& netLook=(mode==Mode::Creator||(mode==Mode::Library&&libraryReturn==Mode::Creator))?previousLook:look;
            world.combatMode=combatMode;
            onlineGame.tick({world.player.x,world.player.y,world.player.z,world.facing,world.gaitPhase,
                world.motionBlend,world.runBlend,world.airBlend,std::max(world.crouchBlend,world.takeoffBlend()),world.vy,
                uint8_t(netLook.body),uint8_t(netLook.skin),net::motion(world),std::remainder(yaw-world.facing,6.2831853f),pitch},elapsed);
            if(network){
                if(!onlineGame.ready()){
                    if(mode==Mode::Creator){look=previousLook;identityLook=previousIdentity;}
                    studioAudio::stop();libraryAudio.stop();capture(hwnd,false);
                    gameNotice(hwnd,L"Conexion con el servidor interrumpida.",L"EDW",MB_ICONINFORMATION);
                    break;
                }
                styleClock+=elapsed;
                if(styleClock>=.4f){
                    styleClock=0;
                    std::string fabric;
                    for(int slot:sewing.worn)if(slot>=0&&slot<int(sewing.stock.size())){
                        auto& piece=sewing.stock[slot];
                        fabric+=char(piece.shape);fabric+=char(piece.easeCm);
                        fabric.append(reinterpret_cast<const char*>(piece.cells.data()),tailor::N);
                    }
                    if(fabric!=sentFabric){onlineGame.garments(fabric);sentFabric=std::move(fabric);}
                    bool preview=mode==Mode::Creator||(mode==Mode::Library&&libraryReturn==Mode::Creator);
                    std::ostringstream out;
                    if(creator::writeModel(out,{netLook,preview?previousIdentity:identityLook,playerExtra})){
                        auto data=out.str();
                        if(data!=sentStyle){onlineGame.outfit(data);sentStyle=std::move(data);}
                    }
                }
                int right=visibleHand(world,bag.right(terrain)),left=visibleHand(world,bag.left(terrain));
                if(right!=lastRight||left!=lastLeft){
                    onlineGame.hands(right,left);lastRight=right;lastLeft=left;
                }
                for(auto& b:remoteBolts)b.step(terrain,std::min(elapsed,.12f));
                std::erase_if(remoteBolts,[](const auto& b){return !b.active;});
                for(auto& cast:onlineGame.casts)if(remoteBolts.size()<64){
                    if(std::abs(cast.side)==2){
                        if(arrows.size()<128)arrows.push_back(archery::Flight::fire({cast.x,cast.y,cast.z},cast.yaw,cast.pitch,cast.charge));
                        continue;
                    }
                    static World origin;
                    origin.player={cast.x,cast.y,cast.z};
                    fluid::MagicBolt orb;orb.fire(origin,cast.yaw,cast.pitch,cast.charge,cast.side);
                    orb.hitMobs=false;remoteBolts.push_back(orb);
                }
                onlineGame.casts.clear();
                if(wasAdmin&&!onlineGame.admin()){
                    spectator=terrain.creative=world.flying=false;worldEdit.wand=false;
                }
                for(size_t i=0;i<6&&i<terrain.mobs.size();++i){
                    auto& m=terrain.mobs[i];auto& s=onlineGame.mobs[i];
                    m.x=s[0];m.y=s[1];m.z=s[2];m.yaw=s[3];m.hp=s[4];m.attack=s[5];
                    m.motion=s[6];m.run=s[7];m.gait=s[8];m.angry=s[9]!=0;
                }
                while(!onlineGame.defeated.empty()){
                    int i=onlineGame.defeated.front();onlineGame.defeated.pop_front();
                    if(size_t(i)<terrain.mobs.size()){terrain.mobs[i].hp=0;defeatMob(i);}
                }
                for(auto [source,amount]:onlineGame.hits)if(!terrain.creative&&!spectator&&!world.invulnerable()){
                    float damage=std::min(terrain.health,playerStatus.absorb(amount));
                    terrain.health-=damage;injuries.hurt(guarding?body::Arms:body::Torso,damage,bag.rpgItems.stats(playerRpg.stats()).healthMax);
                    spiritual.hurt(damage,bag.rpgItems.stats(playerRpg.stats()).healthMax,true);
                    worldNotice=std::string(source<0?"PVP / DANO ":"NPC / DANO ")+std::to_string(int(std::ceil(damage)));noticeTime=1.5f;
                }
                if(!onlineGame.hits.empty())lifeClock=1;
                onlineGame.hits.clear();
                if(terrain.health<=0)respawn();
                wasAdmin=onlineGame.admin();
                lifeClock+=elapsed;
                if(lifeClock>=.35f||!onlineGame.hits.empty()){
                    onlineGame.vitals(terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,terrain.creative||spectator);
                    lifeClock=0;
                }
                bagTimer+=elapsed;if(bagTimer>=1){sendBag();bagTimer=0;}
                for(auto& message:onlineGame.takeChat())chatHistory.add(message);
                syncTerrain();
                if(pendingStation>=0&&onlineGame.placementReply){
                    if(onlineGame.placementReply>0){
                        buildingSite.plans.erase(buildingSite.plans.begin()+pendingStation);
                        worldNotice="ESTRUCTURA INSTALADA";aimedPlan=buildHoldTarget=-1;
                    }else{
                        for(int n=0;n<3;++n)if(reserved[n]>0&&!bag.rpgItems.grant(building::materialIds[n],reserved[n]))
                            drops.push_back({building::materialIds[n],reserved[n],world.player});
                        worldNotice="SERVIDOR RECHAZO LA ESTRUCTURA";
                    }
                    pendingStation=-1;onlineGame.placementReply=0;noticeTime=2;bag.syncStorage(terrain);rpgDirty=true;
                }
                if(onlineGame.layoutChanged){
                    onlineGame.layoutChanged=false;atelier::layout=onlineGame.layout;atelier::rebuild(terrain);
                }
                if(onlineGame.rejected()){chatHistory.add("SERVIDOR / EDICION RECHAZADA",true);}
            }
            if(network)resetWorldRequest=false;
            if(resetWorldRequest){
                onlineGame.command("leave");
                resetWorldRequest=false;
                // Retain the Terrain object's address: the render loop owns a reference to it.
                World fresh(true,true);*world.terrain=std::move(*fresh.terrain);fresh.terrain=std::move(world.terrain);world=std::move(fresh);configureWorld();
                atelier::resetFixtures();npcCombat.clear();
                if(!atelier::commit(terrain,{}))gameNotice(hwnd,L"No se pudo reiniciar la sastreria.",L"EDW",MB_ICONWARNING);
                ++worldEpoch;stamp.reset();customNPCs.clear();buildingSite={};removePlan=false;buildHoldTarget=-1;soilMode=0;soilHeld=soilPress=false;soilHit={};selectedPlan=aimedPlan=-1;planPreview.reset();planPlace=false;renderPanel=false;architect=architecture::Editor{};playerCamp=camp::Camp{};
                bag=adventure::Bag{};bag.rpgItems.init();bag.grantRpg(terrain,items::Bow);bag.grantRpg(terrain,items::Arrow,16);bag.rpgItems.grant(building::materialIds[0],64);bag.rpgItems.grant(building::materialIds[1],36);bag.rpgItems.grant(building::materialIds[2],32);buildingSite.starter=true;for(auto& id:bag.hot)if(adventure::block(id)||id==adventure::Campfire)id=adventure::Empty;bag.syncStorage(terrain);playerRpg=rpg::Progression{};spiritual.reset();playerStatus.clear();playerGuard={};combatRandom={};guarding=false;meditateRequest=false;look=appearance::Appearance{};identityLook=identity::Selection{};playerExtra={};previousLook=look;previousIdentity=identityLook;history.clear();
                reconcileRaceActors(terrain);npcVisuals.clear();drops.clear();throwCharge.reset();injuries={};atelier::liftId=0;magicBolts.clear();arrows.clear();bowDraw.cancel();pendingPlacement.reset();cancelHands();
                combatMode=spectator=inventoryOpen=mapOpen=commandOpen=false;campMenu=radialPage=campAction=0;commandLine.clear();commandPending.clear();chatHistory={};{std::ofstream out(chatFile);chatHistory.save(out);}worldEdit={};wandPick=0;previewParticles.clear();
                brushMode=0;brushBuildSize=brushDestroySize=1;sphereBrush=false;precisionBrush={4,true};brushAnchor.reset();buildAnchor.reset();buildEvents.clear();buildSelected=-1;buildAction=0;enterBuildRequest=false;buildTool=architecture::Select;buildMaterial=voxel::Stone;buildLevel=0;buildGrid=4;
                mineHeld=placeHeld=placeRequest=leftAimHeld=rightAimHeld=jumpRequest=magicRequest=slashRequest=rollRequest=dodgeRequest=interactRequest=eatRequest=dropRequest=toolToggle=microToggle=false;pendingDrop=0;
                leftAimPulse=rightAimPulse=ruptureTime=ruptureManual=modeFlash=0;hotSelect=-1;hotDelta=microDelta=0;placeCooldown=0;std::fill(std::begin(keys),std::end(keys),false);
                yaw=0;pitch=.24f;cameraZoom={};cameraMode=fluid::CameraMode::Behind;cameraRig.ready=false;resetRpg();applyRpg();previousHeld=bag.right(terrain);previousLeft=bag.left(terrain);
                accumulator=simulationClock=saveClock=mineCooldown=0;mapClock=2;identityClock=0;
                bool appearanceSaved=saveLook();bool worldSaved=saveWorld();mode=Mode::Playing;capture(hwnd,focused);worldNotice=appearanceSaved&&worldSaved?"PARTIDA REINICIADA":"REINICIO: ERROR AL GUARDAR PARTIDA";noticeTime=3;rpgDirty=false;
            }
            if(rpgDirty){rpgDirty=false;applyRpg();if(!saveWorld())rpgNotice="ERROR AL GUARDAR";}
            if(minimized||!width||!height){Sleep(20);accumulator=0;continue;}
            renderer.resize(width,height);identityClock+=std::min(elapsed,.1f);
            if(mode==Mode::Playing&&!previewParticles.empty()){
                float delta=std::min(elapsed,.1f);
                for(auto& spark:previewParticles){
                    spark.p=blank::add(spark.p,blank::mul(spark.velocity,delta));spark.life-=delta;
                }
                std::erase_if(previewParticles,[](const auto& spark){return spark.life<=0;});
            }
            if(mode==Mode::Creator&&eal::studio()){
                float dt=std::min(elapsed,.1f);
                if(!eal::active)studioAudio::update(dt);
                auto& edit=eas::edit;
                if(eas::state.playing&&easDuration()>0&&edit.zoom>1){
                    float t=eas::state.time/easDuration();
                    if(edit.position(t)>1||edit.position(t)<0)edit.offset=std::clamp(t,0.f,1-1/edit.zoom);
                }
                auto frame=dock::layout.get(dock::Viewport);
                if(focused&&!keys[VK_CONTROL]&&!frame.hidden&&!frame.folded&&dock::layout.drag<0)
                    eas::camera.move(dt,float(keys['W']-keys['S']),float(keys['D']-keys['A']),float(keys['E']-keys['Q']),keys[VK_SHIFT]);
                previewYaw=eas::camera.yaw-eas::Camera::pi;previewPitch=-eas::camera.pitch;
            }
            bool authorizedCommand=false;
            if(network&&commandPending.empty()&&!onlineGame.approved.empty()){
                commandPending=onlineGame.approved.front();onlineGame.approved.pop_front();authorizedCommand=true;
            }
            if(network&&!commandPending.empty()&&commandPending.front()!='/'){
                onlineGame.sendText(commandPending);commandPending.clear();
            }
            if(!commandPending.empty()){
                bool slashCommand=commandPending.front()=='/';std::istringstream in(commandPending);std::string cmd,extra;in>>cmd;cmd=commands::lower(cmd);worldNotice=commandPending.front()=='/'?"COMANDO NO VALIDO":"TU: "+commandPending;commandPending.clear();
                if(cmd=="/online"){
                    std::string action,address;
                    in>>action>>address;
                    action=commands::lower(action);
                    if(in>>extra)worldNotice="USO /ONLINE JOIN IP:PUERTO";
                    else if(action=="join"&&!network&&titleScreen::user.empty())worldNotice="INICIA SESION EN CUENTA";
                    else if(action=="join"&&!network&&saves::validAddress(address)){pendingServer=address;break;}
                    else if(action=="leave"&&network)break;
                    else if(action=="join"&&!network)worldNotice="DIRECCION NO VALIDA";
                    else worldNotice=onlineGame.command(action,address);
                }
                else if(network&&slashCommand&&(!authorizedCommand||!onlineGame.admin())){
                    if(!authorizedCommand&&onlineGame.approve(in.str())){slashCommand=false;worldNotice.clear();}
                    else worldNotice="SOLO ADMINISTRADORES";
                }
                else if(cmd=="/time"){
                    int hour=sunclock::parse(in.str());
                    if(!hour)worldNotice="USO /TIME SET 1-24 / DAY / NIGHT";
                    else{
                        if(!network){solarOffset=sunclock::offset(hour,terrain.clock);rpgDirty=true;}
                        worldNotice=std::string("HORA ")+std::to_string(hour%12?hour%12:12)+(hour%24<12?" AM":" PM");
                    }
                }
                else if(cmd=="/gamemode"||cmd=="/gm"){int gm;if(in>>gm&&gm>=1&&gm<=3&&!(in>>extra)){spectator=gm==3;terrain.creative=gm!=1;
                    if(network)onlineGame.vitals(terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,terrain.creative);
                    else if(terrain.creative)for(auto& npc:terrain.mobs){npc.angry=false;npc.attack=0;}
                    if(gm!=2)worldEdit.wand=false;world.flying=spectator;world.resetJump();magicBolts.clear();arrows.clear();bowDraw.cancel();worldNotice=gm==1?"SUPERVIVENCIA":gm==2?"CREATIVO":"ESPECTADOR";if(spectator){cameraZoom.remainder=0;cameraMode=fluid::CameraMode::First;cameraRig.ready=false;}else if(world.collides(world.player.x,world.player.y,world.player.z)){world.player.y=terrain.floorBelow(world.player.x,float(voxel::Top),world.player.z);cameraRig.ready=false;}if(spectator&&mode==Mode::Build){mode=Mode::Playing;capture(hwnd,true);}}}
                else if(cmd=="/help"||cmd=="/list"){
                    std::string category;in>>category;category=commands::lower(category);commandLine=category=="terrain"?"/terrain ":category=="effects"?"/effect me ":category=="particles"?"/particle ":category=="sounds"?"/sound ":"/";commandOpen=true;chatHistory.begin();commandChoice=0;commandCaret=commandLine.size();capture(hwnd,false);worldNotice="CATALOGO DE COMANDOS";
                }
                else if(cmd=="/effect"){
                    std::string who,key;float seconds=0,strength=1;bool ok=bool(in>>who>>key);who=commands::lower(who);key=commands::lower(key);
                    std::vector<std::pair<status::State*,int>> targets;
                    if(who=="me"||who=="self"||who=="all")targets.push_back({&playerStatus,status::Player});
                    if(who=="target"){int id=fluid::hitTarget(world,true,yaw,pitch,1);if(id>=0)targets.push_back({&terrain.mobs[size_t(id)].statuses,id});}
                    if(who=="npcs"||who=="all")for(size_t i=0;i<terrain.mobs.size();++i)if(terrain.mobs[i].hp>0)targets.push_back({&terrain.mobs[i].statuses,int(i)});
                    int changed=0;if(terrain.creative&&!spectator&&ok&&!targets.empty()){
                      if(key=="clear"){std::string state;in>>state;int id=state.empty()?-1:status::parse(commands::lower(state));if((state.empty()||id>=0)&&!(in>>extra))for(auto [st,targetId]:targets){if(id<0)st->clear();else st->remove(status::Id(id));++changed;}}
                      else{int id=status::parse(key);if(id>=0){auto def=status::definitions[id];seconds=def.duration;
                        std::string a,b;if(in>>a){try{size_t used=0;seconds=std::stof(a,&used);ok=used==a.size();}catch(...){ok=false;}if(in>>b){try{size_t used=0;strength=std::stof(b,&used);ok=ok&&used==b.size();}catch(...){ok=false;}}}
                        if(ok&&std::isfinite(seconds)&&seconds>=.1f&&seconds<=60&&std::isfinite(strength)&&strength>=.1f&&strength<=5&&!(in>>extra))for(auto [st,targetId]:targets)if((id!=status::Dominated||targetId>=0)&&st->apply(status::Id(id),seconds,def.potency*strength,status::Player,def.policy,def.maxStacks))++changed;}}
                    }
                    worldNotice=changed?"EFECTO ACTUALIZADO / ENTIDADES "+std::to_string(changed):"CREATIVO: /EFFECT ME EFECTO SEG FUERZA";if(changed)rpgDirty=true;
                }
                else if(cmd=="/particle"){
                    std::string kind,who="me";int count=24;float duration=3;bool ok=bool(in>>kind);kind=commands::lower(kind);auto& list=commands::particles();auto it=std::find(list.begin(),list.end(),kind);
                    if(in>>count){if(in>>duration){if(in>>who){}}else if(!in.eof())ok=false;}else if(!in.eof())ok=false;who=commands::lower(who);
                    std::vector<Vec> points;if(who=="me"||who=="all")points.push_back(world.player);if(who=="target"){int id=fluid::hitTarget(world,true,yaw,pitch,1);if(id>=0){auto& m=terrain.mobs[size_t(id)];points.push_back({m.x,m.y,m.z});}}if(who=="npcs"||who=="all")for(auto& m:terrain.mobs)if(m.hp>0)points.push_back({m.x,m.y,m.z});
                    if(ok&&it!=list.end()&&count>=1&&count<=100&&std::isfinite(duration)&&duration>=.1f&&duration<=10&&!points.empty()&&!(in>>extra)){
                      int type=int(it-list.begin()),added=0;for(auto pos:points)for(int i=0;i<count&&previewParticles.size()<512;++i){float a=combatRandom.next()*XM_2PI,r=.2f+combatRandom.next()*.65f;Vec p{pos.x+std::cos(a)*r,pos.y+.3f+combatRandom.next()*1.6f,pos.z+std::sin(a)*r};previewParticles.push_back({p,{std::cos(a)*.35f,type==2||type==6?-.7f:.55f,std::sin(a)*.35f},duration,duration,type});++added;}worldNotice="PARTICULAS "+kind+" / "+std::to_string(added);
                    }else worldNotice="USO: /PARTICLE FIRE CANTIDAD SEG OBJETIVO";
                }
                else if(cmd=="/sound"||cmd=="/playsound"){std::string kind;in>>kind;kind=commands::lower(kind);if(kind=="stop"){PlaySoundA(nullptr,nullptr,0);worldNotice="SONIDO DETENIDO";}else{auto& list=commands::sounds();auto it=std::find(list.begin(),list.end(),kind);if(it!=list.end()&&it-list.begin()<3&&identityCatalog&&!identityCatalog->voices.empty()){
                    size_t voice=identityLook.voice?size_t(identityLook.voice-1):0;if(voice<identityCatalog->voices.size()){auto& data=identityCatalog->voices[voice].sounds[size_t(it-list.begin())];if(!data.empty())PlaySoundA(reinterpret_cast<LPCSTR>(data.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);worldNotice="SONIDO "+kind;}
                    }else worldNotice="SONIDO NO DISPONIBLE";}}
                else if(cmd=="/terrain"){
                    std::string op;float radius=1.f;in>>op;op=commands::lower(op);
                    if(!terrain.creative||spectator)worldNotice="TERRENO: REQUIERE /GM 2";
                    else if(!rules.debug()&&op=="dig"&&in>>radius&&std::isfinite(radius)&&radius>=.5f&&radius<=3.f&&!(in>>extra)){
                        Vec o=aimOrigin(world),d=fluid::lookDirection(yaw,pitch);
                        auto hit=terrain.surfaceField.ray({o.x,o.y,o.z},{d.x,d.y,d.z},12.f);
                        if(network&&hit.hit)worldNotice=onlineGame.carve(hit.p.x,hit.p.y,hit.p.z,radius)?"ENVIADO AL SERVIDOR":"RADIO O LIMITE NO VALIDO";
                        else if(hit.hit&&terrain.surfaceField.carve(hit.p,radius)){worldNotice="TERRENO ESCULPIDO";rpgDirty=true;}
                        else worldNotice="APUNTA AL TERRENO / RADIO .5 A 3 / LIMITE 1024";
                    }else worldNotice="USO: /TERRAIN DIG 1";
                }
                else if(cmd=="/poss1"||cmd=="/poss2"||cmd=="/pos1"||cmd=="/pos2"||cmd=="/wand"||cmd=="/set"||cmd=="/replace"||cmd=="/sphere"||cmd=="/hsphere"||cmd=="/walls"||cmd=="/undo"||cmd=="/redo"||cmd=="/deselect")worldNotice="EDITOR VOXEL RETIRADO";
                else if(cmd=="/status"||cmd=="/estado"){std::string key,who="self";float sec=0;if(terrain.creative&&!spectator&&in>>key){
                    status::State* target=&playerStatus;int targetId=-1;bool syntax=true;
                    if(key!="clear"&&key!="limpiar"){if(in>>sec){if(in>>who){}if(!std::isfinite(sec)||sec<.1f||sec>60)syntax=false;}else if(!in.eof())syntax=false;}
                    else if(in>>who){}
                    if(who=="target"||who=="objetivo"){targetId=fluid::hitTarget(world,true,yaw,pitch,1);target=targetId>=0?&terrain.mobs[size_t(targetId)].statuses:nullptr;}
                    else if(who!="self"&&who!="yo")syntax=false;
                    int state=status::parse(key);
                    if(syntax&&target&&(key=="clear"||key=="limpiar")){target->clear();worldNotice="ESTADOS LIMPIADOS";rpgDirty=true;}
                    else if(syntax&&target&&state>=0&&(state!=status::Dominated||targetId>=0)&&target->apply(status::Id(state),status::Player,sec)){worldNotice=status::definitions[state].label;rpgDirty=true;}
                    else worldNotice="ESTADO NO APLICADO / SIN OBJETIVO";
                }else worldNotice="CREATIVO: /STATUS EFECTO SEG [TARGET]";}
                else if(cmd=="/giveitem"){int id,n=1;if(terrain.creative&&!spectator&&in>>id&&id>=1&&id<=items::CatalogCount){if(in>>n){}if(n>=1&&n<=99&&bag.grantRpg(terrain,items::Base+id-1,n)){worldNotice=std::string("ITEM: ")+items::catalog[id-1].name;rpgDirty=true;}else worldNotice="CANTIDAD NO VALIDA / MOCHILA LLENA";}else worldNotice="CREATIVO: /GIVEITEM 1-53 [1-99]";}
                else if(cmd=="/fly"&&!(in>>extra)){if(spectator)worldNotice="ESPECTADOR SIEMPRE VUELA";else{world.flying=!world.flying;worldNotice=world.flying?"VUELO ACTIVADO":"VUELO DESACTIVADO";}}
                else if(cmd=="/flyspeed"){float speed;if(in>>speed&&std::isfinite(speed)&&speed>=1&&speed<=30&&!(in>>extra)){world.flySpeed=speed;worldNotice="VELOCIDAD DE VUELO ACTUALIZADA";}else worldNotice="USO: /FLYSPEED 1-30";}
                if(slashCommand)chatHistory.add(worldNotice,true);{std::ofstream out(chatFile);if(out)chatHistory.save(out);}noticeTime=0;
            }
            wandPick=0;campAction=0;enterBuildRequest=false;worldEdit.wand=false;
            if(mode!=Mode::Playing||!focused||inventoryOpen||mapOpen||radialPage||campMenu||commandOpen){spiritual.cancelCultivation();meditateRequest=false;}
            if(terrain.creative)spiritual.reset();
            guarding=false;
            if(!focused||mode!=Mode::Playing||inventoryOpen||mapOpen||commandOpen||campMenu||radialPage||spectator){
                soilHeld=soilPress=false;soilHit={};
                atelier::liftId=0;liftPressed=false;throwCharge.reset();
                for(auto& obj:drops)if(obj.lifted){obj.lifted=false;obj.vx=obj.vy=obj.vz=0;}
            }
            atelier::aimed=-1;atelier::previewOn=false;
            if(combatMode||spectator||soilMode||selectedPlan>=0)atelier::choice=-1;
            if(combatMode||atelier::choice>=0)atelier::liftId=0;
            if(mode==Mode::Playing&&focused&&!inventoryOpen&&!commandOpen&&!radialPage&&!campMenu&&!mapOpen){
                atelier::aimed=atelier::target(world);
                if(!atelier::liftId&&atelier::removeRequest&&atelier::aimed>=0&&playerStatus.canAct()){
                    if(network)onlineGame.removeFixture(atelier::targetId);
                    else{
                        auto next=atelier::layout;
                        worldNotice=next.remove(atelier::targetId,"",true,world.player.x,world.player.y,world.player.z)&&atelier::commit(terrain,std::move(next))?"ESTRUCTURA RETIRADA":"NO SE PUDO RETIRAR";noticeTime=2;
                    }
                    atelier::aimed=-1;
                }
                if(aimedPlan<0&&!atelier::liftId&&interactRequest&&atelier::aimed>=0&&playerStatus.canAct())atelier::enter(hwnd);
            }
            atelier::confirmPlace=atelier::removeRequest=false;
            if(mode==Mode::Playing&&focused){
                if(hotSelect>=0){if(hotSelect<adventure::Bag::Slots)bag.select(hotSelect);hotSelect=-1;}if(hotDelta)bag.select(bag.selected+hotDelta);hotDelta=0;
                if(toolToggle){bag.nextTool();toolToggle=false;}
                if(dropRequest||pendingDrop){
                    int id=pendingDrop?pendingDrop:bag.held(terrain);
                    if(!id){
                        if(dropRequest){
                            for(int hand:{bag.right(terrain),bag.left(terrain),bag.usable(terrain,bag.hot[1])})
                                if(hand&&adventure::classify(hand).transferable()){id=hand;break;}
                        }
                    }
                    bool ok=!spectator&&adventure::dropSelected(terrain,drops,id,world.player,yaw,&bag);
                    if(ok){rpgDirty=true;bagHits.clear();cancelHands();}
                    if(inventoryOpen)rpgNotice=ok?"":"NO SE PUEDE SOLTAR";
                    else if(!ok){worldNotice="NO SE PUEDE SOLTAR";noticeTime=1.2f;}
                    pendingDrop=0;dropRequest=false;
                }
                int leftItem=bag.left(terrain),item=bag.right(terrain);terrain.selected=adventure::block(item)?item:voxel::Air;
                if(item!=previousHeld){world.rightAttack.cancel();handRight.cancel();previousHeld=item;}if(leftItem!=previousLeft){world.leftAttack.cancel();handLeft.cancel();previousLeft=leftItem;}
                bag.shown=std::max(0.f,bag.shown-elapsed);
                microToggle=false;microDelta=0;
                if(!inventoryOpen&&!radialPage&&!campMenu&&!commandOpen){
                float d=std::min(elapsed,.1f);
                if(!combatMode&&!spectator&&!soilMode&&selectedPlan<0){
                    int kit=mouseDownLeft?leftItem:mouseDownRight?item:0;
                    if(items::fixture(kit)){
                        selectedPlan=building::Table+kit-items::Table;planRotation=0;planPlace=false;
                        cancelHands();mouseDownLeft=mouseDownRight=false;
                    }
                }
                bool eligible=playerStatus.canSkill()&&playerStatus.canMove()&&!combatMode&&!terrain.creative&&!spectator&&!world.flying&&world.grounded&&!world.evading()&&!world.leftAttack.active()&&!world.rightAttack.active()&&terrain.hunger>0&&!spiritual.raging();
                bool disturbed=keys['W']||keys['A']||keys['S']||keys['D']||keys[VK_SPACE]||keys['Q']||keys['E']||keys['H']||keys['U']||keys[VK_SHIFT]||mouseDownLeft||mouseDownRight||leftAimHeld||rightAimHeld||handLeft.held||handRight.held||rollRequest||dodgeRequest;
                if(meditateRequest){meditateRequest=false;bool was=spiritual.meditating;bool nowMeditating=spiritual.toggleMeditation(eligible&&!disturbed&&std::hypot(world.vx,world.vz)<.15f);if(nowMeditating){cancelHands();worldNotice="CULTIVO INICIADO";}else worldNotice=was?"CULTIVO CANCELADO":"CULTIVO: QUIETO, EN TIERRA Y MODO PACIFICO";noticeTime=2;}
                if(spiritual.meditating&&(!eligible||disturbed))spiritual.cancelCultivation();
                spiritual.tick(d,!terrain.creative&&!spectator);
                bool guardHeld=playerStatus.canAct()&&combatMode&&keys['R']&&captured&&!spectator&&!world.evading()&&!world.leftAttack.active()&&!world.rightAttack.active()&&world.grounded&&!world.flying;
                playerGuard.tick(d,guardHeld&&playerGuard.ready());
                guarding=guardHeld&&playerGuard.ready()&&world.vitals.energy>=3;
                if(guarding||!playerStatus.canAct())cancelHands();
                ruptureTime=0;modeFlash=std::max(0.f,modeFlash-d);

                injuries.tick(d);
                {
#include "Telekinesis.inl"
                }
                if(!spectator)adventure::updateDrops(terrain,drops,world.player,d,&bag);
                placeRequest=false;pendingPlacement.reset();
                {
                    Vec origin=aimOrigin(world),dir=fluid::lookDirection(yaw,pitch);surfaceworld::Point o{origin.x,origin.y,origin.z},dd{dir.x,dir.y,dir.z};
                    if(soilMode&&!spectator&&!rules.debug()){
                        soilHit=terrain.surfaceField.ray(o,dd,12.f);
                        if(soilMode==2&&soilHit.hit&&(soilPress||soilHeld)){
                            if(!levelHeight)levelHeight=soilHit.p.y;
                            soilHit.p.y=*levelHeight;
                        }
                        auto p=soilHit.p;
                        auto overlaps=[&](float x,float y,float z,float h){
                            float closest=std::clamp(p.y,y,y+h);
                            return std::hypot(p.x-x,p.y-closest,p.z-z)<soilRadius+.42f;
                        };
                        soilSafe=soilHit.hit&&captured&&playerStatus.canAct();
                        if(soilMode!=1){
                            if(overlaps(world.player.x,world.player.y,world.player.z,world.bodyHeight()))soilSafe=false;
                            for(auto& m:terrain.mobs)if(m.hp>0&&overlaps(m.x,m.y,m.z,1.8f))soilSafe=false;
                        }
                        for(auto& b:terrain.dynamicBoxes){
                            float dist=building::rayBox(o,dd,b,12.f);
                            if(dist>=0&&dist<building::distance(o,p)-.02f)soilSafe=false;
                            if(soilMode!=1&&voxel::intersects(b,p.x,p.y-soilRadius,p.z,soilRadius,2*soilRadius))soilSafe=false;
                        }
                        soilWait=std::max(0.f,soilWait-d);
                        if(soilPress||(soilHeld&&soilWait<=0)){
                            soilPress=false;soilWait=.21f;
                            float brush=soilMode==2?surfaceworld::Terrain::levelBrush+soilRadius:soilRadius*soilMode;
                            bool ok=soilSafe&&(network?onlineGame.carve(p.x,p.y,p.z,brush):terrain.surfaceField.carve(p,brush));
                            if(ok){rpgDirty=true;mapClock=2;}
                            else{worldNotice=!soilHit.hit?"APUNTA AL TERRENO":!soilSafe?"ZONA OCUPADA":"LIMITE DE EDICION";noticeTime=.55f;}
                        }
                    }
                    auto occlusion=terrain.surfaceField.ray(o,dd,5.f);aimedPlan=buildingSite.target(o,dd,occlusion.hit?building::distance(o,occlusion.p)+.1f:5.f);
                    if(removePlan){
                        removePlan=false;
                        if(pendingStation<0&&!spectator&&aimedPlan>=0&&playerStatus.canAct()){
                            auto p=buildingSite.plans[aimedPlan];
                            if(!p.complete()&&buildingSite.hasTrim(p)){worldNotice="RETIRA PRIMERO LA TABLA DE REMATE";noticeTime=2;}
                            else if(!p.complete()){
                                if(!terrain.creative)for(int n=0;n<3;++n)if(p.paid[n])
                                    drops.push_back({building::materialIds[n],p.paid[n],{p.p.x,p.p.y+.55f,p.p.z}});
                                buildingSite.plans.erase(buildingSite.plans.begin()+aimedPlan);
                                atelier::rebuild(terrain);aimedPlan=buildHoldTarget=-1;interactRequest=false;
                                rpgDirty=true;worldNotice="PLANO RETIRADO";noticeTime=1.5f;
                            }
                        }
                    }
                    planPreview.reset();planValid=false;
                    if(selectedPlan>=0&&!spectator){
                        auto hit=terrain.surfaceField.ray(o,dd,8.f);float nearestDistance=hit.hit?building::distance(o,hit.p):8.f;bool found=hit.hit;
                        auto at=hit.p;for(auto b:terrain.dynamicBoxes){float k=building::rayBox(o,dd,b,nearestDistance);if(k>=0&&k<nearestDistance){nearestDistance=k;at=o+dd*k;found=true;if(std::abs(at.y-b.y-b.h)<.12f)at.y=b.y+b.h;}}
                        auto snapped=buildingSite.snap(selectedPlan,planRotation,o,dd,{world.player.x,world.player.y,world.player.z},world.bodyHeight(),terrain);
                        if((found&&selectedPlan!=building::Trim)||snapped){building::Plan p;p.type=selectedPlan;p.rotation=planRotation;p.p={std::round(at.x*4.f)*.25f,at.y,std::round(at.z*4.f)*.25f};if(snapped)p=*snapped;
                            else if(std::abs(at.y-hit.p.y)<.01f)building::Site::fit(p,terrain);
                            if(p.type>=building::Table)p.rotation=0;
                            planValid=buildingSite.valid(p,terrain,{world.player.x,world.player.y,world.player.z},world.bodyHeight());if(p.type>=building::Table){
                                fixtures::Unit u{0,p.type-building::Table,p.p.x,p.p.y,p.p.z};
                                planValid=planValid&&atelier::layout.space(u)&&(!network||u.supported(terrain));
                            }
                            planPreview=p;
                            if(planPlace){if(planValid){buildingSite.plans.push_back(p);worldNotice="PLANO COLOCADO / APORTA MATERIALES CON E";rpgDirty=true;selectedPlan=-1;planPreview.reset();}else worldNotice="EL PLANO NECESITA APOYO Y ESPACIO LIBRE";noticeTime=2;}}
                    }
                    planPlace=false;
                }
#include "BowInput.inl"
                if(mouseDownLeft)handLeft.down(leftItem);if(mouseDownRight)handRight.down(item);
                if(mouseUpLeft)handLeft.up();if(mouseUpRight)handRight.up();
                mouseDownLeft=mouseDownRight=mouseUpLeft=mouseUpRight=false;
                // H is a hold-only alias for the selected consumable (right hand).
                static bool foodKey=false;if(!combatMode&&keys['H']&&!foodKey&&(item==adventure::Berries||items::consumable(item))&&!handRight.held)handRight.down(item);
                if(!keys['H']&&foodKey&&!rightAimHeld)handRight.up();foodKey=keys['H'];
                auto use=[&](adventure::HandGesture& g,bool left){
                    using namespace adventure;auto event=g.tick(d);if(spectator||combatMode||!playerStatus.canAct())return;
                    if(event==HandEvent::Mine)return;
                    else if(event==HandEvent::Consume){if(items::consumable(g.item)){if(bag.rpgItems.consume(g.item,terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,world.vitals,terrain.creative)){if(g.item==211)playerStatus.remove(status::Bleed);if(g.item==212)playerStatus.apply(status::Regen,status::Player);worldNotice=std::string("USADO: ")+name(g.item);noticeTime=2;rpgDirty=true;}else{worldNotice="RECURSO AL MAXIMO";noticeTime=1.2f;}}else if(terrain.food>0||terrain.creative){if(!terrain.creative)--terrain.food;terrain.hunger=std::min(20.f,terrain.hunger+5.f);}}
                    else if(event==HandEvent::Equip&&gear(g.item)&&bag.units(terrain,g.item)>0){
                        if(equipClothing(g.item)){worldNotice="EQUIPO COLOCADO";noticeTime=2;}
                    }
                };
                use(handLeft,true);use(handRight,false);
                if(!keys['E']||spectator||!playerStatus.canAct()){buildHoldTarget=-1;buildHoldTime=0;buildHoldDone=false;}
                if(interactRequest){buildHoldTarget=aimedPlan;buildHoldTime=0;buildHoldDone=false;}
                bool quickBuild=false;
                if(keys['E']&&buildHoldTarget>=0&&!buildHoldDone){
                    if(aimedPlan!=buildHoldTarget){buildHoldDone=true;}
                    else if((buildHoldTime+=d)>=.40f){quickBuild=true;buildHoldDone=true;}
                }
                if(interactRequest||quickBuild){interactRequest=false;if(spectator||!playerStatus.canAct()){}else if(aimedPlan>=0&&size_t(aimedPlan)<buildingSite.plans.size()&&!buildingSite.plans[aimedPlan].complete()){
                    auto& p=buildingSite.plans[aimedPlan];
                    auto trial=p;auto stock=bag.rpgItems;
                    int added=(quickBuild||terrain.creative)?trial.fundAll(stock,terrain.creative):int(trial.fund(stock,false));
                    bool blocked=false,stepUp=false;
                    for(auto b:buildingSite.shapes(p,false)){
                        if(voxel::intersects(b,world.player.x,world.player.y,world.player.z,.32f,world.bodyHeight())){
                            if(building::Site::deck(p)&&world.player.y>=b.y-.12f&&!world.collides(world.player.x,b.y+b.h+.02f,world.player.z))stepUp=true;
                            else blocked=true;
                        }
                        for(auto& m:terrain.mobs)if(m.hp>0&&voxel::intersects(b,m.x,m.y,m.z,.30f,1.8f))blocked=true;
                    }
                    bool station=p.type>=building::Table&&trial.complete();
                    if(pendingStation>=0)worldNotice="ESPERANDO AL SERVIDOR";
                    else if(p.type==building::Trim&&!buildingSite.trimSupported(p,true))worldNotice="TERMINA LA PARED PRIMERO";
                    else if(blocked)worldNotice="DESPEJA EL ESPACIO DE CONSTRUCCION";
                    else if(!added)worldNotice="FALTAN MATERIALES";
                    else{
                        bool ok=true;
                        if(station){
                            fixtures::Unit u{0,p.type-building::Table,p.p.x,p.p.y,p.p.z};
                            auto next=atelier::layout;
                            if(network){
                                ok=next.space(u)&&u.supported(terrain)&&std::hypot(u.x-world.player.x,u.y-world.player.y,u.z-world.player.z)<=5;
                                if(ok){
                                    pendingStation=aimedPlan;onlineGame.placementReply=0;
                                    for(int n=0;n<3;++n)reserved[n]=terrain.creative?0:trial.paid[n]-p.paid[n];
                                    onlineGame.placeFixture(u);
                                }
                            }else ok=next.add(u)&&atelier::commit(terrain,std::move(next));
                        }
                        if(ok){
                            if(stepUp)world.player.y=p.p.y+building::deckHeight+.02f;
                            if(station&&!network){buildingSite.plans.erase(buildingSite.plans.begin()+aimedPlan);aimedPlan=buildHoldTarget=-1;}
                            else if(!station)p=trial;
                            bag.rpgItems=std::move(stock);atelier::rebuild(terrain);bag.syncStorage(terrain);rpgDirty=true;
                            worldNotice=station&&network?"SOLICITUD ENVIADA":trial.complete()?"CONSTRUCCION COMPLETADA":"MATERIAL APORTADO";
                        }else worldNotice="NO SE PUDO INSTALAR";
                    }
                    noticeTime=2;
                }else if(!quickBuild){worldNotice="NO HAY NADIE CERCA";size_t i=0;for(auto& m:terrain.mobs){if(m.hp>0&&m.kind==0&&!m.angry&&std::hypot(m.x-world.player.x,m.z-world.player.z)<3&&std::abs(m.y-world.player.y)<2){worldNotice=std::string(npcName(i))+": BIENVENIDO VIAJERO";break;}++i;}noticeTime=3;}}

                if(world.flying&&playerStatus.canMove()){world.player.y=std::clamp(world.player.y+d*world.flySpeed*(float(keys[VK_SPACE])-float(keys[VK_CONTROL])),float(surfaceworld::Terrain::bottom+2),float(voxel::Top-2));}
                simulationClock+=d;while(simulationClock>=.1f){terrain.tick(.1f,[&](voxel::I p){
                    for(auto& m:terrain.mobs)if(m.hp>0&&adventure::overlaps({p,{},16,true},{m.x,m.y,m.z},.28f,1.7f))return true;
                    return p.x+1>world.player.x-.34f&&p.x<world.player.x+.34f&&p.z+1>world.player.z-.34f&&p.z<world.player.z+.34f&&p.y+1>world.player.y+.035f&&p.y<world.player.y+world.bodyHeight();
                });float beforeNpc=terrain.health;if(!network)adventure::updateMobs(terrain,world.player,.1f,world.invulnerable(),0,1,[&](size_t id,float base){
                    auto& m=terrain.mobs[id];auto targetStats=bag.rpgItems.stats(playerRpg.stats());auto result=combat::resolve(base,combat::School::Physical,m.statuses.stats(m.profile.stats()),targetStats,combatRandom.rolls(),combat::frontal(yaw,m.x-world.player.x,m.z-world.player.z),guarding&&playerStatus.canAct(),&playerGuard,world.vitals.energy,m.statuses.outgoing(),spiritual.incoming()*playerStatus.incoming(int(id)));
                    if(result.staminaCost>0)world.vitals.spendEnergy(result.staminaCost);if(result.guardBroken)guarding=false;float old=terrain.health;float remaining=playerStatus.absorb(result.damage);terrain.health=std::max(0.f,terrain.health-remaining);float actual=old-terrain.health;
                    auto procs=adventure::meleeProcs(adventure::armed(terrain,id)?adventure::Sword:adventure::Empty,0);int triggered=terrain.health>0?status::onHit(playerStatus,procs,result,actual,int(id),targetStats,combatRandom):-1;
                    injuries.hurt(result.blocked||guarding?body::Arms:body::Torso,actual,targetStats.healthMax);
                    if(actual>0)npcCombat[id]=GetTickCount64()+6000;
                    if(actual>0&&m.statuses.lifeSteal()>0)m.hp=std::min(m.profile.stats().healthMax,m.hp+actual*m.statuses.lifeSteal());
                    char message[80];std::snprintf(message,sizeof message,"%s %.1f",result.guardBroken?"GUARDIA ROTA":result.missed?"ESQUIVADO":result.parried?"PARADA":result.blocked?"BLOQUEO":result.critical?"CRITICO RECIBIDO":"DANO RECIBIDO",actual);worldNotice=message;if(triggered>=0)worldNotice+=" / "+std::string(status::definitions[triggered].label);noticeTime=1.7f;
                },defeatMob,[&](const status::Step& tick){if(!terrain.creative&&terrain.health>0){float dealt=0;for(int i=0;i<status::Count;++i)if(tick.sources[i]==status::Player)dealt+=tick.applied[i];auto st=bag.rpgItems.stats(playerRpg.stats());spiritual.dealt(dealt,st.healthMax);terrain.health=std::min(st.healthMax,terrain.health+dealt*std::min(.5f,combat::percent(st.lifeSteal,50)+playerStatus.lifeSteal()));}});simulationClock-=.1f;
                    if(!terrain.creative)spiritual.hurt(beforeNpc-terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,true);
                    auto a=terrain.fluidAt(world.player.x,world.player.y+.08f,world.player.z),b=terrain.fluidAt(world.player.x,world.player.y+.9f,world.player.z);
                    if(!terrain.creative){if(a==voxel::Lava||b==voxel::Lava)playerStatus.apply(status::Burn,4,.8f,status::Environment,status::Policy::Refresh);else if(a==voxel::Acid||b==voxel::Acid)playerStatus.apply(status::Poison,6,.5f,status::Environment,status::Policy::Refresh);else if(a==voxel::Water||b==voxel::Water)playerStatus.remove(status::Burn);}
                    auto effectTick=playerStatus.tick(.1f,terrain.health,bag.rpgItems.stats(playerRpg.stats()),terrain.creative||spectator);
                    if(effectTick.damage>0){spiritual.hurt(effectTick.damage,bag.rpgItems.stats(playerRpg.stats()).healthMax,false);for(int i=0;i<status::Count;++i){int source=effectTick.sources[i];if(effectTick.applied[i]>0&&source>=0&&size_t(source)<terrain.mobs.size()){auto& m=terrain.mobs[size_t(source)];if(m.hp>0)m.hp=std::min(m.profile.stats().healthMax,m.hp+effectTick.applied[i]*m.statuses.lifeSteal());}}}
                    float beforeHazard=terrain.health;
                    if(terrain.survivalTick(.1f,world.player.x,world.player.y,world.player.z,keys[VK_SHIFT]&&!guarding,bag.rpgItems.stats(playerRpg.stats()).elementResist,true))respawn();
                    else if(!terrain.creative){
                        auto maxHp=bag.rpgItems.stats(playerRpg.stats()).healthMax;
                        if(terrain.hazardTime>0)injuries.hurt(body::Legs,beforeHazard-terrain.health,maxHp);
                        spiritual.hurt(beforeHazard-terrain.health,maxHp,false);
                    }}
                if(!terrain.creative)terrain.health=spiritual.heal(terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,bag.rpgItems.stats(playerRpg.stats()).lifeRegen,d,terrain.hunger>0);
                saveClock+=d;if(saveClock>=30){saveWorld();saveClock=0;}noticeTime=std::max(0.f,noticeTime-d);
                accumulator+=std::min(elapsed,.1f);
                auto damageMob=[&](int id,float damage,combat::School school,Vec direction,const status::ProcList& procs){
                    if(network||id<0||size_t(id)>=terrain.mobs.size()||!combatMode)return;auto& m=terrain.mobs[size_t(id)];if(m.hp<=0)return;float hp=m.hp;auto targetStats=m.profile.stats();if(adventure::armed(terrain,size_t(id))&&m.statuses.canAttack()&&m.attack<=.55f){targetStats.blockRate+=12.f;targetStats.parry+=5.f;}
                    auto result=combat::resolve(damage,school,playerStatus.stats(bag.rpgItems.stats(playerRpg.stats())),targetStats,combatRandom.rolls(),combat::frontal(m.yaw,-direction.x,-direction.z),false,nullptr,100,spiritual.outgoing()*playerStatus.outgoing(),m.statuses.incoming(status::Player));
                    m.hp=std::max(0.f,m.hp-m.statuses.absorb(result.damage));float dealt=hp-m.hp;if(dealt>0)npcCombat[id]=GetTickCount64()+6000;int triggered=m.hp>0?status::onHit(m.statuses,procs,result,dealt,status::Player,targetStats,combatRandom):-1;
                    if(!terrain.creative){spiritual.dealt(dealt,bag.rpgItems.stats(playerRpg.stats()).healthMax);terrain.health=std::min(bag.rpgItems.stats(playerRpg.stats()).healthMax,terrain.health+dealt*std::min(.5f,combat::percent(bag.rpgItems.stats(playerRpg.stats()).lifeSteal,50)+playerStatus.lifeSteal()));}
                    char message[80];std::snprintf(message,sizeof message,"%s %.1f",result.missed?"FALLO":result.parried?"NPC PARA":result.blocked?"NPC BLOQUEA":result.critical?"CRITICO":"DANO",dealt);worldNotice=message;if(triggered>=0)worldNotice+=" / "+std::string(status::definitions[triggered].label);noticeTime=1.7f;
                    if(!terrain.creative&&m.kind==0)m.angry=true;
                    if(m.hp<=0)defeatMob(size_t(id));
                };
                if(!network&&combatMode){
                    // Resolve after iteration because defeating a mob can append loot.
                    std::vector<psi::Impact> impacts;
                    for(auto& obj:drops)if(obj.thrown){
                        auto hit=psi::hit(obj,terrain);if(hit.target>=0)impacts.push_back(hit);
                    }
                    for(auto& hit:impacts)damageMob(hit.target,hit.damage,combat::School::Physical,hit.dir,{});
                }
                while(accumulator>=1.f/120){
                    float beforeFall=terrain.health;
                    auto stats=bag.rpgItems.stats(playerRpg.stats());world.vitals.configure(stats.chiMax,stats.staminaMax,stats.chiRegen*(packs::active.chi*.01f)*playerStatus.chiRegen(),stats.staminaRegen*playerStatus.staminaRegen());
                    float move=playerStatus.movement()*injuries.movement();bool act=playerStatus.canAct(),mobil=playerStatus.canMove();
                    bool leftAllowed=leftItem==adventure::Magic?playerStatus.canSkill():playerStatus.canAttack(),rightAllowed=item==adventure::Magic?playerStatus.canSkill():playerStatus.canAttack();
                    if(!act){guarding=false;cancelHands();world.vx=world.vz=0;world.evasion=fluid::Evasion::None;world.actionTime=0;}
                    if(!mobil){world.vx=world.vz=0;world.evasion=fluid::Evasion::None;world.actionTime=0;}
                    if(!leftAllowed)world.leftAttack.cancel();if(!rightAllowed)world.rightAttack.cancel();
                    world.step({(float(keys['W'])-float(keys['S']))*(guarding?.55f:1.f)*move,(float(keys['D'])-float(keys['A']))*(guarding?.55f:1.f)*move,yaw,keys[VK_SHIFT]&&!guarding&&mobil&&!playerStatus.has(status::Exhaust),world.prepareJump(jumpRequest,!guarding&&mobil&&!spectator,1.f/120),pitch,
                        guarding||bowDraw.hand<0||(!combatMode&&adventure::useFor(leftItem)!=adventure::Use::Attack&&(leftAimHeld||leftAimPulse>0)),guarding||bowDraw.hand>0||(!combatMode&&adventure::useFor(item)!=adventure::Use::Attack&&(rightAimHeld||rightAimPulse>0||handRight.held)),(keys[VK_CONTROL]&&!rightAltHeld)||spiritual.meditating,rollRequest&&!guarding&&mobil,dodgeRequest&&!guarding&&mobil,
                        !guarding&&leftAllowed&&handLeft.pressed&&(combatMode||adventure::useFor(leftItem)==adventure::Use::Attack),!guarding&&rightAllowed&&handRight.pressed&&(combatMode||adventure::useFor(item)==adventure::Use::Attack),handLeft.held&&leftAllowed,handRight.held&&rightAllowed,leftItem==adventure::Magic,item==adventure::Magic,spectator||!act,!leftAllowed||(!combatMode&&adventure::useFor(leftItem)!=adventure::Use::Attack),!rightAllowed||(!combatMode&&adventure::useFor(item)!=adventure::Use::Attack)},1.f/120);
                    if(!terrain.creative){
                        injuries.hurt(body::Legs,beforeFall-terrain.health,stats.healthMax);
                        spiritual.hurt(beforeFall-terrain.health,stats.healthMax,false);
                    }
                    auto impact=[&](const fluid::Attack& a,bool left){
                        voiceSound(left?0:1);
                        if(network&&(combatMode||a.spell))onlineGame.swing(a.heading,a.pitch,a.charge,a.spell,left?-1:1,!combatMode);
                        if(a.spell){fluid::MagicBolt bolt;bolt.fire(world,a.heading,a.pitch,a.charge,left?-1:1);bolt.damage+=bag.rpgItems.stats(playerRpg.stats()).chiDamage;bolt.hitMobs=combatMode;bolt.procs=adventure::magicProcs(bag.rpgItems,a.charge);if(magicBolts.size()<64)magicBolts.push_back(bolt);}
                        else{auto dir=fluid::lookDirection(a.heading,a.pitch);Vec src=aimOrigin(world);float range=2.5f+a.charge*.45f;
                            int target=combatMode?fluid::hitTarget(world,false,a.heading,a.pitch,a.charge):-1;
                            float momentum=1.f+std::clamp((dir.x*world.vx+dir.z*world.vz)*.026f,-.12f,.25f);
                            if(target>=0)damageMob(target,injuries.grip()*momentum*(adventure::meleeDamage(left?leftItem:item)+bag.rpgItems.stats(playerRpg.stats()).damage-1.f)*fluid::chargePower(a.charge),combat::School::Physical,dir,adventure::meleeProcs(left?leftItem:item,a.charge));

                        }
                    };
                    if(world.insufficientMana){worldNotice="ENERGIA CHI INSUFICIENTE";noticeTime=1.2f;}
                    else if(world.insufficientEnergy){worldNotice="ESTAMINA INSUFICIENTE";noticeTime=1.2f;}
                    if(world.leftImpact)impact(world.leftAttack,true);
                    if(world.rightImpact)impact(world.rightAttack,false);
                    for(auto& shot:arrows){
                        int target=shot.step(terrain);
                        if(target>=0&&shot.harmful)damageMob(target,shot.damage(),combat::School::Physical,shot.direction(),{});
                    }
                    std::erase_if(arrows,[](const auto& a){return !a.active;});
                    for(auto& bolt:magicBolts){int id=bolt.step(terrain,1.f/120);damageMob(id,bolt.damage,combat::School::Chi,bolt.dir,bolt.procs);}

                    std::erase_if(magicBolts,[](const auto& bolt){return !bolt.active;});
                    leftAimPulse=std::max(0.f,leftAimPulse-1.f/120);rightAimPulse=std::max(0.f,rightAimPulse-1.f/120);
                    handLeft.pressed=handRight.pressed=false;jumpRequest=rollRequest=dodgeRequest=magicRequest=slashRequest=false;accumulator-=1.f/120;
                }
                if(spiritual.cultivate(d,eligible&&playerStatus.canSkill()&&playerStatus.canMove()&&world.grounded&&terrain.hunger>0&&!disturbed,playerRpg,world.vitals)){applyRpg();saveWorld();worldNotice="ASCENSION COMPLETA / CHENG "+playerRpg.cheng();noticeTime=4;}

                }else{accumulator=0;ruptureTime=0;pendingPlacement.reset();}
            }else{accumulator=0;ruptureTime=0;pendingPlacement.reset();}

            int oldLevel=playerRpg.level;bool oldGate=playerRpg.gateReady();playerRpg.sync(terrain.xp);
            if(playerRpg.level!=oldLevel||(!oldGate&&playerRpg.gateReady())){applyRpg();saveWorld();worldNotice=playerRpg.gateReady()?"CHENG LISTO: K PARA CULTIVAR":"NIVEL "+std::to_string(playerRpg.level)+" / CHI POINTS +";noticeTime=3;}
            updateGameCamera(world,std::min(elapsed,.1f));
            bool creating=mode==Mode::Creator;
            Vec solar{};
            if(!creating && mode!=Mode::Library && mode!=Mode::Tailor){
                double seconds=network?sunclock::utc()+onlineGame.sunOffset:double(terrain.clock)+solarOffset;
                solar=solarDirection(seconds);
            }
            UINT backgroundCount=0;XMMATRIX backgroundVP=XMMatrixIdentity();Vec backgroundEye{};
            if(mode==Mode::Tailor){
                v.clear();atelier::picks.clear();atelier::station(v,atelier::viewId,{0,0,0},true);
            }else if(mode==Mode::Library){v.clear();}
            else if(creating){
                v.clear();
                auto bg=gameCamera(world);backgroundEye=bg.eye;
                float ar=float(width)/std::max(1u,height);
                if(eal::studio()){
                    easSkinFaces.clear();
                    auto frame=dock::layout.get(dock::Viewport);
                    if(eas::camera.grid&&!frame.hidden&&!frame.folded){
                        quad(v,{-8,0,-8},{8,0,-8},{8,0,8},{-8,0,8},{1,1,1});
                        for(auto& vertex:v)vertex.material=-10001.f;
                    }
                }else terrainScene(v,world,bg.eye,procedural::unit(blank::sub(bg.target,bg.eye)),ar);
                
                backgroundCount=UINT(v.size());
                backgroundVP=XMMatrixLookAtLH(XMVectorSet(bg.eye.x,bg.eye.y,bg.eye.z,1),XMVectorSet(bg.target.x,bg.target.y,bg.target.z,1),XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(XMConvertToRadians(65),ar,.06f,110);
                    if(eas::state.active&&eas::draft&&!eas::draft->background.empty()){
                        auto path=library::Catalog::utf(eas::draft->background);
                        if(path!=easBackdrop.path&&!easBackdrop.load(path)){
                            easBackdrop={};easBackdrop.path=path;easTell("FONDO NO DISPONIBLE");
                        }
                        if(easBackdrop.displayed<0)++libraryRevision;
                        easBackdrop.draw(renderer,v,dock::layout.get(dock::Viewport),eas::draft->plane,eas::state.time);
                    }
                direct.points.clear();direct.ranges.clear();direct.trial=false;
                static World mannequin;auto r=dock::layout.get(dock::Viewport);if(!r.hidden&&!r.folded){
                if(eal::active&&eal::rigged){
                    direct.base=v.size();
                    renderAvatar(v,mannequin,false,catalog,labSample.look,labSample.identity,playerAvatarCache,true,nullptr,0,nullptr,adventure::Empty,adventure::Empty,true,&labSample.extra);
                }else if(animalPreview<0){if(!eal::active)tryAvatar(v,mannequin,catalog);}else voxelAnimals::visit(animalPreview==0?voxelAnimals::Species::Wolf:voxelAnimals::Species::Pig,[&](const voxelAnimals::Part& p){
                    using voxelAnimals::meters;Color c=animalPreview==0?Color{.62f,.64f,.66f}:Color{.91f,.58f,.65f};
                    if(animalPreview==0&&p.tile==124)c={.78f,.78f,.76f};
                    box(v,{meters(p.x+p.w*.5f),meters(p.y),meters(p.z+p.l*.5f)+voxelAnimals::gaitOffset(p,identityClock,0,.65f)},{meters(p.w),meters(p.h),meters(p.l)},c);
                });
                if(eal::active)labDraw(renderer,v,catalog);}
            }else if(mode==Mode::Library){v.clear();}else{v.clear();adaptiveFrame={};auto sceneCam=mode==Mode::Build?buildCamera():gameCamera(world);auto sceneForward=procedural::unit(blank::sub(sceneCam.target,sceneCam.eye));float sceneAspect=float(width)/std::max(1u,height);solarSky(v,sceneForward,sceneAspect);
                backgroundCount=3;
                if(!spectator)avatar(v,world,cameraMode==fluid::CameraMode::First&&mode==Mode::Playing,catalog,false,bag.right(terrain),bag.left(terrain),std::min(3,adaptive::chooseLod(std::hypot(sceneCam.eye.x-world.player.x,sceneCam.eye.z-world.player.z))));
                if(mode==Mode::Playing)sceneCam=gameCamera(world);
                Vec fxRight=lowpoly::unit(lowpoly::cross(Vec{0,1,0},sceneForward)),fxUp=lowpoly::cross(sceneForward,fxRight);
                auto sparkle=[&](Vec p,float size,Color color,int kind,float rotation){
                    int n=worldSprites(renderer);
                    if(n)spriteQuad(v,p,fxRight,fxUp,size*.5f,rotation,color,kind%n,4,256);
                };
                terrainScene(v,world,sceneCam.eye,sceneForward,sceneAspect,solar);drawBuilding(v,sceneCam.eye,sceneForward,sceneAspect);drawFlights(v,world,yaw,pitch,arrowHeight(world),cameraMode==fluid::CameraMode::First);for(auto group:{&magicBolts,&remoteBolts})for(auto& bolt:*group)if(bolt.active&&visibleSphere(bolt.pos,sceneCam.eye,sceneForward,.8f,sceneAspect,float(renderOptions.distance))){float r=bolt.visual;box(v,bolt.pos,{r*2,r*2,r*2},{.81f,.34f,1.f});if(renderOptions.effects)for(int i=1;i<=4;++i){auto p=blank::sub(bolt.pos,blank::mul(bolt.dir,i*.12f));float q=r*(1.f-i*.17f);sparkle(p,q*2,{.46f,.19f,.78f},3,0);}}for(auto& drop:drops)if(entityVisible(world,drop.p.x,drop.p.y,drop.p.z)&&visibleSphere(drop.p,sceneCam.eye,sceneForward,.4f,sceneAspect,float(renderOptions.entities)))drawDrop(v,drop);
                if(renderOptions.effects&&!spectator&&(spiritual.meditating||spiritual.raging())&&cameraMode!=fluid::CameraMode::First){
                    Color aura=spiritual.raging()?Color{1,.22f,.08f}:Color{.34f,.62f,1.f};
                    for(int i=0;i<20;++i){float a=identityClock*(spiritual.raging()?2.6f:1.2f)+i*XM_2PI/20.f;float r=.75f+.08f*std::sin(identityClock*3+i);float h=.10f+.70f*(.5f+.5f*std::sin(a*2+identityClock));
                        sparkle({world.player.x+r*std::cos(a),world.player.y+h,world.player.z+r*std::sin(a)},.095f,aura,7,a);}
                }
                for(auto& p:previewParticles)if(renderOptions.effects&&entityVisible(world,p.p.x,p.p.y,p.p.z)&&visibleSphere(p.p,sceneCam.eye,sceneForward,.2f,sceneAspect,48)){float sz=.025f+.045f*std::clamp(p.life/p.maxLife,0.f,1.f);sparkle(p.p,sz*1.6f,particleColors[p.type],p.type,identityClock*2);}
                auto statusFx=[&](Vec pos,const status::State& st){if(!visibleSphere(pos,sceneCam.eye,sceneForward,2,sceneAspect,25))return;int n=0;for(int k=0;k<status::Count;++k)if(st.has(status::Id(k))){static constexpr Color colors[status::Count]={{1,.85f,.18f},{.23f,.78f,.31f},{.74f,.35f,1},{1,.24f,.28f},{.20f,.78f,1},{.72f,.25f,1},{.90f,.08f,.20f},{.35f,.94f,.15f},{1,.32f,.045f},{.85f,.24f,.28f},{.67f,.33f,.89f},{.18f,.85f,.95f},{1,.7f,.12f},{1,.10f,.24f},{.98f,.26f,.72f},{.18f,.56f,1},{.28f,1,.49f},{.98f,.15f,.58f},{.53f,.27f,.9f}};Color c=colors[k];for(int j=0;j<3;++j){float a=identityClock*2+j*XM_2PI/3+n*.8f;float h=k==status::Stun?2.f:.18f+.20f*(n%7)+.17f*std::sin(a*2);sparkle({pos.x+.52f*std::cos(a),pos.y+h,pos.z+.52f*std::sin(a)},.075f,c,k,a);}++n;}};
                if(renderOptions.effects&&!spectator)statusFx(world.player,playerStatus);for(auto& m:terrain.mobs)if(renderOptions.effects&&m.hp>0&&entityVisible(world,m.x,m.y,m.z))statusFx({m.x,m.y,m.z},m.statuses);
                atelier::fixtures(v,sceneCam.eye,sceneForward,sceneAspect);
                remoteAvatars(v,world,catalog,sceneCam.eye,sceneForward,sceneAspect);
                npcAvatars(v,world,catalog,sceneCam.eye,sceneForward,sceneAspect,mode==Mode::Playing&&focused&&!inventoryOpen?std::min(elapsed,.1f):0.f);

            }
            if(rules.debug()&&mode==Mode::Playing)gallery::draw(v,world,catalog);
            auto camera=mode==Mode::Build?buildCamera():gameCamera(world);Vec target=camera.target,eye=camera.eye;
            if(debug&&mode==Mode::Playing){
                const Vec debugForward=procedural::unit(blank::sub(target,eye));
                const float debugAspect=float(width)/std::max(1u,height);
                auto wire=[&](voxel::DynamicBox b,Color c){
                    if(visibleSphere({b.x,b.y+b.h*.5f,b.z},eye,debugForward,
                        .5f*std::sqrt(b.w*b.w+b.h*b.h+b.d*b.d),debugAspect,16.f))planWire(v,b,c);
                };
                for(auto b:terrain.dynamicBoxes)wire(b,{1,.67f,.14f});
                for(auto& m:terrain.mobs)if(m.hp>0)wire({m.x,m.y,m.z,.6f,1.8f,.6f,0},{1,.29f,.25f});
                auto pos=world.player;
                constexpr float radius=.31f;
                float low=pos.y+.015f+radius,high=pos.y+world.bodyHeight()-radius;
                auto rimPoint=[&](float az,float el,float y){
                    float r=radius*std::cos(el);
                    return Vec{pos.x+r*std::cos(az),y+radius*std::sin(el),pos.z+r*std::sin(az)};
                };
                auto lineCapsule=[&](Vec a,Vec b){shaft(v,a,b,.006f,{.2f,1,.97f});};
                if(cameraMode!=fluid::CameraMode::First)for(int i=0;i<16;++i){
                    float az=XM_2PI*i/16;
                    for(float y:{low,high}){
                        lineCapsule(rimPoint(az,0,y),rimPoint(az+XM_2PI/16,0,y));
                        if(i%2==0)for(int j=0;j<5;++j){
                            float step=(y==low?-1.f:1.f)*XM_PI/10;
                            lineCapsule(rimPoint(az,j*step,y),rimPoint(az,(j+1)*step,y));
                        }
                    }
                    if(i%2==0)lineCapsule(rimPoint(az,0,low),rimPoint(az,0,high));
                }
                // Outline actual nearby collision triangles, including overhangs.
                using TerrainPoint=surfaceworld::Point;
                TerrainPoint feet{pos.x,low,pos.z};
                terrain.surfaceField.nearby(pos.x,pos.z,3.f,pos.y-2.5f,high+2.f,[&](const surfaceworld::Triangle& t){
                    const auto& a=t.p;
                    auto n=surfaceworld::unit(surfaceworld::cross(a[1]-a[0],a[2]-a[0]));
                    bool contact=surfaceworld::Terrain::touches(t,feet,high,radius+.005f);
                    Color color=contact?Color{1,.71f,.12f}:Color{.23f,.96f,.39f};
                    auto vertex=[&](TerrainPoint point){
                        auto q=point+n*.003f;
                        return Vec{q.x,q.y,q.z};
                    };
                    auto center=(a[0]+a[1]+a[2])*(1.f/3);
                    for(int k=0;k<3;++k){
                        auto u=a[k],w=a[(k+1)%3];
                        float width=contact?.12f:.035f;
                        Vec A=vertex(u),B=vertex(w),C=vertex(w+(center-w)*width),D=vertex(u+(center-u)*width);
                        tri(v,A,B,C,color);tri(v,A,C,D,color);
                    }
                    return false;
                });
            }
            UINT worldCount=UINT(v.size());
            if(mode==Mode::Tailor)atelier::camera(eye,target);
            if(creating&&eal::studio()){
                eye=eas::camera.eye;target=blank::add(eye,eas::camera.forward());
            }else if(creating){
                target={0,animalPreview>=0?(animalPreview==0?.75f:.5f):modelExtra.chibi?(faceFocus?1.19f:.68f):(faceFocus?1.59f:.92f)*appearance::stature(look),0};
                auto frame=dock::layout.get(dock::Viewport);
                float fit=std::min((frame.h-58)/484.f,frame.w/785.f*float(width)/std::max(1u,height)/(16.f/9.f));
                float distance=(faceFocus?previewZoom*.38f:previewZoom)/std::max(.18f,fit);
                eye={sinf(previewYaw)*cosf(previewPitch)*distance,target.y+sinf(previewPitch)*distance,cosf(previewYaw)*cosf(previewPitch)*distance};
            }
            float aspect=float(width)/height;XMMATRIX view=XMMatrixLookAtLH(XMVectorSet(eye.x,eye.y,eye.z,1),XMVectorSet(target.x,target.y,target.z,1),XMVectorSet(0,1,0,0));XMMATRIX projection=XMMatrixPerspectiveFovLH(XMConvertToRadians(65),aspect,.06f,creating?110.f:5500.f);
            if(creating&&eal::studio()){
                auto r=dock::layout.get(dock::Viewport);
                // Match the vertical FOV of a dedicated viewport, including when resized.
                float scale=744.f/(r.h-58);
                projection=XMMatrixPerspectiveFovLH(XMConvertToRadians(65),aspect,.012f,700.f);
                projection.r[0]=XMVectorScale(projection.r[0],scale);
                projection.r[1]=XMVectorScale(projection.r[1],scale);
                projection.r[2]=XMVectorAdd(projection.r[2],XMVectorSet((r.x+r.w*.5f)/683.f-1,1-(r.y+r.h*.5f-3)/372.f,0,0));
                backgroundVP=view*projection;backgroundEye=eye;
            }else if(creating){auto r=dock::layout.get(dock::Viewport);projection.r[2]=XMVectorAdd(projection.r[2],XMVectorSet((r.x+r.w*.5f)/683.f-1+panX,1-(r.y+r.h*.5f-3)/372.f+panY,0,0));}
            Color white{.85f,.88f,.96f},violet{.57f,.34f,.85f},muted{.43f,.52f,.65f};
            if(mode==Mode::Tailor){
                XMStoreFloat4x4(&atelier::matrix,view*projection);atelier::ui(v,aspect);
            }else if(mode==Mode::Library){libraryUI(v,aspect,renderer,catalog);}
            else if(creating){XMStoreFloat4x4(&direct.vp,view*projection);if(eal::editing())easHoverSkin(v);else lightViewport(v);creatorUI(v,aspect,catalog);}
            else if(mode==Mode::Build){buildHud(v,aspect);}
            else if(mode==Mode::Paused&&renderPanel){drawRenderPanel(v,aspect);}
            else if(mode==Mode::Paused){
                rect(v,-.46f,.46f,.92f,network?.81f:.97f,{.045f,.05f,.09f});
                centered(v,"PAUSA",.37f,.019f,aspect,white);
                if(network){
                    const auto& list=onlineGame.roster();
                    rosterOffset=std::clamp(rosterOffset,0,std::max(0,int(list.size())-10));
                    rect(v,.49f,.62f,.49f,1.24f,{.026f,.052f,.08f});
                    auto caption="JUGADORES / "+std::to_string(list.size());
                    text(v,caption.c_str(),.515f,.565f,std::min(.0075f,.43f*aspect/(6*caption.size())),aspect,{.45f,.94f,.85f});
                    int n=-rosterOffset;
                    for(auto& [id,tag]:list){
                        if(n<0){++n;continue;}if(n==10)break;
                        float y=.45f-.096f*n++;
                        bool self=id==onlineGame.localId();
                        rect(v,.505f,y,.46f,.085f,menuLight({.06f,.11f,.15f},.505f,y,.46f,.085f,self));
                        titleScreen::name(v,titleScreen::wide(tag),.644f,y-.042f,.25f,aspect);
                        auto it=onlineGame.latency.find(id);
                        int ms=it==onlineGame.latency.end()?-1:int(it->second);
                        auto value=ms<0?std::string("-- MS"):std::to_string(ms)+" MS";
                        text(v,value.c_str(),.786f,y-.024f,std::min(.0055f,.17f*aspect/(6*value.size())),aspect,
                            ms<0?white:ms<90?Color{.43f,.94f,.8f}:ms<170?Color{1,.8f,.36f}:Color{1,.46f,.42f});
                    }
                    if(list.size()>10)text(v,"RUEDA / DESPLAZAR",.515f,-.532f,.005f,aspect,white);
                }
                const char* labels[]={"CONTINUAR","AJUSTES","REINICIAR","MENU PRINCIPAL"};
                for(int row=0;row<(network?3:4);++row){
                    int i=network&&row==2?3:row;
                    float y=.19f-row*.16f;
                    rect(v,-.36f,y,.72f,.12f,menuLight(i==2?Color{.40f,.12f,.20f}:Color{.16f,.28f,.31f},-.36f,y,.72f,.12f));
                    centered(v,labels[i],y-.032f,.011f,aspect,white);
                }
            }else{
                const Color panel{.038f,.09f,.095f},edge{.24f,.40f,.36f},mint{.63f,.90f,.76f};
                auto slot=[&](int id,float x,float y,float w,float h,bool selected,const char* key){
                    rect(v,x,y,w,h,selected?mint:edge);rect(v,x+.004f,y-.006f,w-.008f,h-.012f,uiLight({.10f,.18f,.19f},inventoryOpen&&hitBox(mouseX,mouseY,x,y,w,h),selected));
                    float iw=std::min(w*.54f,h*.48f/aspect);itemIcon(v,id,x+(w-iw)*.5f,y-h*.16f,iw,iw*aspect);
                    if(key)text(v,key,x+.009f,y-.012f,.006f,aspect,muted);
                    if(id){char n[24];if(terrain.creative&&adventure::block(id))std::snprintf(n,sizeof n,"INF");else std::snprintf(n,sizeof n,"%.3g",(adventure::gear(id)||items::get(id))?double(bag.units(terrain,id)):adventure::count(terrain,id));text(v,n,x+.008f,y-h+.045f,.006f,aspect,white);}
                };
                const float sw=std::min(.18f,.245f/aspect),bw=sw*adventure::Bag::Slots;
                if(!inventoryOpen&&!mapOpen){int row=0;for(int i=0;i<status::Count;++i)if(playerStatus.has(status::Id(i))){auto& e=playerStatus.effects[i];float x=-.965f,y=.67f-row*.069f;Color c=status::definitions[i].group==status::Group::Buff?Color{.38f,.91f,.68f}:Color{.97f,.48f,.40f};char label[80];std::snprintf(label,sizeof label,"%s %.1fs X%d",status::definitions[i].label,e.remaining,e.stacks);rect(v,x,y,.39f,.060f,panel);rect(v,x,y,.005f,.060f,c);statusIcon(v,status::Id(i),x+.009f,y,.058f/aspect,.058f);text(v,label,x+.012f+.061f/aspect,y-.016f,.0062f,aspect,c);++row;}}

                if(!showHud&&noticeTime>0&&!inventoryOpen&&!mapOpen)centered(v,worldNotice.c_str(),-.43f,.010f,aspect,white);
                if(!inventoryOpen&&!mapOpen&&spiritual.meditating){
                    centered(v,playerRpg.gateReady()?(world.vitals.mana<world.vitals.chiMax*.5f?"CULTIVO: RECUPERANDO ENERGIA CHI":"ASCENSION CHENG"):"CULTIVO / K CANCELAR",-.40f,.011f,aspect,violet);
                    rect(v,-.25f,-.45f,.50f,.015f,panel);rect(v,-.25f,-.45f,.50f*(playerRpg.gateReady()?spiritual.cultivationTime/rpg::SpiritualCore::RitualDuration:world.vitals.mana/world.vitals.chiMax),.015f,violet);
                }
                if(!inventoryOpen&&!mapOpen&&combatMode&&(guarding||playerGuard.value<100||playerGuard.broken>0)){
                    centered(v,playerGuard.broken>0?"GUARDIA ROTA":guarding?"GUARDIA ACTIVA":"GUARDIA / R",.54f,.010f,aspect,mint);
                    rect(v,-.22f,.49f,.44f,.018f,panel);rect(v,-.22f,.49f,.44f*playerGuard.value/100,.018f,{.36f,.65f,.98f});
                }
                if(!inventoryOpen&&!mapOpen&&spiritual.raging()){char rageLabel[64];std::snprintf(rageLabel,sizeof rageLabel,"RAGE ACTIVO %.1f S",spiritual.rageTime);centered(v,rageLabel,.67f,.012f,aspect,{1,.33f,.14f});}
                if(modeFlash>0&&!inventoryOpen&&!mapOpen)centered(v,combatMode?"MODO COMBATE":"MODO PACIFICO",.76f,.011f,aspect,combatMode?violet:mint);
                if(showHud&&!inventoryOpen){auto progress=[&](const adventure::HandGesture& g,bool left){if(!g.held)return;auto k=adventure::useFor(g.item);float duration=k==adventure::Use::Food?1.f:k==adventure::Use::Gear?.7f:k==adventure::Use::Attack?.88f:.25f;float x=left?-.43f:.05f;rect(v,x,-.48f,.38f,.015f,panel);rect(v,x,-.48f,.38f*std::clamp(g.age/duration,0.f,1.f),.015f,mint);};progress(handLeft,true);progress(handRight,false);}
                if(showHud&&!inventoryOpen){
                rect(v,-bw*.5f-.016f,-.64f,bw+.032f,.34f,panel);
                auto meter=[&](int index,const char* name,float value,float maximum,Color color){
                    float gap=.012f,w=(bw-gap*4)/5,x=-bw*.5f+index*(w+gap);
                    char label[40];std::snprintf(label,sizeof label,"%s %.0f",name,value);
                    text(v,label,x,-.655f,std::min(.0061f,w*aspect/(6.f*std::max<size_t>(1,strlen(label)))),aspect,white);
                    rect(v,x,-.708f,w,.024f,{.14f,.17f,.18f});
                    rect(v,x,-.708f,w*std::clamp(value/maximum,0.f,1.f),.024f,color);
                };
                meter(0,"VIDA",terrain.health,bag.rpgItems.stats(playerRpg.stats()).healthMax,{.84f,.28f,.35f});
                meter(1,"ENERGIA CHI",world.vitals.mana,world.vitals.chiMax,{.28f,.50f,.99f});
                meter(2,"ESTAMINA",world.vitals.energy,world.vitals.staminaMax,{.39f,.85f,.54f});
                meter(3,"HAMBRE",terrain.hunger,20,{.82f,.63f,.28f});
                meter(4,"RAGE",spiritual.rage,rpg::SpiritualCore::RageMax,{.97f,.29f,.19f});
                rect(v,-bw*.5f,-.742f,bw,.012f,{.17f,.24f,.19f});rect(v,-bw*.5f,-.742f,bw*playerRpg.fraction(),.012f,{.38f,.81f,.39f});
                for(int i=0;i<adventure::Bag::Slots;++i){float x=-bw*.5f+i*sw;slot(bag.hot[i],x,-.777f,sw-.006f,.183f,bag.selected==i,(i==0?"1 L":i==1?"2 R":std::to_string(i+1).c_str()));}
                if(bag.shown>0)centered(v,adventure::name(bag.item()),-.57f,.011f,aspect,mint);
                }
                if(showHud&&!inventoryOpen&&!mapOpen){


                if(noticeTime>0)centered(v,worldNotice.c_str(),-.43f,.012f,aspect,white);
                if(!inventoryOpen&&cameraMode!=fluid::CameraMode::Front){
                    auto ring=[&](int i,float r){float a=i*6.2831853f/32;return Vec{r*std::cos(a)/aspect,r*std::sin(a),0};};
                    for(int i=0;i<32;++i)quad(v,ring(i,.012f),ring(i+1,.012f),ring(i+1,.017f),ring(i,.017f),white,1);
                }
                }
                float mapX=std::floor(world.player.x)-48,mapZ=std::floor(world.player.z)-48;
                if(showHud||mapOpen)mapClock+=elapsed;else mapClock=2;if((showHud||mapOpen)&&mapClock>=1){mapClock=0;for(int z=0;z<48;++z)for(int x=0;x<48;++x)mapTiles[x+z*48]=terrain.topBlock(int(mapX)+x*2,int(mapZ)+z*2);}
                if(renderOptions.map&&showHud&&!mapOpen&&!inventoryOpen){float hh=.30f,ww=hh/aspect,mx=.97f-ww,my=.96f;rect(v,mx-.008f,my+.008f,ww+.016f,hh+.016f,edge);
                    for(int z=0;z<48;++z)for(int x=0;x<48;++x)rect(v,mx+x*ww/48,my-z*hh/48,ww/48,hh/48,voxelColor(mapTiles[x+z*48]));
                    for(auto& m:terrain.mobs)if(m.hp>0&&std::abs(m.x-mapX-48)<48&&std::abs(m.z-mapZ-48)<48&&entityVisible(world,m.x,m.y,m.z))rect(v,mx+(m.x-mapX)*ww/96-.004f,my-(m.z-mapZ)*hh/96+.004f,.008f,.012f,m.kind==3||m.angry?Color{1,.25f,.3f}:mint);
                    rect(v,mx+(world.player.x-mapX)*ww/96-.004f,my-(world.player.z-mapZ)*hh/96+.004f,.008f,.012f,white);
                }
                if(showHud&&!inventoryOpen&&!mapOpen&&!spectator)onlineLabels(v,aspect,view*projection,world);
                if(showHud&&!inventoryOpen&&!mapOpen){size_t n=0;for(auto& m:terrain.mobs){size_t id=n++;if(m.hp<=0||id>=npcVisuals.size()||!npcVisuals[id].drawn||std::hypot(m.x-world.player.x,m.z-world.player.z)>14)continue;
                    auto q=XMVector4Transform(XMVectorSet(m.x,id<npcVisuals.size()&&npcVisuals[id].labelY>m.y?npcVisuals[id].labelY:m.y+2.25f,m.z,1),view*projection);float w=XMVectorGetW(q);
                    if(w<=.1f)continue;float x=XMVectorGetX(q)/w,y=XMVectorGetY(q)/w;if(std::abs(x)>.97f||std::abs(y)>.94f)continue;
                    const char* label=npcName(id);float sc=.007f,tw=float(strlen(label))*6*sc/aspect;
                    if(renderOptions.labels)text(v,label,x-tw*.5f,y+.065f,sc,aspect,m.kind==3||m.angry?Color{1,.39f,.45f}:mint);if(network?(id<onlineGame.mobFight.size()&&onlineGame.mobFight[id]>0):(npcCombat.contains(id)&&npcCombat[id]>GetTickCount64()))lifeBar(v,x,y,aspect,m.hp/m.profile.stats().healthMax);
                }}
                if(!inventoryOpen&&!mapOpen){
                    auto projectStatus=[&](Vec p,const status::State& st,bool self){if(std::none_of(st.effects.begin(),st.effects.end(),[](const auto& e){return e.remaining>0;}))return;if(!self&&std::hypot(p.x-world.player.x,p.z-world.player.z)>24)return;
                      if(!self){Vec dir=blank::sub(p,eye);float len=std::sqrt(dir.x*dir.x+dir.y*dir.y+dir.z*dir.z);if(len>.1f&&terrain.ray(eye.x,eye.y,eye.z,dir.x/len,dir.y/len,dir.z/len,len-.15f,false).hit)return;}
                      auto q=XMVector4Transform(XMVectorSet(p.x,p.y,p.z,1),view*projection);float w=XMVectorGetW(q);if(w<=.1f)return;float x=XMVectorGetX(q)/w,y=XMVectorGetY(q)/w;if(std::abs(x)<.97f&&std::abs(y)<.96f)statusList(v,st,x,std::min(.83f,y+.15f),aspect);};
                    if(!spectator&&cameraMode!=fluid::CameraMode::First)projectStatus({world.player.x,world.player.y+world.bodyHeight()+.3f,world.player.z},playerStatus,true);
                    for(size_t i=0;i<terrain.mobs.size();++i){auto& m=terrain.mobs[i];if(renderOptions.labels&&m.hp>0&&i<npcVisuals.size()&&npcVisuals[i].drawn)projectStatus({m.x,i<npcVisuals.size()&&npcVisuals[i].labelY>m.y?npcVisuals[i].labelY:m.y+2.25f,m.z},m.statuses,false);}
                }
                if(inventoryOpen){
                    static float tiltX=.21f,tiltY=0;
                    POINT pointer{};
                    if(!rpgPressed&&focused&&GetCursorPos(&pointer)&&ScreenToClient(hwnd,&pointer)){
                        float blend=1.f-std::exp(-10.f*elapsed);
                        tiltX+=(std::clamp(2.f*pointer.x/std::max(1u,width)-1.f,-1.f,1.f)-tiltX)*blend;
                        tiltY+=(std::clamp(1.f-2.f*pointer.y/std::max(1u,height),-1.f,1.f)-tiltY)*blend;
                    }
                    spatial::frame.setup(eye,target,aspect,1.f/XMVectorGetY(projection.r[1]),cameraMode==fluid::CameraMode::First,tiltX,tiltY);
                    size_t begin=v.size();
                    drawRpg(v,world,catalog,1672.f/941,rpgArtReady);
                    for(size_t i=begin;i<v.size();++i){
                        auto& q=v[i];auto p=spatial::frame.point(q.x/rpg::FloatingBag::Scale,q.y/rpg::FloatingBag::Scale);
                        q.x=p.x;q.y=p.y;q.z=p.z;q.ui=2;
                    }
                }
                if(mapOpen&&!inventoryOpen){
                    rect(v,-.59f,.76f,1.18f,1.49f,{.035f,.055f,.07f});centered(v,"MAPA / TERRENO",.70f,.014f,aspect,white);
                    for(int z=0;z<48;++z)for(int x=0;x<48;++x)rect(v,-.55f+x*1.1f/48,.57f-z*1.2f/48,1.1f/48,1.2f/48,voxelColor(mapTiles[x+z*48]));
                    rect(v,-.55f+(world.player.x-mapX)*1.1f/96-.009f,.57f-(world.player.z-mapZ)*1.2f/96+.009f,.018f,.018f,{1,1,1});
                }
            }
            if(mode==Mode::Build&&noticeTime>0){centered(v,worldNotice.c_str(),.68f,.009f,aspect,white);noticeTime=std::max(0.f,noticeTime-elapsed);}if((mode==Mode::Playing&&!inventoryOpen)||mode==Mode::Build)overlayHud(v,aspect);
            if(rules.debug()&&mode==Mode::Playing&&!inventoryOpen&&!radialPage&&!commandOpen&&!mapOpen&&showHud)
                gallery::labels(v,aspect,view*projection);
            if(radialPage&&(mode==Mode::Playing||mode==Mode::Build)&&!inventoryOpen)
                toolWheel(v,eye,target,aspect,1.f/XMVectorGetY(projection.r[1]),elapsed);
            if(mode==Mode::Playing&&atelier::previewOn){
                std::string instruction=adventure::fixtureClass(atelier::choice).label()+" / "+atelier::views[atelier::choice]+"  /  J CAMBIAR   Q COLOCAR   ESC CANCELAR";
                rect(v,-.49f,-.20f,.98f,.083f,atelier::panel);
                centered(v,instruction.c_str(),-.22f,std::min(.007f,aspect*.0034f),aspect,atelier::validSpot?atelier::cyan:Color{1,.45f,.4f});
            }
            if(mode==Mode::Playing&&!atelier::liftId&&atelier::aimed>=0&&!inventoryOpen&&!commandOpen){
                rect(v,-.24f,-.21f,.48f,.083f,atelier::panel);
                centered(v,(std::string("E USAR / F MOVER / ")+atelier::views[atelier::aimed]).c_str(),-.225f,.008f,aspect,atelier::gold);
            }
            fpsTime+=elapsed;++frames;if(fpsTime>=.5f){fps=frames/fpsTime;efeGenFps=float(renderer.nativeGeneratedTotal()-efeGenPrevious)/fpsTime;efeGenPrevious=renderer.nativeGeneratedTotal();fpsTime=0;frames=0;}
            const bool efeGameplay=efeNativeRequested&&focused&&mode==Mode::Playing&&!creating&&!inventoryOpen&&!mapOpen&&!commandOpen&&!onlinePanel&&!radialPage&&!campMenu;
            const float efeHudShift=efeGameplay?.055f:0.f;
            if(efeGameplay){
                char info[96];if(renderer.nativeUnavailable())std::snprintf(info,sizeof info,"EFE NATIVE NO DISPONIBLE");
                else if(renderer.nativeGenerated())std::snprintf(info,sizeof info,"EFE ON  REAL %.0f + GEN %.0f = %.0f",fps,efeGenFps,fps+efeGenFps);
                else std::snprintf(info,sizeof info,"EFE INICIANDO");
                text(v,info,-.96f,.98f,.0065f,aspect,Color{1,.90f,0});
            }
            if(debug&&!creating&&mode!=Mode::Library&&mode!=Mode::Tailor){char buf[64];std::snprintf(buf,sizeof buf,"FPS %.0f TRI %u  TERRENO / EDICIONES %zu",fps,worldCount/3,terrain.surfaceField.brushes.size());text(v,buf,-.96f,.96f-efeHudShift,.0055f,aspect,white);
                char meshInfo[160];std::snprintf(meshInfo,sizeof meshInfo,"AVATARES %zu  TRI %zu/%zu  OCULTAS %zu  INTERNAS %zu  LOD %zu",adaptiveFrame.actors,adaptiveFrame.submitted,adaptiveFrame.original,adaptiveFrame.hidden,adaptiveFrame.internal,adaptiveFrame.lod);text(v,meshInfo,-.96f,.91f-efeHudShift,.0055f,aspect,white);
                std::snprintf(meshInfo,sizeof meshInfo,"CACHE %zu/%zu  FUERA %zu  PROXIES %zu  GPU %zu KB",adaptiveFrame.hits,adaptiveFrame.hits+adaptiveFrame.rebuilds,adaptiveFrame.cull,adaptiveFrame.proxy,(adaptiveFrame.submitted+adaptiveFrame.proxy*12)*3*sizeof(Vertex)/1024);text(v,meshInfo,-.96f,.86f-efeHudShift,.0055f,aspect,white);}
            if(debug&&mode==Mode::Playing&&!spectator&&!inventoryOpen&&!mapOpen){
                // Draw over the character so the body cannot hide a probe.
                auto rayOverlay=[&](Vec a,Vec b,Color color,bool hit){
                    auto project=[&](Vec p){return XMVector4Transform(XMVectorSet(p.x,p.y,p.z,1),view*projection);};
                    auto va=project(a),vb=project(b);
                    float wa=XMVectorGetW(va),wb=XMVectorGetW(vb);
                    if(wb<=.06f)return;
                    float bx=XMVectorGetX(vb)/wb,by=XMVectorGetY(vb)/wb;
                    if(wa>.06f){
                        float ax=XMVectorGetX(va)/wa,ay=XMVectorGetY(va)/wa;
                        float dx=(bx-ax)*aspect,dy=by-ay,len=std::hypot(dx,dy);
                        if(len>.001f){
                            float x=-dy*.003f/(len*aspect),y=dx*.003f/len;
                            quad(v,{ax+x,ay+y,0},{bx+x,by+y,0},{bx-x,by-y,0},{ax-x,ay-y,0},color,1);
                        }
                    }
                    rect(v,bx-.008f/aspect,by+.008f,.016f/aspect,.016f,hit?color:Color{1,.15f,.12f});
                };
                auto& feet=playerAvatarCache.feetContact;
                const Color palette[]={{1,.4f,.88f},{.23f,.68f,1},{1,.83f,.15f},{.28f,1,.8f}};
                auto down=[&](Vec a,World::Support h,int i){
                    rayOverlay(a,{a.x,h.y,a.z},palette[i],h.hit);
                };
                for(int i=0;i<2;++i)down(feet.start[i],feet.support[i],i);
                auto center=world.centerRay();
                down(blank::add(world.player,{0,.325f,0}),center,2);
                Vec origin=aimOrigin(world),d=fluid::lookDirection(yaw,pitch);
                surfaceworld::Point o{origin.x,origin.y,origin.z},dir{d.x,d.y,d.z};
                auto surfaceHit=terrain.surfaceField.ray(o,dir,12.f);
                bool found=surfaceHit.hit;
                float reach=found?building::distance(o,surfaceHit.p):12.f;
                for(const auto& b:terrain.dynamicBoxes){
                    float k=building::rayBox(o,dir,b,reach);
                    if(k>=0&&k<reach){reach=k;found=true;}
                }
                rayOverlay(origin,blank::add(origin,blank::mul(d,reach)),palette[3],found);
                // Collinear rays collapse to one pixel in first person.
                char label[64];
                for(int i=0;i<4;++i){
                    if(i<2)std::snprintf(label,sizeof label,"PIE %s  %s",i?"DER":"IZQ",feet.support[i].hit?"CONTACTO":"LIBRE");
                    if(i==2)std::snprintf(label,sizeof label,"CAPSULA  %s",world.grounded?"SUELO":"AIRE");
                    if(i==3)std::snprintf(label,sizeof label,"MIRA  %.2f M  %s",reach,found?"IMPACTO":"LIBRE");
                    text(v,label,-.96f,.80f-efeHudShift-i*.049f,.0055f,aspect,palette[i]);
                }
            }
            renderer.draw(v,worldCount,view*projection,eye,creating,backgroundCount,backgroundVP,backgroundEye,solar,efeGameplay);
        }
        if(network&&onlineGame.ready()){
            sendBag();onlineGame.tick({world.player.x,world.player.y,world.player.z,world.facing},.01f);
        }
        onlineGame.command("leave");atelier::save();
        if(!saveWorld()){
            pendingServer.clear();
            gameNotice(running?hwnd:nullptr,L"No se pudo guardar el mundo.",L"EDW",MB_ICONERROR);
        }
        if(rules.debug()){libraryAudio.stop();gallery::samples.clear();}
        activeWorld=nullptr;onlinePanel=commandOpen=inventoryOpen=mapOpen=renderPanel=false;
        radialPage=campMenu=0;PlaySoundA(nullptr,nullptr,0);
        }
        return 0;
    }catch(const std::exception& e){ClipCursor(nullptr);MessageBoxA(nullptr,e.what(),"Eternal Darkness World - Error",MB_OK|MB_ICONERROR);return 1;}
}

