#include "e1_protocol.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

using namespace dish_sniffer;

namespace {

std::vector<uint8_t> make_frame(uint8_t tipo, const std::vector<uint8_t> &body) {
  std::vector<uint8_t> frame;
  uint8_t len_field = static_cast<uint8_t>(10 + body.size());  // total_len = len_field + 1
  frame.push_back(0xAA);
  frame.push_back(len_field);
  frame.push_back(0xE1);
  frame.push_back(0x00);
  frame.push_back(0x00);
  frame.push_back(0x00);
  frame.push_back(0x01);
  frame.push_back(0x00);
  frame.push_back(0x00);
  frame.push_back(tipo);
  frame.insert(frame.end(), body.begin(), body.end());
  uint8_t cs = E1Decoder::compute_checksum(frame.data(), frame.size() + 1);
  frame.push_back(cs);
  return frame;
}

void test_checksum_and_validation() {
  // Known 19-byte DOMANDA_STATO frame from dishSniffer.ino:
  // {0xAA, 0x12, 0xE1, 0, 0, 0, 0, 0, 0, 0x03, 0x01, 0, 0, 0, 0, 0, 0, 0, 0x09}
  const uint8_t query[] = {0xAA, 0x12, 0xE1, 0, 0, 0, 0, 0, 0, 0x03, 0x01, 0, 0, 0, 0, 0, 0, 0, 0x09};
  assert(E1Decoder::compute_checksum(query, sizeof(query)) == 0x09);
  assert(E1Decoder::validate_frame(query, sizeof(query)));

  // Bad checksum rejected
  uint8_t bad_cs[sizeof(query)];
  std::memcpy(bad_cs, query, sizeof(query));
  bad_cs[sizeof(bad_cs) - 1] ^= 0xFF;
  assert(!E1Decoder::validate_frame(bad_cs, sizeof(bad_cs)));

  // Truncated frame rejected
  assert(!E1Decoder::validate_frame(query, sizeof(query) - 1));
  assert(!E1Decoder::validate_frame(query, 10));

  // Wrong header rejected
  uint8_t bad_hdr[sizeof(query)];
  std::memcpy(bad_hdr, query, sizeof(query));
  bad_hdr[0] = 0x55;
  assert(!E1Decoder::validate_frame(bad_hdr, sizeof(bad_hdr)));
}

void test_status_frame_decoding() {
  E1Decoder dec;
  std::vector<uint8_t> body(24, 0x00);
  body[0] = 0x01;   // status message marker
  body[1] = 0x02;   // In funzione
  body[2] = 65;     // 65% progress
  body[3] = 0x00;
  body[4] = 45;     // 45 min elapsed
  body[5] = 0x01;
  body[6] = 0x04;   // 260 min remaining (0x0104)
  body[9] = 0x01;   // armata = true
  body[10] = 0x00;
  body[11] = 30;    // 30 min delay
  body[16] = 0x02;  // Lavaggio
  body[19] = 0x02;  // Intensivo 65°
  body[20] = 0x04;  // Solo inferiore
  body[21] = 0x03;  // booster (bit 0) + igiene (bit 1)
  body[22] = 0x04;  // auto_door_release ON (bit 1 == 0)

  auto frame = make_frame(0x04, body);
  assert(dec.decode_frame(Direction::BoardToModule, frame.data(), frame.size()));
  assert(dec.frames_sm() == 1);
  assert(dec.frames_ms() == 0);

  const auto &st = dec.status();
  assert(st.valid);
  assert(st.raw_state == 0x02);
  assert(st.progress_pct == 65);
  assert(st.elapsed_min == 45);
  assert(st.remaining_min == 260);
  assert(st.remote_armed == true);
  assert(st.delay_min == 30);
  assert(st.raw_phase == 0x02);
  assert(st.raw_program == 0x02);
  assert(st.raw_baskets == 0x04);
  assert(st.booster == true);
  assert(st.igiene == true);
  assert(st.auto_door_release == true);
  assert(st.state_name() == "In funzione");
  assert(st.program_name() == "Intensivo 65°");
  assert(st.phase_name() == "Lavaggio");
  assert(st.baskets_name() == "Solo inferiore");

  // Test Delayed Start state override (byte 1 == 0x02 && byte 16 == 0x06) and auto_door_release OFF (bit 1 == 1)
  body[16] = 0x06;
  body[21] = 0x01;  // booster only
  body[22] = 0x06;  // bit 1 set -> auto_door_release OFF
  auto frame2 = make_frame(0x02, body);
  assert(dec.decode_frame(Direction::BoardToModule, frame2.data(), frame2.size()));
  assert(dec.status().state_name() == "Partenza ritardata");
  assert(dec.status().booster == true);
  assert(dec.status().igiene == false);
  assert(dec.status().auto_door_release == false);
}

void test_energy_counter_1a0b() {
  E1Decoder dec;
  // c[0] = 0x02, followed by 4-byte records: 1A 0B 00 96 (150 * 10 = 1500 Wh = 1.50 kWh)
  std::vector<uint8_t> body = {0x02, 0x1A, 0x0B, 0x00, 0x96};
  auto frame = make_frame(0x03, body);
  assert(dec.decode_frame(Direction::BoardToModule, frame.data(), frame.size()));
  assert(dec.has_total_energy());
  assert(dec.total_energy_wh() == 1500);
}

void test_end_of_cycle_report() {
  E1Decoder dec;
  // Assemble 4-part report: type=0x01, count=6, items:
  // 80 (len 2): 00 F3 (243 washes)
  // 83 (len 1): 01 (rinse aid low = true)
  // 86 (len 2): 00 E6 (230 -> 23.0 C)
  // 87 (len 2): 02 8A (650 -> 65.0 C)
  // 88 (len 2): 02 BC (700 -> 70.0 C)
  // 93 (len 2): 06 0E (1550 Wh)
  std::vector<uint8_t> payload = {
      0x01, 0x06,
      0x80, 0x02, 0x00, 0xF3,
      0x83, 0x01, 0x01,
      0x86, 0x02, 0x00, 0xE6,
      0x87, 0x02, 0x02, 0x8A,
      0x88, 0x02, 0x02, 0xBC,
      0x93, 0x02, 0x06, 0x0E,
  };

  // Split across seq 1..4 (each message: 0A <seq> 46 <chunk...>)
  size_t offset = 0;
  for (uint8_t seq = 1; seq <= 4; ++seq) {
    size_t chunk_len = (seq < 4) ? 6 : (payload.size() - offset);
    std::vector<uint8_t> body = {0x0A, seq, 0x46};
    body.insert(body.end(), payload.begin() + offset, payload.begin() + offset + chunk_len);
    offset += chunk_len;
    auto frame = make_frame(0x04, body);
    assert(dec.decode_frame(Direction::BoardToModule, frame.data(), frame.size()));
  }

  const auto &rep = dec.cycle_report();
  assert(rep.valid);
  assert(rep.has_total_washes && rep.total_washes == 243);
  assert(rep.has_rinse_aid_low && rep.rinse_aid_low == true);
  assert(rep.has_inlet_temp && std::fabs(rep.inlet_temp_c - 23.0f) < 0.01f);
  assert(rep.has_wash_temp && std::fabs(rep.wash_temp_c - 65.0f) < 0.01f);
  assert(rep.has_rinse_temp && std::fabs(rep.rinse_temp_c - 70.0f) < 0.01f);
  assert(rep.has_cycle_energy && rep.cycle_energy_wh == 1550);
}

void test_malformed_and_overflow_resistance() {
  E1Decoder dec;
  // Garbage bytes + valid frame embedded in stream
  std::vector<uint8_t> body = {0x02, 0x1A, 0x0B, 0x01, 0x5D};  // 349 * 10 = 3490 Wh
  auto valid_frame = make_frame(0x03, body);

  std::vector<uint8_t> stream = {0x00, 0xFF, 0xAA, 0x05, 0x12, 0xAA, 0x10};
  stream.insert(stream.end(), valid_frame.begin(), valid_frame.end());
  stream.push_back(0xAA);  // trailing incomplete frame

  size_t decoded = dec.feed_bytes(Direction::BoardToModule, stream.data(), stream.size());
  assert(decoded == 1);
  assert(dec.total_energy_wh() == 3490);

  // Oversized report sequence should not overflow internal 160-byte buffer
  for (uint8_t seq = 1; seq <= 4; ++seq) {
    std::vector<uint8_t> huge_body(200, 0x11);
    huge_body[0] = 0x0A;
    huge_body[1] = seq;
    huge_body[2] = 0x46;
    if (seq == 1) {
      huge_body[3] = 0x01;
      huge_body[4] = 50;  // 50 items
    }
    auto frame = make_frame(0x04, huge_body);
    dec.decode_frame(Direction::BoardToModule, frame.data(), frame.size());
  }
}

}  // namespace

int main() {
  test_checksum_and_validation();
  test_status_frame_decoding();
  test_energy_counter_1a0b();
  test_end_of_cycle_report();
  test_malformed_and_overflow_resistance();
  std::cout << "All E1 protocol tests passed!" << std::endl;
  return 0;
}
