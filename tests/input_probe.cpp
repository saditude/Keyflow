#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
static HANDLE logFile;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if(m==WM_KEYDOWN || m==WM_KEYUP || m==WM_SYSKEYDOWN || m==WM_SYSKEYUP) {
        char line[200]; int n=std::snprintf(line,sizeof(line),"%llu,%u,%u,%llu,%llu\n",GetTickCount64(),static_cast<unsigned>(w),m==WM_KEYDOWN||m==WM_SYSKEYDOWN,static_cast<unsigned long long>(l),static_cast<unsigned long long>(GetMessageExtraInfo()));
        DWORD done; WriteFile(logFile,line,n,&done,nullptr); FlushFileBuffers(logFile);
    }
    if(m==WM_PAINT) { PAINTSTRUCT p; auto dc=BeginPaint(h,&p); TextOutW(dc,20,30,L"Keyboard input test receiver",28); EndPaint(h,&p); return 0; }
    if(m==WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE i,HINSTANCE,PWSTR,int) {
    int count; auto args=CommandLineToArgvW(GetCommandLineW(),&count);
    logFile=CreateFileW(count>1 ? args[1] : L"probe.csv",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr); LocalFree(args);
    WNDCLASSW c{}; c.lpfnWndProc=proc; c.hInstance=i; c.lpszClassName=L"Keyflow.InputProbe"; c.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1); RegisterClassW(&c);
    auto h=CreateWindowW(c.lpszClassName,L"Keyflow Input Probe",WS_OVERLAPPEDWINDOW,70,90,560,350,nullptr,nullptr,i,nullptr); ShowWindow(h,SW_SHOW);
    MSG m; while(GetMessageW(&m,nullptr,0,0)>0) { TranslateMessage(&m); DispatchMessageW(&m); }
    CloseHandle(logFile); return 0;
}
