#pragma once

// Pure C++ signal path. All times are unsigned milliseconds, including wraparound.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace esphome::doorbell_meter {
constexpr uint8_t READ = 0x58, WRITE = 0xA8;
constexpr uint8_t WAVE = 0x01, FAST = 0x05, CYCLE = 0x16, MODE = 0x19, LOCK = 0x1D, PACKET = 0xAA;

inline uint32_t le24(const uint8_t *b) {
  return uint32_t(b[0]) | (uint32_t(b[1]) << 8) | (uint32_t(b[2]) << 16);
}
inline int32_t signed_bits(uint32_t value, unsigned bits) {
  const int32_t sign = 1 << (bits - 1);
  return int32_t(value & uint32_t(2 * sign - 1)) - ((value & sign) ? 2 * sign : 0);
}
inline uint8_t checksum(uint8_t sum, const uint8_t *bytes, unsigned n) {
  for (unsigned i = 0; i < n; ++i) sum += bytes[i];
  return uint8_t(~sum);
}
inline bool valid(uint8_t reg, const uint8_t *b, unsigned n) {
  if (reg == PACKET) return n == 23 && b[0] == 0x55 && checksum(READ, b, 22) == b[22];
  return n == 4 && checksum(READ + reg, b, 3) == b[3];
}

struct Peaks {
  uint32_t first{0}, second{0};
  void add(uint32_t v) {
    if (v >= first) { second = first; first = v; }
    else if (v > second) second = v;
  }
};

struct Detector {
  static constexpr uint32_t LEARN_MS = 20000, BIN_MS = 50;
  static constexpr unsigned N = 400;
  float factor{1.35f};
  uint32_t base_f{0}, base_w{0}, started{0}, last_window{0}, last_event{0};
  uint32_t fast_max{0}, wave_max{0}, count{0};
  float max_score{0};
  bool ready{false}, active{false}, latched{false};
  unsigned usable{0}, quiet{0}, missing{0}, nf{0}, nw{0};
  Peaks f{}, w{};
  std::array<uint32_t, N> train_f{}, train_w{};
  void clear_window(uint32_t now) {
    f = {}; w = {}; nf = nw = 0; last_window = now;
  }
  void learn(uint32_t now) {
    started = now; ready = active = latched = false;
    usable = quiet = missing = 0;
    base_f = base_w = fast_max = wave_max = 0; max_score = 0;
    clear_window(now);
  }
  void fast(uint32_t v) { f.add(v); ++nf; fast_max = std::max(fast_max, v); }
  void wave(int32_t v) {
    const uint32_t a = uint32_t(std::abs(v));
    w.add(a); ++nw; wave_max = std::max(wave_max, a);
  }
  bool tick(uint32_t now) {
    if (active && now - last_event >= 1000) active = false;
    const auto age = now - last_window;
    if (age < BIN_MS) return false;
    const bool enough = age < 100 && nf >= 2 && nw >= 3;
    // A single outlier, including a corrupt but plausible reading, must not suffice.
    const auto fv = f.second, wv = w.second;
    clear_window(now);
    if (!enough) {
      if (++missing >= 5 || age >= 300) learn(now);
      return false;
    }
    missing = 0;
    if (!ready) {
      if (usable < N) { train_f[usable] = fv; train_w[usable] = wv; ++usable; }
      if (now - started >= LEARN_MS && usable >= 250) {
        const auto pos = (usable - 1) * 99 / 100;
        std::nth_element(train_f.begin(), train_f.begin() + pos, train_f.begin() + usable);
        std::nth_element(train_w.begin(), train_w.begin() + pos, train_w.begin() + usable);
        base_f = train_f[pos]; base_w = train_w[pos];
        // Don't arm a disconnected or stuck-at-zero channel.
        if (base_f < 4 || base_w < 4) learn(now);
        else ready = true;
      }
      return false;
    }
    const float fr = float(fv) / base_f, wr = float(wv) / base_w;
    // One strong feature and an increase in the other, in the same window.
    const float score = std::min(fr, wr) >= 1.08f ? std::max(fr, wr) : 0.0f;
    max_score = std::max(max_score, score);
    if (fr < 1.08f && wr < 1.08f) {
      if (quiet < 6) ++quiet;
      if (quiet >= 6 && now - last_event >= 1500) latched = false;
    } else quiet = 0;
    if (latched || score < factor) return false;
    latched = active = true;
    last_event = now;
    ++count;
    return true;
  }
};
}  // namespace esphome::doorbell_meter
