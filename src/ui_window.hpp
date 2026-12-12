#pragma once

constexpr UINT WindowControlActivate=WM_APP+72;
HWND windowControls[9]{};
RECT fullViewBounds{},compactViewBounds{};

const wchar_t* sectionName(int section) {
    static const wchar_t* labels[]{L"Repeat keys",L"Sequence macro",L"Autoclicker",L"Mouse macro"};
    return labels[std::clamp(section,0,3)];
}
void paintCaptionGlyph(Graphics& g,RectF r,int id,bool hot=false,bool pressed=false,bool focused=false) {
    Color fill=hot ? (id==83 ? Color(255,186,49,65) : Field) : Bg;
    if(pressed) fill=id==83 ? Color(255,145,37,51) : Surface;
    SolidBrush background(fill); g.FillRectangle(&background,r);
    float unit=mainWindowDpi(window)/96.0f,x=r.X+r.Width/2,y=r.Y+r.Height/2;
    Color ink=id==82 ? mix(Muted,Bg,.55f) : (id==80 && compactView ? Violet : Text);
    Pen pen(ink,1.05f*unit); pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
    auto line=[&](float a,float b,float c,float d) { if(id==80) { a=-a*.8f;c=-c*.8f;b*=.8f;d*=.8f; } g.DrawLine(&pen,x+a*unit,y+b*unit,x+c*unit,y+d*unit); };
    if(id==80) {
        if(!compactView) {
            line(-7,-7,-1.8f,-1.8f); line(-5.5f,-1.8f,-1.8f,-1.8f); line(-1.8f,-5.5f,-1.8f,-1.8f);
            line(7,7,1.8f,1.8f); line(5.5f,1.8f,1.8f,1.8f); line(1.8f,5.5f,1.8f,1.8f);
        } else {
            line(-1.8f,-1.8f,-7,-7); line(-7,-3,-7,-7); line(-3,-7,-7,-7);
            line(1.8f,1.8f,7,7); line(7,3,7,7); line(3,7,7,7);
        }
    } else if(id==81) line(-5,3,5,3);
    else if(id==82) { line(-4.5f,-4.5f,4.5f,-4.5f); line(4.5f,-4.5f,4.5f,4.5f); line(4.5f,4.5f,-4.5f,4.5f); line(-4.5f,4.5f,-4.5f,-4.5f); }
    else { line(-4.5f,-4.5f,4.5f,4.5f); line(4.5f,-4.5f,-4.5f,4.5f); }
    if(focused && id!=82) { Pen cue(Violet,unit); g.DrawLine(&cue,r.X+r.Width/2-6*unit,r.GetBottom()-3*unit,r.X+r.Width/2+6*unit,r.GetBottom()-3*unit); }
}
void paintCompactSection(Graphics& g,RectF r,int section,bool hot=false,bool focused=false) {
    bool enabled=profile().modeEnabled && profile().mode==section;
    float amount=animated(60000+section,enabled ? 1.0f : 0.0f,.2);
    box(g,r,hot ? Field : Surface,focused ? Violet : Color(0,0,0,0),8);
    text(g,sectionName(section),r.X+14,r.Y,r.Width-80,r.Height,13,mix(Muted,Text,amount),enabled);
    RectF toggle(r.GetRight()-52,r.Y+(r.Height-20)/2,36,20);
    box(g,toggle,mix(Field,VioletDark,amount),mix(Border,Violet,amount),10);
    SolidBrush thumb(mix(Muted,Violet,amount)); g.FillEllipse(&thumb,toggle.X+5+14*amount,toggle.Y+4,12.0f,12.0f);
}
void paintCompactStart(Graphics& g,RectF r,bool hot=false,bool focused=false) {
    bool ready=profile().modeEnabled;
    Color fill=state.active ? Field : ready ? Violet : Field;
    if(hot) fill=mix(fill,Text,.07f);
    box(g,r,fill,focused ? Violet : Color(0,0,0,0),9);
    text(g,state.active ? L"■   Stop" : ready ? L"▶   Start" : L"Enable a section below",r.X,r.Y,r.Width,r.Height,15,state.active ? Text : ready ? Bg : Muted,true,true);
}
void drawCompactUI(Graphics& g) {
    hits.clear(); uiOpacity=1; g.Clear(Bg); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.TranslateTransform(offsetX,offsetY); g.ScaleTransform(scale,scale);
    text(g,sectionName(profile().mode),20,12,340,34,23,Text,true);
    Color status=state.active ? (state.paused ? Violet : Green) : Muted;
    SolidBrush dot(status); g.FillEllipse(&dot,21,62,7,7);
    text(g,state.active ? playbackStatusText() : profile().modeEnabled ? L"Ready" : L"All sections disabled",36,50,235,30,12,status);
    text(g,std::to_wstring(state.count)+(profile().mode>=2 ? L" clicks" : L" presses"),250,50,110,30,11,Muted,false,true);
    paintCompactStart(g,RectF(20,94,340,48)); hit(RectF(20,94,340,48),StartStop);
    text(g,L"Toggle: "+hotkeyName(profile().toggle),20,151,340,25,11,Muted,false,true);
    text(g,L"ONE SECTION AT A TIME",22,188,338,22,10,Muted,true);
    for(int i=0;i<4;++i) { RectF r(20,216+i*39.0f,340,34); paintCompactSection(g,r,i); hit(r,CompactSection0+i); }
    text(g,L"Stop: "+hotkeyName(document.emergency),20,371,340,20,10,Muted,false,true);
}
void paintCaption(Graphics& g) {
    g.ResetTransform(); uiOpacity=1; RECT client{}; GetClientRect(window,&client);
    float unit=mainWindowDpi(window)/96.0f,height=static_cast<float>(captionHeight(window)),button=static_cast<float>(captionControlWidth(window,81));
    SolidBrush background(Bg); g.FillRectangle(&background,0.0f,0.0f,static_cast<float>(client.right),height);
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    float center=client.right/2.0f,logo=16*unit,start=center-(compactView ? 8 : 44)*unit;
    Color brand=profileAppActive ? Violet : mix(Violet,Bg,.35f);
    box(g,RectF(start,(height-logo)/2,logo,logo),brand,Color(0,0,0,0),4*unit);
    text(g,L"K",start,(height-logo)/2,logo,logo,12*unit,Bg,true,true);
    if(!compactView) text(g,L"Keyflow",start+23*unit,0,66*unit,height,11*unit,profileAppActive ? Text : Muted,true);
    for(int i=0;i<4;++i) {
        float width=static_cast<float>(captionControlWidth(window,80+i));
        float left=i==0 ? client.right-captionControlsWidth(window) : client.right-(4-i)*button;
        paintCaptionGlyph(g,RectF(left,0,width,height),80+i);
    }
}
struct WindowControlState { PaintBuffer buffer; bool hot=false,armed=false,keyboard=false; };
void resetWindowControl(HWND hwnd) {
    auto* s=reinterpret_cast<WindowControlState*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA)); if(!s) return;
    s->hot=s->armed=s->keyboard=false; if(GetCapture()==hwnd) ReleaseCapture(); InvalidateRect(hwnd,nullptr,FALSE);
}
LRESULT CALLBACK windowControlProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    auto* s=reinterpret_cast<WindowControlState*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE) { s=new WindowControlState; SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s)); }
    if(!s) return DefWindowProcW(hwnd,msg,w,l);
    auto inside=[&](LPARAM point) { RECT r{}; GetClientRect(hwnd,&r); POINT p{GET_X_LPARAM(point),GET_Y_LPARAM(point)}; return PtInRect(&r,p)!=FALSE; };
    auto activate=[&] { if(IsWindowEnabled(hwnd)) PostMessageW(GetParent(hwnd),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(hwnd),BN_CLICKED),reinterpret_cast<LPARAM>(hwnd)); };
    auto paint=[&](HDC target) {
        RECT r{}; GetClientRect(hwnd,&r); HDC dc=s->buffer.begin(target,r.right,r.bottom); if(!dc) return;
        frameNow=motionNow(); Graphics g(dc); uiOpacity=1; g.Clear(Bg); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        int id=GetDlgCtrlID(hwnd); bool focus=s->keyboard && GetFocus()==hwnd && profileAppActive;
        if(id<84) paintCaptionGlyph(g,RectF(0,0,static_cast<float>(r.right),static_cast<float>(r.bottom)),id,s->hot,s->armed,focus);
        else { g.ScaleTransform(scale,scale); RectF bounds(0,0,r.right/scale,r.bottom/scale); if(id==84) paintCompactStart(g,bounds,s->hot,focus); else paintCompactSection(g,bounds,id-85,s->hot,focus); }
        g.Flush(FlushIntentionSync); s->buffer.blit(target,0,0,r.right,r.bottom);
    };
    switch(msg) {
    case WM_NCHITTEST: { LRESULT hit=windowHitTest(GetParent(hwnd),l); if(GetDlgCtrlID(hwnd)<84 && hit!=HTCLIENT && hit!=HTCAPTION) return HTTRANSPARENT; return HTCLIENT; }
    case WM_ERASEBKGND:return 1;
    case WM_NCPAINT:return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); paint(dc); EndPaint(hwnd,&ps); updateFrameDriver(); return 0; }
    case WM_PRINTCLIENT:paint(reinterpret_cast<HDC>(w));return 0;
    case WM_MOUSEMOVE:
        if(!s->hot) { s->hot=true; TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0}; TrackMouseEvent(&track); InvalidateRect(hwnd,nullptr,FALSE); } return 0;
    case WM_MOUSELEAVE:resetWindowControl(hwnd);return 0;
    case WM_LBUTTONDOWN:s->keyboard=false;SetFocus(hwnd);s->armed=true;SetCapture(hwnd);InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_LBUTTONUP: { bool pressed=s->armed && inside(l);resetWindowControl(hwnd);if(pressed) activate();return 0; }
    case WM_CANCELMODE:case WM_CAPTURECHANGED:case WM_KILLFOCUS:case WM_ENABLE:resetWindowControl(hwnd);return 0;
    case WM_SETFOCUS:s->keyboard=true;InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_GETDLGCODE: { auto* key=reinterpret_cast<MSG*>(l); return DLGC_BUTTON|((key && (key->wParam==VK_RETURN || key->wParam==VK_SPACE)) ? DLGC_WANTMESSAGE : 0); }
    case WM_KEYDOWN:if(w==VK_SPACE) { s->armed=true;s->keyboard=true;InvalidateRect(hwnd,nullptr,FALSE);return 0; } if(w==VK_RETURN) { activate();return 0; } break;
    case WM_KEYUP:if(w==VK_SPACE && s->armed) { resetWindowControl(hwnd);activate();return 0; } break;
    case WindowControlActivate:activate();return 0;
    case WM_GETOBJECT:
        if(static_cast<LONG>(l)==OBJID_CLIENT) {
            IAccessible* standard=nullptr;
            if(SUCCEEDED(CreateStdAccessibleObject(hwnd,OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&standard)))) {
                auto* accessible=new ProfileSelectorAccessible(hwnd,standard,GetDlgCtrlID(hwnd)>=85 ? ROLE_SYSTEM_CHECKBUTTON : ROLE_SYSTEM_PUSHBUTTON,WindowControlActivate);
                LRESULT result=LresultFromObject(IID_IAccessible,w,accessible);accessible->Release();return result;
            }
        } break;
    case WM_NCDESTROY:SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);delete s;return DefWindowProcW(hwnd,msg,w,l);
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
void invalidateWindowControls() { for(auto h:windowControls) if(h && IsWindowVisible(h)) InvalidateRect(h,nullptr,FALSE); }
void resetCaptionButtons() { for(auto h:windowControls) if(h) resetWindowControl(h); }
void createCaptionButtons(HWND parent) {
    WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=windowControlProc;wc.hInstance=instance;wc.lpszClassName=L"Keyflow.WindowControl";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassExW(&wc);
    const wchar_t* names[]{L"Compact view",L"Minimize",L"Maximize unavailable",L"Close",L"Toggle playback",L"Repeat keys",L"Sequence macro",L"Autoclicker",L"Mouse macro"};
    for(int i=0;i<9;++i) {
        windowControls[i]=CreateWindowExW(0,wc.lpszClassName,names[i],WS_CHILD|(i==2 ? WS_DISABLED : WS_TABSTOP),0,0,1,1,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(80+i)),instance,nullptr);
        if(optionsTooltip && i<4) { TOOLINFOW tool{sizeof(tool)};tool.hwnd=parent;tool.uId=reinterpret_cast<UINT_PTR>(windowControls[i]);tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;tool.lpszText=const_cast<wchar_t*>(names[i]);SendMessageW(optionsTooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool)); }
    }
}
void layoutCaptionButtons() {
    if(!windowControls[0]) return;
    RECT r{};GetClientRect(window,&r);float unit=mainWindowDpi(window)/96.0f;int width=static_cast<int>(std::lround(44*unit)),height=captionHeight(window);
    HDWP batch=BeginDeferWindowPos(9);
    for(int i=0;i<9;++i) {
        bool visible=!interactiveSizing && (i<4 || compactView);
        int x=i==0 ? r.right-captionControlsWidth(window) : i<4 ? r.right-(4-i)*width : static_cast<int>(offsetX+20*scale);
        int y=i<4 ? 0 : static_cast<int>(offsetY+(i==4 ? 94.0f : 216+(i-5)*39.0f)*scale);
        int w=i<4 ? captionControlWidth(window,80+i) : static_cast<int>(340*scale),h=i<4 ? height : static_cast<int>((i==4 ? 48 : 34)*scale);
        if(batch) batch=DeferWindowPos(batch,windowControls[i],nullptr,x,y,w,h,SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOREDRAW|(visible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
        InvalidateRect(windowControls[i],nullptr,FALSE);
    }
    if(batch) EndDeferWindowPos(batch);
    EnableWindow(windowControls[0],!recordingActive() && !capture.target && !pickingPoint);
    SetWindowTextW(windowControls[0],compactView ? L"Expand view" : L"Compact view");
    if(optionsTooltip) { TOOLINFOW tool{sizeof(tool)};tool.hwnd=window;tool.uId=reinterpret_cast<UINT_PTR>(windowControls[0]);tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;tool.lpszText=const_cast<wchar_t*>(compactView ? L"Expand view" : L"Compact view");SendMessageW(optionsTooltip,TTM_UPDATETIPTEXTW,0,reinterpret_cast<LPARAM>(&tool)); }
}
void selectCompactSection(int section) {
    if(section<0 || section>3 || recordingActive()) return;
    if(profile().mode==section && profile().modeEnabled) { if(!stashEditor() || !saveSequenceOptions()) return;stop();profile().modeEnabled=false;save(); }
    else { const int tabs[]{TabRepeat,TabSequence,TabMouse,TabMouseMacro};action(tabs[section],0); }
    for(int i=4;i<9;++i) if(windowControls[i]) { InvalidateRect(windowControls[i],nullptr,FALSE); NotifyWinEvent(EVENT_OBJECT_STATECHANGE,windowControls[i],OBJID_CLIENT,CHILDID_SELF); }
    frameNow=motionNow(); for(int i=0;i<4;++i) { float target=profile().modeEnabled && profile().mode==i ? 1.0f : 0.0f; if(motionAllowed()) tweens[60000+i].to(target,frameNow,.2);else tweens[60000+i].snap(target); }
    updateFrameDriver(); redraw();
}
void setCompactView(bool compact) {
    if(compactView==compact || recordingActive() || capture.target || pickingPoint || !stashEditor() || !saveSequenceOptions()) return;
    cancelProfilePopup();resetProfileHover();resetCaptionButtons();
    GetWindowRect(window,compactView ? &compactViewBounds : &fullViewBounds);
    compactView=compact;document.compact=compact; if(engine) engine->setCompactView(compact);
    for(int i=0;i<4;++i) tweens[60000+i].snap(profile().modeEnabled && profile().mode==i ? 1.0f : 0.0f);
    RECT desired=compact ? compactViewBounds : fullViewBounds;
    if(desired.right<=desired.left) { GetWindowRect(window,&desired);auto bounds=mainWindowBounds(window,&desired);auto size=proportionalWindowSize(bounds,mainWindowDpi(window)/96.0);desired.right=desired.left+size.cx;desired.bottom=desired.top+size.cy; }
    auto bounds=mainWindowBounds(window,&desired);auto size=proportionalWindowSize(bounds,std::max(1L,desired.right-desired.left-bounds.frame.cx)/static_cast<double>(canvasWidth()));
    MONITORINFO monitor{sizeof(monitor)};GetMonitorInfoW(MonitorFromRect(&desired,MONITOR_DEFAULTTONEAREST),&monitor);
    int x=std::clamp(static_cast<int>(desired.left),static_cast<int>(monitor.rcWork.left),std::max(static_cast<int>(monitor.rcWork.left),static_cast<int>(monitor.rcWork.right-size.cx)));
    int y=std::clamp(static_cast<int>(desired.top),static_cast<int>(monitor.rcWork.top),std::max(static_cast<int>(monitor.rcWork.top),static_cast<int>(monitor.rcWork.bottom-size.cy)));
    SetWindowPos(window,nullptr,x,y,size.cx,size.cy,SWP_NOZORDER|SWP_NOACTIVATE);layout();
    RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW|RDW_NOERASE);save();
}
void showWindowMenu(POINT point) {
    HMENU menu=CreatePopupMenu();if(!menu) return;
    AppendMenuW(menu,MF_STRING,1,compactView ? L"Expand view" : L"Compact view");AppendMenuW(menu,MF_STRING,2,L"Minimize");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,3,L"Close");
    UINT command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
    if(command==1) setCompactView(!compactView);else if(command==2) SendMessageW(window,WM_SYSCOMMAND,SC_MINIMIZE,0);else if(command==3) PostMessageW(window,WM_CLOSE,0,0);
}
