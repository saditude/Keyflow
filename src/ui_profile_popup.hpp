#pragma once

// Borderless popup frame; the native list box retains accessible text names.
struct ProfilePopup {
    const std::vector<ProfileMenuRow>* rows = nullptr;
    HWND hwnd = nullptr, list = nullptr;
    float zoom = 1;
    int result = 0, pressed = -1;
    bool done = false;
    double started = 0;
    PaintBuffer frameBuffer, rowBuffer;
};
ProfilePopup* activeProfilePopup = nullptr;
void cancelProfilePopup() {
    if(activeProfilePopup) { activeProfilePopup->done=true; PostMessageW(activeProfilePopup->hwnd,WM_NULL,0,0); }
}

void selectProfileRow(ProfilePopup& popup,int index) {
    if(index<0) return;
    SendMessageW(popup.list,LB_SETCURSEL,index,0);
    InvalidateRect(popup.hwnd,nullptr,FALSE);
}
int profileRowAt(HWND list,LPARAM position) {
    LRESULT hit=SendMessageW(list,LB_ITEMFROMPOINT,0,position);
    return HIWORD(hit) ? -1 : static_cast<int>(LOWORD(hit));
}

LRESULT CALLBACK profileListProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR data) {
    auto& popup=*reinterpret_cast<ProfilePopup*>(data); const auto& rows=*popup.rows;
    if(msg==WM_ERASEBKGND) return 1;
    auto valid=[&](int i) { return i>=0 && i<static_cast<int>(rows.size()) && !rows[i].separator && rows[i].command; };
    auto accept=[&](int i) { if(valid(i)) { popup.result=static_cast<int>(rows[i].command); popup.done=true; } };
    if(msg==WM_MOUSEMOVE) {
        int i=profileRowAt(hwnd,l);
        if(valid(i) && i!=SendMessageW(hwnd,LB_GETCURSEL,0,0)) selectProfileRow(popup,i);
        return 0;
    }
    if(msg==WM_LBUTTONDOWN) {
        popup.pressed=profileRowAt(hwnd,l); SetCapture(hwnd);
        if(valid(popup.pressed)) selectProfileRow(popup,popup.pressed);
        return 0;
    }
    if(msg==WM_LBUTTONUP) {
        int i=profileRowAt(hwnd,l),pressed=popup.pressed;
        if(GetCapture()==hwnd) ReleaseCapture();
        if(i==pressed) accept(i); popup.pressed=-1; return 0;
    }
    if(msg==WM_CAPTURECHANGED) { popup.pressed=-1; return 0; }
    if(msg==WM_MOUSEWHEEL) {
        int top=static_cast<int>(SendMessageW(hwnd,LB_GETTOPINDEX,0,0)),delta=GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA;
        SendMessageW(hwnd,LB_SETTOPINDEX,std::clamp(top-delta*3,0,static_cast<int>(rows.size())-1),0);
        InvalidateRect(popup.hwnd,nullptr,FALSE); return 0;
    }
    if(msg==WM_KEYDOWN) {
        int selected=static_cast<int>(SendMessageW(hwnd,LB_GETCURSEL,0,0));
        if(w==VK_ESCAPE || w==VK_F4 || w==VK_TAB) { popup.done=true; return 0; }
        if(w==VK_RETURN || w==VK_SPACE) { accept(selected); return 0; }
        if(w==VK_UP || w==VK_DOWN) { selectProfileRow(popup,nextProfileRow(rows,selected,w==VK_DOWN ? 1 : -1)); return 0; }
        if(w==VK_HOME || w==VK_END) { selectProfileRow(popup,nextProfileRow(rows,-1,w==VK_HOME ? 1 : -1)); return 0; }
        if(w==VK_PRIOR || w==VK_NEXT) {
            RECT bounds; GetClientRect(hwnd,&bounds); int page=std::max(1,static_cast<int>(bounds.bottom/(36*popup.zoom))-1);
            int target=std::clamp(selected+(w==VK_NEXT ? page : -page),0,static_cast<int>(rows.size())-1);
            if(!valid(target)) target=nextProfileRow(rows,target,w==VK_NEXT ? 1 : -1);
            selectProfileRow(popup,target); return 0;
        }
    }
    if(msg==WM_CHAR) {
        if(w>=32 && w!=VK_SPACE) selectProfileRow(popup,findProfileInitial(rows,static_cast<int>(SendMessageW(hwnd,LB_GETCURSEL,0,0)),static_cast<wchar_t>(w)));
        return 0;
    }
    if(msg==WM_SYSKEYDOWN) { popup.done=true; return 0; }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(hwnd,profileListProc,3);
    return DefSubclassProc(hwnd,msg,w,l);
}

