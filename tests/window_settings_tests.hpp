#pragma once
void checkWindowGeometry(HWND owner) {
    auto ratio=[&](int w,int h) { assert(w>0 && h>0 && std::abs(w*Height-h*Width)<=Width+Height); };
    auto style=GetWindowLongPtrW(owner,GWL_STYLE);
    assert((style&WS_THICKFRAME) && (style&WS_MINIMIZEBOX) && !(style&WS_MAXIMIZEBOX));
    RECT current{}; GetWindowRect(owner,&current); auto frame=mainWindowFrame(owner);
    for(UINT edge:{WMSZ_LEFT,WMSZ_RIGHT,WMSZ_TOP,WMSZ_BOTTOM,WMSZ_TOPLEFT,WMSZ_TOPRIGHT,WMSZ_BOTTOMLEFT,WMSZ_BOTTOMRIGHT}) {
        RECT r=current; r.right+=83; r.bottom+=129; RECT before=r;
        assert(SendMessageW(owner,WM_SIZING,edge,reinterpret_cast<LPARAM>(&r))==TRUE);
        ratio(r.right-r.left-frame.cx,r.bottom-r.top-frame.cy);
        if(edge==WMSZ_TOPLEFT) assert(r.right==before.right && r.bottom==before.bottom);
        if(edge==WMSZ_BOTTOMRIGHT) assert(r.left==before.left && r.top==before.top);
        if(edge==WMSZ_LEFT || edge==WMSZ_RIGHT) assert(std::abs((r.top+r.bottom)-(before.top+before.bottom))<=1);
        if(edge==WMSZ_TOP || edge==WMSZ_BOTTOM) assert(std::abs((r.left+r.right)-(before.left+before.right))<=1);
    }
    MINMAXINFO limits{}; SendMessageW(owner,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&limits));
    ratio(limits.ptMinTrackSize.x-frame.cx,limits.ptMinTrackSize.y-frame.cy); ratio(limits.ptMaxTrackSize.x-frame.cx,limits.ptMaxTrackSize.y-frame.cy);
    assert(limits.ptMinTrackSize.x<limits.ptMaxTrackSize.x && limits.ptMinTrackSize.y<limits.ptMaxTrackSize.y);
    assert(SetWindowPos(owner,nullptr,0,0,933,511,SWP_NOMOVE|SWP_NOZORDER)); RECT client{}; GetClientRect(owner,&client); ratio(client.right,client.bottom-captionHeight(owner));
    SendMessageW(owner,WM_SYSCOMMAND,SC_MAXIMIZE,0); assert(!IsZoomed(owner));
    ShowWindow(owner,SW_MINIMIZE); assert(IsIconic(owner)); ShowWindow(owner,SW_RESTORE); GetClientRect(owner,&client); ratio(client.right,client.bottom-captionHeight(owner));
}
void CALLBACK dismissSelector(HWND owner,UINT,UINT_PTR timer,DWORD) {
    if(!activeProfilePopup) return;
    KillTimer(owner,timer); assert(profilePopupKind==ProfilePopupKind::Selector); PostMessageW(activeProfilePopup->list,WM_KEYDOWN,VK_ESCAPE,0);
}
void checkSelectorState(HWND owner) {
    document.animations=false; profileAppActive=true; resetProfileHover();
    int w,h; auto baseline=selectorPixels(w,h); auto* selector=profileSelectorState(profileCombo); assert(selector);
    SendMessageW(profileCombo,WM_MOUSEMOVE,0,MAKELPARAM(12,12)); assert(selector->hot);
    SendMessageW(profileCombo,WM_MOUSELEAVE,0,0); assert(!selector->hot && selector->hover.target()==0);
    int w2,h2; assert(selectorPixels(w2,h2)==baseline);
    SendMessageW(profileCombo,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(12,12)); assert(selector->armed && GetCapture()==profileCombo);
    SendMessageW(profileCombo,WM_CANCELMODE,0,0); assert(!selector->armed && !selector->down && GetCapture()!=profileCombo);
    SendMessageW(profileCombo,WM_MOUSEMOVE,0,MAKELPARAM(12,12)); hoverId=pressedId=MoreMenu; tweens[MoreMenu].snap(1); tweens[30000+MoreMenu].snap(1);
    SendMessageW(owner,WM_ACTIVATEAPP,FALSE,0); assert(!selector->hot && !selector->down && hoverId==0 && pressedId==0 && tweens[MoreMenu].target()==0);
    SendMessageW(owner,WM_ACTIVATEAPP,TRUE,0); assert(selectorPixels(w2,h2)==baseline);
    for(UINT key:{VK_RETURN,VK_DOWN,VK_F4,VK_SPACE}) {
        assert(SetTimer(owner,100,20,dismissSelector));
        SendMessageW(profileCombo,WM_KEYDOWN,key,0); if(key==VK_SPACE) SendMessageW(profileCombo,WM_KEYUP,key,0);
        assert(!profilePopupOpen && profilePopupKind==ProfilePopupKind::None && !selector->hot && !selector->armed);
    }
    IAccessible* accessible=nullptr;
    assert(SUCCEEDED(AccessibleObjectFromWindow(profileCombo,OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&accessible))) && accessible);
    VARIANT self{}; self.vt=VT_I4; self.lVal=CHILDID_SELF; VARIANT role{};
    assert(SUCCEEDED(accessible->get_accRole(self,&role)) && role.vt==VT_I4 && role.lVal==ROLE_SYSTEM_COMBOBOX); VariantClear(&role);
    BSTR value=nullptr; assert(SUCCEEDED(accessible->get_accValue(self,&value)) && std::wstring(value)==wide(profile().name)); SysFreeString(value);
    value=nullptr; assert(SUCCEEDED(accessible->get_accDefaultAction(self,&value)) && std::wstring(value)==L"Open profiles"); SysFreeString(value); accessible->Release();
}
void CALLBACK inspectOptions(HWND owner,UINT,UINT_PTR timer,DWORD) {
    auto* popup=activeProfilePopup; if(!popup) return; KillTimer(owner,timer);
    assert(profilePopupKind==ProfilePopupKind::Settings && popup->rows->size()==9);
    assert((*popup->rows)[0].label==L"Minimize & close to system tray" && !(*popup->rows)[0].checked);
    assert((*popup->rows)[2].label.find(L"Change toggle:")==0 && (*popup->rows)[3].label.find(L"Change emergency stop:")==0);
    SendMessageW(popup->hwnd,WM_ACTIVATE,WA_INACTIVE,0); assert(!popup->done);
    PostMessageW(owner,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(30,400));
}
bool fakeTrayFailure=false;
int trayAdds=0,trayDeletes=0;
BOOL WINAPI fakeTray(DWORD command,PNOTIFYICONDATAW data) {
    assert(data->hWnd==window && data->guidItem==TrayGuid);
    if(command==NIM_ADD) { ++trayAdds; return fakeTrayFailure ? FALSE : TRUE; }
    if(command==NIM_DELETE) ++trayDeletes;
    return TRUE;
}
void checkMouseAndTrayWorkflow(HWND owner) {
    wchar_t temporary[MAX_PATH]{}; assert(GetTempPathW(MAX_PATH,temporary));
    configPath=std::wstring(temporary)+L"Keyflow-mouse-tray-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    document.animations=false; document.reactive=false; document.tray=false; state=Snapshot{}; editorDirty=false; profile().mode=2;
    profile().mouse.x=-50; profile().mouse.y=100; profile().mouse.fixed=profile().mouse.hasFixedPoint=true; loadEditor(); layout();
    action(MouseCurrent,0); assert(!profile().mouse.fixed && profile().mouse.x==-50);
    action(MouseFixed,0); assert(profile().mouse.fixed && profile().mouse.x==-50 && !pickingPoint);
    action(TabMouseMacro,0); assert(profile().mode==3 && !IsWindowVisible(editInterval));
    action(NewMouseMacro,0); assert(hasMouseMacro() && mouseSequence().steps.empty() && IsWindowVisible(editPointX));
    setNumber(editPointX,-250); setNumber(editPointY,300); setNumber(editInterval,150); setNumber(editHold,20); setNumber(editMoveTime,180); editorDirty=true;
    action(SaveMouseStep,0); assert(mouseSequence().steps.size()==1 && mouseSequence().steps[0].x==-250 && mouseSequence().steps[0].moveMs==180);
    action(AddMouseStep,0); action(MouseStepMove,0); setNumber(editPointX,500); setNumber(editPointY,400); setNumber(editInterval,250); editorDirty=true; action(SaveMouseStep,0);
    assert(mouseSequence().steps.size()==2 && mouseSequence().steps[1].kind==1);
    action(10000,0); setNumber(editInterval,77); editorDirty=true; action(SaveMouseStep,0); assert(mouseSequence().steps[0].delay==77 && mouseSequence().steps[1].delay==250);
    action(12000,0); assert(mouseSequence().steps[0].kind==1 && selectedMouseStep==1); action(13000,0); assert(mouseSequence().steps.size()==1);
    action(RecordMouseMacro,0); assert(mouseRecorder.active() && rawInputReady && !IsWindowEnabled(profileCombo));
    auto time=mouseRecorder.started(); assert(mouseRecorder.record(0,true,100,150,time+20)); assert(mouseRecorder.record(0,false,100,150,time+60));
    SendMessageW(owner,WM_HOTKEY,1,0); assert(!mouseRecorder.active() && profile().mouseMacros.size()==2 && mouseSequence().steps[0].hold==40 && IsWindowEnabled(profileCombo));
    assert(SetTimer(owner,101,20,inspectOptions)); showSettings(); assert(!profilePopupOpen && profilePopupKind==ProfilePopupKind::None);
    auto original=notifyIconCall; notifyIconCall=fakeTray;
    assert(setTrayEnabled(true) && document.tray && trayPresent && trayAdds==1);
    SendMessageW(owner,WM_CLOSE,0,0); assert(IsWindow(owner) && !IsWindowVisible(owner) && trayHidden && !closing);
    SendMessageW(owner,TrayCallback,0,MAKELPARAM(NIN_SELECT,1)); assert(IsWindowVisible(owner) && !trayHidden);
    SendMessageW(owner,WM_SYSCOMMAND,SC_MINIMIZE,0); assert(trayHidden && !IsWindowVisible(owner));
    SendMessageW(owner,taskbarCreated,0,0); assert(trayAdds==2 && trayPresent && trayHidden);
    assert(setTrayEnabled(false) && IsWindowVisible(owner) && !trayHidden && !trayPresent && trayDeletes==1);
    fakeTrayFailure=true; assert(!setTrayEnabled(true) && !document.tray && IsWindowVisible(owner)); fakeTrayFailure=false;
    assert(setTrayEnabled(true));
    // A missing icon must never turn a tray-close request into an actual exit.
    removeTrayIcon(); fakeTrayFailure=true;
    SendMessageW(owner,WM_CLOSE,0,0); assert(IsWindow(owner) && IsWindowVisible(owner) && !closing && !trayHidden);
    SendMessageW(owner,WM_SYSCOMMAND,SC_MINIMIZE,0); assert(IsWindowVisible(owner) && !IsIconic(owner) && !trayHidden);
    fakeTrayFailure=false; assert(addTrayIcon());
    std::string saved,error; Document decoded; assert(readFile(configPath,saved) && parse(saved,decoded,error) && decoded.tray && decoded.profiles[0].mouseMacros.size()==2);
    SendMessageW(owner,TrayExit,0,0); assert(!IsWindow(owner) && !trayPresent && closing);
    notifyIconCall=original; assert(DeleteFileW(configPath.c_str()));
}
