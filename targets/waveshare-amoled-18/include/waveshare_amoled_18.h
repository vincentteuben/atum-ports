#pragma once
// Waveshare ESP32-S3-Touch-AMOLED-1.8 V1 only (SH8601 + FT3168).
// The panel consumes RGB565 in big-endian byte order. DMA is internal RAM;
// no DMA transaction references PSRAM. See README for vendor provenance.
#include <Arduino.h>
#include <Wire.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <cstring>
#include "amoled_geometry.h"
#include "i2c_access.h"

namespace waveshare18 {
struct ScanoutProfile {
    uint32_t copy_us=0,spi_us=0,bytes_sent=0,stripes=0;
};
class Board {
    static constexpr unsigned max_stripe=16;
    unsigned stripe_=max_stripe;
    ScanoutProfile profile_{};
    spi_device_handle_t spi_=nullptr;
    uint8_t* dma_=nullptr;
    bool bus_=false, ready_=false, touch_=false;
    static constexpr int touch_int=21;
    bool irq_attached_=false, touch_pending_=false;
    portMUX_TYPE touch_irq_mux_=portMUX_INITIALIZER_UNLOCKED;
    TouchGate touch_gate_;
    static void IRAM_ATTR on_touch_irq(void* opaque) {
        auto* self=static_cast<Board*>(opaque);
        portENTER_CRITICAL_ISR(&self->touch_irq_mux_);
        self->touch_pending_=true;
        portEXIT_CRITICAL_ISR(&self->touch_irq_mux_);
    }
    bool take_touch_irq() {
        portENTER_CRITICAL(&touch_irq_mux_);
        const bool pending=touch_pending_;
        touch_pending_=false;
        portEXIT_CRITICAL(&touch_irq_mux_);
        return pending;
    }
    bool read(uint8_t addr,uint8_t reg,uint8_t* data,uint8_t n) {
        return read_register(Wire,addr,reg,data,n);
    }
    bool write(uint8_t addr,uint8_t reg,uint8_t value) {
        Wire.beginTransmission(addr);Wire.write(reg);Wire.write(value);
        return Wire.endTransmission()==0;
    }
    bool command(uint8_t cmd,const uint8_t* data=nullptr,unsigned n=0) {
        if(!spi_||n>4) return false;
        spi_transaction_t t{};
        t.cmd=0x02;t.addr=uint32_t(cmd)<<8;
        t.length=n*8;
        if(n){t.flags=SPI_TRANS_USE_TXDATA;std::memcpy(t.tx_data,data,n);}
        return spi_device_polling_transmit(spi_,&t)==ESP_OK;
    }
    bool value(uint8_t cmd,uint8_t v){return command(cmd,&v,1);}
    bool lines(Rect a) {
        const unsigned endx=a.x+a.w-1,endy=a.y+a.h-1;
        const uint8_t col[]={uint8_t(a.x>>8),uint8_t(a.x),uint8_t(endx>>8),uint8_t(endx)};
        const uint8_t row[]={uint8_t(a.y>>8),uint8_t(a.y),uint8_t(endy>>8),uint8_t(endy)};
        if(!command(0x2a,col,4)||!command(0x2b,row,4)||!command(0x2c)) return false;
        spi_transaction_t t{};
        t.flags=SPI_TRANS_MODE_QIO;t.cmd=0x32;t.addr=0x003c00;
        t.length=unsigned(a.w)*a.h*16;t.tx_buffer=dma_;
        return spi_device_polling_transmit(spi_,&t)==ESP_OK;
    }
public:
    Board()=default;
    Board(const Board&)=delete;
    Board& operator=(const Board&)=delete;
    ~Board(){if(irq_attached_)detachInterrupt(touch_int);if(spi_)spi_bus_remove_device(spi_);if(bus_)spi_bus_free(SPI2_HOST);if(dma_)heap_caps_free(dma_);}
    bool begin(){
        if(ready_)return true;
        if(bus_||spi_||dma_)return false;
        // Keep the speaker amplifier disabled until an audio backend is ready.
        pinMode(46,OUTPUT);digitalWrite(46,LOW);
        if(!Wire.begin(15,14,400000))return false;
        Wire.setTimeOut(20);
        uint8_t out=0,config=0;
        if(!read(0x20,1,&out,1)||!read(0x20,3,&config,1))return false;
        // TCA9554 bit0 LCD_RST, bit1 PWR_EN, bit2 TP_RST. Preserve others.
        if(!write(0x20,1,out&~7u)||!write(0x20,3,config&~7u))return false;
        delay(20);
        if(!write(0x20,1,out|7u))return false;
        delay(150);
        uint8_t status=0;
        touch_=read(0x38,2,&status,1);
        // Reject the V2 controller instead of driving it as an SH8601.
        if(!touch_){Wire.beginTransmission(0x15);if(Wire.endTransmission()==0)return false;}
        if(touch_){
            pinMode(touch_int,INPUT_PULLUP);
            attachInterruptArg(touch_int,on_touch_irq,this,FALLING);
            irq_attached_=true;
        }
        spi_bus_config_t b{};
        b.mosi_io_num=4;b.miso_io_num=5;b.sclk_io_num=11;
        b.quadwp_io_num=6;b.quadhd_io_num=7;
        b.data4_io_num=b.data5_io_num=b.data6_io_num=b.data7_io_num=-1;
        b.max_transfer_sz=W*max_stripe*2;b.flags=SPICOMMON_BUSFLAG_MASTER|SPICOMMON_BUSFLAG_GPIO_PINS;
        if(spi_bus_initialize(SPI2_HOST,&b,SPI_DMA_CH_AUTO)!=ESP_OK)return false;
        bus_=true;
        spi_device_interface_config_t d{};
        d.command_bits=8;d.address_bits=24;d.mode=0;d.clock_speed_hz=40000000;
        d.spics_io_num=12;d.flags=SPI_DEVICE_HALFDUPLEX;d.queue_size=1;
        if(spi_bus_add_device(SPI2_HOST,&d,&spi_)!=ESP_OK)return false;
        dma_=static_cast<uint8_t*>(heap_caps_malloc(W*stripe_*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));
        if(!dma_){stripe_=8;dma_=static_cast<uint8_t*>(heap_caps_malloc(W*stripe_*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));}
        if(!dma_||!command(0x11))return false;
        delay(120);
        ready_=command(0x13)&&command(0x20)&&value(0x3a,0x05)&&command(0x29)&&
               value(0x53,0x28)&&value(0x51,0xd0)&&value(0x59,0);
        delay(10);
        return ready_;
    }
    bool ready()const{return ready_;}
    bool touch_ready()const{return touch_;}
    bool touch(Point& p){
        if(!touch_||!touch_gate_.should_read(take_touch_irq(),digitalRead(touch_int)==LOW))return false;
        uint8_t b[5]{};
        const bool contact=read(0x38,2,b,sizeof(b))&&decode_touch(b,p);
        touch_gate_.finish(contact);
        return contact;
    }
    bool enable_sd(){
        uint8_t out=0,config=0;
        return read(0x20,1,&out,1)&&read(0x20,3,&config,1)&&
               write(0x20,1,out|0x80)&&write(0x20,3,config&0x7f);
    }
    bool brightness(unsigned percent){return ready_&&value(0x51,uint8_t((percent>100?100:percent)*255/100));}
    // Generate stripes directly for SPARK, or copy scanout from RAITH.
    template<class Pixel> bool draw(Pixel pixel){
        if(!ready_)return false;
        for(unsigned y=0;y<H;y+=stripe_){
            const unsigned h=H-y<stripe_?H-y:stripe_;
            for(unsigned row=0;row<h;++row)for(unsigned x=0;x<W;++x){
                const uint16_t c=pixel(x,y+row);
                const size_t i=(size_t(row)*W+x)*2;
                dma_[i]=uint8_t(c>>8);dma_[i+1]=uint8_t(c);
            }
            if(!lines({0,uint16_t(y),W,uint16_t(h)})){ready_=false;return false;}
        }
        return true;
    }
    const ScanoutProfile& profile()const{return profile_;}
    bool present_region(const uint8_t* wire,size_t length,int rotation,Rect logical_damage){
        profile_=ScanoutProfile{};
        if(!ready_||!wire||length!=bytes)return false;
        const Rect region=physical(logical_damage,rotation);
        if(!valid_rect(region,W,H))return false;
        const unsigned end=region.y+region.h;
        for(unsigned y=region.y;y<end;y+=stripe_){
            const unsigned h=end-y<stripe_?end-y:stripe_;
            const Rect a={region.x,uint16_t(y),region.w,uint16_t(h)};
            const uint32_t begin=::micros();
            if(!copy_wire_rect(dma_,size_t(W)*stripe_*2,wire,length,a,rotation))return false;
            const uint32_t copied=::micros();
            if(!lines(a)){ready_=false;return false;}
            const uint32_t sent=::micros();
            profile_.copy_us+=copied-begin;profile_.spi_us+=sent-copied;
            profile_.bytes_sent+=uint32_t(a.w)*a.h*2;++profile_.stripes;
        }
        return true;
    }
    bool present(const uint8_t* wire,size_t length,int rotation=0){
        if(!valid_rotation(rotation))return false;
        return present_region(wire,length,rotation,{0,0,width(rotation),height(rotation)});
    }
};
}
