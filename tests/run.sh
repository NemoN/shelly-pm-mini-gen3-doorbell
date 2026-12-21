#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
src=components/doorbell_meter
cxx=${CXX:-c++}
"$cxx" -std=c++17 -Wall -Wextra -Werror -I"$src" tests/test.cpp -o "$tmp/core"
"$tmp/core"
for h in core/component core/hal core/log components/sensor/sensor components/binary_sensor/binary_sensor components/uart/uart;do
  mkdir -p "$tmp/esphome/$(dirname "$h")"
  echo '#include "stub.h"' > "$tmp/esphome/$h.h"
done
cat > "$tmp/stub.h" <<'STUB'
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
uint32_t millis();
uint32_t micros();
void delay(unsigned);
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define LOG_STR(x) x
namespace esphome {
namespace setup_priority { constexpr float DATA=600; }
struct Component {
 virtual ~Component()=default;
 virtual void setup()=0;virtual void loop()=0;virtual float get_setup_priority() const=0;
 void status_set_warning(const char*){}void status_clear_warning(){}
};
namespace sensor { struct Sensor {float state{};void publish_state(float f){state=f;}}; }
namespace binary_sensor {struct BinarySensor {
 bool state{};void publish_state(bool f){state=f;}void publish_initial_state(bool f){state=f;}
};}
namespace uart {
struct Driver {
 unsigned baud{9600};unsigned get_baud_rate(){return baud;}void set_baud_rate(unsigned b){baud=b;}void load_settings(bool){}
};
struct UARTDevice {
 Driver* parent_{};size_t available();bool read_array(uint8_t*,size_t);void discard_available();
 void write_array(const uint8_t*,size_t);void flush(){}
};
}
}
STUB
"$cxx" -std=c++17 -O1 -Wall -Wextra -Wno-unused-variable -I"$src" -I"$tmp" tests/test_driver.cpp "$src/doorbell_meter.cpp" -o "$tmp/driver"
"$tmp/driver"
