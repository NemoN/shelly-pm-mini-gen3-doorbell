#include "doorbell_meter.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::doorbell_meter {
static const char *const TAG = "doorbell_meter";
// See BL0942 v1.10, sections 1.6, 2.6 and 3.2. Never change gain or anti-creep.
static constexpr uint32_t SPEEDS[] = {9600, 38400, 4800, 19200};
static constexpr uint32_t TARGET_MODE = 0x387 | 0x10;  // 38.4 kBd, abs energy, AC FAST, 50 Hz
static constexpr uint8_t HALF_CYCLE = 0;              // 10 ms at 50 Hz

void Meter::setup() {
  ring_->publish_initial_state(false);
  ready_->publish_initial_state(false);
  rings_->publish_state(0);
  wait_from_ = millis();
  wait_ms_ = 350;
}

void Meter::relearn() {
  recording_ = false;
  detector_.learn(millis());
  sync_outputs_();
  ESP_LOGI(TAG, "Learning the baseline. Leave the doorbell idle for at least 20 seconds.");
}

void Meter::sync_outputs_() {
  if (armed_ != detector_.ready) {
    armed_ = detector_.ready;
    ready_->publish_state(armed_);
    if (armed_) ESP_LOGI(TAG, "Detector ready. FAST=%u WAVE=%u", unsigned(detector_.base_f), unsigned(detector_.base_w));
  }
  if (ringing_ != detector_.active) {
    ringing_ = detector_.active;
    ring_->publish_state(ringing_);
    if (ringing_) rings_->publish_state(detector_.count);
  }
}

void Meter::request_(uint8_t reg, uint32_t now) {
  // At most one outstanding transaction. Single register replies have no header.
  const uint8_t q[] = {READ, reg};
  pending_ = reg;
  sent_ = now;
  write_array(q, sizeof(q));
}

void Meter::write_reg_(uint8_t reg, uint32_t val) {
  uint8_t b[] = {WRITE, reg, uint8_t(val), uint8_t(val >> 8), uint8_t(val >> 16), 0};
  b[5] = checksum(0, b, 5);
  write_array(b, sizeof(b));
  flush();
  delay(1);  // configuration only, never on the sampling path
}

void Meter::set_speed_(uint32_t baud) {
  if (parent_->get_baud_rate() != baud) {
    parent_->set_baud_rate(baud);
    parent_->load_settings(false);
  }
  discard_available();
}

void Meter::error_(uint32_t now) {
  pending_ = 0;
  ++errors_;
  discard_available();
  wait_from_ = now;
  wait_ms_ = 25;  // allow a late response to drain before another request
  if (phase_ != Phase::RUN || ++failures_ >= 4) {
    if (phase_ == Phase::RUN) {
      if (recording_) ESP_LOGW(TAG, "Recording stopped because the UART connection was lost");
      recording_ = false;
      detector_.learn(now);
      sync_outputs_();
      for (auto *s : {power_, current_, voltage_, frequency_, energy_}) s->publish_state(NAN);
    }
    phase_ = Phase::PROBE;
    probe_index_ = (probe_index_ + 1) % 4;
    wait_ms_ = probe_index_ == 0 ? 1500 : 80;
    if (probe_index_ == 0) {
      status_set_warning(LOG_STR("BL0942 not responding"));
      ESP_LOGW(TAG, "BL0942 measurement mode could not be verified");
    }
  }
}

void Meter::packet_() {
  // CF_CNT is a 24-bit hardware counter. Deliberately no persistent billing total.
  const float pref = uref_ * iref_ * 3537.0f / (305978.0f * 73989.0f);
  voltage_->publish_state(le24(buffer_ + 4) / uref_);
  current_->publish_state(1000.0f * le24(buffer_ + 1) / iref_);
  power_->publish_state(signed_bits(le24(buffer_ + 10), 24) / pref);
  energy_->publish_state(le24(buffer_ + 13) * 419430.4f / (3600.0f * pref));
  uint16_t period = uint16_t(buffer_[16]) | (uint16_t(buffer_[17]) << 8);
  frequency_->publish_state(period ? 1000000.0f / period : NAN);
}

