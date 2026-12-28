#pragma once

#include "e1_protocol.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"

namespace esphome {
namespace dish_sniffer {

class DishSnifferComponent : public Component {
 public:
  void set_uart_sm(uart::UARTComponent *uart_sm) { this->uart_sm_ = uart_sm; }
  void set_uart_ms(uart::UARTComponent *uart_ms) { this->uart_ms_ = uart_ms; }

  // Numeric sensors
  void set_progress_sensor(sensor::Sensor *s) { this->progress_sensor_ = s; }
  void set_elapsed_minutes_sensor(sensor::Sensor *s) { this->elapsed_minutes_sensor_ = s; }
  void set_remaining_minutes_sensor(sensor::Sensor *s) { this->remaining_minutes_sensor_ = s; }
  void set_delay_minutes_sensor(sensor::Sensor *s) { this->delay_minutes_sensor_ = s; }
  void set_total_energy_wh_sensor(sensor::Sensor *s) { this->total_energy_wh_sensor_ = s; }
  void set_total_energy_kwh_sensor(sensor::Sensor *s) { this->total_energy_kwh_sensor_ = s; }
  void set_last_cycle_energy_wh_sensor(sensor::Sensor *s) { this->last_cycle_energy_wh_sensor_ = s; }
  void set_last_cycle_inlet_temp_sensor(sensor::Sensor *s) { this->last_cycle_inlet_temp_sensor_ = s; }
  void set_last_cycle_wash_temp_sensor(sensor::Sensor *s) { this->last_cycle_wash_temp_sensor_ = s; }
  void set_last_cycle_rinse_temp_sensor(sensor::Sensor *s) { this->last_cycle_rinse_temp_sensor_ = s; }
  void set_total_washes_sensor(sensor::Sensor *s) { this->total_washes_sensor_ = s; }
  void set_frames_total_sensor(sensor::Sensor *s) { this->frames_total_sensor_ = s; }
  void set_frames_sm_sensor(sensor::Sensor *s) { this->frames_sm_sensor_ = s; }
  void set_frames_ms_sensor(sensor::Sensor *s) { this->frames_ms_sensor_ = s; }

  // Binary sensors
  void set_remote_armed_binary_sensor(binary_sensor::BinarySensor *s) { this->remote_armed_binary_sensor_ = s; }
  void set_door_open_binary_sensor(binary_sensor::BinarySensor *s) { this->door_open_binary_sensor_ = s; }
  void set_booster_binary_sensor(binary_sensor::BinarySensor *s) { this->booster_binary_sensor_ = s; }
  void set_igiene_binary_sensor(binary_sensor::BinarySensor *s) { this->igiene_binary_sensor_ = s; }
  void set_auto_door_release_binary_sensor(binary_sensor::BinarySensor *s) {
    this->auto_door_release_binary_sensor_ = s;
  }
  void set_rinse_aid_low_binary_sensor(binary_sensor::BinarySensor *s) { this->rinse_aid_low_binary_sensor_ = s; }

  // Text sensors
  void set_state_text_sensor(text_sensor::TextSensor *s) { this->state_text_sensor_ = s; }
  void set_program_text_sensor(text_sensor::TextSensor *s) { this->program_text_sensor_ = s; }
  void set_phase_text_sensor(text_sensor::TextSensor *s) { this->phase_text_sensor_ = s; }
  void set_baskets_text_sensor(text_sensor::TextSensor *s) { this->baskets_text_sensor_ = s; }
  void set_door_state_text_sensor(text_sensor::TextSensor *s) { this->door_state_text_sensor_ = s; }

  void setup() override;
  void loop() override;
  void dump_config() override;

 protected:
  void read_uart(::dish_sniffer::Direction dir, uart::UARTComponent *uart_comp);
  void publish_updates();

  uart::UARTComponent *uart_sm_{nullptr};
  uart::UARTComponent *uart_ms_{nullptr};

  ::dish_sniffer::E1Decoder decoder_{};

  sensor::Sensor *progress_sensor_{nullptr};
  sensor::Sensor *elapsed_minutes_sensor_{nullptr};
  sensor::Sensor *remaining_minutes_sensor_{nullptr};
  sensor::Sensor *delay_minutes_sensor_{nullptr};
  sensor::Sensor *total_energy_wh_sensor_{nullptr};
  sensor::Sensor *total_energy_kwh_sensor_{nullptr};
  sensor::Sensor *last_cycle_energy_wh_sensor_{nullptr};
  sensor::Sensor *last_cycle_inlet_temp_sensor_{nullptr};
  sensor::Sensor *last_cycle_wash_temp_sensor_{nullptr};
  sensor::Sensor *last_cycle_rinse_temp_sensor_{nullptr};
  sensor::Sensor *total_washes_sensor_{nullptr};
  sensor::Sensor *frames_total_sensor_{nullptr};
  sensor::Sensor *frames_sm_sensor_{nullptr};
  sensor::Sensor *frames_ms_sensor_{nullptr};

  binary_sensor::BinarySensor *remote_armed_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *door_open_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *booster_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *igiene_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *auto_door_release_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *rinse_aid_low_binary_sensor_{nullptr};

  text_sensor::TextSensor *state_text_sensor_{nullptr};
  text_sensor::TextSensor *program_text_sensor_{nullptr};
  text_sensor::TextSensor *phase_text_sensor_{nullptr};
  text_sensor::TextSensor *baskets_text_sensor_{nullptr};
  text_sensor::TextSensor *door_state_text_sensor_{nullptr};

  uint32_t last_published_frames_{0};
};

}  // namespace dish_sniffer
}  // namespace esphome
