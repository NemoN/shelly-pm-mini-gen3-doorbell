// Feed the real driver simulated UART frames. Host clock and electrical samples are synthetic.
#include "doorbell_meter.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <cmath>
using namespace esphome::doorbell_meter;
using namespace esphome;
uint32_t clock_us;
static unsigned corrupt=0;
static uint32_t baud, mode_reg, cyc, unlock;
static std::vector<uint8_t> rx;
static uint32_t got_at;
static unsigned press_ms;
static bool silent=false, force_idle=false;
uint32_t millis(){return clock_us/1000;}
uint32_t micros(){return clock_us;}
void delay(unsigned n){clock_us+=1000*n;}
size_t uart::UARTDevice::available(){return clock_us>=got_at?rx.size():0;}
void uart::UARTDevice::discard_available(){rx.clear();}
bool uart::UARTDevice::read_array(uint8_t *p,size_t n){
  if(available()!=n)return false;
  std::copy(rx.begin(),rx.end(),p);rx.clear();return true;
}
void uart::UARTDevice::write_array(const uint8_t *p,size_t n){
  if(parent_->baud!=baud||silent) return;
  if(n==6){
    assert(p[0]==0xa8&&p[5]==checksum(0,p,5));
    const auto value=le24(p+2);
    if(p[1]==LOCK)unlock=value;
    else if(unlock==0x55){
      if(p[1]==CYCLE)cyc=value;
      else if(p[1]==MODE){mode_reg=value;baud=38400;}
      else assert(false);
    }
    return;
  }
  assert(n==2&&p[0]==0x58);
  const uint8_t reg=p[1];
  const unsigned time=millis();
  const bool loud=!force_idle&&time>=press_ms&&time-press_ms<100;
  const int wave=int(1000*(loud?2:1)*std::sin(0.000314159265*clock_us));
  if(reg==PACKET){
    rx.assign(23,0);rx[0]=0x55;rx[16]=0x20;rx[17]=0x4e;
    rx[4]=0x10;rx[5]=0xbe;rx[6]=0x37;
    rx[22]=checksum(READ,rx.data(),22);
  } else {
    assert(reg==MODE||reg==CYCLE||reg==WAVE||reg==FAST);
    uint32_t v=reg==MODE?mode_reg:reg==CYCLE?cyc:reg==FAST?(loud?4000:2000):(wave&0xfffff);
    rx={uint8_t(v),uint8_t(v>>8),uint8_t(v>>16),0};
    rx[3]=checksum(READ+reg,rx.data(),3);
  }
  if(corrupt){--corrupt;rx.back()^=0x40;}
  got_at=clock_us+(2+rx.size())*10000000/baud+75;
}
struct TrialMeter : Meter {
  void check_trial(){
    assert(!recording_ && !reporting_ && windows_>=290 && logged_==windows_);
    unsigned elevated=0;
    for(unsigned i=0;i<windows_;i++){
      if(trial_[i].fast>3000 && trial_[i].wave>1400) elevated++;
    }
    assert(elevated>0);
  }
};
int main(){
 for(unsigned phase=0;phase<=50;phase++){
   clock_us=got_at=0;rx.clear();baud=(phase%2)?38400:9600;
   mode_reg=baud==9600?0x87:0x397;cyc=1;unlock=0;
   press_ms=22500+phase;
   TrialMeter m;
   uart::Driver d;
   binary_sensor::BinarySensor ring,ready;
   m.set_ring(&ring);m.set_ready(&ready);m.parent_=&d;
   m.set_references(15883.34,251065.68);
   sensor::Sensor channels[14];
   m.set_fast_peak(channels+0);m.set_wave_peak(channels+1);
   m.set_fast_base(channels+2);m.set_wave_base(channels+3);
   m.set_fast_rate(channels+4);m.set_wave_rate(channels+5);
   m.set_uart_errors(channels+6);m.set_score(channels+7);
   m.set_rings(channels+8);m.set_voltage(channels+9);m.set_current(channels+10);
   m.set_power(channels+11);m.set_energy(channels+12);m.set_frequency(channels+13);
   m.setup();
   auto step=[&](unsigned ms){for(auto t=millis()+ms;millis()<t;clock_us+=250)m.loop();};
   step(22000);
   assert(ready.state&&!ring.state&&unlock==0&&cyc==0&&baud==38400);
   assert(channels[4].state>65&&channels[5].state>120);
   assert(channels[13].state==50);
   if(phase==0){m.set_factor(4);m.record_trial();step(19000);
     assert(!ring.state && channels[8].state==0);
     m.check_trial();continue;
   }
   step(800);
   assert(ring.state&&channels[8].state==1);
   m.dump_samples();step(1500);
   assert(!ring.state);corrupt=1;step(100);assert(ready.state);
   silent=true;step(500);assert(!ready.state&&!ring.state);
   silent=false;step(25000);assert(ready.state&&!ring.state&&channels[8].state==1);
 }
 puts("PASS 50 synthetic 100 ms presses + subthreshold recording, cold + warm boot, checksum rejection, loss and reconnection");
}
