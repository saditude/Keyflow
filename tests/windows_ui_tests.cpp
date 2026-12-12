// Exercise real Win32 controls/messages without generating system input,
// registering global hotkeys, or reading/writing a user's profile file.
#define wWinMain keyflowApplicationEntry
#include "../src/main.cpp"
#undef wWinMain
#include <cassert>
#include <iostream>

namespace {
int scenario = 0, attempts = 0;
bool drovePopup = false;
void CALLBACK drivePopup(HWND owner,UINT,UINT_PTR timer,DWORD) {
    auto* popup=activeProfilePopup;
    if(!popup || !popup->list) {
        if(++attempts>100) { KillTimer(owner,timer); PostQuitMessage(99); }
        return;
    }
    drovePopup=true; KillTimer(owner,timer);
    assert(!(GetWindowLongPtrW(popup->hwnd,GWL_STYLE)&(WS_BORDER|WS_CAPTION)));
    assert(!(GetWindowLongPtrW(popup->list,GWL_STYLE)&(WS_BORDER|WS_VSCROLL)));
    assert(GetWindowLongPtrW(popup->list,GWL_STYLE)&LBS_HASSTRINGS);
    assert(SendMessageW(owner,QueryBuild,0,0)==BuildId);
    wchar_t accessibleName[128]{};
    SendMessageW(popup->list,LB_GETTEXT,scenario==4 ? 0 : 1,reinterpret_cast<LPARAM>(accessibleName));
    assert(std::wstring(accessibleName)==(scenario==4 ? L"Profile 0" : L"Alpha"));
    if(scenario==0) {
        PostMessageW(popup->list,WM_KEYDOWN,VK_DOWN,0);
        PostMessageW(popup->list,WM_KEYDOWN,VK_RETURN,0);
    } else if(scenario==1) {
        RECT row{}; SendMessageW(popup->list,LB_GETITEMRECT,1,reinterpret_cast<LPARAM>(&row));
        LPARAM point=MAKELPARAM(30,(row.top+row.bottom)/2);
        PostMessageW(popup->list,WM_LBUTTONDOWN,MK_LBUTTON,point);
        PostMessageW(popup->list,WM_LBUTTONUP,0,point);
    } else if(scenario==2) PostMessageW(owner,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(20,400));
    else if(scenario==3) { state.active=true; SendMessageW(popup->hwnd,WM_ACTIVATE,WA_INACTIVE,0); }
    else if(scenario==4) {
        assert(SendMessageW(popup->list,LB_GETCURSEL,0,0)==95);
        RECT row{},bounds{}; GetClientRect(popup->list,&bounds);
        SendMessageW(popup->list,LB_GETITEMRECT,95,reinterpret_cast<LPARAM>(&row));
        assert(row.top>=0 && row.bottom<=bounds.bottom);
        PostMessageW(popup->list,WM_KEYDOWN,VK_END,0);
        PostMessageW(popup->list,WM_KEYDOWN,VK_RETURN,0);
    } else if(scenario==5) PostMessageW(popup->list,WM_KEYDOWN,VK_ESCAPE,0);
    else if(scenario==6) {
        BYTE opacity=0; DWORD flags=0; COLORREF color=0;
        assert(GetLayeredWindowAttributes(popup->hwnd,&color,&opacity,&flags));
        assert(opacity==255 && (flags&LWA_ALPHA));
        PostMessageW(popup->list,WM_KEYDOWN,VK_ESCAPE,0);
    } else if(scenario==8) {
        state.active=false; SendMessageW(popup->hwnd,WM_ACTIVATE,WA_INACTIVE,0); assert(!popup->done); PostMessageW(popup->list,WM_KEYDOWN,VK_ESCAPE,0);
    } else if(scenario==7) {
        PostMessageW(popup->list,WM_CHAR,L'b',0);
        PostMessageW(popup->list,WM_KEYDOWN,VK_RETURN,0);
    }
}
}