void Meter::accept_(uint8_t reg, uint32_t now) {
  const uint32_t val = le24(buffer_);
  switch (phase_) {
    case Phase::PROBE:
      if (val > 1023 || (val & 3) != 3) return error_(now);
      mode_read_ = val;
      phase_ = Phase::CONFIRM;
      return;
    case Phase::CONFIRM:
      if (val != mode_read_) return error_(now);
      // The meter may still be at the fast rate after an ESP-only reboot.
      write_reg_(LOCK, 0x55);
      write_reg_(CYCLE, HALF_CYCLE);
      write_reg_(MODE, TARGET_MODE);
      set_speed_(38400);
      write_reg_(LOCK, 0);
      phase_ = Phase::VERIFY_MODE;
      return;
    case Phase::VERIFY_MODE:
      if (val != TARGET_MODE) return error_(now);
      phase_ = Phase::VERIFY_CYCLE;
      return;
    case Phase::VERIFY_CYCLE:
      if (val != HALF_CYCLE) return error_(now);
      phase_ = Phase::RUN;
      fast_n_ = wave_n_ = failures_ = 0;
      last_good_ = last_packet_ = stats_ = now;
      last_fast_ = now - 10;
      status_clear_warning();
      ESP_LOGI(TAG, "BL0942 running at 38400 baud. MODE and FAST cycle verified.");
      relearn();
      return;
    case Phase::RUN:
      break;
  }
  failures_ = 0;
  last_good_ = now;
  if (reg == PACKET) { packet_(); return; }
  const int32_t raw = reg == FAST ? int32_t(val) : signed_bits(val, 20);
  history_[next_] = {micros(), raw, reg};
  next_ = (next_ + 1) % CAPACITY;
  if (stored_ < CAPACITY) ++stored_;
  if (reg == FAST) { ++fast_n_; detector_.fast(val); }
  else { ++wave_n_; detector_.wave(raw); }
}

void Meter::report_(uint32_t now) {
  const float sec = (now - stats_) / 1000.0f;
  fast_rate_->publish_state(fast_n_ / sec);
  wave_rate_->publish_state(wave_n_ / sec);
  fast_peak_->publish_state(detector_.fast_max);
  wave_peak_->publish_state(detector_.wave_max);
  fast_base_->publish_state(detector_.base_f);
  wave_base_->publish_state(detector_.base_w);
  score_->publish_state(detector_.max_score);
  uart_errors_->publish_state(errors_);
  stats_ = now;
  fast_n_ = wave_n_ = detector_.fast_max = detector_.wave_max = 0;
  detector_.max_score = 0;
}

void Meter::dump_samples() {
  if (recording_ || reporting_ || dumping_ || !stored_) return;
  for (unsigned j = 0; j < stored_; j++)
    dump_[j] = history_[(next_ + CAPACITY - stored_ + j) % CAPACITY];
  dumping_ = stored_;
  printed_ = 0;
  ESP_LOGI(TAG, "Recorded %u samples (elapsed us, F or W, raw value)", dumping_);
}

void Meter::print_chunk_(uint32_t now) {
  if (!dumping_ || now - dump_time_ < 50) return;
  dump_time_ = now;
  char line[230];
  unsigned n = 0;
  for (unsigned j = 0; j < 8 && printed_ < dumping_; ++j, ++printed_) {
    const auto &s = dump_[printed_];
    n += snprintf(line + n, sizeof(line) - n, "%u,%c,%d ", unsigned(s.us - dump_[0].us),
                  s.reg == FAST ? 'F' : 'W', int(s.raw));
  }
  ESP_LOGI(TAG, "RAW %s", line);
  if (printed_ == dumping_) dumping_ = 0;
}

