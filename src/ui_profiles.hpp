#pragma once

bool profilePopupOpen=false,profileAppActive=true;
enum class ProfilePopupKind { None,Selector,Actions,Settings,Points,MouseMacros };
ProfilePopupKind profilePopupKind=ProfilePopupKind::None;
constexpr UINT ProfileSelectorActivate=WM_APP+51;
constexpr UINT_PTR ProfileSelectorTimer=71;
void showProfileSwitcher();

void paintProfileRow(Graphics& g,RectF r,const ProfileMenuRow& row,bool selected) {
    SolidBrush background(Surface); g.FillRectangle(&background,r);
    if(row.separator) { Pen line(Border,1); g.DrawLine(&line,r.X+12,r.Y+r.Height/2,r.GetRight()-12,r.Y+r.Height/2); return; }
    if(selected) box(g,RectF(r.X+4,r.Y+2,r.Width-8,r.Height-4),row.danger ? Color(255,58,32,44) : Field,Color(0,0,0,0),6);
    if(row.checked) {
        Pen check(Violet,1.8f); check.SetStartCap(LineCapRound); check.SetEndCap(LineCapRound);
        PointF points[]={{r.X+12,r.Y+r.Height/2},{r.X+15,r.Y+r.Height/2+3},{r.X+21,r.Y+r.Height/2-4}}; g.DrawLines(&check,points,3);
    }
    text(g,row.label,r.X+32,r.Y,r.Width-46,r.Height,13,row.danger ? Red : Text,false);
}

