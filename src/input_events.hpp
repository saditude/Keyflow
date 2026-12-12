#pragma once

bool rawInputReady = false, rawInputWarning = false;
void refreshInputRegistration(bool forceOff=false) {
    bool visual=document.reactive && IsWindowVisible(window) && !IsIconic(window);
    bool wanted=!forceOff && (recordingActive() || visual);
    if(!visual || forceOff) inputFeedback.clear();
    if(wanted==rawInputReady) return;
    DWORD flags=wanted ? RIDEV_INPUTSINK|RIDEV_DEVNOTIFY : RIDEV_REMOVE;
    HWND target=wanted ? window : nullptr;
    RAWINPUTDEVICE devices[]={{1,6,flags,target},{1,2,flags,target}};
    if(RegisterRawInputDevices(devices,2,sizeof(RAWINPUTDEVICE))) {
        rawInputReady=wanted;
        if(!visual) inputFeedback.clear();
    } else if(!rawInputWarning && wanted) {
        rawInputWarning=true; toast(L"Live input feedback is unavailable. Playback and shortcut capture still work.",true);
    }
}
int feedbackKey(const RAWKEYBOARD& key) {
    int vk=key.VKey; bool extended=(key.Flags&RI_KEY_E0)!=0;
    if(vk==255 || !vk) return 0;
    if(vk==VK_SHIFT) return static_cast<int>(MapVirtualKeyW(key.MakeCode,MAPVK_VSC_TO_VK_EX));
    if(vk==VK_CONTROL) return extended ? VK_RCONTROL : VK_LCONTROL;
    if(vk==VK_MENU) return extended ? VK_RMENU : VK_LMENU;
    if(vk==VK_RETURN && extended) return 0x10D;
    if(!extended && !(key.Flags&RI_KEY_E1)) {
        switch(key.MakeCode) {
        case 0x52:return VK_NUMPAD0; case 0x4F:return VK_NUMPAD1; case 0x50:return VK_NUMPAD2;
        case 0x51:return VK_NUMPAD3; case 0x4B:return VK_NUMPAD4; case 0x4C:return VK_NUMPAD5;
        case 0x4D:return VK_NUMPAD6; case 0x47:return VK_NUMPAD7; case 0x48:return VK_NUMPAD8;
        case 0x49:return VK_NUMPAD9; case 0x53:return VK_DECIMAL;
        }
    }
    return vk;
}
bool processFeedbackPacket(const RAWINPUT& input,double now) {
    if(!document.reactive) return false;
    bool changed=false;
    if(input.header.dwType==RIM_TYPEKEYBOARD) {
        const auto& key=input.data.keyboard;
        if(key.ExtraInformation==GeneratedInputTag) return false;
        int vk=feedbackKey(key); bool down=(key.Flags&RI_KEY_BREAK)==0;
        if(vk==VK_PAUSE && down) { inputFeedback.pulse(vk,now,motionAllowed()); changed=true; }
        else changed=inputFeedback.set(vk,down,now,motionAllowed());
    } else if(input.header.dwType==RIM_TYPEMOUSE) {
        const auto& mouse=input.data.mouse;
        if(mouse.ulExtraInformation==GeneratedInputTag) return false;
        const USHORT downs[]{RI_MOUSE_LEFT_BUTTON_DOWN,RI_MOUSE_RIGHT_BUTTON_DOWN,RI_MOUSE_MIDDLE_BUTTON_DOWN,RI_MOUSE_BUTTON_4_DOWN,RI_MOUSE_BUTTON_5_DOWN};
        const USHORT ups[]{RI_MOUSE_LEFT_BUTTON_UP,RI_MOUSE_RIGHT_BUTTON_UP,RI_MOUSE_MIDDLE_BUTTON_UP,RI_MOUSE_BUTTON_4_UP,RI_MOUSE_BUTTON_5_UP};
        const int keys[]{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2};
        for(int i=0;i<5;++i) {
            if(mouse.usButtonFlags&downs[i]) changed=inputFeedback.set(keys[i],true,now,motionAllowed()) || changed;
            if(mouse.usButtonFlags&ups[i]) changed=inputFeedback.set(keys[i],false,now,motionAllowed()) || changed;
        }
        if(mouse.usButtonFlags&(RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL)) { inputFeedback.pulse(FeedbackWheel,now,motionAllowed()); changed=true; }
    }
    return changed;
}
bool processRecordingPacket(const RAWINPUT& input,Time now) {
    if(!recorder.active() || input.header.dwType!=RIM_TYPEKEYBOARD || input.data.keyboard.ExtraInformation==GeneratedInputTag) return false;
    int key=feedbackKey(input.data.keyboard);
    bool control=key==profile().toggle.vk || key==document.emergency.vk;
    for(const auto& repeat:profile().repeats) control=control || (repeat.hotkey.vk && key==repeat.hotkey.vk);
    for(const auto& macro:profile().macros)control=control || (macro.hotkey.vk && key==macro.hotkey.vk);
    if(control) return false;
    bool down=(input.data.keyboard.Flags&RI_KEY_BREAK)==0;
    bool changed=recorder.record(key,down,now);
    if(key==VK_PAUSE && down) recorder.record(key,false,now+1);
    if(recorder.needsStop() && !recordingLimitPosted) { recordingLimitPosted=true; PostMessageW(window,RecordingFull,static_cast<WPARAM>(recordingGeneration),0); }
    return changed;
}
void receiveFeedback(HRAWINPUT handle) {
    if(!rawInputReady) return;
    RAWINPUT input{}; UINT size=sizeof(input);
    UINT count=GetRawInputData(handle,RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER));
    if(count==static_cast<UINT>(-1) || count<sizeof(RAWINPUTHEADER)) return;
    Time now=static_cast<Time>(GetTickCount64());
    Time eventTime=now-static_cast<DWORD>(static_cast<DWORD>(now)-static_cast<DWORD>(GetMessageTime()));
    bool recorded=processRecordingPacket(input,eventTime);
    if(mouseRecorder.active() && input.header.dwType==RIM_TYPEMOUSE && input.data.mouse.ulExtraInformation!=GeneratedInputTag) {
        POINT point{}; GetCursorPos(&point); DWORD pid=0; GetWindowThreadProcessId(WindowFromPoint(point),&pid);
        // Ignore clicks on Keyflow itself, including its stop/cancel controls.
        if(pid!=GetCurrentProcessId()) {
            const USHORT down[]{RI_MOUSE_LEFT_BUTTON_DOWN,RI_MOUSE_RIGHT_BUTTON_DOWN,RI_MOUSE_MIDDLE_BUTTON_DOWN};
            const USHORT up[]{RI_MOUSE_LEFT_BUTTON_UP,RI_MOUSE_RIGHT_BUTTON_UP,RI_MOUSE_MIDDLE_BUTTON_UP};
            for(int i=0;i<3;++i) { if(input.data.mouse.usButtonFlags&down[i]) recorded=mouseRecorder.record(i,true,point.x,point.y,eventTime) || recorded; if(input.data.mouse.usButtonFlags&up[i]) recorded=mouseRecorder.record(i,false,point.x,point.y,eventTime) || recorded; }
            if(mouseRecorder.full() && !recordingLimitPosted) { recordingLimitPosted=true; PostMessageW(window,RecordingFull,static_cast<WPARAM>(recordingGeneration),0); }
        }
    }
    if(IsIconic(window) || !IsWindowVisible(window)) return;
    if(processFeedbackPacket(input,motionNow()) || recorded) { redraw(); updateFrameDriver(); }
}
