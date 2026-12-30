// Borderless EDW dialogs. Keep native Unicode editing, selection, IME and password masking.
namespace eternalDialog {
constexpr COLORREF ink=RGB(9,16,26),field=RGB(17,37,48),gold=RGB(249,202,115),jade=RGB(113,230,206),paper=RGB(228,236,247);
struct Panel {
    std::wstring title,body;
    LibraryPrompt* input=nullptr;
    const std::vector<std::wstring>* options=nullptr;
    bool confirm=false;
    HFONT font=nullptr,heading=nullptr;
    HBRUSH background=nullptr;
    ~Panel(){DeleteObject(font);DeleteObject(heading);DeleteObject(background);}
};
static void fill(HDC dc,RECT r,COLORREF color){
    SetDCBrushColor(dc,color);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static INT_PTR CALLBACK procedure(HWND dlg,UINT msg,WPARAM wp,LPARAM lp){
    auto p=reinterpret_cast<Panel*>(GetWindowLongPtrW(dlg,DWLP_USER));
    if(msg==WM_INITDIALOG){
        p=reinterpret_cast<Panel*>(lp);SetWindowLongPtrW(dlg,DWLP_USER,lp);
        SetWindowTextW(dlg,p->title.c_str());
        RECT owner{};GetWindowRect(GetParent(dlg)?GetParent(dlg):GetDesktopWindow(),&owner);
        int w=std::clamp(int(owner.right-owner.left)-36,350,610);
        int h=p->options?344:p->input?204:254;
        MONITORINFO info{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(GetParent(dlg),MONITOR_DEFAULTTONEAREST),&info);
        auto area=info.rcWork;
        int x=std::max(area.left,std::min(area.right-w,(owner.left+owner.right-w)/2));
        int y=std::max(area.top,std::min(area.bottom-h,(owner.top+owner.bottom-h)/2));
        SetWindowPos(dlg,nullptr,x,y,w,h,SWP_NOZORDER);
        p->font=CreateFontW(-19,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Consolas");
        p->heading=CreateFontW(-22,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,L"Consolas");
        p->background=CreateSolidBrush(field);
        auto child=[&](LPCWSTR type,LPCWSTR title,DWORD style,int left,int top,int cw,int ch,int id){
            HWND c=CreateWindowExW(0,type,title,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,left,top,cw,ch,dlg,(HMENU)INT_PTR(id),GetModuleHandleW(nullptr),nullptr);
            SendMessageW(c,WM_SETFONT,(WPARAM)p->font,TRUE);return c;
        };
        HWND target=nullptr;
        if(p->input){
            auto& data=*p->input;
            target=child(L"EDIT",data.value.c_str(),ES_AUTOHSCROLL|(data.password?ES_PASSWORD:0),38,83,w-76,26,101);
            SendMessageW(target,EM_SETLIMITTEXT,160,0);SendMessageW(target,EM_SETSEL,0,-1);
        }else if(p->options){
            target=child(L"LISTBOX",L"",LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|WS_VSCROLL|LBS_NOINTEGRALHEIGHT,24,68,w-48,192,102);
            SendMessageW(target,LB_SETITEMHEIGHT,0,32);
            for(auto& s:*p->options)SendMessageW(target,LB_ADDSTRING,0,(LPARAM)s.c_str());
            SendMessageW(target,LB_SETCURSEL,0,0);
        }
        bool pair=p->input||p->confirm||p->options;
        int bw=pair?(w-62)/2:w-48;
        auto ok=child(L"BUTTON",p->confirm?L"CONFIRMAR":p->input&&!p->input->account?L"GUARDAR":L"ACEPTAR",BS_OWNERDRAW,24,h-64,bw,40,IDOK);
        if(pair){
            auto back=child(L"BUTTON",L"CANCELAR",BS_OWNERDRAW,w-24-bw,h-64,bw,40,IDCANCEL);
            if(p->confirm)target=back;
        }
        if(!ok||((p->input||p->options)&&!target)){EndDialog(dlg,IDCANCEL);return TRUE;}
        SendMessageW(dlg,DM_SETDEFID,p->confirm?IDCANCEL:IDOK,0);
        SetFocus(target?target:ok);SetTimer(dlg,1,70,nullptr);return FALSE;
    }
    if(!p)return FALSE;
    switch(msg){
    case WM_TIMER:
        for(int id:{IDOK,IDCANCEL})if(HWND button=GetDlgItem(dlg,id))InvalidateRect(button,nullptr,FALSE);
        return TRUE;
    case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp,paper);SetBkColor((HDC)wp,field);return (INT_PTR)p->background;
    case WM_ERASEBKGND:return TRUE;
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(dlg,&ps);RECT r;GetClientRect(dlg,&r);
        fill(dc,r,ink);fill(dc,{0,0,r.right,3},gold);
        SetBkMode(dc,TRANSPARENT);auto old=SelectObject(dc,p->heading);SetTextColor(dc,gold);
        RECT title{12,7,r.right-12,61};
        DrawTextW(dc,p->title.c_str(),-1,&title,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
        if(p->input){
            fill(dc,{24,70,r.right-24,120},jade);fill(dc,{26,72,r.right-26,118},field);
        }else if(!p->options){
            RECT body{25,65,r.right-25,r.bottom-73};
            SelectObject(dc,p->font);SetTextColor(dc,paper);
            DrawTextW(dc,p->body.c_str(),-1,&body,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS);
        }
        SelectObject(dc,old);EndPaint(dlg,&ps);return TRUE;
    }
    case WM_DRAWITEM:{
        auto& d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);auto r=d.rcItem;
        bool row=d.CtlID==102;bool chosen=(d.itemState&(ODS_SELECTED|ODS_FOCUS))!=0;
        POINT mouse;GetCursorPos(&mouse);ScreenToClient(d.hwndItem,&mouse);
        bool hot=PtInRect(&r,mouse)!=0;
        int pulse=int(10+9*std::sin(GetTickCount64()*.006));
        fill(d.hDC,r,chosen?gold:hot?jade:RGB(42,76,86));InflateRect(&r,-1,-1);
        fill(d.hDC,r,chosen?RGB(32,81+pulse,92+pulse):hot?RGB(31,66,76):field);
        wchar_t label[96]{};GetWindowTextW(d.hwndItem,label,96);
        auto s=row&&p->options&&d.itemID<p->options->size()?(*p->options)[d.itemID].c_str():label;
        auto old=SelectObject(d.hDC,p->font);SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,chosen?gold:paper);
        DrawTextW(d.hDC,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        SelectObject(d.hDC,old);return TRUE;
    }
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(id==IDCANCEL){EndDialog(dlg,IDCANCEL);return TRUE;}
        if(id!=IDOK&&!(id==102&&HIWORD(wp)==LBN_DBLCLK))return FALSE;
        if(p->input){
            wchar_t value[512]{};GetDlgItemTextW(dlg,101,value,512);
            if(!value[0]||(p->input->account&&!profile::validTag(std::wstring_view(value)))){
                SecureZeroMemory(value,sizeof value);p->title=p->input->account?L"USA DE 1 A 25 CARACTERES":L"ESCRIBE UN VALOR";
                InvalidateRect(dlg,nullptr,FALSE);SetFocus(GetDlgItem(dlg,101));return TRUE;
            }
            p->input->value=value;SecureZeroMemory(value,sizeof value);
        }
        if(p->options){
            auto picked=SendDlgItemMessageW(dlg,102,LB_GETCURSEL,0,0);
            if(picked!=LB_ERR)EndDialog(dlg,100+picked);
        }else EndDialog(dlg,IDOK);
        return TRUE;
    }
    case WM_CLOSE:EndDialog(dlg,IDCANCEL);return TRUE;
    }
    return FALSE;
}
static INT_PTR run(HWND owner,Panel& panel){
    struct alignas(4) Layout{DLGTEMPLATE dlg;WORD menu,klass,title;} layout{};
    layout.dlg.style=WS_POPUP|WS_CLIPCHILDREN;
    layout.dlg.cx=250;layout.dlg.cy=110;
    return DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&layout.dlg,owner,procedure,(LPARAM)&panel);
}
static int selectRow(HWND owner,const wchar_t* title,const std::vector<std::wstring>& options){
    Panel panel{title,L"",nullptr,&options};
    auto pick=run(owner,panel);return pick>=100?int(pick-99):0;
}
}
static int gameNotice(HWND owner,LPCWSTR message,LPCWSTR title,UINT flags){
    eternalDialog::Panel panel{title,message,nullptr,nullptr,(flags&MB_TYPEMASK)==MB_YESNO};
    bool yes=eternalDialog::run(owner,panel)==IDOK;
    return panel.confirm?(yes?IDYES:IDNO):(yes?IDOK:IDCANCEL);
}
static bool promptDialog(HWND owner,LibraryPrompt& data){
    eternalDialog::Panel panel{data.caption,L"",&data};return eternalDialog::run(owner,panel)==IDOK;
}
