# Pico Inky Monitor (`czujnik_powietrza`)

Environmental and air quality monitoring station built for the **Raspberry Pi Pico 2 W** using a **BME280** weather sensor, a **PMS5003** laser particulate matter sensor, and a **Pimoroni Pico Inky Pack** monochrome e-paper display.

## Features

- **Air quality monitoring (PMS5003):** Measures atmospheric PM1.0, PM2.5, and PM10 concentrations (µg/m³) over UART with a sliding-window, checksum-verified 32-byte frame parser, 30 s startup stabilization, and 10 s stale-data timeout.
- **Weather monitoring (BME280):** Measures temperature (°C), relative humidity (%), and sea-level-reduced atmospheric pressure (hPa, configured for Wrocław at 120 m a.s.l.) over I2C with automatic address detection (`0x76` / `0x77`), factory calibration compensation, and automatic reconnection every 5 s if disconnected.
- **E-paper UI (Pico Inky Pack, 296×128):** Refreshes automatically every 60 s (first draw 3 s after boot) or immediately when switching views with the onboard buttons.
- **USB serial telemetry:** Outputs sensor readings, button presses, and status messages over USB CDC every 2 s.

## Display Views & Controls

The three tactile buttons on the Pico Inky Pack (active-low, 200 ms debounce) switch between views:

| Button | GPIO | View | On-screen title | Contents |
| ------ | ---- | ---- | --------------- | -------- |
| **A** | `GP12` | Welcome *(default)* | `STACJA POGODOWA` | Greeting screen (`Dzien dobry!`) with sun and snowflake icons |
| **B** | `GP13` | Air Quality | `JAKOSC POWIETRZA` | PM1.0, PM2.5, PM10 in `ug/m3` (or status message during warm-up / no UART data) |
| **C** | `GP14` | Environment | `PARAMETRY OTOCZENIA` | Temperature (`C`), humidity (`%`), pressure (`hPa`) |

## Hardware & Wiring

### Components

- Raspberry Pi Pico 2 W (`pico2_w`, RP2350)
- Pimoroni Pico Inky Pack (PIM634 — 2.9" 296×128 UC8151 monochrome e-paper)
- Bosch BME280 I2C sensor breakout
- Plantower PMS5003 particulate matter sensor

### Pinout

| Peripheral | Interface | Pico GPIO | Notes |
| ---------- | --------- | --------- | ----- |
| **BME280** | I2C1 (`100 kHz`) | `GP6` (SDA), `GP7` (SCL) | Internal pull-ups enabled; auto-detects `0x76` or `0x77` (3.3 V logic/power) |
| **PMS5003** | UART0 (`9600 8N1`) | `GP0` (TX → sensor RX), `GP1` (RX ← sensor TX) | 3.3 V UART logic; sensor fan/laser requires 5 V power (`VBUS`) and common `GND` |
| **Inky Pack (Display)** | SPI0 (UC8151) | `GP17` (CS), `GP18` (SCK), `GP19` (MOSI), `GP20` (DC), `GP21` (RESET), `GP26` (BUSY) | Standard Pimoroni Pico Inky Pack header mapping |
| **Inky Pack (Buttons)** | GPIO input | `GP12` (A), `GP13` (B), `GP14` (C) | Internal pull-up, active-low |

## Project Structure

```text
.
├── CMakeLists.txt          # Build configuration (pico2_w, Pico SDK, Pimoroni drivers)
├── pico_sdk_import.cmake   # Raspberry Pi Pico SDK import / FetchContent helper
├── main.cpp                # Pin definitions, init sequence, main loop, USB serial logging
├── bme280.h / bme280.cpp   # BME280 I2C driver, calibration loading, compensation math
├── pms5003.h / pms5003.cpp # PMS5003 UART driver, active-mode setup, sliding-window parser
└── inky_screen.h / .cpp    # UC8151 e-paper views and debounced button handling
```

## Building

### Prerequisites

- CMake ≥ 3.13 and Ninja (or Make)
- ARM GNU Toolchain (`arm-none-eabi-gcc` / `arm-none-eabi-g++`) with Cortex-M33 support
- Git (used to download the Raspberry Pi Pico SDK automatically when `PICO_SDK_PATH` is not set)
- [pimoroni-pico](https://github.com/pimoroni/pimoroni-pico) C++ library cloned locally

### Configure & Compile

```bash
git clone https://github.com/pimoroni/pimoroni-pico.git
cmake -B build -G Ninja -DPIMORONI_PICO_PATH=/path/to/pimoroni-pico
cmake --build build
```

> **Note:** `CMakeLists.txt` enables `PICO_SDK_FETCH_FROM_GIT=ON`, so CMake downloads the Pico SDK into the build directory automatically. To reuse an existing local installation instead, pass `-DPICO_SDK_PATH=/path/to/pico-sdk`.

The build generates `build/pico_inky_monitor.uf2` (along with `.elf`, `.bin`, and `.hex` outputs).

## Flashing & Running

1. Hold the **BOOTSEL** button on the Raspberry Pi Pico 2 W and connect it to your computer via USB.
2. Copy `build/pico_inky_monitor.uf2` to the mounted `RP2350` mass-storage drive.
3. The Pico reboots automatically and displays the welcome screen after ~3 seconds.
4. *(Optional)* Open the Pico's USB serial port (CDC) to view live logs and sensor readings every 2 seconds:
   ```text
   START: Pico 2 W + BME280 + PMS5003 + Inky Pack
   PMS5003: UART0 GP0/GP1, start stabilizacji 30 s
   BME280 znaleziony: I2C 0x76 (GP6/GP7)
   Temp 22.45 C | RH 46.10 % | p 1013.25 hPa
   PM1.0 4 | PM2.5 7 | PM10 9 ug/m3
   ```

> **Warm-up note:** The PMS5003 requires 30 seconds after startup to stabilize before air quality values are shown. During this period, view **B** displays `BRAK DANYCH Z PMS5003`.
