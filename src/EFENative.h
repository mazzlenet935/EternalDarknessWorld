#pragma once
// Eternal Frame Engine - DX12 native integration. No capture or process injection.
#include <d3d12.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdint>
#include <climits>
#include <cstring>
#include <stdexcept>

namespace efe_native {
inline constexpr char shader[] = R"HLSL(
cbuffer Params : register(b0) { uint Width; uint Height; uint Reserved0; uint Reserved1; };
Texture2D<float4> Now : register(t0);
Texture2D<float4> Previous : register(t1);
Texture2D<float4> Motion : register(t2);
RWTexture2D<float4> Field : register(u0);
SamplerState LinearClamp : register(s0);
int2 bound(int2 p) { return clamp(p,int2(0,0),int2(Width-1,Height-1)); }
float luminance(float3 p) {return dot(p,float3(.2126,.7152,.0722));}
float cost(int2 origin,int2 offset,int step) {
    float sum=0;int n=0;
    [loop] for(int y=step/2;y<16;y+=step) {
        [loop] for(int x=step/2;x<16;x+=step) {
            int2 p=bound(origin+int2(x,y)),q=p-offset;
            sum+=abs(luminance(Now.Load(int3(p,0)).rgb)-luminance(Previous.Load(int3(bound(q),0)).rgb));
            if(any(q<0)||any(q>=int2(Width,Height)))sum+=.18;
            n++;
        }
    }
    return sum/max(n,1);
}
[numthreads(8,8,1)]
void NativeMotion(uint3 id:SV_DispatchThreadID) {
    if(id.x>=(Width+15)/16||id.y>=(Height+15)/16)return;
    int2 origin=int2(id.xy)*16;
    float zero=cost(origin,int2(0,0),4);
    if(zero<.014){Field[id.xy]=float4(0,0,0,zero);return;}
    float coarse=cost(origin,int2(0,0),8);
    int2 rough=int2(0,0);
    [loop] for(int y=-24;y<=24;y+=8)
        [loop] for(int x=-24;x<=24;x+=8) {
            int2 d=int2(x,y);float value=cost(origin,d,8)+.00065*length(float2(d));
            if(value<coarse){coarse=value;rough=d;}
        }
    float best=zero;int2 v=int2(0,0);
    [loop] for(int y=-4;y<=4;y+=2)
        [loop] for(int x=-4;x<=4;x+=2) {
            int2 d=clamp(rough+int2(x,y),int2(-24,-24),int2(24,24));
            float value=cost(origin,d,4)+.0007*length(float2(d));
            if(value<best){best=value;v=d;}
        }
    rough=v;
    [loop] for(int y=-1;y<=1;y++)
        [loop] for(int x=-1;x<=1;x++) {
            int2 d=clamp(rough+int2(x,y),int2(-24,-24),int2(24,24));
            float value=cost(origin,d,4)+.0007*length(float2(d));
            if(value<best){best=value;v=d;}
        }
    float confidence=saturate((zero-best)/(zero+.035));
    if(confidence<.08)v=int2(0,0);
    Field[id.xy]=float4(float2(v),confidence,zero);
}
float4 NativeVS(uint id:SV_VertexID):SV_Position {
    float2 q=float2((id<<1)&2,id&2);
    return float4(q*float2(2,-2)+float2(-1,1),0,1);
}
float4 NativePS(float4 pos:SV_Position):SV_Target {
    int2 p=bound(int2(pos.xy));float4 c=Now.Load(int3(p,0));
    float4 v=Motion.Load(int3(p/16,0));
    float2 q=float2(p)-.5*v.xy;
    if(v.z<.08||any(q<0)||any(q>float2(Width-1,Height-1)))return c;
    float4 n=Motion.Load(int3(int2(q)/16,0));
    float a=saturate(1-length(v.xy-n.xy)/(3+.35*length(v.xy)));
    float weight=smoothstep(.08,.35,v.z)*a;
    float4 future=Now.SampleLevel(LinearClamp,(q+.5)/float2(Width,Height),0);
    return float4(lerp(c.rgb,future.rgb,weight),1);
}
)HLSL";

