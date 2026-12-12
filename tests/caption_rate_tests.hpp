#pragma once

void checkCaptionRateAndPause(HWND owner) {
    // This checks real Windows non-client geometry. Painting a fake caption
    // into a bitmap alone did not catch the duplicate OS title bar.
    RECT outer{},client{};GetWindowRect(owner,&outer);GetClientRect(owner,&client);POINT origin{};ClientToScreen(owner,&origin);
    assert(origin.x==outer.left && origin.y==outer.top && client.right==outer.right-outer.left && client.bottom==outer.bottom-outer.top);
    assert(!(GetWindowLongPtrW(owner,GWL_STYLE)&WS_CAPTION));
    for(int i=0;i<4;++i) {
        RECT control{};GetWindowRect(windowControls[i],&control);
        assert(control.top==origin.y && control.bottom-control.top==captionHeight(owner));
        assert(control.right-control.left==captionControlWidth(owner,80+i));
    }
    auto bounds=mainWindowBounds(owner);auto start=proportionalWindowSize(bounds,bounds.minimum+.15*(bounds.maximum-bounds.minimum));
    int previous=0;
    for(int i=0;i<20;++i) {
        RECT raw{40,40,40+start.cx+i*2,40+start.cy+i};RECT a=raw,b=raw;
        constrainSizing(owner,a,WMSZ_BOTTOMRIGHT);assert(a.right-a.left>=previous);previous=a.right-a.left;
        assert(SetWindowPos(owner,nullptr,0,0,a.right-a.left,a.bottom-a.top,SWP_NOMOVE|SWP_NOZORDER));
        constrainSizing(owner,b,WMSZ_BOTTOMRIGHT);assert(a.right==b.right && a.bottom==b.bottom);
    }
    wchar_t temporary[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,temporary));configPath=std::wstring(temporary)+L"Keyflow-rate-ui-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    profile().mode=2;profile().modeEnabled=true;profile().mouse=MouseSettings{};editorDirty=false;document.animations=false;loadEditor();layout();
    assert(IsWindowVisible(editClickRate) && !IsWindowVisible(editInterval));
    action(MouseRateCps,0);SetWindowTextW(editClickRate,L"12.5");assert(applyMouseEditor(false));
    assert(profile().mouse.interval==80 && profile().mouse.timingUnit==ClickCPS && mouseTimingQuantity(profile().mouse)==12.5);
    action(MouseRateMin,0);SetWindowTextW(editClickRate,L"1.5");assert(applyMouseEditor(false));assert(profile().mouse.interval==90000);
    action(MouseRateHours,0);SetWindowTextW(editClickRate,L"1.5");assert(applyMouseEditor(false));assert(profile().mouse.interval==5400000);
    setCompactView(true);assert(!IsWindowVisible(editClickRate) && profile().mouse.interval==5400000);
    document.animations=true;systemMotion=true;frameNow=motionNow();tweens[60002].snap(1);selectCompactSection(2);
    assert(!profile().modeEnabled && tweens[60002].target()==0 && tweens[60002].active(frameNow));
    float halfway=tweens[60002].value(frameNow+.1);assert(halfway>0 && halfway<1);selectCompactSection(2);assert(profile().modeEnabled && tweens[60002].target()==1);
    document.animations=false;checkCompleteFrame(owner);assert(!tweens[60002].active(motionNow()));
    state.active=state.paused=true;state.pauseReason=PauseReason::OwnTarget;assert(playbackStatusText()==L"Paused · inside Keyflow");state.pauseReason=PauseReason::Activation;assert(playbackStatusText()==L"Waiting for release");state=Snapshot{};
    std::string saved,error;Document decoded;assert(readFile(configPath,saved) && parse(saved,decoded,error) && decoded.profiles[0].mouse.interval==5400000 && decoded.profiles[0].mouse.timingUnit==ClickHours);
    setCompactView(false);assert(IsWindowVisible(editClickRate) && mouseTimingQuantity(profile().mouse)==1.5);assert(DeleteFileW(configPath.c_str()));
}
