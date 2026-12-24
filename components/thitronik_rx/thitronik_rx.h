#pragma once
#include "esphome/core/component.h"
#include "esphome/core/gpio.h"
#include "rx_core.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include <string>
#include <cmath>

namespace esphome { namespace thitronik_rx {
class ThitronikRx : public Component {
 public:
  void set_rx_pin(InternalGPIOPin *pin) { pin_ = pin; }
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
  bool fresh() const { return rx_.fresh(uint64_t(esp_timer_get_time())); }
  uint32_t frames() const { return rx_.frames; }
  uint32_t errors() const { return rx_.symbol_errors; }
  uint32_t rejected() const { return rx_.rejected; }
  uint32_t symbols() const { return rx_.symbols; }
  uint32_t overruns() const { return overrun_events_; }
  // Returns raw candidate status, deliberately not interpreted as physical truth.
  std::string flag_text(unsigned field) const;
  std::string list_text(bool battery) const;
  float reason() const { return fresh() ? float(rx_.status.reason) : NAN; }
  float count() const { return fresh() ? float(rx_.status.count()) : NAN; }
 private:
  struct Edge { uint64_t at; bool level; };
  static constexpr unsigned Q_SIZE = 1024;
  InternalGPIOPin *pin_{nullptr};
  ISRInternalGPIOPin isr_pin_{};
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  Edge queue_[Q_SIZE]{};
  unsigned head_{0}, tail_{0};
  bool overflow_{false};
  uint32_t overrun_events_{0};
  bool have_run_{false}, last_level_{true}, flushed_{false};
  uint64_t last_at_{0};
  thitronik_rx_core::Receiver rx_{};
  static void IRAM_ATTR edge_isr(ThitronikRx *self);
  void consume_(const Edge &edge);
};
}}  // namespace esphome::thitronik_rx
