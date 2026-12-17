#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace waveshare18 {
constexpr uint16_t W=368,H=448;
constexpr size_t pixels=size_t(W)*H, bytes=pixels*2;
struct Point { uint16_t x,y; };
constexpr bool landscape(int rotation) { return rotation==90||rotation==270; }
constexpr uint16_t width(int r) { return landscape(r)?H:W; }
constexpr uint16_t height(int r) { return landscape(r)?W:H; }
constexpr Point logical(uint16_t x,uint16_t y,int r) {
    return r==90?Point{uint16_t(y),uint16_t(W-1-x)}:
           r==180?Point{uint16_t(W-1-x),uint16_t(H-1-y)}:
           r==270?Point{uint16_t(H-1-y),x}:Point{x,y};
}
constexpr size_t index(uint16_t x,uint16_t y,int r) {
    return size_t(logical(x,y,r).y)*width(r)+logical(x,y,r).x;
}
// All rectangles are half-open. Expand the physical panel window to a
// four-pixel horizontal and two-line vertical boundary for DMA alignment.
struct Rect { uint16_t x,y,w,h; };
constexpr bool valid_rotation(int r) { return r==0||r==90||r==180||r==270; }
inline bool valid_rect(Rect a,unsigned w,unsigned h) {
    return a.w&&a.h&&a.x<w&&a.y<h&&a.w<=w-a.x&&a.h<=h-a.y;
}
inline Rect merge(Rect a,Rect b) {
    if(!a.w||!a.h)return b;
    if(!b.w||!b.h)return a;
    unsigned x=a.x<b.x?a.x:b.x,y=a.y<b.y?a.y:b.y;
    unsigned endx=a.x+a.w>b.x+b.w?a.x+a.w:b.x+b.w;
    unsigned endy=a.y+a.h>b.y+b.h?a.y+a.h:b.y+b.h;
    return {uint16_t(x),uint16_t(y),uint16_t(endx-x),uint16_t(endy-y)};
}
inline Rect physical(Rect a,int r) {
    if(!valid_rotation(r)||!valid_rect(a,width(r),height(r)))return {0,0,0,0};
    Rect b=a;
    if(r==90)b={uint16_t(W-a.y-a.h),a.x,a.h,a.w};
    if(r==180)b={uint16_t(W-a.x-a.w),uint16_t(H-a.y-a.h),a.w,a.h};
    if(r==270)b={a.y,uint16_t(H-a.x-a.w),a.h,a.w};
    unsigned endx=(b.x+b.w+3u)&~3u,endy=(b.y+b.h+1u)&~1u;
    b.x=uint16_t(b.x&~3u);b.y=uint16_t(b.y&~1u);
    b.w=uint16_t(endx-b.x);b.h=uint16_t(endy-b.y);
    return b;
}
// Source already contains RAITH's big-endian wire bytes. Native portrait
// uses contiguous memcpy, never reconstructs or swaps individual pixels.
inline bool copy_wire_rect(uint8_t* dst,size_t capacity,const uint8_t* src,size_t length,Rect a,int r) {
    if(!dst||!src||length!=bytes||!valid_rotation(r)||!valid_rect(a,W,H)||capacity<size_t(a.w)*a.h*2)return false;
    const size_t rowbytes=size_t(a.w)*2;
    if(r==0&&a.w==W){
        memcpy(dst,src+size_t(a.y)*W*2,rowbytes*a.h);
    }else if(r==0){
        for(unsigned row=0;row<a.h;++row)
            memcpy(dst+row*rowbytes,src+(size_t(a.y+row)*W+a.x)*2,rowbytes);
    }else{
        for(unsigned row=0;row<a.h;++row)for(unsigned col=0;col<a.w;++col){
            const size_t from=index(a.x+col,a.y+row,r)*2;
            const size_t to=(size_t(row)*a.w+col)*2;
            dst[to]=src[from];dst[to+1]=src[from+1];
        }
    }
    return true;
}
// FT3168: read TD_STATUS followed by P1_XH, XL, YH, YL.
inline bool decode_touch(const uint8_t (&b)[5],Point& p) {
    if ((b[0]&15)==0 || (b[0]&15)>2 || (b[1]>>6)==1 || (b[1]>>6)==3) return false;
    const unsigned x=((b[1]&15)<<8)|b[2],y=((b[3]&15)<<8)|b[4];
    if(x>=W||y>=H) return false;
    p={uint16_t(x),uint16_t(y)};return true;
}
}
