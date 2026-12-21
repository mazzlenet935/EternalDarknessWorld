#include <windows.h>
#include <d3dcompiler.h>
#include <cstring>
#include <iostream>
#include "RenderShader.h"
int main(){
    for(auto stage: {"VS","PS"}){
        ID3DBlob* blob=nullptr;ID3DBlob* err=nullptr;
        HRESULT hr=D3DCompile(edw::render::shader,std::strlen(edw::render::shader),nullptr,nullptr,nullptr,stage,stage[0]=='V'?"vs_5_0":"ps_5_0",0,0,&blob,&err);
        if(FAILED(hr)){if(err){std::cerr.write(static_cast<const char*>(err->GetBufferPointer()),err->GetBufferSize());err->Release();}if(blob)blob->Release();return 1;}
        if(err)err->Release();if(blob)blob->Release();
    }
    std::cout<<"Native DX12 vertex and pixel shaders compiled successfully\n";
}
