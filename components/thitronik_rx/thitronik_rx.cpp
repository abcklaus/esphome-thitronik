#include "thitronik_rx.h"
#include "esphome/core/log.h"
#include <algorithm>
#include <cmath>

namespace esphome { namespace thitronik_rx {
static const char *const TAG = "thitronik_rx";
void ThitronikRx::setup() {
  if (pin_ == nullptr) { mark_failed(); return; }
  pin_->setup();
  pin_->pin_mode(gpio::FLAG_INPUT);  // Always RX-only; no pull or output drive.
  isr_pin_ = pin_->to_isr();
  pin_->attach_interrupt(&ThitronikRx::edge_isr, this, gpio::INTERRUPT_ANY_EDGE);
}
void IRAM_ATTR ThitronikRx::edge_isr(ThitronikRx *self) {
  const uint64_t now = uint64_t(esp_timer_get_time());
  const bool level = self->isr_pin_.digital_read();
  portENTER_CRITICAL_ISR(&self->mux_);
  const unsigned next = (self->head_ + 1u) & (Q_SIZE - 1u);
  if (next == self->tail_) self->overflow_ = true;
  else {
    self->queue_[self->head_].at = now;
    self->queue_[self->head_].level = level;
    self->head_ = next;
  }
  portEXIT_CRITICAL_ISR(&self->mux_);
}
void ThitronikRx::consume_(const Edge &edge) {
  if (have_run_ && edge.level == last_level_) {
    // Lost transition or duplicate event: do not infer missing data.
    rx_.reset_stream();
    have_run_ = false;
  }
  if (have_run_ && !flushed_ && edge.at >= last_at_) {
    const uint64_t dt = edge.at - last_at_;
    rx_.feed_run(last_level_, uint32_t(std::min<uint64_t>(dt, 32767)), edge.at);
  }
  last_at_ = edge.at; last_level_ = edge.level; have_run_ = true; flushed_ = false;
}
void ThitronikRx::loop() {
  // Bound work per main-loop iteration; no I/O or logging inside the ISR.
  for (unsigned i = 0; i < 1024; ++i) {
    Edge edge{}; bool available = false; bool dropped = false;
    uint64_t now = 0;
    portENTER_CRITICAL(&mux_);
    if (overflow_) {
      tail_ = head_; overflow_ = false; dropped = true;
    } else if (head_ != tail_) {
      edge = queue_[tail_]; tail_ = (tail_ + 1u) & (Q_SIZE - 1u); available = true;
    } else { now = uint64_t(esp_timer_get_time()); }
    portEXIT_CRITICAL(&mux_);
    if (dropped) { ++overrun_events_; rx_.reset_stream(); have_run_ = false; continue; }
    if (available) { consume_(edge); continue; }
    if (have_run_ && !flushed_ && now >= last_at_ && now - last_at_ >= thitronik_rx_core::Receiver::IDLE_US) {
      rx_.feed_run(last_level_, uint32_t(std::min<uint64_t>(now-last_at_, 32767)), now);
      flushed_ = true;
    }
    break;
  }
}
void ThitronikRx::dump_config() {
  ESP_LOGCONFIG(TAG, "Thitronik RX-only diagnostic prototype");
  ESP_LOGCONFIG(TAG, "1200 baud, 9N1 candidate; no TX; no physical-status guarantee");
}
std::string ThitronikRx::flag_text(unsigned field) const {
  if (!fresh()) return "Keine aktuellen Daten";
  bool b;
  const auto &s = rx_.status;
  switch (field) {
    case 0: b=s.alarm; break; case 1: b=s.armed; break; case 2: b=s.locked; break;
    case 3: b=s.ignition; break; case 4: b=s.gas_alarm; break; case 5: b=s.door_open; break;
    default: return "Unbekannt";
  }
  return b ? "1 (unverifiziert)" : "0 (unverifiziert)";
}
std::string ThitronikRx::list_text(bool battery) const {
  if (!fresh()) return "Keine aktuellen Daten";
  std::string out;
  const auto &s = rx_.status;
  for (unsigned i = 0; i < s.count(); ++i) {
    if (i) out += ',';
    out += (battery ? s.bat[i] : s.stat[i]) ? '1' : '0';
  }
  return out.empty() ? "Keine Elemente" : out;
}
}}  // namespace esphome::thitronik_rx
