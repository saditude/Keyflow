// Included inside main.cpp's private namespace after its shared drawing helpers.

std::wstring fieldText(HWND edit) { wchar_t value[40]{}; GetWindowTextW(edit,value,40); return value; }
void fieldPreview(Graphics& g, HWND edit, float x,float y,float w) { text(g,fieldText(edit),x,y,w,25,15); }
std::wstring decimalText(double value) {
    wchar_t textValue[48]{};swprintf(textValue,48,L"%.12g",value);return textValue;
}
double readDecimal(HWND edit,bool& ok) {
    auto value=fieldText(edit);wchar_t* end=nullptr;double result=wcstod(value.c_str(),&end);
    if(value.empty() || !end || *end || !std::isfinite(result) || result<=0) {ok=false;return 0;}return result;
}
void loadMouseEditor() {
    loadingEditor=true;editMouse=profile().mouse;
    SetWindowTextW(editClickRate,decimalText(mouseTimingQuantity(editMouse)).c_str());setNumber(editHold,editMouse.hold);
    setNumber(editMouseGap,editMouse.pairGap);setNumber(editMouseLimit,editMouse.limit);setNumber(editMouseDelay,editMouse.delaySeconds);
    loadingEditor=false;editorDirty=false;redraw();
}
bool readMouseEditor(MouseSettings& m) {
    bool ok=true;double quantity=readDecimal(editClickRate,ok);
    m.hold=number(editHold,ok,0,3600000);m.pairGap=number(editMouseGap,ok,1,1000);m.limit=number(editMouseLimit,ok,0,1000000);m.delaySeconds=number(editMouseDelay,ok,0,60);
    std::string error=ok ? setMouseTiming(m,quantity,m.timingUnit) : "Enter a positive rate or interval and valid click timing.";
    if(error.empty()) error=validateMouse(m);
    if(!ok || !error.empty()) {toast(wide(error),true);return false;}return true;
}
bool applyMouseEditor(bool announce) {
    stop();auto m=editMouse;if(!readMouseEditor(m)) return false;
    Profile next=profile();next.mouse=m;if(!commitProfile(next)) return false;
    loadingEditor=true;editMouse=m;setNumber(editHold,m.hold);setNumber(editMouseGap,m.pairGap);loadingEditor=false;editorDirty=false;
    if(announce && !saveFailed) toast(L"Autoclicker settings saved. Faster rates may shorten the hold and pair gap to fit.");redraw();return true;
}
void changeMouseTimingUnit(int actionId) {
    stop();auto m=editMouse;if(!readMouseEditor(m)) return;
    double period=mouseExactInterval(m);const int units[]{ClickCPS,ClickMilliseconds,ClickSeconds,ClickMinutes,ClickHours};m.timingUnit=units[actionId-MouseRateCps];
    const double factors[]{1,1000,60000,3600000};m.timingValue=m.timingUnit==ClickCPS ? (m.type ? 2000.0 : 1000.0)/period : period/factors[m.timingUnit];
    editMouse=m;loadingEditor=true;SetWindowTextW(editClickRate,decimalText(m.timingValue).c_str());setNumber(editHold,m.hold);setNumber(editMouseGap,m.pairGap);loadingEditor=false;editorDirty=true;redraw();
}
void segment(Graphics& g, RectF r,const std::wstring& label,int id,bool selected) {
    float amount=animated(20000+id,selected ? 1.0f : 0.0f,.2);
    float hover=animated(id,hoverId==id ? 1.0f : 0.0f);
    float press=animated(30000+id,pressedId==id ? 1.0f : 0.0f,.09);
    r=RectF(r.X+press,r.Y+press,r.Width-press*2,r.Height-press*2);
    box(g,r,mix(mix(Field,VioletDark,amount),Color(255,76,66,115),hover*.35f),mix(Border,Violet,amount),8);
    text(g,label,r.X,r.Y,r.Width,r.Height,12,mix(Muted,Text,amount),true,true); hit(r,id);
}
std::wstring mouseButtonName() {
    static const wchar_t* names[]{L"Left button",L"Right button",L"Middle button"};
    return names[std::clamp(editMouse.button,0,2)];
}
void drawMouseUI(Graphics& g) {
    box(g,RectF(28,208,874,328),Surface,Border,14);
    text(g,L"AUTOCLICKER",48,222,500,24,11,Muted,true);
    // Static geometry is intentionally simple; only the timing ring and halo move.
    float left=feedbackAmount(VK_LBUTTON),right=feedbackAmount(VK_RBUTTON),middle=feedbackAmount(VK_MBUTTON),wheel=feedbackAmount(FeedbackWheel);
    float pulse=std::max(tweenValue(clickPulse),std::max({left,right,middle,wheel})*.65f);
    for(int i=2;i>=0;--i) {
        float radius=99+i*13+pulse*12;
        Color color=mix(Border,Violet,.15f+pulse*.45f);
        Pen ring(alpha(Color(static_cast<BYTE>(30+35*pulse),color.GetR(),color.GetG(),color.GetB())),1.3f);
        g.DrawEllipse(&ring,240-radius,389-radius,radius*2,radius*2);
    }
    box(g,RectF(168,280,144,208),Bg,Border,66);
    auto path=std::unique_ptr<GraphicsPath>(rounded(RectF(168,280,144,208),66));
    GraphicsState saved=g.Save(); g.SetClip(path.get());
    for(int i=0;i<2;++i) {
        float physical=i==0 ? left : right;
        if(editMouse.button==i || physical>.001f) {
            RectF selected(i==0 ? 169.0f : 240.0f,281,71,87);
            Color base=editMouse.button==i ? VioletDark : Bg;
            SolidBrush fill(alpha(mix(base,Violet,std::max(physical*.65f,editMouse.button==i ? pulse*.45f : 0.0f)))); g.FillRectangle(&fill,selected);
        }
    }
    g.Restore(saved);
    Pen divider(alpha(Border),1.5f); g.DrawLine(&divider,240,282,240,364); g.DrawLine(&divider,169,368,311,368);
    float wheelGlow=std::max(middle,wheel);
    box(g,RectF(231,310,18,39),mix(editMouse.button==2 ? VioletDark : Field,Violet,wheelGlow),mix(editMouse.button==2 ? Violet : Border,Violet,wheelGlow),8);
    box(g,RectF(157,362,5,27),mix(Field,Violet,feedbackAmount(VK_XBUTTON1)),Border,2);
    box(g,RectF(157,397,5,27),mix(Field,Violet,feedbackAmount(VK_XBUTTON2)),Border,2);
    float progress=0;
    if(state.active && !state.paused) progress=1-std::clamp(state.mouseWait/static_cast<float>(std::max<std::int64_t>(1,profile().mouse.interval)),0.0f,1.0f);
    Pen arc(alpha(Violet),3.5f); arc.SetStartCap(LineCapRound); arc.SetEndCap(LineCapRound);
    if(progress>.001f) g.DrawArc(&arc,125.0f,274.0f,230.0f,230.0f,-90.0f,359.0f*progress);
    text(g,state.active ? (state.paused ? playbackStatusText() : L"Clicking in rhythm") : L"Ready when you are",74,498,332,24,12,state.active && !state.paused ? Green : Muted,false,true);
    text(g,L"Every click, on cue.",440,239,438,45,29,Text,true);
    std::wstring status=state.active ? (state.paused ? playbackStatusText() : (state.mouseClicks==0 && state.mouseWait>0 ? L"Starting in "+std::to_wstring((state.mouseWait+999)/1000)+L" s" : L"Running")) : L"Your next session starts here";
    box(g,RectF(441,296,403,31),Field,Color(0,0,0,0),15); text(g,status,456,296,372,31,12,state.active && !state.paused ? Green : Muted,true);
    bool valid=true;double quantity=readDecimal(editClickRate,valid);std::int64_t interval=0;
    valid=valid && mouseIntervalFor(quantity,editMouse.timingUnit,editMouse.type,interval);
    wchar_t cps[48]{};if(valid) swprintf(cps,48,L"%.4g",(editMouse.type ? 2000.0 : 1000.0)/mouseMilliseconds(quantity,editMouse.timingUnit,editMouse.type));else wcscpy(cps,L"—");
    text(g,cps,441,334,255,78,57,Violet,true);text(g,L"clicks / second",696,351,175,29,13,Muted);
    text(g,mouseButtonName()+L"  ·  "+(editMouse.type ? L"Double click" : L"Single click"),444,416,425,27,14,Text,true);
    text(g,editMouse.fixed ? L"Fixed target: "+std::to_wstring(editMouse.x)+L", "+std::to_wstring(editMouse.y) : L"Target follows your cursor",444,449,424,26,12,Muted);
    const int ids[]{MousePreset1,MousePreset5,MousePreset10,MousePreset25}; const wchar_t* names[]{L"1 CPS",L"5 CPS",L"10 CPS",L"25 CPS"};
    for(int i=0;i<4;++i) button(g,RectF(441+i*104.0f,491,96,30),names[i],ids[i]);

    box(g,RectF(28,552,874,274),Surface,Border,14);
    text(g,L"Session",48,568,340,32,20,Text,true);
    text(g,L"Live counters  ·  A double-click pair is one action",371,568,505,32,12,Muted);
    const wchar_t* captions[]{L"CLICKS SENT",L"ACTIONS COMPLETED",L"NEXT ACTION"};
    std::wstring values[]{std::to_wstring(state.mouseClicks),std::to_wstring(state.mouseActions),!state.active ? L"—" : (state.paused ? L"Waiting" : std::to_wstring(state.mouseWait)+L" ms")};
    for(int i=0;i<3;++i) {
        float x=48+i*280.0f;
        box(g,RectF(x,621,266,137),Bg,Border,12);
        text(g,captions[i],x+18,638,230,24,11,Muted,true);
        text(g,values[i],x+18,676,232,53,i==2 ? 26.0f : 36.0f,i==0 ? Violet : Text,true);
    }
    button(g,RectF(48,779,258,30),L"Save fixed point…",SavePoint,false,0,editMouse.hasFixedPoint);
    button(g,RectF(322,779,258,30),L"Saved points…",ChoosePoint);
    text(g,L"Build point sequences in Mouse macro",598,779,285,30,11,Muted);

    box(g,RectF(930,208,322,618),Surface,Border,14);
    text(g,L"MOUSE SETTINGS",953,221,250,24,11,Muted,true);
    text(g,L"Button",954,258,250,22,12,Text,true);
    segment(g,RectF(953,289,87,35),L"Left",MouseLeft,editMouse.button==0);
    segment(g,RectF(1048,289,87,35),L"Right",MouseRight,editMouse.button==1);
    segment(g,RectF(1143,289,87,35),L"Middle",MouseMiddle,editMouse.button==2);
    text(g,L"Click type",954,342,250,22,12,Text,true);
    segment(g,RectF(953,371,134,35),L"Single",MouseSingle,editMouse.type==0);
    segment(g,RectF(1095,371,134,35),L"Double",MouseDouble,editMouse.type==1);
    text(g,L"Timing",954,411,276,20,11,Muted,true);
    const wchar_t* unitLabels[]{L"CPS",L"ms",L"s",L"min",L"h"};const int unitIds[]{MouseRateCps,MouseRateMs,MouseRateSec,MouseRateMin,MouseRateHours};const int units[]{ClickCPS,ClickMilliseconds,ClickSeconds,ClickMinutes,ClickHours};
    for(int i=0;i<5;++i) segment(g,RectF(953+i*56.0f,437,52,28),unitLabels[i],unitIds[i],editMouse.timingUnit==units[i]);
    text(g,editMouse.timingUnit==ClickCPS ? L"Custom CPS" : L"Interval",954,475,134,22,12,Text,true);text(g,L"Hold (0 = tap)",1099,475,134,22,11,Text,true);
    inputBox(g,RectF(953,501,134,40),editClickRate,31);inputBox(g,RectF(1099,501,131,40),editHold,21);
    fieldPreview(g,editClickRate,965,509,105);fieldPreview(g,editHold,1111,509,104);
    text(g,L"Pair gap · ms",954,550,134,22,11,Text,true);text(g,L"Actions (0 = ∞)",1099,550,134,22,11,Text,true);
    inputBox(g,RectF(953,575,134,40),editMouseGap,25);inputBox(g,RectF(1099,575,131,40),editMouseLimit,26);
    fieldPreview(g,editMouseGap,965,583,105);fieldPreview(g,editMouseLimit,1111,583,104);
    text(g,L"Start delay · seconds",954,624,139,36,11,Text,true);inputBox(g,RectF(1099,624,131,36),editMouseDelay,27);fieldPreview(g,editMouseDelay,1111,630,104);
    segment(g,RectF(953,677,134,34),L"Cursor",MouseCurrent,!editMouse.fixed);
    segment(g,RectF(1095,677,134,34),L"Fixed point",MouseFixed,editMouse.fixed);
    text(g,L"1 ms–7 days · up to 1,000 CPS",954,712,276,17,10,Muted);
    button(g,RectF(953,731,276,42),L"Save clicker settings",Apply,true);
    button(g,RectF(953,785,276,27),L"Pick location  ·  3 second countdown",PickMousePoint);
}

