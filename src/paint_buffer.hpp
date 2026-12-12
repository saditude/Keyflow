#pragma once
#include <windows.h>
#include <algorithm>

namespace keyflow {
// Reuse a complete surface so native erase/default-button frames never leak in.
class PaintBuffer {
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr, original_ = nullptr;
    int width_ = 0, height_ = 0;
    unsigned allocations_=0;
public:
    PaintBuffer() = default;
    PaintBuffer(const PaintBuffer&) = delete;
    PaintBuffer& operator=(const PaintBuffer&) = delete;
    ~PaintBuffer() { reset(); }
    unsigned allocations() const { return allocations_; }
    void reset() {
        if(dc_) { if(original_) SelectObject(dc_,original_); if(bitmap_) DeleteObject(bitmap_); DeleteDC(dc_); }
        dc_=nullptr; bitmap_=original_=nullptr; width_=height_=0;
    }
    HDC begin(HDC reference,int width,int height) {
        if(width<=0 || height<=0) return nullptr;
        if(!dc_) dc_=CreateCompatibleDC(reference);
        if(!dc_) return nullptr;
        if(!bitmap_ || width>width_ || height>height_) {
            int nextWidth=std::max(width_,(width+127)/128*128),nextHeight=std::max(height_,(height+127)/128*128);
            HBITMAP next=CreateCompatibleBitmap(reference,nextWidth,nextHeight);
            if(!next) return nullptr;
            HBITMAP previous=static_cast<HBITMAP>(SelectObject(dc_,next));
            if(!original_) original_=previous;
            if(bitmap_) DeleteObject(bitmap_);
            bitmap_=next; width_=nextWidth; height_=nextHeight; ++allocations_;
        }
        return dc_;
    }
    void blit(HDC target,int x,int y,int width,int height) const { BitBlt(target,x,y,width,height,dc_,0,0,SRCCOPY); }
};
}
