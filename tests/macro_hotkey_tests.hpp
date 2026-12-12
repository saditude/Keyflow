#pragma once

void checkMacroHotkeys(HWND owner) {
    wchar_t temporary[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,temporary));
    configPath=std::wstring(temporary)+L"Keyflow-macro-hotkeys-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    document.animations=false;document.reactive=false;document.tray=false;state=Snapshot{};editorDirty=false;
    openMacro(0);assert(profile().macros.size()>=2);
    Hotkey first{Ctrl|Alt|Shift,VK_F16},second{Alt|Shift,VK_F17},blocked{Ctrl|Alt|Shift,VK_F18};
    capture.target=5;capture.macroIndex=0;capture.key=first;finishCapture();assert(profile().macros[0].hotkey==first);
    capture.target=5;capture.macroIndex=0;capture.key={0,VK_ESCAPE};finishCapture();assert(profile().macros[0].hotkey==first);
    assert(setMacroHotkey(1,second));
    assert(!setMacroHotkey(1,first) && profile().macros[1].hotkey==second);
    assert(!setMacroHotkey(0,profile().toggle) && !setMacroHotkey(0,document.emergency) && !setMacroHotkey(0,{0,'A'}) && !setMacroHotkey(0,{0,VK_F12}));
    HWND blocker=CreateWindowW(L"STATIC",L"Macro shortcut reservation test",WS_POPUP,0,0,1,1,owner,nullptr,instance,nullptr);assert(blocker);
    assert(RegisterHotKey(blocker,970,blocked.mods|MOD_NOREPEAT,blocked.vk));
    assert(!setMacroHotkey(0,blocked) && profile().macros[0].hotkey==first);
    assert(!RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));UnregisterHotKey(blocker,970);
    action(ClearMacroHotkey,0);assert(!profile().macros[0].hotkey.vk && profile().macros[1].hotkey==second);
    assert(RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));
    assert(!setMacroHotkey(0,first) && !profile().macros[0].hotkey.vk);UnregisterHotKey(blocker,971);
    capture.target=5;capture.macroIndex=0;capture.key=first;finishCapture();assert(profile().macros[0].hotkey==first);
    checkCompleteFrame(owner);assert(std::any_of(hits.begin(),hits.end(),[](const Hit& hit){return hit.id==CaptureMacroHotkey;}));
    std::string saved,error;Document decoded;assert(readFile(configPath,saved) && parse(saved,decoded,error));
    assert(decoded.profiles[0].macros[0].hotkey==first && decoded.profiles[0].macros[1].hotkey==second);
    int previousProfile=document.active;assert(document.profiles.size()>1);document.active=1;assert(registerHotkeys(profile()));
    assert(RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));UnregisterHotKey(blocker,971);
    document.active=previousProfile;assert(registerHotkeys(profile()) && !RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));
    // Synthetic WM_HOTKEY messages exercise selection while minimized. The
    // engine is absent in this test, so no system input can be generated.
    profile().mode=2;profile().modeEnabled=false;editorDirty=false;loadEditor();layout();ShowWindow(owner,SW_MINIMIZE);
    SendMessageW(owner,WM_HOTKEY,301,MAKELPARAM(second.mods,second.vk));
    assert(IsIconic(owner) && profile().mode==1 && profile().modeEnabled && profile().activeMacro==1);
    ShowWindow(owner,SW_RESTORE);
    // Macro bindings are suspended and excluded from raw capture while an
    // explicit recording runs; cancellation restores the original bindings.
    beginRecording();assert(recorder.active() && RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));
    RAWINPUT packet{};packet.header.dwType=RIM_TYPEKEYBOARD;packet.data.keyboard.VKey=VK_F16;
    assert(!processRecordingPacket(packet,recorder.started()+1));UnregisterHotKey(blocker,971);cancelRecording();
    assert(!RegisterHotKey(blocker,971,first.mods|MOD_NOREPEAT,first.vk));
    // A continuous Ctrl hold must not mask an Alt+Shift macro shortcut.
    Profile held=profile();held.mode=0;held.repeats={{'H',Ctrl,100,20,true,{},true}};
    assert(prepareContinuousShortcuts(held));auto variant=std::find_if(continuousShortcuts.begin(),continuousShortcuts.end(),[](const auto& binding){return binding.action==301;});assert(variant!=continuousShortcuts.end());
    SendMessageW(owner,WM_HOTKEY,variant->id,MAKELPARAM(second.mods|Ctrl,second.vk));assert(profile().activeMacro==1);clearContinuousShortcuts();
    held.mode=1;held.activeMacro=0;held.macros[0].steps={{'H',Ctrl,200,0}};assert(prepareContinuousShortcuts(held));
    assert(std::any_of(continuousShortcuts.begin(),continuousShortcuts.end(),[](const auto& binding){return binding.action==301;}));clearContinuousShortcuts();
    // Removing an earlier macro re-registers the shifted binding. A stale
    // message carrying its old key must not trigger the replacement macro.
    Profile next=profile();next.macros.erase(next.macros.begin());next.activeMacro=0;assert(commitProfile(next));
    profile().mode=2;profile().modeEnabled=false;editorDirty=false;loadEditor();layout();
    SendMessageW(owner,WM_HOTKEY,300,MAKELPARAM(first.mods,first.vk));assert(profile().mode==2);
    SendMessageW(owner,WM_HOTKEY,300,MAKELPARAM(second.mods,second.vk));assert(profile().mode==1 && profile().activeMacro==0);
    assert(setMacroHotkey(0,{}) && RegisterHotKey(blocker,972,second.mods|MOD_NOREPEAT,second.vk));UnregisterHotKey(blocker,972);
    assert(readFile(configPath,saved) && parse(saved,decoded,error) && !decoded.profiles[0].macros[0].hotkey.vk);
    unregisterHotkeys();DestroyWindow(blocker);refreshInputRegistration(true);assert(DeleteFileW(configPath.c_str()));
}
