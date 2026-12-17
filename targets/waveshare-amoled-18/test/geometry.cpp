#include "amoled_geometry.h"
#include <cassert>
#include <vector>
int main(){
    using namespace waveshare18;
    static_assert(bytes==329728,"native framebuffer size");
    for(int r:{0,90,180,270}){
        std::vector<bool> used(pixels);
        for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
            auto p=logical(x,y,r);assert(p.x<width(r)&&p.y<height(r));
            auto i=index(x,y,r);assert(i<pixels&&!used[i]);used[i]=true;
        }
    }
    Point p{};
    const uint8_t press[]={1,0x81,0x6f,0x01,0xbf};
    assert(decode_touch(press,p)&&p.x==367&&p.y==447);
    const uint8_t release[]={0,0,0,0,0};
    const uint8_t invalid[]={1,0x81,0x70,0,0};
    assert(!decode_touch(release,p)&&!decode_touch(invalid,p));
}
