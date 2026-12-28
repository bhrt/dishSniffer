#include "dish_sniffer.h"
#include "esphome/core/log.h"

namespace esphome {
namespace dish_sniffer {

static const char *const TAG = "dish_sniffer";

namespace {

void publish_sensor_if_changed(sensor::Sensor *s, float value) {
  if (s != nullptr && (!s->has_state() || s->raw_state != value)) {
    s->publish_state(value);
  }
}

void publish_binary_if_changed(binary_sensor::BinarySensor *s, bool value) {
  if (s != nullptr && (!s->has_state() || s->state != value)) {
    s->publish_state(value);
  }
}

void publish_text_if_changed(text_sensor::TextSensor *s, const std::string &value) {
  if (s != nullptr && (!s->has_state() || s->raw_state != value)) {
    s->publish_state(value);
  }
}

}  // namespace

void DishSnifferComponent::setup() {
  ESP_LOGCONFIG(TAG, "Setting up DishSniffer (read-only E1 bus monitor)...");
}

void DishSnifferComponent::loop() {
  this->read_uart(::dish_sniffer::Direction::BoardToModule, this->uart_sm_);
  if (this->uart_ms_ != nullptr) {
    this->read_uart(::dish_sniffer::Direction::ModuleToBoard, this->uart_ms_);
  }

  if (this->decoder_.total_frames() != this->last_published_frames_) {
    this->last_published_frames_ = this->decoder_.total_frames();
    this->publish_updates();
  }
}

void DishSnifferComponent::read_uart(::dish_sniffer::Direction dir, uart::UARTComponent *uart_comp) {
  if (uart_comp == nullptr) {
    return;
  }
  uint8_t buf[64];
  size_t avail = uart_comp->available();
  while (avail > 0) {
    size_t to_read = avail > sizeof(buf) ? sizeof(buf) : avail;
    if (!uart_comp->read_array(buf, to_read)) {
      break;
    }
    this->decoder_.feed_bytes(dir, buf, to_read);
    avail = uart_comp->available();
  }
}

void DishSnifferComponent::publish_updates() {
  publish_sensor_if_changed(this->frames_total_sensor_, static_cast<float>(this->decoder_.total_frames()));
  publish_sensor_if_changed(this->frames_sm_sensor_, static_cast<float>(this->decoder_.frames_sm()));
  publish_sensor_if_changed(this->frames_ms_sensor_, static_cast<float>(this->decoder_.frames_ms()));

  const auto &st = this->decoder_.status();
  if (st.valid) {
    publish_sensor_if_changed(this->progress_sensor_, static_cast<float>(st.progress_pct));
    publish_sensor_if_changed(this->elapsed_minutes_sensor_, static_cast<float>(st.elapsed_min));
    publish_sensor_if_changed(this->remaining_minutes_sensor_, static_cast<float>(st.remaining_min));
    publish_sensor_if_changed(this->delay_minutes_sensor_, static_cast<float>(st.delay_min));

    publish_binary_if_changed(this->remote_armed_binary_sensor_, st.remote_armed);
    publish_binary_if_changed(this->booster_binary_sensor_, st.booster);
    publish_binary_if_changed(this->igiene_binary_sensor_, st.igiene);
    publish_binary_if_changed(this->auto_door_release_binary_sensor_, st.auto_door_release);

    publish_text_if_changed(this->state_text_sensor_, st.state_name());
    publish_text_if_changed(this->program_text_sensor_, st.program_name());
    publish_text_if_changed(this->phase_text_sensor_, st.phase_name());
    publish_text_if_changed(this->baskets_text_sensor_, st.baskets_name());
  }

  if (this->decoder_.door_state() != ::dish_sniffer::DoorState::Unknown) {
    publish_binary_if_changed(this->door_open_binary_sensor_, this->decoder_.is_door_open());
    publish_text_if_changed(this->door_state_text_sensor_, this->decoder_.door_state_name());
  }

  if (this->decoder_.has_total_energy()) {
    const uint32_t wh = this->decoder_.total_energy_wh();
    publish_sensor_if_changed(this->total_energy_wh_sensor_, static_cast<float>(wh));
    publish_sensor_if_changed(this->total_energy_kwh_sensor_, static_cast<float>(wh) / 1000.0f);
  }

  const auto &rep = this->decoder_.cycle_report();
  if (rep.valid) {
    if (rep.has_cycle_energy) {
      publish_sensor_if_changed(this->last_cycle_energy_wh_sensor_, static_cast<float>(rep.cycle_energy_wh));
    }
    if (rep.has_inlet_temp) {
      publish_sensor_if_changed(this->last_cycle_inlet_temp_sensor_, rep.inlet_temp_c);
    }
    if (rep.has_wash_temp) {
      publish_sensor_if_changed(this->last_cycle_wash_temp_sensor_, rep.wash_temp_c);
    }
    if (rep.has_rinse_temp) {
      publish_sensor_if_changed(this->last_cycle_rinse_temp_sensor_, rep.rinse_temp_c);
    }
    if (rep.has_total_washes) {
      publish_sensor_if_changed(this->total_washes_sensor_, static_cast<float>(rep.total_washes));
    }
    if (rep.has_rinse_aid_low) {
      publish_binary_if_changed(this->rinse_aid_low_binary_sensor_, rep.rinse_aid_low);
    }
  }
}

void DishSnifferComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "DishSniffer:");
  ESP_LOGCONFIG(TAG, "  UART SM (board->module): %s", this->uart_sm_ != nullptr ? "configured" : "missing");
  ESP_LOGCONFIG(TAG, "  UART MS (module->board): %s", this->uart_ms_ != nullptr ? "configured" : "disabled");
}

}  // namespace dish_sniffer
}  // namespace esphome
