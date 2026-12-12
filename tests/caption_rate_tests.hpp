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
    assert(!IsWindowVisible(editClickRate) && !IsWindowVisible(editInterval) && !IsWindowVisible(editHold));
    for(auto h:{editClickHours,editClickMinutes,editClickSeconds,editClickMilliseconds})assert(IsWindowVisible(h));
    assert(fieldText(editClickHours)==L"0" && fieldText(editClickMinutes)==L"0" && fieldText(editClickSeconds)==L"0" && fieldText(editClickMilliseconds)==L"100");
    // Switching modes must not rewrite the user's fields into converted
    // fractions. Each mode keeps its entered values while editing.
    setNumber(editClickHours,1);setNumber(editClickMinutes,30);setNumber(editClickMilliseconds,0);
    action(MouseTimingCps,0);assert(IsWindowVisible(editClickRate) && fieldText(editClickRate)==L"10");SetWindowTextW(editClickRate,L"12.5");
    action(MouseTimingInterval,0);assert(!IsWindowVisible(editClickRate) && fieldText(editClickHours)==L"1" && fieldText(editClickMinutes)==L"30");
    action(MouseTimingCps,0);assert(fieldText(editClickRate)==L"12.5");assert(applyMouseEditor(false));
    assert(profile().mouse.interval==80 && profile().mouse.timingUnit==ClickCPS && mouseTimingQuantity(profile().mouse)==12.5);
    action(MouseTimingInterval,0);setNumber(editClickHours,0);setNumber(editClickMinutes,1);setNumber(editClickSeconds,30);setNumber(editClickMilliseconds,0);
    MSG enter{};enter.hwnd=editClickMinutes;enter.message=WM_KEYDOWN;enter.wParam=VK_RETURN;
    assert(dispatchEditorReturn(enter) && profile().mouse.interval==90000);
    enter.hwnd=windowControls[0];assert(!dispatchEditorReturn(enter));
    setNumber(editClickHours,1);setNumber(editClickMinutes,30);setNumber(editClickSeconds,0);assert(applyMouseEditor(false));assert(profile().mouse.interval==5400000);
    assert(!IsWindowEnabled(editClickOffset));action(MouseRandomOffset,0);setNumber(editClickOffset,40);assert(applyMouseEditor(false));
    assert(profile().mouse.randomOffset && profile().mouse.randomOffsetMs==40 && IsWindowEnabled(editClickOffset));
    setNumber(editClickOffset,80);action(MouseRandomOffset,0);assert(applyMouseEditor(false) && !profile().mouse.randomOffset && profile().mouse.randomOffsetMs==80);
    action(MouseRandomOffset,0);setNumber(editClickOffset,40);assert(applyMouseEditor(false));
    assert(!IsWindowVisible(editMouseGap) && !IsWindowVisible(editMouseDelay));action(MouseAdvanced,0);
    assert(mouseAdvancedOptions && IsWindowVisible(editHold) && IsWindowVisible(editMouseGap) && IsWindowVisible(editMouseLimit) && IsWindowVisible(editMouseDelay));
    auto checkField=[&](HWND field,RectF area) {
        RECT r{};GetWindowRect(field,&r);MapWindowPoints(nullptr,owner,reinterpret_cast<POINT*>(&r),2);
        assert(r.left==static_cast<int>(offsetX+(area.X+12)*scale) && r.top==static_cast<int>(offsetY+(area.Y+8)*scale));
        assert(r.right-r.left==static_cast<int>((area.Width-24)*scale) && r.bottom-r.top==static_cast<int>(25*scale));
    };
    for(int attempt=0;attempt<4;++attempt) {
        auto b=mainWindowBounds(owner);auto size=proportionalWindowSize(b,b.minimum+(b.maximum-b.minimum)*(attempt+1)/5.0);
        assert(SetWindowPos(owner,nullptr,0,0,size.cx,size.cy,SWP_NOMOVE|SWP_NOZORDER));
        HWND fields[]{editHold,editMouseGap,editMouseLimit,editMouseDelay};for(int i=0;i<4;++i)checkField(fields[i],mouseAdvancedRect(i));
        checkCompleteFrame(owner);
    }
    action(MouseAdvanced,0);assert(!IsWindowVisible(editMouseGap) && !IsWindowVisible(editHold));
    setCompactView(true);assert(!IsWindowVisible(editClickRate) && profile().mouse.interval==5400000);
    assert(!IsWindowVisible(editClickHours) && !IsWindowVisible(editClickOffset) && profile().mouse.randomOffset);
    document.animations=true;systemMotion=true;frameNow=motionNow();tweens[60002].snap(1);selectCompactSection(2);
    assert(!profile().modeEnabled && tweens[60002].target()==0 && tweens[60002].active(frameNow));
    float halfway=tweens[60002].value(frameNow+.1);assert(halfway>0 && halfway<1);selectCompactSection(2);assert(profile().modeEnabled && tweens[60002].target()==1);
    document.animations=false;checkCompleteFrame(owner);assert(!tweens[60002].active(motionNow()));
    state.active=state.paused=true;state.pauseReason=PauseReason::OwnTarget;assert(playbackStatusText()==L"Paused · inside Keyflow");state.pauseReason=PauseReason::Activation;assert(playbackStatusText()==L"Waiting for release");state=Snapshot{};
    std::string saved,error;Document decoded;assert(readFile(configPath,saved) && parse(saved,decoded,error) && decoded.profiles[0].mouse.interval==5400000 && decoded.profiles[0].mouse.randomOffset && decoded.profiles[0].mouse.randomOffsetMs==40);
    setCompactView(false);assert(IsWindowVisible(editClickHours) && !IsWindowVisible(editClickRate) && fieldText(editClickHours)==L"1" && fieldText(editClickMinutes)==L"30");assert(DeleteFileW(configPath.c_str()));
}