LRESULT CALLBACK profilePopupProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    auto* popup=reinterpret_cast<ProfilePopup*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE) {
        popup=static_cast<ProfilePopup*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        popup->hwnd=hwnd; SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(popup));
    }
    if(!popup) return DefWindowProcW(hwnd,msg,w,l);
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_MEASUREITEM: {
        auto* item=reinterpret_cast<MEASUREITEMSTRUCT*>(l);
        if(item->CtlType==ODT_LISTBOX && item->itemID<popup->rows->size()) {
            item->itemHeight=static_cast<UINT>(std::ceil(((*popup->rows)[item->itemID].separator ? 10.0f : 36.0f)*popup->zoom)); return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(l);
        if(item->CtlType!=ODT_LISTBOX || item->itemID>=popup->rows->size()) break;
        float previousOpacity=uiOpacity; uiOpacity=1;
        int width=item->rcItem.right-item->rcItem.left,height=item->rcItem.bottom-item->rcItem.top;
        HDC dc=popup->rowBuffer.begin(item->hDC,width,height); if(!dc) { uiOpacity=previousOpacity; return TRUE; }
        { Graphics g(dc); g.Clear(Surface); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); g.ScaleTransform(popup->zoom,popup->zoom);
          paintProfileRow(g,RectF(0,0,(item->rcItem.right-item->rcItem.left)/popup->zoom,(item->rcItem.bottom-item->rcItem.top)/popup->zoom),(*popup->rows)[item->itemID],(item->itemState&ODS_SELECTED)!=0); }
        popup->rowBuffer.blit(item->hDC,item->rcItem.left,item->rcItem.top,width,height);
        uiOpacity=previousOpacity; return TRUE;
    }
    case WM_CTLCOLORLISTBOX: SetBkColor(reinterpret_cast<HDC>(w),RGB(22,28,39)); return reinterpret_cast<LRESULT>(surfaceBrush);
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC target=BeginPaint(hwnd,&ps); RECT r; GetClientRect(hwnd,&r);
        HDC dc=popup->frameBuffer.begin(target,r.right,r.bottom); if(!dc) { EndPaint(hwnd,&ps); return 0; }
        float previousOpacity=uiOpacity; uiOpacity=1;
        { Graphics g(dc); g.Clear(Surface); g.SetSmoothingMode(SmoothingModeAntiAlias); g.ScaleTransform(popup->zoom,popup->zoom);
          box(g,RectF(.5f,.5f,r.right/popup->zoom-1,r.bottom/popup->zoom-1),Surface,Border,10);
          if(popup->list) {
              int count=static_cast<int>(popup->rows->size()),top=static_cast<int>(SendMessageW(popup->list,LB_GETTOPINDEX,0,0));
              RECT last{},listBounds{}; GetClientRect(popup->list,&listBounds); SendMessageW(popup->list,LB_GETITEMRECT,count-1,reinterpret_cast<LPARAM>(&last));
              if(top>0 || last.bottom>listBounds.bottom) {
                  float available=r.bottom/popup->zoom-16,visible=std::max(1.0f,listBounds.bottom/(36*popup->zoom));
                  float thumb=std::min(available,std::max(20.0f,available*visible/count));
                  float y=8+(available-thumb)*std::clamp(top/std::max(1.0f,count-visible),0.0f,1.0f);
                  box(g,RectF(r.right/popup->zoom-5,y,2,thumb),Muted,Color(0,0,0,0),1);
              }
          } }
        uiOpacity=previousOpacity; popup->frameBuffer.blit(target,0,0,r.right,r.bottom); EndPaint(hwnd,&ps); return 0;
    }
    case WM_TIMER: {
        float t=std::clamp(static_cast<float>((motionNow()-popup->started)/.12),0.0f,1.0f);
        SetLayeredWindowAttributes(hwnd,0,static_cast<BYTE>(255*(1-std::pow(1-t,3))),LWA_ALPHA);
        if(t>=1 || !motionAllowed()) { SetLayeredWindowAttributes(hwnd,0,255,LWA_ALPHA); KillTimer(hwnd,1); }
        return 0;
    }
    case WM_ACTIVATE: if(LOWORD(w)==WA_INACTIVE && state.active) { popup->done=true; PostMessageW(hwnd,WM_NULL,0,0); } return 0;
    case WM_CLOSE: popup->done=true; PostMessageW(hwnd,WM_NULL,0,0); return 0;
    case WM_DESTROY: KillTimer(hwnd,1); popup->done=true; return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}

