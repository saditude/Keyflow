#pragma once

void drawSettingsGear(Graphics& g) {
    float amount=animated(SettingsMenu,profileAppActive && hoverId==SettingsMenu ? 1.0f : 0.0f,.12);
    Color fill=profilePopupKind==ProfilePopupKind::Settings ? VioletDark : mix(Surface,Field,amount);
    box(g,RectF(1200,40,52,36),fill,Color(0,0,0,0),9);
    Pen gear(alpha(recordingActive() ? Muted : Text),1.7f); gear.SetStartCap(LineCapRound); gear.SetEndCap(LineCapRound);
    PointF points[33];
    for(int i=0;i<=32;++i) { double angle=(i-2)*3.141592653589793/16; float radius=(i%4==1 || i%4==2) ? 10.5f : 8.0f; points[i]=PointF(1226+radius*static_cast<float>(std::cos(angle)),58+radius*static_cast<float>(std::sin(angle))); }
    g.DrawLines(&gear,points,33); g.DrawEllipse(&gear,1222.5f,54.5f,7.0f,7.0f);
    if(!recordingActive()) hit(RectF(1200,40,52,36),SettingsMenu);
}

constexpr UINT TrayCallback=WM_APP+60,TrayExit=WM_APP+61,TrayRestore=WM_APP+62;
bool trayPresent=false,trayHidden=false,trayModern=false,exitRequested=false;
UINT taskbarCreated=0;
using NotifyIconCall=BOOL(WINAPI*)(DWORD,PNOTIFYICONDATAW);
NotifyIconCall notifyIconCall=Shell_NotifyIconW;
constexpr GUID TrayGuid{0x304fb261,0x7330,0x4f1d,{0xa5,0x19,0x74,0x8e,0x32,0x6a,0x90,0x10}};
NOTIFYICONDATAW trayData() {
    NOTIFYICONDATAW data{sizeof(data)}; data.hWnd=window; data.uID=1; data.guidItem=TrayGuid;
    data.uFlags=NIF_GUID|NIF_MESSAGE|NIF_ICON|NIF_TIP|NIF_SHOWTIP; data.uCallbackMessage=TrayCallback;
    data.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1)); if(!data.hIcon) data.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    wcscpy(data.szTip,L"Keyflow 1.0 — keyboard & mouse automation"); return data;
}
bool addTrayIcon() {
    if(trayPresent) return true;
    auto data=trayData(); trayPresent=notifyIconCall(NIM_ADD,&data)!=FALSE;
    if(trayPresent) { data.uVersion=NOTIFYICON_VERSION_4; trayModern=notifyIconCall(NIM_SETVERSION,&data)!=FALSE; }
    return trayPresent;
}
void removeTrayIcon() {
    if(trayPresent) { auto data=trayData(); notifyIconCall(NIM_DELETE,&data); }
    trayPresent=trayModern=false;
}
void restoreFromTray() {
    trayHidden=false; ShowWindow(window,SW_RESTORE); SetForegroundWindow(window); SetFocus(window);
    refreshInputRegistration(); updateFrameDriver(); redraw();
}
bool hideToTray() {
    if(!document.tray || closing || pickingPoint) return false;
    if(!addTrayIcon()) { restoreFromTray(); toast(L"Windows could not create a tray icon. Keyflow is staying visible.",true); return false; }
    cancelProfilePopup(); resetProfileHover(); if(capture.target) cancelCapture();
    trayHidden=true; ShowWindow(window,SW_HIDE); refreshInputRegistration(); updateFrameDriver(); return true;
}
bool setTrayEnabled(bool enabled) {
    if(enabled && !addTrayIcon()) { toast(L"Windows could not create a tray icon. Tray mode is still off.",true); return false; }
    document.tray=enabled;
    if(!enabled) { if(trayHidden) restoreFromTray(); removeTrayIcon(); }
    save(); redraw(); return true;
}
void trayCommand(UINT command) {
    if(command==1) restoreFromTray();
    else if(command==2) { if(recorder.active()) finishRecording(); if(mouseRecorder.active()) finishMouseRecording(); stop(); }
    else if(command==3) PostMessageW(window,TrayExit,0,0);
}
void showTrayMenu(POINT point) {
    HMENU menu=CreatePopupMenu(); if(!menu) return;
    AppendMenuW(menu,MF_STRING,1,L"Show Keyflow"); AppendMenuW(menu,MF_STRING,2,L"Stop all"); AppendMenuW(menu,MF_SEPARATOR,0,nullptr); AppendMenuW(menu,MF_STRING,3,L"Exit Keyflow"); SetMenuDefaultItem(menu,1,FALSE);
    SetForegroundWindow(window);
    UINT chosen=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|TPM_BOTTOMALIGN,point.x,point.y,0,window,nullptr);
    DestroyMenu(menu); PostMessageW(window,WM_NULL,0,0); trayCommand(chosen);
}
void showSettings() {
    if(recordingActive() || capture.target || pickingPoint || profilePopupOpen) return;
    std::vector<ProfileMenuRow> rows;
    auto add=[&](UINT id,std::wstring label,bool checked=false) { ProfileMenuRow row; row.command=id; row.label=std::move(label); row.checked=checked; row.width=370; rows.push_back(row); };
    auto separator=[&] { ProfileMenuRow row; row.separator=true; row.width=370; rows.push_back(row); };
    add(1,L"Minimize & close to system tray",document.tray);
    separator(); add(2,L"Change toggle: "+hotkeyName(profile().toggle)); add(3,L"Change emergency stop: "+hotkeyName(document.emergency));
    separator(); add(4,L"Live input feedback",document.reactive); add(5,L"Smooth animations",document.animations);
    separator(); add(6,L"Help / About Keyflow");
    int choice=trackProfileMenu(rows,1252,82,true,ProfilePopupKind::Settings);
    if(choice==1) setTrayEnabled(!document.tray);
    if(choice==2) beginCapture(2); if(choice==3) beginCapture(4);
    if(choice==4) { document.reactive=!document.reactive; refreshInputRegistration(); save(); redraw(); }
    if(choice==5) { document.animations=!document.animations; save(); redraw(); }
    if(choice==6) showHelp();
}
