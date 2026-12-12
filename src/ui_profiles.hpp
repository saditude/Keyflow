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

bool drawProfileItem(DRAWITEMSTRUCT* item) {
    if(!item) return false;
    if(item->CtlType!=ODT_BUTTON || item->CtlID!=24) return false;
    float previousOpacity=uiOpacity; uiOpacity=1;
    Graphics g(item->hDC); g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.SetClip(Rect(item->rcItem.left,item->rcItem.top,item->rcItem.right-item->rcItem.left,item->rcItem.bottom-item->rcItem.top));
    g.TranslateTransform(static_cast<float>(item->rcItem.left),static_cast<float>(item->rcItem.top));
    g.ScaleTransform(scale,scale);
    RectF r(0,0,(item->rcItem.right-item->rcItem.left)/scale,(item->rcItem.bottom-item->rcItem.top)/scale);
    {
        SolidBrush background(Bg); g.FillRectangle(&background,r);
        bool focused=(item->itemState&ODS_FOCUS)!=0;
        Color fill=(profileButtonHot || (item->itemState&ODS_SELECTED)) ? Color(255,42,52,70) : Field;
        box(g,RectF(.5f,.5f,r.Width-1,r.Height-1),fill,(focused || profilePopupOpen) ? Violet : Border,7);
        text(g,wide(profile().name),12,0,r.Width-43,r.Height,14,Text);
        Pen arrow(Muted,1.5f); PointF points[]={{r.Width-23,r.Height/2-2},{r.Width-18,r.Height/2+3},{r.Width-13,r.Height/2-2}};
        g.DrawLines(&arrow,points,3);
    }
    uiOpacity=previousOpacity; return true;
}

#include "ui_profile_popup.hpp"

LRESULT CALLBACK profileButtonProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR) {
    if(msg==WM_MOUSEMOVE && !profileButtonHot) {
        profileButtonHot=true; TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0}; TrackMouseEvent(&track); InvalidateRect(hwnd,nullptr,FALSE);
    }
    if(msg==WM_MOUSELEAVE) { profileButtonHot=false; InvalidateRect(hwnd,nullptr,FALSE); }
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS) InvalidateRect(hwnd,nullptr,FALSE);
    if(msg==WM_GETDLGCODE) {
        auto* key=reinterpret_cast<MSG*>(l);
        if(key && key->message==WM_KEYDOWN && (key->wParam==VK_DOWN || key->wParam==VK_F4 || key->wParam==VK_RETURN))
            return DefSubclassProc(hwnd,msg,w,l)|DLGC_WANTMESSAGE;
    }
    if(msg==WM_KEYDOWN && (w==VK_DOWN || w==VK_F4 || w==VK_RETURN)) { showProfileSwitcher(); return 0; }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(hwnd,profileButtonProc,2);
    return DefSubclassProc(hwnd,msg,w,l);
}
