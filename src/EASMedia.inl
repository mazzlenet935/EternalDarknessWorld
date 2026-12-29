// The library and the studio share texture slot t1. Only upload on frame changes.
struct EasBackdrop {
    std::filesystem::path path;
    UINT width=0,height=0;
    std::vector<std::vector<BYTE>> frames;
    std::vector<float> ends;
    int displayed=-1;
    UINT metadata(IWICMetadataQueryReader* reader,LPCWSTR key,UINT fallback=0){
        if(!reader)return fallback;
        PROPVARIANT value{};
        if(SUCCEEDED(reader->GetMetadataByName(key,&value))){
            if(value.vt==VT_UI2)fallback=value.uiVal;
            if(value.vt==VT_UI1)fallback=value.bVal;
        }
        PropVariantClear(&value);return fallback;
    }
    bool decode(const std::filesystem::path& file){
        path=file;
        HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        struct Guard{HRESULT h;~Guard(){if(SUCCEEDED(h))CoUninitialize();}} guard{hr};
        try{
            ComPtr<IWICImagingFactory> factory;
            ck(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
            ComPtr<IWICBitmapDecoder> decoder;
            ck(factory->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder));
            GUID format{};ck(decoder->GetContainerFormat(&format));
            bool gif=IsEqualGUID(format,GUID_ContainerFormatGif);
            UINT count=1,w=0,h=0;
            if(gif){
                ck(decoder->GetFrameCount(&count));
                ComPtr<IWICMetadataQueryReader> info;decoder->GetMetadataQueryReader(&info);
                w=metadata(info.Get(),L"/logscrdesc/Width");h=metadata(info.Get(),L"/logscrdesc/Height");
            }
            if(!count||count>4096)return false;
            std::vector<BYTE> canvas;
            double scale=1;
            for(UINT i=0;i<count;++i){
                ComPtr<IWICBitmapFrameDecode> frame;ck(decoder->GetFrame(i,&frame));
                UINT fw=0,fh=0;ck(frame->GetSize(&fw,&fh));
                if(!fw||!fh||fw>32768||fh>32768||UINT64(fw)*fh>100000000)return false;
                if(!i){
                    if(!w||!h){w=fw;h=fh;}
                    scale=std::min({1.,1280./std::max(w,h),std::sqrt(33554432./(double(w)*h*count))});
                    width=std::max(1u,UINT(w*scale));height=std::max(1u,UINT(h*scale));
                    canvas.resize(size_t(width)*height*4);
                }
                ComPtr<IWICMetadataQueryReader> info;
                if(gif)frame->GetMetadataQueryReader(&info);
                UINT left=metadata(info.Get(),L"/imgdesc/Left"),top=metadata(info.Get(),L"/imgdesc/Top");
                if(left+fw>w||top+fh>h)return false;
                UINT x=std::min(width-1,UINT(left*scale)),y=std::min(height-1,UINT(top*scale));
                UINT tw=std::max(1u,UINT((left+fw)*scale)-x),th=std::max(1u,UINT((top+fh)*scale)-y);
                ComPtr<IWICBitmapScaler> scaler;ck(factory->CreateBitmapScaler(&scaler));
                ck(scaler->Initialize(frame.Get(),tw,th,WICBitmapInterpolationModeFant));
                ComPtr<IWICFormatConverter> convert;ck(factory->CreateFormatConverter(&convert));
                ck(convert->Initialize(scaler.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
                std::vector<BYTE> pixels(size_t(tw)*th*4);
                ck(convert->CopyPixels(nullptr,tw*4,UINT(pixels.size()),pixels.data()));
                UINT disposal=metadata(info.Get(),L"/grctlext/Disposal");
                auto composed=canvas;
                for(UINT j=0;j<th;++j)for(UINT k=0;k<tw;++k){
                    auto src=&pixels[4*(j*tw+k)];
                    if(src[3])memcpy(&composed[4*((y+j)*width+x+k)],src,4);
                }
                frames.push_back(std::move(composed));
                float delay=.01f*metadata(info.Get(),L"/grctlext/Delay",10);
                ends.push_back((ends.empty()?0:ends.back())+(delay>0?delay:.1f));
                if(disposal!=3)canvas=frames.back();
                if(disposal==2)for(UINT j=0;j<th;++j)memset(&canvas[4*((y+j)*width+x)],0,tw*4);
            }
            return true;
        }catch(...){return false;}
    }
    bool load(const std::filesystem::path& file){
        EasBackdrop next;
        if(!next.decode(file))return false;
        *this=std::move(next);return true;
    }
    void draw(Renderer& renderer,std::vector<Vertex>& v,dock::Box r,float aspect,float time){
        if(frames.empty()||r.hidden||r.folded||r.h<95)return;
        int index=int(std::upper_bound(ends.begin(),ends.end(),std::fmod(time,ends.back()))-ends.begin());
        if(index!=displayed){
            try{renderer.uploadImage(frames[index],width,height);displayed=index;}
            catch(...){displayed=-1;return;}
        }
        float w=r.w/683,h=(r.h-94)/372,ratio=float(width)/height/aspect;
        w=std::min(w,h*ratio);h=w/ratio;
        float x=(r.x+r.w*.5f)/683-1-w*.5f,y=1-(r.y+r.h*.5f+15)/372+h*.5f;
        Vertex a{x,y,0,0,0,1,1,-12},b{x+w,y,0,1,0,1,1,-12},c{x+w,y-h,0,1,1,1,1,-12},d{x,y-h,0,0,1,1,1,-12};
        v.insert(v.end(),{a,b,c,a,c,d});
    }
};
static EasBackdrop easBackdrop;
