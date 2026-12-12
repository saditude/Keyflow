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
    else if(scenario==3) SendMessageW(popup->hwnd,WM_ACTIVATE,WA_INACTIVE,0);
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
    } else if(scenario==7) {
        PostMessageW(popup->list,WM_CHAR,L'b',0);
        PostMessageW(popup->list,WM_KEYDOWN,VK_RETURN,0);
    }
}
}

int main() {
    instance=GetModuleHandleW(nullptr); SetProcessDPIAware();
    ULONG_PTR gdip=0; GdiplusStartupInput startup;
    assert(GdiplusStartup(&gdip,&startup,nullptr)==Ok);
    INITCOMMONCONTROLSEX common{sizeof(common),ICC_STANDARD_CLASSES}; InitCommonControlsEx(&common);
    fieldBrush=CreateSolidBrush(RGB(31,39,53)); surfaceBrush=CreateSolidBrush(RGB(22,28,39));
    document=Document{}; document.animations=false;
    entrance.snap(1); contentFade.snap(1); overlayFade.snap(0); frameNow=motionNow(); buildKeyboard();
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=wndProc; wc.hInstance=instance;
    wc.lpszClassName=L"Keyflow.UiTest"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); assert(RegisterClassExW(&wc));
    HWND owner=CreateWindowW(wc.lpszClassName,L"Keyflow UI test",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,20,20,1296,940,nullptr,nullptr,instance,nullptr);
    assert(owner); ShowWindow(owner,SW_SHOWNORMAL); UpdateWindow(owner);
    assert(GetWindowLongPtrW(profileCombo,GWL_STYLE)&BS_OWNERDRAW);
    MSG queued;
    while(PeekMessageW(&queued,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&queued); DispatchMessageW(&queued); }
    std::vector<ProfileMenuRow> actions={{L"",0,false,false,true},{L"Alpha",1},{L"",0,false,false,true},{L"Amber",2},{L"Beta",3}};
    for(scenario=0;scenario<=7;++scenario) {
        std::vector<ProfileMenuRow> rows=actions;
        if(scenario==4) {
            rows.clear();
            for(unsigned i=0;i<100;++i) { ProfileMenuRow row; row.label=L"Profile "+std::to_wstring(i); row.command=100+i; row.checked=i==95; row.width=230; rows.push_back(row); }
        }
        document.animations=scenario==6; drovePopup=false; attempts=0;
        assert(SetTimer(owner,99,scenario==6 ? 200 : 25,drivePopup));
        int choice=trackProfileMenu(rows,scenario==4 ? 826.0f : 1252.0f,82,scenario!=4);
        assert(drovePopup); assert(!activeProfilePopup && !profilePopupOpen);
        int expected=scenario==0 ? 2 : scenario==1 ? 1 : scenario==4 ? 199 : scenario==7 ? 3 : 0;
        assert(choice==expected);
    }
    DestroyWindow(owner); fontCache.clear(); fontFamily.reset();
    if(backDC) { SelectObject(backDC,backOriginal); if(backBitmap) DeleteObject(backBitmap); DeleteDC(backDC); }
    if(editFont) DeleteObject(editFont); DeleteObject(fieldBrush); DeleteObject(surfaceBrush); GdiplusShutdown(gdip);
    std::cout<<"PASS native profile controls: themed frames, accessible labels, mouse/keyboard selection, 100-profile scrolling, focus/outside/Esc dismissal, fade, build identity\n";
}