int trackProfileMenu(std::vector<ProfileMenuRow>& rows,float x,float y,bool rightAlign=false,ProfilePopupKind kind=ProfilePopupKind::None) {
    if(rows.empty() || profilePopupOpen) return 0;
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=profilePopupProc; wc.hInstance=instance;
    wc.lpszClassName=L"Keyflow.ProfilePopup"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.style=CS_DROPSHADOW;
    RegisterClassExW(&wc);
    ProfilePopup popup; popup.rows=&rows; popup.zoom=scale; popup.started=motionNow();
    POINT anchor{static_cast<LONG>(offsetX+x*scale),static_cast<LONG>(offsetY+y*scale)}; ClientToScreen(window,&anchor);
    MONITORINFO monitor{sizeof(monitor)}; GetMonitorInfoW(MonitorFromPoint(anchor,MONITOR_DEFAULTTONEAREST),&monitor);
    int padding=std::max(4,static_cast<int>(std::ceil(8*scale))),width=static_cast<int>(std::ceil(rows.front().width*scale))+padding*2;
    int content=0; for(const auto& row:rows) content+=static_cast<int>(std::ceil((row.separator ? 10.0f : 36.0f)*scale));
    int height=std::min(content+padding*2,std::min(static_cast<int>(480*scale),static_cast<int>(monitor.rcWork.bottom-monitor.rcWork.top)-16));
    int left=rightAlign ? anchor.x-width : anchor.x;
    left=std::clamp(left,static_cast<int>(monitor.rcWork.left)+8,static_cast<int>(monitor.rcWork.right)-width-8);
    int top=anchor.y;
    if(top+height>monitor.rcWork.bottom-8) top=std::max(static_cast<int>(monitor.rcWork.top)+8,static_cast<int>(anchor.y)-height-40);
    HWND previousFocus=GetFocus();
    if(GetCapture()==window) ReleaseCapture(); resetProfileHover();
    HWND hwnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED,wc.lpszClassName,L"Profile menu",WS_POPUP|WS_CLIPCHILDREN,left,top,width,height,window,nullptr,instance,&popup);
    if(!hwnd) return 0;
    SetWindowRgn(hwnd,CreateRoundRectRgn(0,0,width+1,height+1,static_cast<int>(20*scale),static_cast<int>(20*scale)),TRUE);
    popup.list=CreateWindowExW(0,L"LISTBOX",rightAlign ? L"Profile actions" : L"Saved profiles",WS_CHILD|WS_VISIBLE|LBS_OWNERDRAWVARIABLE|LBS_HASSTRINGS|LBS_NOINTEGRALHEIGHT|LBS_NOTIFY,
        padding,padding,width-padding*2,height-padding*2,hwnd,reinterpret_cast<HMENU>(1),instance,nullptr);
    if(!popup.list) { DestroyWindow(hwnd); return 0; }
    SetWindowSubclass(popup.list,profileListProc,3,reinterpret_cast<DWORD_PTR>(&popup));
    int selected=nextProfileRow(rows,-1,1);
    for(size_t i=0;i<rows.size();++i) {
        SendMessageW(popup.list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(rows[i].label.c_str()));
        if(!rightAlign && rows[i].checked) selected=static_cast<int>(i);
    }
    selectProfileRow(popup,selected);
    profilePopupOpen=true; profilePopupKind=kind==ProfilePopupKind::None ? (rightAlign ? ProfilePopupKind::Actions : ProfilePopupKind::Selector) : kind;
    activeProfilePopup=&popup; InvalidateRect(profileCombo,nullptr,FALSE); redraw();
    SetLayeredWindowAttributes(hwnd,0,motionAllowed() ? 0 : 255,LWA_ALPHA);
    ShowWindow(hwnd,SW_SHOW); SetFocus(popup.list); UpdateWindow(hwnd);
    if(motionAllowed()) SetTimer(hwnd,1,16,nullptr);
    MSG message{}; bool quit=false;
    while(!popup.done && IsWindow(window)) {
        int got=GetMessageW(&message,nullptr,0,0);
        if(got<=0) { quit=got==0; break; }
        bool inside=message.hwnd==hwnd || IsChild(hwnd,message.hwnd);
        if(!inside && (message.message==WM_LBUTTONDOWN || message.message==WM_RBUTTONDOWN || message.message==WM_NCLBUTTONDOWN || message.message==WM_NCRBUTTONDOWN)) { popup.done=true; continue; }
        if(message.hwnd==window && (message.message==WM_SIZE || message.message==WM_MOVE || message.message==WM_DPICHANGED || message.message==WM_CLOSE)) popup.done=true;
        TranslateMessage(&message); DispatchMessageW(&message);
    }
    bool restore=GetForegroundWindow()==hwnd || GetForegroundWindow()==window;
    activeProfilePopup=nullptr;
    if(GetCapture()==popup.list) ReleaseCapture(); DestroyWindow(hwnd);
    profilePopupOpen=false; profilePopupKind=ProfilePopupKind::None; resetProfileHover();
    if(restore && IsWindow(window)) { SetForegroundWindow(window); SetFocus(IsWindow(previousFocus) ? previousFocus : profileCombo); }
    if(quit) PostQuitMessage(static_cast<int>(message.wParam));
    redraw(); return popup.result;
}
