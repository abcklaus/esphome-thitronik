#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace thitronik_rx_core {
// Passive RX-only prototype. No transmission, commands, or raw frame export.
struct CandidateStatus {
  bool alarm{}, armed{}, locked{}, ignition{}, gas_alarm{}, door_open{};
  uint8_t reason{}, count_a{}, count_b{};
  std::array<uint8_t, 30> bat{}, stat{};
  uint8_t count() const {
    unsigned n = unsigned(count_a) + unsigned(count_b);
    return uint8_t(n > 30 ? 30 : n);
  }
};
class Receiver {
 public:
  static constexpr uint32_t BIT_US = 833;
  static constexpr uint32_t IDLE_US = 10000;
  static constexpr uint64_t FRESH_US = 5000000;
  static constexpr size_t FRAME_SIZE = 51;
  uint32_t symbols{}, symbol_errors{}, frames{}, rejected{};
  CandidateStatus status{};
  void reset_stream() {
    bit_pos_ = 0; collecting_ = false; word_ = 0;
    used_ = 0; frame_active_ = false; has_frame_ = false;
  }
  bool fresh(uint64_t now) const {
    return has_frame_ && now >= last_frame_ && now - last_frame_ < FRESH_US;
  }
  // Decode a contiguous logic-level duration. Timestamp is local receive time.
  void feed_run(bool high, uint32_t duration_us, uint64_t now) {
    const uint32_t n0 = uint32_t((uint64_t(duration_us) + BIT_US/2) / BIT_US);
    const unsigned n = n0 > 11 ? 11 : n0;
    for (unsigned i = 0; i < n; ++i) {
      if (!collecting_) {
        if (!high) { collecting_ = true; bit_pos_ = 0; word_ = 0; }
      } else if (bit_pos_ < 9) {
        if (high) word_ |= uint16_t(1u << bit_pos_);
        ++bit_pos_;
      } else {
        collecting_ = false;
        if (high) { ++symbols; accept_symbol(word_, now); }
        else { ++symbol_errors; used_ = 0; frame_active_ = false; has_frame_ = false; }
      }
    }
  }
 private:
  bool collecting_{false}, frame_active_{false}, has_frame_{false};
  uint8_t bit_pos_{0};
  uint16_t word_{0};
  size_t used_{0};
  uint64_t last_frame_{0};
  std::array<uint8_t, FRAME_SIZE> frame_{};
  void accept_symbol(uint16_t word, uint64_t now) {
    // The marker restarts collection. No marker generation or TX path exists.
    if ((word & 0x100u) == 0) { used_ = 0; frame_active_ = true; }
    if (!frame_active_) return;
    frame_[used_++] = uint8_t(word);
    if (used_ != FRAME_SIZE) return;
    used_ = 0; frame_active_ = false;
    for (size_t i = 0; i < 21; ++i) {
      if (i != 18 && (frame_[i] & 0xc0u) == 0xc0u) {
        ++rejected; has_frame_ = false; return;
      }
    }
    decode_candidate();
    ++frames; last_frame_ = now; has_frame_ = true;
  }
  void decode_candidate() {
    // Static alignment of Connection Node and Brain status offsets.
    // Semantic polarity and physical compatibility require separate validation.
    status.alarm = (frame_[16] >> 5) & 1u;
    status.armed = (frame_[16] >> 2) & 1u;
    status.locked = (frame_[16] >> 3) & 1u;
    status.ignition = (frame_[17] >> 5) & 1u;
    status.gas_alarm = (frame_[17] >> 1) & 1u;
    status.door_open = frame_[17] & 1u;
    status.reason = frame_[18];
    status.count_a = frame_[19]; status.count_b = frame_[20];
    for (size_t i = 0; i < 15; ++i) {
      status.bat[2*i] = (frame_[i] >> 1) & 1u;
      status.stat[2*i] = frame_[i] & 1u;
      status.bat[2*i+1] = (frame_[i] >> 5) & 1u;
      status.stat[2*i+1] = (frame_[i] >> 4) & 1u;
    }
  }
};
}  // namespace thitronik_rx_core
