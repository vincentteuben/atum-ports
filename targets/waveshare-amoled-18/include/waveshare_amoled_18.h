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

namespace waveshare18 {
class Board {
    static constexpr int stripe=8;
    spi_device_handle_t spi_=nullptr;
    uint8_t* dma_=nullptr;
    bool bus_=false, ready_=false, touch_=false;
    bool read(uint8_t addr,uint8_t reg,uint8_t* data,uint8_t n) {
        Wire.beginTransmission(addr);Wire.write(reg);
        if(Wire.endTransmission(false)!=0||Wire.requestFrom(addr,n)!=n) return false;
        for(uint8_t i=0;i<n;++i) data[i]=uint8_t(Wire.read());
        return true;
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
    bool lines(unsigned y,unsigned h) {
        const uint8_t col[]={0,0,uint8_t((W-1)>>8),uint8_t(W-1)};
        const auto end=y+h-1;
        const uint8_t row[]={uint8_t(y>>8),uint8_t(y),uint8_t(end>>8),uint8_t(end)};
        if(!command(0x2a,col,4)||!command(0x2b,row,4)||!command(0x2c)) return false;
        spi_transaction_t t{};
        t.flags=SPI_TRANS_MODE_QIO;t.cmd=0x32;t.addr=0x003c00;
        t.length=W*h*16;t.tx_buffer=dma_;
        return spi_device_polling_transmit(spi_,&t)==ESP_OK;
    }
public:
    Board()=default;
    Board(const Board&)=delete;
    Board& operator=(const Board&)=delete;
    ~Board(){if(spi_)spi_bus_remove_device(spi_);if(bus_)spi_bus_free(SPI2_HOST);if(dma_)heap_caps_free(dma_);}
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
        spi_bus_config_t b{};
        b.mosi_io_num=4;b.miso_io_num=5;b.sclk_io_num=11;
        b.quadwp_io_num=6;b.quadhd_io_num=7;
        b.data4_io_num=b.data5_io_num=b.data6_io_num=b.data7_io_num=-1;
        b.max_transfer_sz=W*stripe*2;b.flags=SPICOMMON_BUSFLAG_MASTER|SPICOMMON_BUSFLAG_GPIO_PINS;
        if(spi_bus_initialize(SPI2_HOST,&b,SPI_DMA_CH_AUTO)!=ESP_OK)return false;
        bus_=true;
        spi_device_interface_config_t d{};
        d.command_bits=8;d.address_bits=24;d.mode=0;d.clock_speed_hz=40000000;
        d.spics_io_num=12;d.flags=SPI_DEVICE_HALFDUPLEX;d.queue_size=1;
        if(spi_bus_add_device(SPI2_HOST,&d,&spi_)!=ESP_OK)return false;
        dma_=static_cast<uint8_t*>(heap_caps_malloc(W*stripe*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));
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
        uint8_t b[5]{};
        return touch_&&read(0x38,2,b,sizeof(b))&&decode_touch(b,p);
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
        for(unsigned y=0;y<H;y+=stripe){
            const unsigned h=H-y<stripe?H-y:stripe;
            for(unsigned row=0;row<h;++row)for(unsigned x=0;x<W;++x){
                const uint16_t c=pixel(x,y+row);
                const size_t i=(size_t(row)*W+x)*2;
                dma_[i]=uint8_t(c>>8);dma_[i+1]=uint8_t(c);
            }
            if(!lines(y,h)){ready_=false;return false;}
        }
        return true;
    }
    bool present(const uint8_t* wire,size_t length,int rotation=0){
        if(!wire||length!=bytes||(rotation!=0&&rotation!=90&&rotation!=180&&rotation!=270))return false;
        return draw([&](unsigned x,unsigned y){
            const size_t i=index(x,y,rotation)*2;
            return uint16_t(uint16_t(wire[i])<<8|wire[i+1]);
        });
    }
};
}
