#pragma once

// The selector and popup share Keyflow's palette and typography.
bool profileButtonHot = false, profilePopupOpen = false;
void showProfileSwitcher();

void paintProfileRow(Graphics& g, RectF r, const ProfileMenuRow& row, bool selected) {
    SolidBrush background(Surface); g.FillRectangle(&background,r);
    if(row.separator) {
        Pen line(Border,1); g.DrawLine(&line,r.X+12,r.Y+r.Height/2,r.GetRight()-12,r.Y+r.Height/2); return;
    }
    if(selected) box(g,RectF(r.X+4,r.Y+2,r.Width-8,r.Height-4),row.danger ? Color(255,58,32,44) : Field,Color(0,0,0,0),6);
    if(row.checked) {
        Pen check(Violet,1.8f); check.SetStartCap(LineCapRound); check.SetEndCap(LineCapRound);
        PointF points[]={{r.X+12,r.Y+r.Height/2},{r.X+15,r.Y+r.Height/2+3},{r.X+21,r.Y+r.Height/2-4}};
        g.DrawLines(&check,points,3);
    }
    text(g,row.label,r.X+32,r.Y,r.Width-46,r.Height,13,row.danger ? Red : Text,false);
}

PaintBuffer profileSelectorBuffer;
void paintProfileSelector(HWND hwnd,HDC target,bool pressed,bool focused) {
    RECT bounds; GetClientRect(hwnd,&bounds);
    HDC dc=profileSelectorBuffer.begin(target,bounds.right,bounds.bottom); if(!dc) return;
    float previousOpacity=uiOpacity; uiOpacity=1; frameNow=motionNow();
    { Graphics g(dc); g.Clear(Bg); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); g.ScaleTransform(scale,scale);
      RectF r(0,0,bounds.right/scale,bounds.bottom/scale);
      float hover=animated(42024,profileButtonHot ? 1.0f : 0.0f,.12);
      float down=animated(42025,pressed ? 1.0f : 0.0f,.08);
      float focus=animated(42026,(focused || profilePopupOpen) ? 1.0f : 0.0f,.12);
      Color fill=mix(Field,Color(255,42,52,70),std::max(hover,down));
      box(g,RectF(.5f,.5f,r.Width-1,r.Height-1),fill,mix(Border,Violet,focus),7);
      text(g,wide(profile().name),12+down*.5f,0,r.Width-43,r.Height,14,Text);
      Pen arrow(profilePopupOpen ? Violet : Muted,1.5f); float direction=profilePopupOpen ? -1.0f : 1.0f;
      PointF points[]={{r.Width-23,r.Height/2-2*direction},{r.Width-18,r.Height/2+3*direction},{r.Width-13,r.Height/2-2*direction}};
      g.DrawLines(&arrow,points,3); }
    uiOpacity=previousOpacity; profileSelectorBuffer.blit(target,0,0,bounds.right,bounds.bottom);
}
bool drawProfileItem(DRAWITEMSTRUCT* item) {
    if(!item || item->CtlType!=ODT_BUTTON || item->CtlID!=24) return false;
    paintProfileSelector(item->hwndItem,item->hDC,(item->itemState&ODS_SELECTED)!=0,(item->itemState&ODS_FOCUS)!=0); return true;
}

#include "ui_profile_popup.hpp"

LRESULT CALLBACK profileButtonProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR) {
    // IsDialogMessage may promote a button to the default style. Keep ownership
    // of every pixel instead of allowing a classic focus/default-button border.
    if(msg==BM_SETSTYLE) return DefSubclassProc(hwnd,msg,(w&~static_cast<WPARAM>(BS_TYPEMASK))|BS_OWNERDRAW,l);
    if(msg==WM_NCPAINT || msg==WM_ERASEBKGND) return msg==WM_ERASEBKGND ? 1 : 0;
    if(msg==WM_PAINT || msg==WM_PRINTCLIENT) {
        PAINTSTRUCT paint{}; HDC dc=msg==WM_PAINT ? BeginPaint(hwnd,&paint) : reinterpret_cast<HDC>(w);
        paintProfileSelector(hwnd,dc,(SendMessageW(hwnd,BM_GETSTATE,0,0)&BST_PUSHED)!=0,GetFocus()==hwnd);
        if(msg==WM_PAINT) EndPaint(hwnd,&paint); return 0;
    }
    if(msg==WM_MOUSEMOVE && !profileButtonHot) {
        profileButtonHot=true; TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0}; TrackMouseEvent(&track); InvalidateRect(hwnd,nullptr,FALSE); redraw();
    }
    if(msg==WM_MOUSELEAVE) { profileButtonHot=false; InvalidateRect(hwnd,nullptr,FALSE); redraw(); }
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_CAPTURECHANGED) { InvalidateRect(hwnd,nullptr,FALSE); redraw(); }
    if(msg==WM_GETDLGCODE) {
        auto* key=reinterpret_cast<MSG*>(l);
        if(key && key->message==WM_KEYDOWN && (key->wParam==VK_DOWN || key->wParam==VK_F4 || key->wParam==VK_RETURN))
            return DefSubclassProc(hwnd,msg,w,l)|DLGC_WANTMESSAGE;
    }
    if(msg==WM_KEYDOWN && (w==VK_DOWN || w==VK_F4 || w==VK_RETURN)) { showProfileSwitcher(); return 0; }
    if(msg==WM_NCDESTROY) { profileSelectorBuffer.reset(); RemoveWindowSubclass(hwnd,profileButtonProc,2); }
    return DefSubclassProc(hwnd,msg,w,l);
}
