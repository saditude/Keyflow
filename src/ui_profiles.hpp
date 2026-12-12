#pragma once

// Keep native menu navigation, scrolling, dismissal and accessibility while
// drawing the profile controls with Keyflow's own palette and typography.
struct ProfileMenuRow {
    MSAAMENUINFO accessibility{}; // Must remain first for Windows MSAA.
    std::wstring label;
    UINT command = 0;
    bool checked = false, danger = false, separator = false;
    float width = 272;
};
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

bool measureProfileItem(MEASUREITEMSTRUCT* item) {
    if(!item || item->CtlType!=ODT_MENU || !item->itemData) return false;
    auto& row=*reinterpret_cast<ProfileMenuRow*>(item->itemData);
    item->itemWidth=static_cast<UINT>(std::ceil(row.width*scale));
    item->itemHeight=static_cast<UINT>(std::ceil((row.separator ? 10.0f : 36.0f)*scale));
    return true;
}

bool drawProfileItem(DRAWITEMSTRUCT* item) {
    if(!item) return false;
    bool selector=item->CtlType==ODT_BUTTON && item->CtlID==24;
    bool menu=item->CtlType==ODT_MENU && item->itemData;
    if(!selector && !menu) return false;
    float previousOpacity=uiOpacity; uiOpacity=1;
    Graphics g(item->hDC); g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.SetClip(Rect(item->rcItem.left,item->rcItem.top,item->rcItem.right-item->rcItem.left,item->rcItem.bottom-item->rcItem.top));
    g.TranslateTransform(static_cast<float>(item->rcItem.left),static_cast<float>(item->rcItem.top));
    g.ScaleTransform(scale,scale);
    RectF r(0,0,(item->rcItem.right-item->rcItem.left)/scale,(item->rcItem.bottom-item->rcItem.top)/scale);
    if(menu) paintProfileRow(g,r,*reinterpret_cast<ProfileMenuRow*>(item->itemData),(item->itemState&ODS_SELECTED)!=0);
    else {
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

int trackProfileMenu(std::vector<ProfileMenuRow>& rows, float x, float y, bool rightAlign=false) {
    HMENU menu=CreatePopupMenu(); if(!menu) return 0;
    MENUINFO info{sizeof(info)}; info.fMask=MIM_BACKGROUND|MIM_STYLE;
    info.hbrBack=surfaceBrush; info.dwStyle=MNS_NOCHECK; SetMenuInfo(menu,&info);
    for(size_t i=0;i<rows.size();++i) {
        auto& row=rows[i];
        row.accessibility={MSAA_MENU_SIG,static_cast<DWORD>(row.label.size()),row.label.data()};
        MENUITEMINFOW entry{sizeof(entry)};
        entry.fMask=MIIM_ID|MIIM_FTYPE|MIIM_STATE|MIIM_DATA;
        entry.wID=row.command; entry.fType=MFT_OWNERDRAW;
        entry.fState=(row.separator ? MFS_DISABLED : MFS_ENABLED)|(row.checked ? MFS_CHECKED : 0);
        entry.dwItemData=reinterpret_cast<ULONG_PTR>(&row);
        if(!InsertMenuItemW(menu,static_cast<UINT>(i),TRUE,&entry)) { DestroyMenu(menu); return 0; }
    }
    POINT p{static_cast<LONG>(offsetX+x*scale),static_cast<LONG>(offsetY+y*scale)};
    ClientToScreen(window,&p);
    UINT flags=TPM_RETURNCMD|TPM_RIGHTBUTTON|(rightAlign ? TPM_RIGHTALIGN : TPM_LEFTALIGN);
    if(!motionAllowed()) flags|=TPM_NOANIMATION;
    profilePopupOpen=true; InvalidateRect(profileCombo,nullptr,FALSE);
    // The menu owns input while open. Do not keep a canvas press captured.
    if(GetCapture()==window) ReleaseCapture(); pressedId=0;
    int choice=static_cast<int>(TrackPopupMenuEx(menu,flags,p.x,p.y,window,nullptr));
    profilePopupOpen=false; InvalidateRect(profileCombo,nullptr,FALSE);
    DestroyMenu(menu); redraw(); return choice;
}

LRESULT profileMenuCharacter(WPARAM key, LPARAM handle) {
    HMENU menu=reinterpret_cast<HMENU>(handle); int count=GetMenuItemCount(menu),selected=-1;
    for(int i=0;i<count;++i) if(GetMenuState(menu,i,MF_BYPOSITION)&MF_HILITE) selected=i;
    for(int step=1;step<=count;++step) {
        int index=(selected+step+count)%count; MENUITEMINFOW item{sizeof(item)}; item.fMask=MIIM_DATA|MIIM_STATE;
        if(!GetMenuItemInfoW(menu,index,TRUE,&item) || !item.dwItemData || (item.fState&MFS_DISABLED)) continue;
        const auto& row=*reinterpret_cast<const ProfileMenuRow*>(item.dwItemData);
        if(!row.label.empty() && std::towupper(row.label.front())==std::towupper(static_cast<wchar_t>(LOWORD(key))))
            return MAKELRESULT(index,MNC_SELECT);
    }
    return MAKELRESULT(0,MNC_IGNORE);
}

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