class Engine {
    template<class T> using Ptr=Microsoft::WRL::ComPtr<T>;
    Ptr<ID3D12RootSignature> root_;
    Ptr<ID3D12PipelineState> compute_,graphics_;
    Ptr<ID3D12DescriptorHeap> heap_;
    Ptr<ID3D12Resource> history_[2],field_;
    UINT w_{},h_{},stride_{},current_{},count_{};
    bool sampled_[2]{},fieldReadable_{};
    static constexpr D3D12_RESOURCE_STATES ReadState=static_cast<D3D12_RESOURCE_STATES>(
       static_cast<unsigned>(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)|static_cast<unsigned>(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));
    static void check(HRESULT hr){if(FAILED(hr))throw std::runtime_error("EFE Native DX12 resource/pipeline failure");}
    static D3D12_RESOURCE_BARRIER transition(ID3D12Resource* r,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after){
        D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,before,after};return b;
    }
    static Ptr<ID3DBlob> compile(const char* entry,const char* profile) {
        Ptr<ID3DBlob> result,error;
        check(D3DCompile(shader,sizeof(shader)-1,"EFENative",nullptr,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&result,&error));
        return result;
    }
    void pipelines(ID3D12Device* dev) {
        if(root_&&compute_&&graphics_)return;
        root_.Reset();compute_.Reset();graphics_.Reset();
        D3D12_DESCRIPTOR_RANGE ranges[3]{};
        ranges[0].RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;ranges[0].NumDescriptors=2;ranges[0].BaseShaderRegister=0;
        ranges[1].RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_UAV;ranges[1].NumDescriptors=1;
        ranges[2].RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;ranges[2].NumDescriptors=1;ranges[2].BaseShaderRegister=2;
        D3D12_ROOT_PARAMETER params[4]{};
        params[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;params[0].Constants.Num32BitValues=4;
        for(UINT i=1;i<4;i++){params[i].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;params[i].DescriptorTable={1,&ranges[i-1]};}
        params[3].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_NEVER;sampler.MaxAnisotropy=1;sampler.MaxLOD=D3D12_FLOAT32_MAX;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC roots{};roots.NumParameters=4;roots.pParameters=params;roots.NumStaticSamplers=1;roots.pStaticSamplers=&sampler;
        Ptr<ID3DBlob> sig,error;check(D3D12SerializeRootSignature(&roots,D3D_ROOT_SIGNATURE_VERSION_1,&sig,&error));
        check(dev->CreateRootSignature(0,sig->GetBufferPointer(),sig->GetBufferSize(),IID_PPV_ARGS(&root_)));
        auto cs=compile("NativeMotion","cs_5_0"),vs=compile("NativeVS","vs_5_0"),ps=compile("NativePS","ps_5_0");
        D3D12_COMPUTE_PIPELINE_STATE_DESC cp{};cp.pRootSignature=root_.Get();cp.CS={cs->GetBufferPointer(),cs->GetBufferSize()};
        check(dev->CreateComputePipelineState(&cp,IID_PPV_ARGS(&compute_)));
        D3D12_GRAPHICS_PIPELINE_STATE_DESC gp{};gp.pRootSignature=root_.Get();
        gp.VS={vs->GetBufferPointer(),vs->GetBufferSize()};gp.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
        auto& b=gp.BlendState.RenderTarget[0];b.SrcBlend=D3D12_BLEND_ONE;b.DestBlend=D3D12_BLEND_ZERO;b.BlendOp=D3D12_BLEND_OP_ADD;
        b.SrcBlendAlpha=D3D12_BLEND_ONE;b.DestBlendAlpha=D3D12_BLEND_ZERO;b.BlendOpAlpha=D3D12_BLEND_OP_ADD;b.LogicOp=D3D12_LOGIC_OP_NOOP;b.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
        gp.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;gp.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;gp.RasterizerState.DepthClipEnable=TRUE;
        gp.DepthStencilState.DepthEnable=FALSE;gp.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;gp.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_ALWAYS;
        gp.DepthStencilState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};
        gp.DepthStencilState.BackFace=gp.DepthStencilState.FrontFace;
        gp.SampleMask=UINT_MAX;gp.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;gp.NumRenderTargets=1;
        gp.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;gp.SampleDesc.Count=1;
        check(dev->CreateGraphicsPipelineState(&gp,IID_PPV_ARGS(&graphics_)));
    }
    D3D12_GPU_DESCRIPTOR_HANDLE gpu(UINT index)const{
        auto h=heap_->GetGPUDescriptorHandleForHeapStart();h.ptr+=UINT64(index)*stride_;return h;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE cpu(UINT index)const{
        auto h=heap_->GetCPUDescriptorHandleForHeapStart();h.ptr+=SIZE_T(index)*stride_;return h;
    }
public:
    void invalidate(){count_=0;} // retains resources while disabled
    void releaseTextures() {
        history_[0].Reset();history_[1].Reset();field_.Reset();heap_.Reset();
        w_=h_=current_=count_=0;sampled_[0]=sampled_[1]=fieldReadable_=false;
    }
    bool prepare(ID3D12Device* dev,UINT w,UINT h) {
        if(w==w_&&h==h_&&heap_)return true;
        releaseTextures();
        try {
            pipelines(dev);
            D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;hd.NumDescriptors=8;hd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            check(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&heap_)));
            stride_=dev->GetDescriptorHandleIncrementSize(hd.Type);
            D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;hp.CreationNodeMask=hp.VisibleNodeMask=1;
            D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w;d.Height=h;d.DepthOrArraySize=d.MipLevels=1;d.SampleDesc.Count=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
            for(auto& t:history_)check(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&t)));
            d.Width=(w+15)/16;d.Height=(h+15)/16;d.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;d.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
            check(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_UNORDERED_ACCESS,nullptr,IID_PPV_ARGS(&field_)));
            D3D12_SHADER_RESOURCE_VIEW_DESC srv{};srv.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;srv.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;srv.Texture2D.MipLevels=1;
            D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};uav.ViewDimension=D3D12_UAV_DIMENSION_TEXTURE2D;uav.Format=d.Format;
            for(UINT i=0;i<2;i++){
                srv.Format=DXGI_FORMAT_R8G8B8A8_UNORM;dev->CreateShaderResourceView(history_[i].Get(),&srv,cpu(i*4));
                dev->CreateShaderResourceView(history_[1-i].Get(),&srv,cpu(i*4+1));
                dev->CreateUnorderedAccessView(field_.Get(),nullptr,&uav,cpu(i*4+2));
                srv.Format=d.Format;dev->CreateShaderResourceView(field_.Get(),&srv,cpu(i*4+3));
            }
            w_=w;h_=h;return true;
        }catch(...){releaseTextures();return false;}
    }
    // Record after the 3D world and before drawing the HUD. Source is a render target.
    void capture(ID3D12GraphicsCommandList* list,ID3D12Resource* source) {
        current_=count_?1-current_:0;
        if(sampled_[current_]) {
            auto b=transition(history_[current_].Get(),ReadState,D3D12_RESOURCE_STATE_COPY_DEST);list->ResourceBarrier(1,&b);
        }
        auto a=transition(source,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);list->ResourceBarrier(1,&a);
        list->CopyResource(history_[current_].Get(),source);
        D3D12_RESOURCE_BARRIER barriers[]={transition(source,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET),
            transition(history_[current_].Get(),D3D12_RESOURCE_STATE_COPY_DEST,ReadState)};
        list->ResourceBarrier(2,barriers);sampled_[current_]=true;if(count_<2)++count_;
    }
    bool ready()const{return count_>=2&&heap_;}
    // Record on the next real DXGI backbuffer, already in RENDER_TARGET state.
    void predict(ID3D12GraphicsCommandList* list,D3D12_CPU_DESCRIPTOR_HANDLE target) {
        if(!ready())return;
        if(fieldReadable_) {auto b=transition(field_.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);list->ResourceBarrier(1,&b);}
        UINT constants[]{w_,h_,0,0};
        ID3D12DescriptorHeap* hs[]={heap_.Get()};list->SetDescriptorHeaps(1,hs);
        list->SetComputeRootSignature(root_.Get());list->SetPipelineState(compute_.Get());
        list->SetComputeRoot32BitConstants(0,4,constants,0);list->SetComputeRootDescriptorTable(1,gpu(current_*4));list->SetComputeRootDescriptorTable(2,gpu(current_*4+2));
        list->Dispatch((w_+127)/128,(h_+127)/128,1);
        auto b=transition(field_.Get(),D3D12_RESOURCE_STATE_UNORDERED_ACCESS,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);list->ResourceBarrier(1,&b);fieldReadable_=true;
        list->SetGraphicsRootSignature(root_.Get());list->SetPipelineState(graphics_.Get());
        list->SetGraphicsRoot32BitConstants(0,4,constants,0);list->SetGraphicsRootDescriptorTable(1,gpu(current_*4));list->SetGraphicsRootDescriptorTable(3,gpu(current_*4+3));
        D3D12_VIEWPORT vp{0,0,float(w_),float(h_),0,1};D3D12_RECT sc{0,0,LONG(w_),LONG(h_)};
        list->RSSetViewports(1,&vp);list->RSSetScissorRects(1,&sc);
        list->OMSetRenderTargets(1,&target,FALSE,nullptr);list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);list->DrawInstanced(3,1,0,0);
    }
};
}
