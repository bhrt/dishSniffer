# Hardware Wiring & Board Selection (`CON1` Bus)

This document describes how to connect an ESP32 board in parallel to the `CON1` UART bus between the Samsung/Midea dishwasher main board and the Samsung `CWAP210M` Wi-Fi module.

## 1. `CON1` Pinout & Parallel Tap

Tap the `CON1` bus **in parallel** so the original `CWAP210M` module remains connected and SmartThings keeps working.

| Wire Color | Signal Direction | Voltage / Notes |
| :--- | :--- | :--- |
| **Red** | `GND` | Common ground reference (`0 V`). **Must** be connected to ESP32 `GND`. |
| **White** | `+5V` | Regulated 5 V supply from main board. Can power the ESP32 via `5V` / `VIN` pin. |
| **Yellow** | Main Board → Wi-Fi Module (`SM` / `RX1`) | `9600 8N1` UART, **5 V logic** idle-high. Connect to ESP32 `uart_sm` RX pin. |
| **Black** | Wi-Fi Module → Main Board (`MS` / `RX2`) | `9600 8N1` UART, **5 V logic** with pull-up on the main board. Connect to ESP32 `uart_ms` RX pin (optional in Phase 1). |
| **Brown** | Fixed high / auxiliary | Not required for Phase 1 RX-only ESPHome operation. |

> [!WARNING]
> Do **NOT** place resistive voltage dividers to ground (`GND`) on the Yellow or Black data lines. A `1 kΩ + 2 kΩ` divider loads the bus enough to prevent the main board from responding.

---

## 2. Electrical Protection Options (5 V Bus ↔ 3.3 V ESP32)

ESP32 GPIOs are **3.3 V** and are not officially 5 V-tolerant.

### Option A: Minimum Protection (Series Resistors)
- Place a **`1 kΩ` to `4.7 kΩ` series resistor** in-line on each tapped data line (`Yellow` → `RX1`, `Black` → `RX2`).
- Limits current into the ESP32's internal ESD clamping diodes without loading the bus to ground.
- Suitable for quick prototyping or RX-only sniffing.

### Option B: Full Protection (Bidirectional BSS138 Level Shifter — Recommended)
- Use a **4-channel bidirectional BSS138 MOSFET level shifter** (`HV = +5V` from White wire, `LV = 3.3V` from ESP32 regulator, `GND` common).
- **RX-only (Phase 1):** Connect `Yellow` (and optionally `Black`) to `HV1`/`HV2`, and read from `LV1`/`LV2` on the ESP32 GPIOs.
- **Advantages:** Zero 5 V stress on ESP32 GPIOs, high input impedance (does not load the `CON1` bus), and ready for future open-drain TX support.

---

## 3. Board Selection & Safe GPIO Guidance

The ESPHome `dish_sniffer` component is **board-agnostic**. Any ESP32 board with Wi-Fi and at least 1–2 hardware UARTs works.

| Board / SoC | Wi-Fi | Recommended Safe RX GPIOs | Notes / Conflicts to Avoid |
| :--- | :--- | :--- | :--- |
| **Wemos Lolin D32 Pro v2 (ESP32)** | Yes | `GPIO16`, `GPIO17` (or `GPIO22`, `GPIO19`) | Avoid strapping pins (`GPIO0`, `GPIO2`, `GPIO12`, `GPIO15`) and flash pins (`GPIO6–11`). `GPIO34–39` are input-only (valid for RX-only). |
| **ESP32-S3 (DevKitC / Mini)** | Yes | `GPIO17`, `GPIO18` (or `GPIO4`, `GPIO5`) | Avoid USB-JTAG pins (`GPIO19`, `GPIO20`) and PSRAM/flash pins (`GPIO26–37` on octal PSRAM boards). |
| **ESP32-C6 (DevKitC / SuperMini)** | Yes | `GPIO4`, `GPIO5` (or `GPIO16`, `GPIO17`) | Supports Wi-Fi 6; avoid strapping pins (`GPIO8`, `GPIO9`, `GPIO15`) and USB (`GPIO12`, `GPIO13`). |
| **M5Stack Atom Lite (ESP32)** | Yes | `GPIO22` (`SM`), `GPIO19` (`MS`) | Original `dishSniffer.ino` target. |
| **M5Stack Atom Echo (ESP32)** | Yes | *Not recommended* | Internal I2S speaker/mic uses `GPIO19`, `GPIO22`, `GPIO23`, `GPIO33` — conflicts with `dishSniffer` pinout. |
| **ESP32-H2** | **No** | *Unsupported* | IEEE 802.15.4 / BLE only; **lacks Wi-Fi** required for ESPHome native API / OTA. |