LRESULT CALLBACK pickTipProc(HWND hwnd,UINT message,WPARAM w,LPARAM l) {
    if(message==WM_PAINT) {
        PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); RECT r; GetClientRect(hwnd,&r);
        FillRect(dc,&r,surfaceBrush); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(164,143,255));
        HFONT old=static_cast<HFONT>(SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT)));
        auto left=pickDeadline>GetTickCount64() ? (pickDeadline-GetTickCount64()+999)/1000 : 0;
        std::wstring title=L"Keyflow  ·  Picking in "+std::to_wstring(left)+L" s";
        TextOutW(dc,18,18,title.c_str(),static_cast<int>(title.size())); SetTextColor(dc,RGB(236,240,249));
        const wchar_t* hint=L"Move pointer to target. Esc cancels."; TextOutW(dc,18,49,hint,static_cast<int>(wcslen(hint)));
        SelectObject(dc,old); EndPaint(hwnd,&ps); return 0;
    }
    return DefWindowProcW(hwnd,message,w,l);
}
void cancelPointPick(bool restore) {
    pickingPoint=false; pickForMouseMacro=false; KillTimer(window,7); UnregisterHotKey(window,3);
    if(pickTip) { DestroyWindow(pickTip); pickTip=nullptr; }
    if(restore && !closing) { ShowWindow(window,SW_RESTORE); SetForegroundWindow(window); }
}
void beginPointPick() {
    if(pickForMouseMacro) { if(!hasMouseMacro()) { pickForMouseMacro=false; return; } stop(); }
    else if(!applyMouseEditor(false)) return;
    pickingPoint=true; pickDeadline=GetTickCount64()+3000;
    RegisterHotKey(window,3,MOD_NOREPEAT,VK_ESCAPE);
    RECT work{}; SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    pickTip=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,L"Keyflow.PickTip",L"Keyflow point picker",WS_POPUP|WS_BORDER,work.right-315,work.bottom-120,300,88,nullptr,nullptr,instance,nullptr);
    ShowWindow(window,SW_MINIMIZE);
    if(pickTip) ShowWindow(pickTip,SW_SHOWNOACTIVATE);
    SetTimer(window,7,100,nullptr);
}
void tickPointPick() {
    if(!pickingPoint) return;
    if(pickTip) InvalidateRect(pickTip,nullptr,TRUE);
    if(GetTickCount64()<pickDeadline) return;
    POINT point{}; GetCursorPos(&point); DWORD pid=0; GetWindowThreadProcessId(WindowFromPoint(point),&pid);
    bool forMacro=pickForMouseMacro; cancelPointPick();
    if(pid==GetCurrentProcessId()) { toast(L"Pick a target outside Keyflow and the countdown panel.",true); return; }
    if(forMacro) {
        editMouseStep.x=point.x; editMouseStep.y=point.y; setNumber(editPointX,point.x); setNumber(editPointY,point.y); editorDirty=true;
        toast(L"Location selected. Save the step to keep it."); return;
    }
    editMouse.x=point.x; editMouse.y=point.y; editMouse.fixed=editMouse.hasFixedPoint=true; editorDirty=true;
    if(applyMouseEditor(false)) toast(L"Fixed point saved: "+std::to_wstring(point.x)+L", "+std::to_wstring(point.y)+L".");
}
void mouseAction(int id) {
    stop();
    if(id==PickMousePoint || id==MouseFixed) {
        if(id==MouseFixed && editMouse.fixed) return;
        if(id==MouseFixed && editMouse.hasFixedPoint) { editMouse.fixed=true; editorDirty=true; applyMouseEditor(false); return; }
        pickForMouseMacro=false; beginPointPick(); return;
    }
    if(id>=MouseLeft && id<=MouseMiddle) editMouse.button=id-MouseLeft;
    else if(id==MouseSingle || id==MouseDouble) editMouse.type=id==MouseDouble;
    else if(id==MouseCurrent) { editMouse.fixed=false; editorDirty=true; applyMouseEditor(false); return; }
    else if(id>=MousePreset1 && id<=MousePreset25) {
        const double rates[]{1,5,10,25};editMouse.timingUnit=ClickCPS;
        loadingEditor=true;SetWindowTextW(editClickRate,decimalText(rates[id-MousePreset1]).c_str());loadingEditor=false;
    }
    editorDirty=true; redraw();
}
