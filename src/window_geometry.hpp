#pragma once

// Keep the client canvas proportional. Caption and resize borders are outside
// the ratio, and are measured for the destination monitor's DPI.
constexpr DWORD MainWindowStyle=(WS_OVERLAPPEDWINDOW&~(WS_MAXIMIZEBOX|WS_CAPTION))|WS_CLIPCHILDREN;
constexpr DWORD MainWindowExStyle=WS_EX_APPWINDOW|WS_EX_COMPOSITED;
int canvasWidth() { return compactView ? CompactWidth : Width; }
int canvasHeight() { return compactView ? CompactHeight : Height; }
UINT windowDpiOverride=0;
UINT mainWindowDpi(HWND hwnd) {
    if(windowDpiOverride) return windowDpiOverride;
    static auto get=reinterpret_cast<UINT(WINAPI*)(HWND)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));
    UINT dpi=get && hwnd ? get(hwnd) : 0; return dpi ? dpi : 96;
}
int captionHeight(HWND hwnd,UINT dpi=0) { return static_cast<int>(std::lround(32*(dpi ? dpi : mainWindowDpi(hwnd))/96.0)); }
SIZE mainWindowFrame(HWND hwnd,UINT dpi=0) {
    DWORD style=hwnd ? static_cast<DWORD>(GetWindowLongPtrW(hwnd,GWL_STYLE)) : MainWindowStyle;
    DWORD extended=hwnd ? static_cast<DWORD>(GetWindowLongPtrW(hwnd,GWL_EXSTYLE)) : MainWindowExStyle;
    style&=~(WS_MINIMIZE|WS_MAXIMIZE);
    RECT r{0,0,Width,Height};
    static auto adjust=reinterpret_cast<BOOL(WINAPI*)(LPRECT,DWORD,BOOL,DWORD,UINT)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"AdjustWindowRectExForDpi"));
    if(!adjust || !adjust(&r,style,FALSE,extended,dpi ? dpi : mainWindowDpi(hwnd))) AdjustWindowRectEx(&r,style,FALSE,extended);
    return {r.right-r.left-Width,r.bottom-r.top-Height+captionHeight(hwnd,dpi)};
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
    auto bounds=mainWindowBounds(hwnd,&rect); RECT current{}; GetWindowRect(hwnd,&current);
    double width=std::max(1L,rect.right-rect.left-bounds.frame.cx),height=std::max(1L,rect.bottom-rect.top-bounds.frame.cy);
    bool horizontal=edge==WMSZ_LEFT || edge==WMSZ_RIGHT;
    bool vertical=edge==WMSZ_TOP || edge==WMSZ_BOTTOM;
    bool useWidth=horizontal || (!vertical && std::abs((rect.right-rect.left)-(current.right-current.left))/static_cast<double>(canvasWidth())>=std::abs((rect.bottom-rect.top)-(current.bottom-current.top))/static_cast<double>(canvasHeight()));
    auto size=proportionalWindowSize(bounds,useWidth ? width/canvasWidth() : height/canvasHeight());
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