// Include every 50 ms window independently of the threshold. Log only after
// capture, so the diagnostic traffic cannot slow down the trial itself.
void Meter::record_trial() {
  if (phase_ != Phase::RUN || !armed_ || recording_ || reporting_ || dumping_) {
    ESP_LOGW(TAG, "Cannot start a test while the detector is learning or another recording is active");
    return;
  }
  windows_ = logged_ = 0;
  recording_ = true;
  trial_start_ = millis();
  ESP_LOGI(TAG, "Test started. Press the doorbell once within 15 seconds.");
}

void Meter::collect_window_(uint32_t now) {
  const auto elapsed = now - trial_start_;
  if (detector_.last_window - trial_start_ <= elapsed && windows_ < WINDOWS) {
    trial_[windows_++] = {detector_.f.second, detector_.w.second, uint16_t(elapsed),
                          uint8_t(std::min(255u, detector_.nf)), uint8_t(std::min(255u, detector_.nw))};
  }
  if (elapsed >= TRIAL_MS || windows_ == WINDOWS) {
    recording_ = false;
    reporting_ = true;
    ESP_LOGI(TAG, "Test data (end_ms,FAST2,absWAVE2,nF,nW) for %u windows", windows_);
  }
}

void Meter::print_trial_(uint32_t now) {
  if (now - dump_time_ < 50) return;
  dump_time_ = now;
  char line[200]{};
  unsigned n = 0;
  for (unsigned j = 0; j < 5 && logged_ < windows_; ++j, ++logged_) {
    const auto &w = trial_[logged_];
    n += snprintf(line+n, sizeof(line)-n, "%u,%u,%u,%u,%u ", unsigned(w.ms),
                  unsigned(w.fast), unsigned(w.wave), unsigned(w.nf), unsigned(w.nw));
  }
  ESP_LOGI(TAG, "TEST %s", line);
  if (logged_ == windows_) {
    reporting_ = false;
    ESP_LOGI(TAG, "Test complete");
  }
}

void Meter::loop() {
  uint32_t now = millis();
  if (phase_ == Phase::RUN) {
    if (now - last_good_ > 250) {
      failures_ = 4;
      return error_(now);
    }
    if (recording_ && now - detector_.last_window >= Detector::BIN_MS) collect_window_(now);
    if (detector_.tick(now)) {
      ESP_LOGI(TAG, "Doorbell press %u", unsigned(detector_.count));
    }
    sync_outputs_();
    if (now - stats_ >= 5000) report_(now);
    if (recording_ && !armed_) {
      recording_ = false;
      ESP_LOGW(TAG, "Recording stopped because the detector is no longer ready");
    }
    if (reporting_) print_trial_(now);
    else print_chunk_(now);
  }
  if (wait_ms_) {
    if (now - wait_from_ < wait_ms_) return;
    wait_ms_ = 0;
    discard_available();
  }
  if (pending_) {
    const uint8_t len = pending_ == PACKET ? 23 : 4;
    const auto avail = available();
    if (avail < len) {
      if (now - sent_ > 40) error_(now);
      return;
    }
    uint8_t reg = pending_;
    pending_ = 0;
    if (avail != len || now - sent_ > 40 || !read_array(buffer_, len) || !valid(reg, buffer_, len))
      return error_(now);
    accept_(reg, now);
    if (wait_ms_) return;
    now = millis();
  }
  if (phase_ == Phase::PROBE) set_speed_(SPEEDS[probe_index_]);
  if (phase_ != Phase::RUN) return request_(phase_ == Phase::VERIFY_CYCLE ? CYCLE : MODE, now);
  // UART RX wakes ESPHome. No busy loop and no blocking reads.
  if (now - last_fast_ >= 10) {
    last_fast_ = now;
    request_(FAST, now);
  } else if (now - last_packet_ >= 5000) {
    last_packet_ = now;
    request_(PACKET, now);
  } else {
    request_(WAVE, now);
  }
}
}  // namespace esphome::doorbell_meter
