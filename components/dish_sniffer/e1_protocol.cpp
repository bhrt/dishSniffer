#include "e1_protocol.h"

#include <cstdio>
#include <cstring>

namespace dish_sniffer {

namespace {

std::string format_hex_fallback(const char *prefix, uint8_t code) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%s %02X", prefix, code);
  return std::string(buf);
}

}  // namespace

std::string E1Status::state_name() const {
  if (raw_state == 0x02 && raw_phase == 0x06) {
    return "Partenza ritardata";
  }
  switch (raw_state) {
    case 0x01:
      return "Ferma";
    case 0x02:
      return "In funzione";
    case 0x03:
      return "In pausa";
    default:
      return format_hex_fallback("stato", raw_state);
  }
}

std::string E1Status::program_name() const {
  switch (raw_program) {
    case 0x01:
      return "Auto 45-65°";
    case 0x02:
      return "Intensivo 65°";
    case 0x04:
      return "Eco 50°";
    case 0x05:
      return "Delicato 40°";
    case 0x08:
      return "Prelavaggio";
    case 0x09:
      return "Express 60°";
    case 0x0D:
      return "Extra silenzioso";
    case 0x10:
      return "Pulizia vasca";
    default:
      return format_hex_fallback("codice", raw_program);
  }
}

std::string E1Status::phase_name() const {
  switch (raw_phase) {
    case 0x00:
      return "Nessuna";
    case 0x01:
      return "Prelavaggio";
    case 0x02:
      return "Lavaggio";
    case 0x03:
      return "Risciacquo";
    case 0x04:
      return "Asciugatura";
    case 0x05:
      return "Fine";
    case 0x06:
      return "In attesa (partenza ritardata)";
    case 0x07:
      return "Scarico";
    default:
      return format_hex_fallback("fase", raw_phase);
  }
}

std::string E1Status::baskets_name() const {
  switch (raw_baskets) {
    case 0x01:
      return "Entrambi";
    case 0x04:
      return "Solo inferiore";
    case 0x02:
      return "Solo superiore?";
    default:
      return format_hex_fallback("codice", raw_baskets);
  }
}

uint8_t E1Decoder::compute_checksum(const uint8_t *frame, size_t len) {
  if (frame == nullptr || len < kMinFrameLen) {
    return 0;
  }
  uint8_t sum = 0;
  for (size_t i = 1; i + 1 < len; ++i) {
    sum = static_cast<uint8_t>(sum + frame[i]);
  }
  return static_cast<uint8_t>(~sum + 1);
}

bool E1Decoder::validate_frame(const uint8_t *frame, size_t len) {
  if (frame == nullptr || len < kMinFrameLen || len > kMaxFrameLen) {
    return false;
  }
  if (frame[0] != 0xAA) {
    return false;
  }
  const size_t expected_len = static_cast<size_t>(frame[1]) + 1;
  if (expected_len != len) {
    return false;
  }
  return compute_checksum(frame, len) == frame[len - 1];
}

std::string E1Decoder::door_state_name() const {
  switch (door_state_) {
    case DoorState::Closed:
      return "chiusa";
    case DoorState::Open:
      return "aperta";
    case DoorState::LockedWashing:
      return "bloccata (lavaggio)";
    case DoorState::AutoOpenDrying:
      return "aperta (automatica)";
    default:
      return "?";
  }
}

bool E1Decoder::decode_frame(Direction dir, const uint8_t *frame, size_t len) {
  if (!validate_frame(frame, len)) {
    return false;
  }

  if (dir == Direction::BoardToModule) {
    ++frames_sm_;
  } else {
    ++frames_ms_;
    return true;
  }

  const uint8_t tipo = frame[9];
  const uint8_t *body = frame + 10;
  const size_t body_len = len - 11;

  if ((tipo == 0x02 || tipo == 0x03 || tipo == 0x04) && body_len >= 24 && body[0] == 0x01) {
    handle_status(body);
    return true;
  }

  if (tipo == 0x04 && body_len >= 3 && body[0] == 0x03) {
    handle_door_event(body);
    return true;
  }

  if ((tipo == 0x03 || tipo == 0x04) && body_len >= 5 && body[0] == 0x02) {
    handle_counters(body, body_len);
    return true;
  }

  if ((tipo == 0x03 || tipo == 0x04) && body_len >= 3 && body[0] == 0x0A) {
    handle_report_part(body, body_len);
    return true;
  }

  return true;
}

