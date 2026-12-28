#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace dish_sniffer {

enum class Direction : uint8_t {
  BoardToModule = 0,  // Yellow wire (SM)
  ModuleToBoard = 1,  // Black wire (MS)
};

enum class DoorState : int8_t {
  Unknown = -1,
  Closed = 0,
  Open = 1,
  LockedWashing = 2,
  AutoOpenDrying = 3,
};

struct E1Status {
  bool valid{false};
  uint8_t raw_state{0};
  uint8_t progress_pct{0};
  uint16_t elapsed_min{0};
  uint16_t remaining_min{0};
  bool remote_armed{false};
  uint16_t delay_min{0};
  uint8_t raw_phase{0};
  uint8_t raw_program{0};
  uint8_t raw_baskets{0};
  bool booster{false};
  bool igiene{false};
  bool auto_door_release{false};

  std::string state_name() const;
  std::string program_name() const;
  std::string phase_name() const;
  std::string baskets_name() const;
};

struct E1CycleReport {
  bool valid{false};
  bool has_total_washes{false};
  uint32_t total_washes{0};
  bool has_rinse_aid_low{false};
  bool rinse_aid_low{false};
  bool has_inlet_temp{false};
  float inlet_temp_c{0.0f};
  bool has_wash_temp{false};
  float wash_temp_c{0.0f};
  bool has_rinse_temp{false};
  float rinse_temp_c{0.0f};
  bool has_cycle_energy{false};
  uint32_t cycle_energy_wh{0};
};

class E1Decoder {
 public:
  static constexpr size_t kMinFrameLen = 11;
  static constexpr size_t kMaxFrameLen = 256;
  static constexpr size_t kMaxReportLen = 160;
  static constexpr size_t kRxBufSize = 512;

  static uint8_t compute_checksum(const uint8_t *frame, size_t len);
  static bool validate_frame(const uint8_t *frame, size_t len);

  bool decode_frame(Direction dir, const uint8_t *frame, size_t len);
  size_t feed_bytes(Direction dir, const uint8_t *data, size_t len);

  const E1Status &status() const { return status_; }
  DoorState door_state() const { return door_state_; }
  bool is_door_open() const {
    return door_state_ == DoorState::Open || door_state_ == DoorState::AutoOpenDrying;
  }
  std::string door_state_name() const;

  bool has_total_energy() const { return has_total_energy_; }
  uint32_t total_energy_wh() const { return total_energy_wh_; }

  const E1CycleReport &cycle_report() const { return cycle_report_; }

  uint32_t frames_sm() const { return frames_sm_; }
  uint32_t frames_ms() const { return frames_ms_; }
  uint32_t total_frames() const { return frames_sm_ + frames_ms_; }

 private:
  void handle_status(const uint8_t *body);
  void handle_door_event(const uint8_t *body);
  void handle_counters(const uint8_t *body, size_t body_len);
  void handle_report_part(const uint8_t *body, size_t body_len);
  void finalize_report();

  E1Status status_{};
  DoorState door_state_{DoorState::Unknown};
  bool has_total_energy_{false};
  uint32_t total_energy_wh_{0};
  E1CycleReport cycle_report_{};

  uint32_t frames_sm_{0};
  uint32_t frames_ms_{0};

  std::array<uint8_t, kMaxReportLen> report_buf_{};
  size_t report_len_{0};

  std::array<std::array<uint8_t, kRxBufSize>, 2> rx_buf_{};
  std::array<size_t, 2> rx_len_{0, 0};
};

}  // namespace dish_sniffer
