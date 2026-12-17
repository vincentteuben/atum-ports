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
    // Check physical partial windows and byte-exact copies for all rotations.
    std::vector<uint8_t> wire(bytes),out(bytes);
    for(size_t i=0;i<bytes;++i)wire[i]=uint8_t(i*29u+(i>>8));
    for(int r:{0,90,180,270}){
        const Rect dirty[]={ {0,0,width(r),height(r)}, {1,3,7,9},
                             {uint16_t(width(r)-1),uint16_t(height(r)-1),1,1},
                             {0,17,14,25} };
        for(auto d:dirty){
            Rect a=physical(d,r);
            assert(valid_rect(a,W,H)&&a.x%4==0&&a.w%4==0&&a.y%2==0&&a.h%2==0);
            for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
                auto q=logical(x,y,r);
                if(q.x>=d.x&&q.x<d.x+d.w&&q.y>=d.y&&q.y<d.y+d.h)
                    assert(x>=a.x&&x<a.x+a.w&&y>=a.y&&y<a.y+a.h);
            }
            assert(copy_wire_rect(out.data(),out.size(),wire.data(),wire.size(),a,r));
            for(unsigned y=0;y<a.h;++y)for(unsigned x=0;x<a.w;++x){
                size_t src=index(a.x+x,a.y+y,r)*2,dst=(size_t(y)*a.w+x)*2;
                assert(out[dst]==wire[src]&&out[dst+1]==wire[src+1]);
            }
        }
    }
    const auto joined=merge({1,2,4,5},{3,0,9,10});
    assert(joined.x==1&&joined.y==0&&joined.w==11&&joined.h==10);
    assert(!copy_wire_rect(out.data(),1,wire.data(),wire.size(),{0,0,W,H},0));
    assert(!valid_rect(physical({0,0,0,0},0),W,H));
    Point p{};
    const uint8_t press[]={1,0x81,0x6f,0x01,0xbf};
    assert(decode_touch(press,p)&&p.x==367&&p.y==447);
    const uint8_t release[]={0,0,0,0,0};
    const uint8_t invalid[]={1,0x81,0x70,0,0};
    assert(!decode_touch(release,p)&&!decode_touch(invalid,p));
}
