#pragma once
#include "EASMaterials.h"
namespace edw::lienzo {
struct Canvas {
    std::vector<eas::Atlas::Tile> tiles;
    std::vector<unsigned char> rgba;
    int cols=0,rows=0,layer=0;
    bool wire=false;
    float zoom=1,x=0,y=0;
    std::vector<uint32_t> pixels;
    static uint32_t rgb(Vec c){
        auto byte=[](float f){return uint32_t(255*std::clamp(f,0.f,1.f)+.5f);};
        return byte(c.x)<<16|byte(c.y)<<8|byte(c.z);
    }
    void reset(){zoom=1;x=y=0;}
    void scale(float factor,float u,float v){
        float next=std::clamp(zoom*factor,.25f,64.f);
        x=u+(x-u)*next/zoom;y=v+(y-v)*next/zoom;zoom=next;
    }
    // Render in window pixels, so zoom never magnifies the sidebar thumbnail.
    void paint(int w,int h){
        pixels.assign(size_t(w)*h,0x0c131d);
        float ratio=rows?float(cols)/rows:1.f;
        float dh=zoom*.97f*std::min(float(h),w/ratio),dw=dh*ratio;
        float left=(w-dw)*.5f+x,top=(h-dh)*.5f+y;
        if(cols&&rows){
            for(int j=0;j<h;++j)for(int i=0;i<w;++i){
                float u=(i+.5f-left)/dw,v=(j+.5f-top)/dh;
                if(u<0||v<0||u>=1||v>=1)continue;
                size_t k=(size_t(v*rows)*cols+size_t(u*cols))*4;
                if(k+3>=rgba.size())continue;
                float a=rgba[k+3]/255.f,g=((i/16+j/16)%2)?.16f:.23f;
                Vec color{rgba[k]/255.f,rgba[k+1]/255.f,rgba[k+2]/255.f};
                pixels[j*w+i]=rgb(layer?Vec{a,a,a}:blank::mix({g,g,g},color,a));
            }
            return;
        }
        for(auto& tile:tiles){
            auto xy=[&](Vec p){return Vec{left+p.x*dw,top+p.y*dh,0};};
            Vec a=xy(tile.uv[0]),b=xy(tile.uv[1]),c=xy(tile.uv[2]);
            float det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
            if(std::abs(det)<1e-6f)continue;
            int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(w-1,int(std::max({a.x,b.x,c.x})));
            int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(h-1,int(std::max({a.y,b.y,c.y})));
            auto& colors=layer?tile.normal:tile.color;
            auto edge=[&](Vec p,Vec q){return wire?.75f*std::hypot(p.x-q.x,p.y-q.y)/std::abs(det):0.f;};
            float e0=edge(b,c),e1=edge(c,a),e2=edge(a,b);
            for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i){
                float u=((b.y-c.y)*(i+.5f-c.x)+(c.x-b.x)*(j+.5f-c.y))/det;
                float v=((c.y-a.y)*(i+.5f-c.x)+(a.x-c.x)*(j+.5f-c.y))/det,t=1-u-v;
                if(u<0||v<0||t<0)continue;
                auto col=blank::add(blank::mul(colors[0],u),blank::add(blank::mul(colors[1],v),blank::mul(colors[2],t)));
                pixels[j*w+i]=(u<e0||v<e1||t<e2)?0x40e2d5:rgb(col);
            }
        }
    }
};
#ifdef EDW_LIENZO_WINDOW
inline Canvas canvas;
inline HWND window=nullptr;
inline LRESULT CALLBACK procedure(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    static POINT last{};
    auto& c=canvas;RECT r{};GetClientRect(hwnd,&r);
    int w=r.right,h=r.bottom-40;
    auto redraw=[&]{InvalidateRect(hwnd,nullptr,FALSE);};
    auto action=[&](int i){
        if(i<2)c.layer=i;
        if(i==2&&!c.rows)c.wire=!c.wire;
        if(i==3)c.reset();
        if(i==4||i==5)c.scale(i==4?.8f:1.25f,0,0);
        redraw();
    };
    switch(msg){
    case WM_DESTROY:window=nullptr;canvas={};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE)DestroyWindow(hwnd);
        else if(wp=='F')action(3);
        else if(wp=='T')action(2);
        else if(wp=='1'||wp=='2')action(int(wp-'1'));
        return 0;
    case WM_LBUTTONDOWN:
        last={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        if(last.y<40)action(last.x/100);else SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if(GetCapture()==hwnd){
            POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            c.x+=pt.x-last.x;c.y+=pt.y-last.y;last=pt;redraw();
        }
        return 0;
    case WM_LBUTTONUP:if(GetCapture()==hwnd)ReleaseCapture();return 0;
    case WM_MOUSEWHEEL:{
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&pt);
        c.scale(std::pow(1.2f,GET_WHEEL_DELTA_WPARAM(wp)/120.f),pt.x-w*.5f,pt.y-40-h*.5f);redraw();return 0;}
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);
        if(w>0&&h>0){
            c.paint(w,h);
            BITMAPINFO info{};auto& bi=info.bmiHeader;
            bi.biSize=sizeof(bi);bi.biWidth=w;bi.biHeight=-h;bi.biPlanes=1;bi.biBitCount=32;bi.biCompression=BI_RGB;
            SetDIBitsToDevice(dc,0,40,w,h,0,0,0,h,c.pixels.data(),&info,DIB_RGB_COLORS);
        }
        auto brush=(HBRUSH)GetStockObject(DC_BRUSH);
        RECT bar{0,0,w,40};SetDCBrushColor(dc,RGB(12,20,30));FillRect(dc,&bar,brush);SetBkMode(dc,TRANSPARENT);
        const wchar_t* labels[]={L"Color",c.rows?L"Alfa":L"Normales",L"Triangulos",L"Centrar",L"Zoom -",L"Zoom +"};
        for(int i=0;i<6;++i){
            if(c.rows&&i==2)continue;
            bool on=c.layer==i||(i==2&&c.wire);
            RECT box{100*i+2,3,100*i+98,37};
            SetDCBrushColor(dc,on?RGB(39,85,92):RGB(25,37,50));FillRect(dc,&box,brush);
            SetTextColor(dc,on?RGB(255,211,129):RGB(211,235,241));
            DrawTextW(dc,labels[i],-1,&box,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        auto tip=std::to_wstring(int(c.zoom*100))+L"%    Rueda / Arrastrar";
        SetTextColor(dc,RGB(84,216,203));TextOutW(dc,612,12,tip.c_str(),int(tip.size()));
        EndPaint(hwnd,&ps);return 0;}
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
inline void open(HWND owner,const eas::Atlas& atlas,int layer,bool wire){
    canvas={};canvas.layer=layer;canvas.wire=wire;
    if(auto im=atlas.last.image){canvas.cols=im->cols;canvas.rows=im->rows;canvas.rgba=im->rgba;}
    else canvas.tiles=atlas.tiles;
    auto title=L"Lienzo  /  "+library::Catalog::utf(atlas.last.name).wstring();
    if(!window){
        WNDCLASSW wc{};wc.lpszClassName=L"EDW_Lienzo";wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpfnWndProc=procedure;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.style=CS_HREDRAW|CS_VREDRAW;
        RegisterClassW(&wc);
        window=CreateWindowW(wc.lpszClassName,title.c_str(),WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,
            std::min(1080,GetSystemMetrics(SM_CXSCREEN)-48),std::min(880,GetSystemMetrics(SM_CYSCREEN)-88),owner,nullptr,wc.hInstance,nullptr);
    }
    if(window){SetWindowTextW(window,title.c_str());ShowWindow(window,IsIconic(window)?SW_RESTORE:SW_SHOW);SetForegroundWindow(window);InvalidateRect(window,nullptr,FALSE);}
}
#endif
}
