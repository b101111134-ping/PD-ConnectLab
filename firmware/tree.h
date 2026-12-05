#pragma once
#include <Arduino.h>
#include <soc/gpio_reg.h>
#include <soc/soc.h>
// Classic ESP32 only: eight WS2812 pixels need a bounded ~240us waveform.
// Avoid RMT waits in Wokwi; unchanged frames never transmit. Real hardware
// still needs separate timing/electrical validation.
class RgbTree {
 uint32_t colors_[8]={},sent_[8]={};
 bool initial_=true;
 portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
 uint32_t tick_=100,zero_=32,one_=64;
public:
 void begin(){pinMode(13,OUTPUT);digitalWrite(13,LOW);uint32_t mhz=getCpuFrequencyMhz();tick_=mhz*125/100;zero_=mhz*4/10;one_=mhz*8/10;}
 static uint32_t Color(uint8_t r,uint8_t g,uint8_t b){return (uint32_t(r)<<16)|(uint32_t(g)<<8)|b;}
 void clear(){for(auto& c:colors_)c=0;}
 void setPixelColor(uint8_t i,uint32_t c){if(i<8)colors_[i]=c;}
 bool show(){
  bool changed=initial_;for(uint8_t i=0;i<8;i++)if(colors_[i]!=sent_[i])changed=true;
  if(!changed)return true;
  portENTER_CRITICAL(&mux_);
  for(auto rgb:colors_){uint8_t bytes[]={uint8_t(rgb>>8),uint8_t(rgb>>16),uint8_t(rgb)};
   for(auto value:bytes)for(int bit=7;bit>=0;--bit){
    const uint32_t high=(value&(1u<<bit))?one_:zero_;
    const uint32_t start=ESP.getCycleCount();REG_WRITE(GPIO_OUT_W1TS_REG,1u<<13);
    while(uint32_t(ESP.getCycleCount()-start)<high){}
    REG_WRITE(GPIO_OUT_W1TC_REG,1u<<13);
    while(uint32_t(ESP.getCycleCount()-start)<tick_){}
   }
  }
  portEXIT_CRITICAL(&mux_);
  for(uint8_t i=0;i<8;i++)sent_[i]=colors_[i];initial_=false;
  // The 100ms render cadence supplies the LOW reset interval.
  return true;
 }
};
