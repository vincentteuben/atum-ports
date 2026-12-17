#pragma once
#include <stdint.h>
#include <stddef.h>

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
    const auto p=logical(x,y,r); return size_t(p.y)*width(r)+p.x;
}
// FT3168: read TD_STATUS followed by P1_XH, XL, YH, YL.
inline bool decode_touch(const uint8_t (&b)[5],Point& p) {
    if ((b[0]&15)==0 || (b[0]&15)>2 || (b[1]>>6)==1 || (b[1]>>6)==3) return false;
    const unsigned x=((b[1]&15)<<8)|b[2],y=((b[3]&15)<<8)|b[4];
    if(x>=W||y>=H) return false;
    p={uint16_t(x),uint16_t(y)};return true;
}
}
