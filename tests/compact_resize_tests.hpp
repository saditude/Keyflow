#pragma once

void checkCompleteFrame(HWND owner) {
    RECT r{};GetClientRect(owner,&r);HDC target=GetDC(owner),dc=CreateCompatibleDC(target);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;info.bmiHeader.biHeight=-r.bottom;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* pixels=nullptr;HBITMAP bitmap=CreateDIBSection(target,&info,DIB_RGB_COLORS,&pixels,nullptr,0);assert(bitmap && pixels);auto previous=SelectObject(dc,bitmap);
    std::fill_n(static_cast<std::uint32_t*>(pixels),r.right*r.bottom,0x00FF00FF);
    SendMessageW(owner,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);GdiFlush();auto* data=static_cast<std::uint32_t*>(pixels);
    auto rgb=[&](int x,int y) {return data[y*r.right+x]&0xFFFFFF;};
    assert(rgb(0,0)==0x0E121A && rgb(r.right-1,r.bottom-1)==0x0E121A && rgb(0,r.bottom-1)==0x0E121A);
    // No uninitialized bitmap area can become a frame during resize.
    assert(std::none_of(data,data+r.right*r.bottom,[](std::uint32_t c) {return (c&0xFFFFFF)==0xFF00FF;}));
    SelectObject(dc,previous);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(owner,target);
}
void checkCompactResizeAndHold(HWND owner) {
    wchar_t temporary[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,temporary));
    configPath=std::wstring(temporary)+L"Keyflow-compact-ui-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    document.animations=false;document.reactive=false;profile().mode=0;profile().modeEnabled=true;profile().repeats.clear();selectedKey='H';editorDirty=false;loadEditor();layout();
    assert(GetWindowLongPtrW(owner,GWL_EXSTYLE)&WS_EX_COMPOSITED);
    action(HoldKeyOption,0);assert(editHoldForever && !IsWindowVisible(editInterval) && !IsWindowVisible(editHold));assert(applyEditor(false));
    assert(profile().repeats.size()==1 && profile().repeats[0].holdForever);loadEditor();assert(editHoldForever);
    // Register control variants so generated Ctrl/Alt/Win/Shift holds cannot
    // mask the emergency stop. No system input is sent by this check.
    profile().repeats[0].mods=Ctrl;profile().toggle={Ctrl|Alt|Shift,VK_F23};document.emergency={Ctrl|Alt|Shift,VK_F24};
    assert(registerHotkeys(profile()) && prepareContinuousShortcuts(profile()) && continuousShortcutsPrepared);
    clearContinuousShortcuts();assert(continuousShortcuts.empty());
    profile().repeats[0].mods=Win;
    HWND blocker=CreateWindowW(L"STATIC",L"Held-modifier shortcut reservation",WS_POPUP,0,0,1,1,owner,nullptr,instance,nullptr);assert(blocker);
    assert(RegisterHotKey(blocker,980,MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_WIN|MOD_NOREPEAT,VK_F24));
    assert(!prepareContinuousShortcuts(profile()) && continuousShortcuts.empty());
    UnregisterHotKey(blocker,980);DestroyWindow(blocker);assert(prepareContinuousShortcuts(profile()));clearContinuousShortcuts();unregisterHotkeys();
    profile().repeats[0].mods=0;
    auto beforeFont=editFont;SendMessageW(owner,WM_ENTERSIZEMOVE,0,0);assert(interactiveSizing && !IsWindowVisible(profileCombo));
    for(auto h:windowControls) assert(!IsWindowVisible(h));
    auto allocations=mainPaintBuffer.allocations();auto bounds=mainWindowBounds(owner);
    for(int i=0;i<12;++i) {
        auto size=proportionalWindowSize(bounds,bounds.minimum+(bounds.maximum-bounds.minimum)*(i%6)/6.0);
        assert(SetWindowPos(owner,nullptr,0,0,size.cx,size.cy,SWP_NOMOVE|SWP_NOZORDER));
        assert(editFont==beforeFont && mainPaintBuffer.allocations()==allocations);checkCompleteFrame(owner);
    }
    SendMessageW(owner,WM_EXITSIZEMOVE,0,0);assert(!interactiveSizing && IsWindowVisible(profileCombo) && IsWindowVisible(windowControls[0]));
    RECT full{};GetWindowRect(owner,&full);setCompactView(true);assert(compactView && document.compact && !IsWindowVisible(profileCombo));
    RECT client{};GetClientRect(owner,&client);assert(std::abs(client.right*CompactHeight-(client.bottom-captionHeight(owner))*CompactWidth)<=CompactWidth+CompactHeight);
    for(int i=4;i<9;++i) assert(IsWindowVisible(windowControls[i]));checkCompleteFrame(owner);
    selectCompactSection(2);assert(profile().mode==2 && profile().modeEnabled);selectCompactSection(2);assert(!profile().modeEnabled);
    selectCompactSection(0);assert(profile().mode==0 && profile().modeEnabled && profile().repeats[0].holdForever);
    IAccessible* accessible=nullptr;assert(SUCCEEDED(AccessibleObjectFromWindow(windowControls[5],OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&accessible))));
    VARIANT self{};self.vt=VT_I4;self.lVal=CHILDID_SELF;VARIANT role{},status{};
    assert(SUCCEEDED(accessible->get_accRole(self,&role)) && role.lVal==ROLE_SYSTEM_CHECKBUTTON);
    assert(SUCCEEDED(accessible->get_accState(self,&status)) && (status.lVal&STATE_SYSTEM_CHECKED));VariantClear(&role);VariantClear(&status);accessible->Release();
    std::string saved,error;Document decoded;assert(readFile(configPath,saved) && parse(saved,decoded,error) && decoded.compact && decoded.profiles[0].repeats[0].holdForever);
    setCompactView(false);assert(!compactView && IsWindowVisible(profileCombo));RECT restored{};GetWindowRect(owner,&restored);assert(restored.right-restored.left==full.right-full.left && restored.bottom-restored.top==full.bottom-full.top);
    for(int i=4;i<9;++i) assert(!IsWindowVisible(windowControls[i]));
    POINT title{40,captionHeight(owner)/2};ClientToScreen(owner,&title);assert(SendMessageW(owner,WM_NCHITTEST,0,MAKELPARAM(title.x,title.y))==HTCAPTION);
    assert(DeleteFileW(configPath.c_str()));
}
