#pragma once
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "meter_core.h"

namespace esphome::doorbell_meter {
class Meter : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_ring(binary_sensor::BinarySensor *s) { ring_ = s; }
  void set_ready(binary_sensor::BinarySensor *s) { ready_ = s; }
  void set_factor(float f) { if (f >= 1.1f && f <= 5.0f) detector_.factor = f; }
  void set_references(float u, float i) { uref_ = u; iref_ = i; }
  void relearn();
  void dump_samples();
  void record_trial();
#define DOORBELL_CHANNEL(id) \
  sensor::Sensor *id##_ = nullptr; \
  void set_##id(sensor::Sensor *s) { id##_ = s; }
  DOORBELL_CHANNEL(fast_peak)
  DOORBELL_CHANNEL(wave_peak)
  DOORBELL_CHANNEL(fast_base)
  DOORBELL_CHANNEL(wave_base)
  DOORBELL_CHANNEL(fast_rate)
  DOORBELL_CHANNEL(wave_rate)
  DOORBELL_CHANNEL(uart_errors)
  DOORBELL_CHANNEL(score)
  DOORBELL_CHANNEL(rings)
  DOORBELL_CHANNEL(voltage)
  DOORBELL_CHANNEL(current)
  DOORBELL_CHANNEL(power)
  DOORBELL_CHANNEL(energy)
  DOORBELL_CHANNEL(frequency)
#undef DOORBELL_CHANNEL

 protected:
  struct Sample { uint32_t us; int32_t raw; uint8_t reg; };
  static constexpr unsigned CAPACITY = 512;
  Sample history_[CAPACITY]{}, dump_[CAPACITY]{};
  unsigned next_{0}, stored_{0}, dumping_{0}, printed_{0};
  uint32_t dump_time_{0};
  struct Window { uint32_t fast, wave; uint16_t ms; uint8_t nf, nw; };
  static constexpr unsigned TRIAL_MS = 15000, WINDOWS = TRIAL_MS / Detector::BIN_MS;
  Window trial_[WINDOWS]{};
  uint32_t trial_start_{0};
  unsigned windows_{0}, logged_{0};
  bool recording_{false}, reporting_{false};
  void collect_window_(uint32_t now);
  void print_trial_(uint32_t now);
  enum class Phase { PROBE, CONFIRM, VERIFY_MODE, VERIFY_CYCLE, RUN };
  Phase phase_{Phase::PROBE};
  Detector detector_{};
  binary_sensor::BinarySensor *ring_{nullptr}, *ready_{nullptr};
  float uref_{0}, iref_{0};
  uint32_t sent_{0}, last_good_{0}, last_fast_{0}, last_packet_{0}, stats_{0};
  uint32_t errors_{0}, fast_n_{0}, wave_n_{0}, mode_read_{0};
  uint32_t wait_from_{0}, wait_ms_{0};
  uint8_t buffer_[23]{}, pending_{0}, probe_index_{0};
  unsigned failures_{0};
  bool armed_{false}, ringing_{false};
  void sync_outputs_();
  void request_(uint8_t reg, uint32_t now);
  void write_reg_(uint8_t reg, uint32_t val);
  void set_speed_(uint32_t baud);
  void error_(uint32_t now);
  void accept_(uint8_t reg, uint32_t now);
  void packet_();
  void report_(uint32_t now);
  void print_chunk_(uint32_t now);
};
}  // namespace esphome::doorbell_meter
