#include "meter_core.h"
#include <cassert>
#include <cstdio>
using namespace esphome::doorbell_meter;

static void frames() {
  const uint8_t mode[] = {0x87,0,0,0x07}; // ~(58+19+87) == 07
  assert(valid(MODE, mode, 4));
  assert(!valid(FAST, mode, 4));
  assert(!valid(MODE, mode, 3));
  assert(signed_bits(0x80000,20) == -524288);
  assert(signed_bits(0x7FFFF,20) == 524287);
  assert(signed_bits(0x0FFFFF,20) == -1);
  assert(signed_bits(0xFFFFFF,24) == -1);
  assert(signed_bits(0x800000,24) == -8388608);
  uint8_t p[23]={0x55};p[22]=0x52;
  assert(valid(PACKET,p,23));p[5]^=1;assert(!valid(PACKET,p,23));
  assert(!valid(PACKET,p,22));
}
static void signal() {
  Detector d;
  uint32_t t=0xffffd000U;  // test millis rollover during training
  d.learn(t);
  auto bin=[&](int f,int w){
    for(int j=0;j<4;j++) d.fast(f);
    for(int j=0;j<14;j++) d.wave(j%2?-w:w);
    return d.tick(t+=50);
  };
  for(int j=0;j<399;j++)assert(!bin(100,300));
  assert(!d.ready);
  assert(!bin(100,300)&&d.ready);
  assert(!bin(100,300));
  d.fast(8000);d.wave(-17000);
  assert(!bin(100,300));
  assert(!bin(180,300));assert(!bin(100,600));
  assert(bin(200,510)&&d.active);
  for(int j=0;j<60;j++) assert(!bin(200,510));
  assert(d.count==1&&!d.active);
  for(int j=0;j<8;j++) assert(!bin(99,280));
  assert(bin(114,580));
  assert(d.count==2);
  for(int j=0;j<5;j++) d.tick(t+=50);
  assert(!d.ready&&!d.active);
  for(int j=0;j<405;j++) assert(!bin(0,0));
  assert(!d.ready);
  d.learn(t);
  for(int j=0;j<400;j++) assert(!bin(100,300));
  assert(d.ready&&d.count==2);
}
int main(){frames();signal();puts("PASS protocol, signed values, learning, spike, coincidence, held press, rearm, loss, zero, wrap");}