namespace {
std::vector<std::uint32_t> selectorPixels(int& width,int& height) {
    RECT bounds; GetClientRect(profileCombo,&bounds); width=bounds.right; height=bounds.bottom;
    HDC reference=GetDC(profileCombo),dc=CreateCompatibleDC(reference);
    BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth=width; info.bmiHeader.biHeight=-height;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32; info.bmiHeader.biCompression=BI_RGB;
    void* pixels=nullptr; HBITMAP bitmap=CreateDIBSection(reference,&info,DIB_RGB_COLORS,&pixels,nullptr,0); assert(bitmap && pixels);
    HGDIOBJ previous=SelectObject(dc,bitmap);
    SendMessageW(profileCombo,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
    GdiFlush(); auto* data=static_cast<std::uint32_t*>(pixels);
    std::vector<std::uint32_t> result(data,data+width*height);
    SelectObject(dc,previous); DeleteObject(bitmap); DeleteDC(dc); ReleaseDC(profileCombo,reference);
    return result;
}
void checkSelectorPainting(HWND owner) {
    document.animations=false;
    for(float zoom:{.75f,1.0f,1.25f,1.5f,2.0f}) {
        RECT desired{0,0,static_cast<LONG>(Width*zoom),static_cast<LONG>(Height*zoom)+captionHeight(owner)};
        AdjustWindowRectEx(&desired,MainWindowStyle,FALSE,MainWindowExStyle);
        SetWindowPos(owner,nullptr,0,0,desired.right-desired.left,desired.bottom-desired.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOSENDCHANGING);
        SetFocus(profileCombo);
        SendMessageW(profileCombo,BM_SETSTYLE,BS_DEFPUSHBUTTON,TRUE);
        assert(!(GetWindowLongPtrW(profileCombo,GWL_STYLE)&WS_BORDER));
        for(bool pressed:{false,true,false}) {
            if(pressed) SendMessageW(profileCombo,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(12,12));
            else SendMessageW(profileCombo,WM_CANCELMODE,0,0);
            int width,height; auto pixels=selectorPixels(width,height);
            auto rgb=[&](int x,int y) { return pixels[y*width+x]&0xFFFFFF; };
            assert(rgb(0,0)==0x0E121A && rgb(width-1,0)==0x0E121A && rgb(0,height-1)==0x0E121A && rgb(width-1,height-1)==0x0E121A);
            // Theme borders are blue/lavender. A classic gray/white frame fails.
            auto themed=[](std::uint32_t c) { return (c&255)>((c>>8)&255); };
            for(int x=0;x<width;++x) assert(themed(rgb(x,0)) && themed(rgb(x,height-1)));
            for(int y=0;y<height;++y) assert(themed(rgb(0,y)) && themed(rgb(width-1,y)));
            RECT stripe{0,0,width,2}; InvalidateRect(profileCombo,&stripe,TRUE); UpdateWindow(profileCombo);
            int w2,h2; auto repeated=selectorPixels(w2,h2); assert(width==w2 && height==h2 && pixels==repeated);
        }
    }
    RECT desired{0,0,Width,Height+captionHeight(owner)}; AdjustWindowRectEx(&desired,MainWindowStyle,FALSE,MainWindowExStyle);
    SetWindowPos(owner,nullptr,0,0,desired.right-desired.left,desired.bottom-desired.top,SWP_NOMOVE|SWP_NOZORDER);
}
#include "window_settings_tests.hpp"
#include "compact_resize_tests.hpp"
void checkRawFeedback(HWND owner) {
    document.reactive=true; document.animations=false; inputFeedback.clear();
    RAWINPUT packet{}; packet.header.dwType=RIM_TYPEKEYBOARD;
    packet.data.keyboard.VKey=VK_CONTROL; packet.data.keyboard.MakeCode=0x1D; packet.data.keyboard.Flags=RI_KEY_E0;
    assert(processFeedbackPacket(packet,1) && inputFeedback.held(VK_RCONTROL) && !inputFeedback.held(VK_LCONTROL));
    packet.data.keyboard.Flags=RI_KEY_E0|RI_KEY_BREAK; assert(processFeedbackPacket(packet,1.01) && !inputFeedback.held(VK_RCONTROL));
    packet.data.keyboard.VKey=VK_RETURN; packet.data.keyboard.MakeCode=0x1C; packet.data.keyboard.Flags=RI_KEY_E0;
    assert(processFeedbackPacket(packet,2) && inputFeedback.held(0x10D));
    packet.data.keyboard.VKey=VK_END; packet.data.keyboard.MakeCode=0x4F; packet.data.keyboard.Flags=0;
    assert(processFeedbackPacket(packet,3) && inputFeedback.held(VK_NUMPAD1));
    packet.data.keyboard.VKey='A'; packet.data.keyboard.MakeCode=0x1E; packet.data.keyboard.ExtraInformation=static_cast<ULONG>(GeneratedInputTag);
    assert(!processFeedbackPacket(packet,4) && !inputFeedback.held('A'));
    packet={}; packet.header.dwType=RIM_TYPEMOUSE;
    packet.data.mouse.usButtonFlags=RI_MOUSE_LEFT_BUTTON_DOWN|RI_MOUSE_RIGHT_BUTTON_DOWN|RI_MOUSE_MIDDLE_BUTTON_DOWN|RI_MOUSE_BUTTON_4_DOWN;
    assert(processFeedbackPacket(packet,5) && inputFeedback.held(VK_LBUTTON) && inputFeedback.held(VK_RBUTTON) && inputFeedback.held(VK_MBUTTON) && inputFeedback.held(VK_XBUTTON1));
    packet.data.mouse.usButtonFlags=RI_MOUSE_LEFT_BUTTON_UP;
    assert(processFeedbackPacket(packet,5.01) && !inputFeedback.held(VK_LBUTTON) && inputFeedback.held(VK_RBUTTON));
    document.animations=true; packet.data.mouse.usButtonFlags=RI_MOUSE_WHEEL;
    assert(processFeedbackPacket(packet,6) && inputFeedback.value(FeedbackWheel,6.01,true)>.5f);
    document.reactive=false; refreshInputRegistration(); assert(!inputFeedback.held(VK_RBUTTON) && !inputFeedback.active(6.02));
    packet.data.mouse.usButtonFlags=RI_MOUSE_LEFT_BUTTON_DOWN; assert(!processFeedbackPacket(packet,7));
    document.reactive=true; refreshInputRegistration(); assert(rawInputReady);
    inputFeedback.set('B',true,8,false); ShowWindow(owner,SW_MINIMIZE);
    assert(!rawInputReady && !inputFeedback.held('B'));
    ShowWindow(owner,SW_RESTORE); refreshInputRegistration(); assert(rawInputReady);
    refreshInputRegistration(true); document.reactive=false; document.animations=false;
}
void checkShortcutBindings(HWND owner) {
    wchar_t temporary[MAX_PATH]{}; assert(GetTempPathW(MAX_PATH,temporary));
    configPath=std::wstring(temporary)+L"Keyflow-ui-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    document.emergency={Ctrl|Alt|Shift,VK_F24}; profile().toggle={Ctrl|Alt|Shift,VK_F23}; document.reactive=true;
    Profile other; other.name="Other"; other.toggle={Ctrl|Alt|Shift,VK_F21}; other.repeats={{'A',0,100,20,true,{}}}; document.profiles.push_back(other);
    assert(registerHotkeys(profile()) && emergencyReady);
    Hotkey replacement{Ctrl|Alt|Shift,VK_F22}; assert(commitEmergency(replacement) && document.emergency==replacement);
    assert(!commitEmergency({Ctrl|Alt|Shift,VK_F21}) && document.emergency==replacement);
    assert(!commitEmergency({Ctrl|Alt,'A'}) && document.emergency==replacement);
    HWND blocker=CreateWindowW(L"STATIC",L"Shortcut reservation test",WS_POPUP,0,0,1,1,owner,nullptr,instance,nullptr); assert(blocker);
    assert(RegisterHotKey(blocker,990,MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_NOREPEAT,VK_F20));
    assert(!commitEmergency({Ctrl|Alt|Shift,VK_F20}) && document.emergency==replacement && emergencyReady);
    assert(!RegisterHotKey(blocker,991,MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_NOREPEAT,VK_F22));
    UnregisterHotKey(blocker,990); DestroyWindow(blocker);
    capture.target=2; capture.key={Ctrl|Alt|Shift,VK_F19}; finishCapture();
    assert((profile().toggle==Hotkey{Ctrl|Alt|Shift,VK_F19}));
    std::string saved,error; Document decoded;
    assert(readFile(configPath,saved) && parse(saved,decoded,error) && decoded.emergency==replacement && decoded.profiles[0].toggle==profile().toggle && decoded.reactive);
    unregisterHotkeys(); refreshInputRegistration(true); document.reactive=false;
    assert(DeleteFileW(configPath.c_str()));
}
}

namespace {
void checkMacroWorkflow(HWND owner) {
    wchar_t temporary[MAX_PATH]{}; assert(GetTempPathW(MAX_PATH,temporary));
    configPath=std::wstring(temporary)+L"Keyflow-macros-ui-"+std::to_wstring(GetCurrentProcessId())+L".kfp";
    document.animations=false; document.reactive=false; profile().mode=1; profile().macros.clear(); profile().activeMacro=-1;
    macroEditorOpen=false; editorDirty=false; selectedStep=-1; loadEditor(); layout();
    assert(!IsWindowVisible(editInterval));
    action(RecordMacro,0); assert(recorder.active() && rawInputReady && !IsWindowEnabled(profileCombo));
    ShowWindow(owner,SW_MINIMIZE); assert(recorder.active() && rawInputReady);
    auto press=[&](int key,bool down,Time time) {
        RAWINPUT packet{}; packet.header.dwType=RIM_TYPEKEYBOARD; packet.data.keyboard.VKey=static_cast<USHORT>(key);
        packet.data.keyboard.Flags=down ? 0 : RI_KEY_BREAK;
        return processRecordingPacket(packet,time);
    };
    Time start=recorder.started();
    assert(press('A',true,start+10)); assert(press('B',true,start+25));
    assert(press('A',false,start+55)); assert(press('B',false,start+100));
    assert(!press(profile().toggle.vk,true,start+110));
    SendMessageW(owner,WM_HOTKEY,1,0);
    ShowWindow(owner,SW_RESTORE); layout();
    assert(!recorder.active() && profile().macros.size()==1 && macroEditorOpen && IsWindowEnabled(profileCombo));
    assert(sequence().steps.size()==2 && sequence().steps[0].hold==45 && sequence().steps[1].delay==15 && sequence().steps[1].hold==75);
    assert(IsWindowVisible(editInterval)); action(BackToMacros,0); assert(!macroEditorOpen && !IsWindowVisible(editInterval));
    action(NewManualMacro,0); assert(macroEditorOpen && profile().macros.size()==2 && profile().activeMacro==1);
    action(1000+'C','C'); setNumber(editInterval,40); setNumber(editHold,25); editMods=Shift; editorDirty=true; action(Apply,0);
    assert(sequence().steps.size()==1 && sequence().steps[0].vk=='C' && sequence().steps[0].delay==40 && sequence().steps[0].mods==Shift);
    assert(profile().macros[0].steps[1].delay==15);
    action(BackToMacros,0); action(RecordMacro,0); start=recorder.started();
    assert(press('X',true,start+1)); assert(press('X',false,start+31)); action(RecordMacro,0);
    assert(profile().macros.size()==3 && profile().macros[2].steps.size()==1 && profile().macros[2].steps[0].hold==30);
    action(BackToMacros,0); action(RecordMacro,0); start=recorder.started(); assert(press('Z',true,start+1)); action(CancelRecording,0);
    assert(!recorder.active() && profile().macros.size()==3);
    openMacro(0); selectedStep=1; loadEditor(); action(1000+'Q','Q'); setNumber(editInterval,77); setNumber(editHold,88); editorDirty=true; action(Apply,0);
    setNumber(editGap,1234); setNumber(editLoops,2); assert(saveSequenceOptions());
    assert(profile().macros[0].steps.size()==2 && profile().macros[0].steps[1].vk=='Q' && profile().macros[0].steps[1].delay==77 && profile().macros[0].steps[1].hold==88 && profile().macros[0].gap==1234 && profile().macros[0].loops==2);
    assert(profile().macros[1].steps[0].delay==40 && profile().macros[1].steps[0].mods==Shift);
    std::string saved,error; Document decoded; assert(readFile(configPath,saved) && parse(saved,decoded,error));
    assert(decoded.profiles[0].macros.size()==3 && decoded.profiles[0].macros[0].steps[1].delay==77 && decoded.profiles[0].macros[1].steps[0].delay==40);
    assert(saved.rfind("KEYFLOW 6\n",0)==0); unregisterHotkeys(); refreshInputRegistration(true); assert(DeleteFileW(configPath.c_str()));
}
}

int main() {
    instance=GetModuleHandleW(nullptr); SetProcessDPIAware(); CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ULONG_PTR gdip=0; GdiplusStartupInput startup;
    assert(GdiplusStartup(&gdip,&startup,nullptr)==Ok);
    INITCOMMONCONTROLSEX common{sizeof(common),ICC_STANDARD_CLASSES}; InitCommonControlsEx(&common);
    fieldBrush=CreateSolidBrush(RGB(31,39,53)); surfaceBrush=CreateSolidBrush(RGB(22,28,39));
    document=Document{}; document.animations=false; document.reactive=false;
    entrance.snap(1); contentFade.snap(1); overlayFade.snap(0); frameNow=motionNow(); buildKeyboard();
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=wndProc; wc.hInstance=instance;
    wc.lpszClassName=L"Keyflow.UiTest"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); assert(RegisterClassExW(&wc));
    HWND owner=CreateWindowExW(MainWindowExStyle,wc.lpszClassName,L"Keyflow UI test",MainWindowStyle,20,20,1296,940,nullptr,nullptr,instance,nullptr);
    assert(owner); ShowWindow(owner,SW_SHOWNORMAL); UpdateWindow(owner);
    wchar_t selectorClass[80]{}; GetClassNameW(profileCombo,selectorClass,80); assert(std::wstring(selectorClass)==L"Keyflow.ProfileSelector");
    MSG queued;
    while(PeekMessageW(&queued,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&queued); DispatchMessageW(&queued); }
    std::vector<ProfileMenuRow> actions={{L"",0,false,false,true},{L"Alpha",1},{L"",0,false,false,true},{L"Amber",2},{L"Beta",3}};
    for(scenario=0;scenario<=8;++scenario) {
        std::vector<ProfileMenuRow> rows=actions;
        if(scenario==4) {
            rows.clear();
            for(unsigned i=0;i<100;++i) { ProfileMenuRow row; row.label=L"Profile "+std::to_wstring(i); row.command=100+i; row.checked=i==95; row.width=230; rows.push_back(row); }
        }
        state.active=false; document.animations=scenario==6; drovePopup=false; attempts=0;
        assert(SetTimer(owner,99,scenario==6 ? 200 : 25,drivePopup));
        int choice=trackProfileMenu(rows,scenario==4 ? 826.0f : 1252.0f,82,scenario!=4);
        assert(drovePopup); assert(!activeProfilePopup && !profilePopupOpen);
        int expected=scenario==0 ? 2 : scenario==1 ? 1 : scenario==4 ? 199 : scenario==7 ? 3 : 0;
        assert(choice==expected); state.active=false;
    }
    checkWindowGeometry(owner); checkSelectorPainting(owner); checkSelectorState(owner); checkRawFeedback(owner); checkCompactResizeAndHold(owner); checkShortcutBindings(owner); checkMacroWorkflow(owner); checkMouseAndTrayWorkflow(owner);
    if(IsWindow(owner)) DestroyWindow(owner); fontCache.clear(); fontFamily.reset();
    mainPaintBuffer.reset();
    if(editFont) DeleteObject(editFont); DeleteObject(fieldBrush); DeleteObject(surfaceBrush); GdiplusShutdown(gdip); CoUninitialize();
    std::cout<<"PASS native controls: popup interactions, selector pixel borders at 75/100/125/150/200 percent, partial repaint, raw feedback, minimized cleanup, shortcut persistence and registration rollback, proportional resize, hover resets, selector accessibility, submenu focus, mouse macros, fixed point recall, tray opt-in/minimize/close/restore/exit and shell restart\n";
}
