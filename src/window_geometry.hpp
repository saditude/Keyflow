#pragma once

// Keep the content canvas proportional. One client-owned caption strip sits
// above it and is measured for the destination monitor's DPI.
constexpr DWORD MainWindowStyle=WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
constexpr DWORD MainWindowExStyle=WS_EX_APPWINDOW|WS_EX_COMPOSITED;
int canvasWidth() { return compactView ? CompactWidth : Width; }
int canvasHeight() { return compactView ? CompactHeight : Height; }
UINT windowDpiOverride=0;
UINT mainWindowDpi(HWND hwnd) {
    if(windowDpiOverride) return windowDpiOverride;
    static auto get=reinterpret_cast<UINT(WINAPI*)(HWND)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));
    UINT dpi=get && hwnd ? get(hwnd) : 0; return dpi ? dpi : 96;
}
int captionHeight(HWND hwnd,UINT dpi=0) { return static_cast<int>(std::lround(30*(dpi ? dpi : mainWindowDpi(hwnd))/96.0)); }
// WM_NCCALCSIZE makes the complete outer rectangle client-owned. Only
// our one caption strip is outside the proportional content canvas.
SIZE mainWindowFrame(HWND hwnd,UINT dpi=0) { return {0,captionHeight(hwnd,dpi)}; }
int captionControlWidth(HWND hwnd,int id) { return static_cast<int>(std::lround((id==80 ? 36 : 44)*mainWindowDpi(hwnd)/96.0)); }
int captionControlsWidth(HWND hwnd) { return captionControlWidth(hwnd,80)+3*captionControlWidth(hwnd,81); }
LRESULT windowHitTest(HWND hwnd,LPARAM location) {
    POINT p{GET_X_LPARAM(location),GET_Y_LPARAM(location)};ScreenToClient(hwnd,&p);RECT r{};GetClientRect(hwnd,&r);
    int grip=std::max(4,static_cast<int>(std::lround(5*mainWindowDpi(hwnd)/96.0)));
    bool left=p.x<grip,right=p.x>=r.right-grip,top=p.y<grip,bottom=p.y>=r.bottom-grip;
    if(top && left) return HTTOPLEFT;if(top && right) return HTTOPRIGHT;if(bottom && left) return HTBOTTOMLEFT;if(bottom && right) return HTBOTTOMRIGHT;
    if(left) return HTLEFT;if(right) return HTRIGHT;if(top) return HTTOP;if(bottom) return HTBOTTOM;
    if(p.y<captionHeight(hwnd) && p.x<r.right-captionControlsWidth(hwnd)) return HTCAPTION;
    return HTCLIENT;
}
struct WindowScaleBounds { SIZE frame; double minimum,maximum; };
WindowScaleBounds mainWindowBounds(HWND hwnd,const RECT* proposed=nullptr,UINT dpi=0) {
    MONITORINFO monitor{sizeof(monitor)};
    HMONITOR target=proposed ? MonitorFromRect(proposed,MONITOR_DEFAULTTONEAREST) : MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
    if(!GetMonitorInfoW(target,&monitor)) SystemParametersInfoW(SPI_GETWORKAREA,0,&monitor.rcWork,0);
    auto frame=mainWindowFrame(hwnd,dpi);
    double availableWidth=std::max(1L,monitor.rcWork.right-monitor.rcWork.left-frame.cx);
    double availableHeight=std::max(1L,monitor.rcWork.bottom-monitor.rcWork.top-frame.cy);
    double maximum=std::max(.1,std::min(availableWidth/canvasWidth(),availableHeight/canvasHeight()));
    if(compactView) maximum=std::min(maximum,1.6*(dpi ? dpi : mainWindowDpi(hwnd))/96.0);
    double minimum=std::min((compactView ? .85 : .75)*(dpi ? dpi : mainWindowDpi(hwnd))/96.0,maximum*.8);
    return {frame,std::max(.1,minimum),maximum};
}
SIZE proportionalWindowSize(const WindowScaleBounds& bounds,double scaleValue) {
    scaleValue=std::clamp(scaleValue,bounds.minimum,bounds.maximum);
    return {static_cast<LONG>(std::lround(canvasWidth()*scaleValue))+bounds.frame.cx,static_cast<LONG>(std::lround(canvasHeight()*scaleValue))+bounds.frame.cy};
}
void constrainSizing(HWND hwnd,RECT& rect,UINT edge) {
    auto bounds=mainWindowBounds(hwnd,&rect);
    double width=std::max(1L,rect.right-rect.left-bounds.frame.cx),height=std::max(1L,rect.bottom-rect.top-bounds.frame.cy);
    bool horizontal=edge==WMSZ_LEFT || edge==WMSZ_RIGHT;
    bool vertical=edge==WMSZ_TOP || edge==WMSZ_BOTTOM;
    double chosen=horizontal ? width/canvasWidth() : vertical ? height/canvasHeight() :
        (width*canvasWidth()+height*canvasHeight())/(static_cast<double>(canvasWidth())*canvasWidth()+static_cast<double>(canvasHeight())*canvasHeight());
    auto size=proportionalWindowSize(bounds,chosen);
    if(vertical) { LONG middle=(rect.left+rect.right)/2; rect.left=middle-size.cx/2; rect.right=rect.left+size.cx; }
    else if(edge==WMSZ_LEFT || edge==WMSZ_TOPLEFT || edge==WMSZ_BOTTOMLEFT) rect.left=rect.right-size.cx;
    else rect.right=rect.left+size.cx;
    if(horizontal) { LONG middle=(rect.top+rect.bottom)/2; rect.top=middle-size.cy/2; rect.bottom=rect.top+size.cy; }
    else if(edge==WMSZ_TOP || edge==WMSZ_TOPLEFT || edge==WMSZ_TOPRIGHT) rect.top=rect.bottom-size.cy;
    else rect.bottom=rect.top+size.cy;
}
void constrainWindowPosition(HWND hwnd,WINDOWPOS& position) {
    if((position.flags&SWP_NOSIZE) || IsIconic(hwnd) || position.cx<=0 || position.cy<=0) return;
    RECT current{}; GetWindowRect(hwnd,&current);
    RECT proposed{position.flags&SWP_NOMOVE ? current.left : position.x,position.flags&SWP_NOMOVE ? current.top : position.y,0,0};
    proposed.right=proposed.left+position.cx; proposed.bottom=proposed.top+position.cy;
    auto bounds=mainWindowBounds(hwnd,&proposed);
    double fromWidth=std::max(1L,static_cast<LONG>(position.cx)-bounds.frame.cx)/static_cast<double>(canvasWidth());
    double fromHeight=std::max(1L,static_cast<LONG>(position.cy)-bounds.frame.cy)/static_cast<double>(canvasHeight());
    // WM_SIZING already chose and anchored this proportional size. Applying
    // the other axis again would oscillate by a pixel at corner drags.
    auto error=static_cast<std::int64_t>(position.cx-bounds.frame.cx)*canvasHeight()-static_cast<std::int64_t>(position.cy-bounds.frame.cy)*canvasWidth();
    if(std::abs(error)<=std::max(canvasWidth(),canvasHeight()) && fromWidth>=bounds.minimum && fromHeight>=bounds.minimum && fromWidth<=bounds.maximum && fromHeight<=bounds.maximum) return;
    bool widthChanged=position.cx!=current.right-current.left,heightChanged=position.cy!=current.bottom-current.top;
    bool useWidth=widthChanged && (!heightChanged || std::abs(position.cx-(current.right-current.left))/static_cast<double>(canvasWidth())>=std::abs(position.cy-(current.bottom-current.top))/static_cast<double>(canvasHeight()));
    auto size=proportionalWindowSize(bounds,useWidth ? fromWidth : fromHeight);
    position.cx=size.cx; position.cy=size.cy;
    // Preserve the last complete frame until WM_SIZE presents the replacement.
}
