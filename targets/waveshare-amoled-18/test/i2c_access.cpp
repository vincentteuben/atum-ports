#include "i2c_access.h"
#include <cassert>
#include <cstddef>
using namespace waveshare18;
struct Bus {
    unsigned writes=0, requests=0, reads=0;
    bool stop=false, fail_write=false, fail_end=false, short_read=false;
    void beginTransmission(uint8_t addr) { assert(addr==0x38); }
    size_t write(uint8_t reg) { ++writes; assert(reg==2); return fail_write?0:1; }
    uint8_t endTransmission(bool send_stop) { stop=send_stop; return fail_end?1:0; }
    uint8_t requestFrom(uint8_t addr,uint8_t n) {
        assert(stop&&addr==0x38); ++requests; return short_read?n-1:n;
    }
    int read() { return ++reads; }
};
int main(){
    Bus b; uint8_t data[5]{};
    assert(read_register(b,0x38,2,data,5));
    assert(b.stop&&b.requests==1&&b.reads==5&&data[4]==5);
    b.short_read=true;
    assert(!read_register(b,0x38,2,data,5)&&b.reads==5&&data[4]==5);
    b.fail_end=true;
    assert(!read_register(b,0x38,2,data,5)&&b.requests==2);
    b.fail_end=false; b.fail_write=true;
    assert(!read_register(b,0x38,2,data,5)&&b.requests==2);
    TouchGate gate;
    for(int i=0;i<1000;++i)assert(!gate.should_read(false,false));
    assert(gate.should_read(true,false)); gate.finish(true);
    assert(gate.should_read(false,false)); gate.finish(false);
    assert(!gate.should_read(false,false));
    assert(gate.should_read(false,true)); gate.finish(false);
    assert(!gate.should_read(false,false));
}