// Flat tonal surfaces, fixed geometry and a keyboard-only focus dot. There is
// no native button, animated outline, moving border or shared canvas tween.
void paintProfileSelectorFace(Graphics& g,RectF r,const std::wstring& name,float hover,float press,bool keyboardFocus,bool opened,bool enabled=true) {
    Color fill=mix(Surface,Color(255,38,47,63),hover);
    fill=mix(fill,Color(255,31,38,54),press*.7f);
    if(opened) fill=Color(255,36,33,55);
    box(g,RectF(r.X+.5f,r.Y+.5f,r.Width-1,r.Height-1),fill,Color(0,0,0,0),9);
    Color icon=opened ? Violet : Muted;
    box(g,RectF(r.X+12,r.Y+10,11,10),Color(0,0,0,0),icon,2);
    box(g,RectF(r.X+16,r.Y+14,11,10),fill,icon,2);
    text(g,name,r.X+38,r.Y,r.Width-78,r.Height,13.5f,enabled ? Text : Muted);
    Pen arrow(enabled ? (opened ? Violet : Muted) : Border,1.5f); arrow.SetStartCap(LineCapRound); arrow.SetEndCap(LineCapRound);
    float mid=r.Y+r.Height/2,sign=opened ? -1.0f : 1.0f;
    PointF points[]={{r.GetRight()-24,mid-2*sign},{r.GetRight()-20,mid+2*sign},{r.GetRight()-16,mid-2*sign}}; g.DrawLines(&arrow,points,3);
    if(keyboardFocus && enabled && !opened) { SolidBrush cue(alpha(Violet)); g.FillEllipse(&cue,r.GetRight()-36,mid-1.5f,3.0f,3.0f); }
}
struct ProfileSelectorState {
    PaintBuffer buffer;
    Tween hover,press;
    bool hot=false,down=false,armed=false,spaceArmed=false,keyboardFocus=false,lastInputMouse=false;
};
ProfileSelectorState* profileSelectorState(HWND hwnd) { return reinterpret_cast<ProfileSelectorState*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA)); }
void profileSelectorAnimate(HWND hwnd,ProfileSelectorState& state,bool hot,bool down) {
    state.hot=hot; state.down=down; double now=motionNow();
    if(motionAllowed()) { state.hover.to(hot ? 1.0f : 0.0f,now,.12); state.press.to(down ? 1.0f : 0.0f,now,.07); }
    else { state.hover.snap(hot ? 1.0f : 0.0f); state.press.snap(down ? 1.0f : 0.0f); }
    if(state.hover.active(now) || state.press.active(now)) SetTimer(hwnd,ProfileSelectorTimer,16,nullptr);
    InvalidateRect(hwnd,nullptr,FALSE);
}
void resetProfileSelector(HWND hwnd) {
    auto* state=profileSelectorState(hwnd); if(!state) return;
    state->hot=state->down=state->armed=state->spaceArmed=false; state->keyboardFocus=false;
    state->hover.snap(0); state->press.snap(0); KillTimer(hwnd,ProfileSelectorTimer);
    if(GetCapture()==hwnd) ReleaseCapture();
    InvalidateRect(hwnd,nullptr,FALSE);
}
void resetProfileHover() {
    hoverId=pressedId=0;
    auto found=tweens.find(MoreMenu); if(found!=tweens.end()) found->second.snap(0);
    found=tweens.find(30000+MoreMenu); if(found!=tweens.end()) found->second.snap(0);
    for(int id:{static_cast<int>(SettingsMenu),30000+SettingsMenu}) { found=tweens.find(id); if(found!=tweens.end()) found->second.snap(0); }
    if(profileCombo && IsWindow(profileCombo)) resetProfileSelector(profileCombo);
    redraw();
}
void drawProfileActions(Graphics& g) {
    float hover=animated(MoreMenu,profileAppActive && hoverId==MoreMenu ? 1.0f : 0.0f,.12);
    float press=animated(30000+MoreMenu,pressedId==MoreMenu ? 1.0f : 0.0f,.07);
    Color fill=profilePopupKind==ProfilePopupKind::Actions ? Color(255,36,33,55) : mix(Surface,Color(255,38,47,63),std::max(hover,press));
    box(g,RectF(1060,40,126,36),fill,Color(0,0,0,0),9);
    text(g,L"Profile  ···",1064,40,118,36,13,recordingActive() ? Muted : Text,true,true);
    if(!recordingActive()) hit(RectF(1060,40,126,36),MoreMenu);
}
void paintProfileSelector(HWND hwnd,HDC target) {
    auto* state=profileSelectorState(hwnd); if(!state) return;
    RECT bounds; GetClientRect(hwnd,&bounds); HDC dc=state->buffer.begin(target,bounds.right,bounds.bottom); if(!dc) return;
    double now=motionNow(); wchar_t name[256]{}; GetWindowTextW(hwnd,name,256);
    float previousOpacity=uiOpacity; uiOpacity=1;
    { Graphics g(dc); g.Clear(Bg); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); g.ScaleTransform(scale,scale);
      paintProfileSelectorFace(g,RectF(0,0,bounds.right/scale,bounds.bottom/scale),name,motionAllowed() ? state->hover.value(now) : (state->hot ? 1.0f : 0.0f),motionAllowed() ? state->press.value(now) : (state->down ? 1.0f : 0.0f),state->keyboardFocus && GetFocus()==hwnd && profileAppActive,profilePopupKind==ProfilePopupKind::Selector,IsWindowEnabled(hwnd)!=FALSE); }
    uiOpacity=previousOpacity; state->buffer.blit(target,0,0,bounds.right,bounds.bottom);
}
#include "profile_accessibility.hpp"
#include "ui_profile_popup.hpp"