size_t E1Decoder::feed_bytes(Direction dir, const uint8_t *data, size_t len) {
  if (data == nullptr || len == 0) {
    return 0;
  }
  const size_t idx = static_cast<size_t>(dir);
  auto &buf = rx_buf_[idx];
  auto &blen = rx_len_[idx];

  size_t decoded_count = 0;
  for (size_t k = 0; k < len; ++k) {
    if (blen >= kRxBufSize) {
      // Shift out oldest byte to keep buffer bounded
      std::memmove(buf.data(), buf.data() + 1, kRxBufSize - 1);
      blen = kRxBufSize - 1;
    }
    buf[blen++] = data[k];

    // Scan buffer for complete valid frames
    size_t pos = 0;
    while (pos + kMinFrameLen <= blen) {
      if (buf[pos] != 0xAA) {
        ++pos;
        continue;
      }
      const size_t frame_len = static_cast<size_t>(buf[pos + 1]) + 1;
      if (frame_len < kMinFrameLen || frame_len > kMaxFrameLen) {
        ++pos;
        continue;
      }
      if (pos + frame_len > blen) {
        break;  // Wait for more bytes
      }
      if (decode_frame(dir, buf.data() + pos, frame_len)) {
        ++decoded_count;
        pos += frame_len;
      } else {
        ++pos;
      }
    }

    if (pos > 0) {
      if (pos < blen) {
        std::memmove(buf.data(), buf.data() + pos, blen - pos);
      }
      blen -= pos;
    }
  }
  return decoded_count;
}

void E1Decoder::handle_status(const uint8_t *body) {
  status_.valid = true;
  status_.raw_state = body[1];
  status_.progress_pct = body[2];
  status_.elapsed_min = static_cast<uint16_t>(body[3] * 256U + body[4]);
  status_.remaining_min = static_cast<uint16_t>(body[5] * 256U + body[6]);
  status_.remote_armed = (body[9] != 0);
  status_.delay_min = static_cast<uint16_t>(body[10] * 256U + body[11]);
  status_.raw_phase = body[16];
  status_.raw_program = body[19];
  status_.raw_baskets = body[20];
  status_.booster = (body[21] & 0x01) != 0;
  status_.igiene = ((body[21] >> 1) & 0x01) != 0;
  status_.auto_door_release = (body[22] & 0x02) == 0;
}

void E1Decoder::handle_door_event(const uint8_t *body) {
  if (body[2] == 0x05) {
    door_state_ = DoorState::Open;
  } else if (body[2] == 0x04) {
    door_state_ = DoorState::Closed;
  } else if (body[2] == 0x00) {
    door_state_ = DoorState::LockedWashing;
  } else if (body[2] == 0x01 && status_.valid && status_.raw_state == 0x02 &&
             status_.raw_phase == 0x04) {
    door_state_ = DoorState::AutoOpenDrying;
  }
}

void E1Decoder::handle_counters(const uint8_t *body, size_t body_len) {
  for (size_t k = 1; k + 3 < body_len; k += 4) {
    if (body[k] == 0x1A && body[k + 1] == 0x0B) {
      total_energy_wh_ = static_cast<uint32_t>(body[k + 2] * 256U + body[k + 3]) * 10U;
      has_total_energy_ = true;
    }
  }
}

void E1Decoder::handle_report_part(const uint8_t *body, size_t body_len) {
  const uint8_t seq = body[1];
  if (seq == 1) {
    report_len_ = 0;
  }
  for (size_t k = 3; k < body_len && report_len_ < kMaxReportLen; ++k) {
    report_buf_[report_len_++] = body[k];
  }
  if (seq == 4) {
    finalize_report();
  }
}

void E1Decoder::finalize_report() {
  if (report_len_ < 2) {
    return;
  }
  const uint8_t count = report_buf_[1];
  size_t i = 2;
  cycle_report_.valid = true;

  for (uint8_t v = 0; v < count && i + 1 < report_len_; ++v) {
    const uint8_t tag = report_buf_[i];
    const uint8_t item_len = report_buf_[i + 1];
    if (i + 2 + item_len > report_len_) {
      break;
    }
    uint32_t val = 0;
    for (uint8_t k = 0; k < item_len && k < 4; ++k) {
      val = (val << 8) | report_buf_[i + 2 + k];
    }
    if (tag == 0x80) {
      cycle_report_.total_washes = val;
      cycle_report_.has_total_washes = true;
    } else if (tag == 0x83) {
      cycle_report_.rinse_aid_low = (val != 0);
      cycle_report_.has_rinse_aid_low = true;
    } else if (tag == 0x86) {
      cycle_report_.inlet_temp_c = static_cast<float>(val) / 10.0f;
      cycle_report_.has_inlet_temp = true;
    } else if (tag == 0x87) {
      cycle_report_.wash_temp_c = static_cast<float>(val) / 10.0f;
      cycle_report_.has_wash_temp = true;
    } else if (tag == 0x88) {
      cycle_report_.rinse_temp_c = static_cast<float>(val) / 10.0f;
      cycle_report_.has_rinse_temp = true;
    } else if (tag == 0x93) {
      cycle_report_.cycle_energy_wh = val;
      cycle_report_.has_cycle_energy = true;
    }
    i += 2 + item_len;
  }
}

}  // namespace dish_sniffer