LRESULT CALLBACK profileSelectorProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    auto* state=profileSelectorState(hwnd);
    if(msg==WM_NCCREATE) { state=new ProfileSelectorState; SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state)); }
    if(!state) return DefWindowProcW(hwnd,msg,w,l);
    auto inside=[&](LPARAM point) { RECT r; GetClientRect(hwnd,&r); POINT p{GET_X_LPARAM(point),GET_Y_LPARAM(point)}; return PtInRect(&r,p)!=FALSE; };
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_NCPAINT: return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); paintProfileSelector(hwnd,dc); EndPaint(hwnd,&ps); return 0; }
    case WM_PRINTCLIENT: paintProfileSelector(hwnd,reinterpret_cast<HDC>(w)); return 0;
    case WM_MOUSEMOVE: {
        bool hot=inside(l) && profileAppActive && IsWindowEnabled(hwnd);
        if(hot && !state->hot) { TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0}; TrackMouseEvent(&track); }
        if(state->hot!=hot || state->down!=(state->armed && hot)) profileSelectorAnimate(hwnd,*state,hot,state->armed && hot);
        return 0;
    }
    case WM_MOUSELEAVE: resetProfileSelector(hwnd); return 0;
    case WM_LBUTTONDOWN:
        if(!IsWindowEnabled(hwnd)) return 0;
        state->lastInputMouse=true; state->keyboardFocus=false; SetFocus(hwnd); state->armed=true; SetCapture(hwnd);
        profileSelectorAnimate(hwnd,*state,true,true); return 0;
    case WM_LBUTTONUP: {
        bool activate=state->armed && inside(l) && IsWindowEnabled(hwnd); state->armed=false;
        if(GetCapture()==hwnd) ReleaseCapture(); profileSelectorAnimate(hwnd,*state,false,false);
        if(activate) showProfileSwitcher(); return 0;
    }
    case WM_CAPTURECHANGED: state->armed=false; profileSelectorAnimate(hwnd,*state,false,false); return 0;
    case WM_CANCELMODE: resetProfileSelector(hwnd); return 0;
    case WM_SETFOCUS: state->keyboardFocus=!state->lastInputMouse; InvalidateRect(hwnd,nullptr,FALSE); return 0;
    case WM_KILLFOCUS: resetProfileSelector(hwnd); return 0;
    case WM_ENABLE: resetProfileSelector(hwnd); return 0;
    case WM_GETDLGCODE: {
        auto* key=reinterpret_cast<MSG*>(l); LRESULT code=DLGC_BUTTON;
        if(key && (key->message==WM_KEYDOWN || key->message==WM_KEYUP) && (key->wParam==VK_RETURN || key->wParam==VK_SPACE || key->wParam==VK_DOWN || key->wParam==VK_F4)) code|=DLGC_WANTMESSAGE;
        return code;
    }
    case WM_KEYDOWN:
        state->lastInputMouse=false; state->keyboardFocus=true;
        if(w==VK_SPACE) { state->spaceArmed=true; profileSelectorAnimate(hwnd,*state,false,true); return 0; }
        if(w==VK_RETURN || w==VK_DOWN || w==VK_F4) { resetProfileSelector(hwnd); showProfileSwitcher(); return 0; }
        InvalidateRect(hwnd,nullptr,FALSE); break;
    case WM_KEYUP:
        if(w==VK_SPACE && state->spaceArmed) { resetProfileSelector(hwnd); showProfileSwitcher(); return 0; }
        break;
    case ProfileSelectorActivate: if(IsWindowEnabled(hwnd)) { resetProfileSelector(hwnd); showProfileSwitcher(); } return 0;
    case WM_TIMER:
        if(w==ProfileSelectorTimer) {
            POINT pointer{}; GetCursorPos(&pointer);
            if(!profileAppActive || (state->hot && WindowFromPoint(pointer)!=hwnd)) { resetProfileSelector(hwnd); return 0; }
            double now=motionNow();
            if(!motionAllowed() || (!state->hover.active(now) && !state->press.active(now))) KillTimer(hwnd,ProfileSelectorTimer);
            InvalidateRect(hwnd,nullptr,FALSE); return 0;
        }
        break;
    case WM_GETOBJECT:
        if(static_cast<LONG>(l)==OBJID_CLIENT) {
            IAccessible* standard=nullptr;
            if(SUCCEEDED(CreateStdAccessibleObject(hwnd,OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&standard)))) {
                auto* accessible=new ProfileSelectorAccessible(hwnd,standard); LRESULT result=LresultFromObject(IID_IAccessible,w,accessible); accessible->Release(); return result;
            }
        }
        break;
    case WM_SETTEXT: { LRESULT result=DefWindowProcW(hwnd,msg,w,l); InvalidateRect(hwnd,nullptr,FALSE); return result; }
    case WM_NCDESTROY:
        KillTimer(hwnd,ProfileSelectorTimer); SetWindowLongPtrW(hwnd,GWLP_USERDATA,0); delete state; return DefWindowProcW(hwnd,msg,w,l);
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
HWND createProfileSelector(HWND parent) {
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=profileSelectorProc; wc.hInstance=instance; wc.lpszClassName=L"Keyflow.ProfileSelector"; wc.hCursor=LoadCursorW(nullptr,IDC_HAND);
    RegisterClassExW(&wc);
    return CreateWindowExW(0,wc.lpszClassName,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP,0,0,230,34,parent,reinterpret_cast<HMENU>(24),instance,nullptr);
}
