# LumiRadar

An open-loop mechanical scanning lidar prototype built on the **STM32F103C8T6** (ARM Cortex-M3).
A time-of-flight laser ranger is carried by a hobby servo that sweeps a 180° arc; per-bearing
ranges are accumulated into a polar point set, projected to Cartesian coordinates and rendered
as a live radar map on a 128×64 OLED. A second operating mode locks the servo onto the nearest
detected obstacle for close-range monitoring.

> Repository: `Quantumlost/OpticRadar` · Firmware project name: **LumiRadar**
> Status: functional prototype (see [Project status](#7-project-status)). No calibrated accuracy
> figures are claimed; ranging performance is subject to on-bench verification.

---

## 1. Background and design goals

Mechanical scanning lidars rotate a single ranging element to sample the environment bearing by
bearing. Compared with solid-state arrays this trades update rate for simplicity and cost, which
makes it a suitable teaching and competition platform. LumiRadar implements the full signal chain
on a single low-cost MCU:

- **Actuation** – position-controlled hobby servo driven by a 50 Hz PWM, sweeping 0–180°.
- **Ranging** – ST VL53L0X time-of-flight sensor over I²C, single-shot measurement per bearing.
- **Perception** – per-bearing range table, nearest-obstacle extraction, polar→Cartesian mapping.
- **Visualisation** – framebuffer-based OLED driver rendering graticule, point cloud and target mark.
- **Interaction** – mode key, proximity buzzer, boot identity screen, and a UART command channel.

Design goals:

1. Keep every function in **one firmware image** (no host-side processing required for basic operation).
2. Keep the main loop non-blocking: all timing is derived from `HAL_GetTick()`, no busy-wait delays
   in the steady-state loop.
3. Invalidate stale data explicitly: a failed or out-of-range measurement clears the corresponding
   map slot instead of leaving an old return in place.
4. Render exactly **one OLED refresh per display frame** to avoid tearing/flicker.

## 2. Hardware composition

| Item | Part / interface | Notes |
|---|---|---|
| MCU | STM32F103C8T6 (Cortex-M3, 72 MHz) | HSE 8 MHz ×9 PLL; APB1 = 36 MHz |
| Laser ranger | ST VL53L0X, I²C address `0x52` (8-bit) | single-shot ranging; returns > 400 mm gated as invalid |
| Scan actuator | Hobby servo, TIM3_CH1 | 50 Hz PWM, pulse 500–2500 µs ↔ 0–180° |
| IMU | MPU6050, I²C address `0x68<<1` | accel/gyro; gyro bias calibrated at boot |
| Display | 128×64 OLED, I²C address `0x78` | page-framebuffer driver |
| Proximity alarm | Active buzzer, active-low | enabled below 200 mm |
| Mode key | Tactile switch, internal pull-up, active-low | debounced, toggles SCAN/TRACK |
| Status LED | On-board LED, active-low | software-PWM breathing at boot |
| Host link | USART1, 115200 8N1 | command echo channel |

### Pin map

| Peripheral | Pin | Configuration |
|---|---|---|
| I²C1 (VL53L0X / MPU6050 / OLED) | PB6 / PB7 | SCL / SDA, 100 kHz |
| Servo PWM | PA6 | TIM3_CH1, PSC = 71 (1 MHz), ARR = 19999 (20 ms) |
| Buzzer | PB0 | GPIO output, active-low |
| Mode key | PB12 | GPIO input, pull-up, active-low |
| USART1 | PA9 / PA10 | TX / RX, 115200 8N1 |
| Status LED | PC13 | GPIO output, active-low |

## 3. Software environment and toolchain

- **STM32CubeMX** – pin/clock/peripheral configuration (`Lidar.ioc`).
- **STM32F1xx HAL Driver** – peripheral abstraction (`Drivers/STM32F1xx_HAL_Driver`).
- **Keil MDK-ARM (µVision, ARMCC)** – primary build & flash path (`MDK-ARM/Lidar.uvprojx`).
- **ST VL53L0X API** – vendored under `Module/VL53L0X_ST/` (core + platform layer).
- **arm-none-eabi-gcc** – optional host-side syntax/semantic check (not the shipping build).
- CMake / arm-clang toolchain files are present under `cmake/` but the CubeMX-generated CMake
  project is **not yet reconciled** with the current source tree (see status).

## 4. Software architecture

```
Core/            CubeMX-generated startup, clock, peripheral init and IRQ plumbing
  Inc/ Src/      main.c hosts the super-loop and application wiring
Module/          application drivers and logic (one module per concern)
  Radar.*        scan/track state machine, range table, nearest target, polar->Cartesian map
  RadarDisplay.* OLED frame composition (mode / IMU / info lines, graticule, points, target)
  Servo.*        angle->pulse conversion and TIM3 compare update
  VL53L0X.*      thin wrapper over the ST API (init, single-shot read, median-filter helper)
  VL53L0X_ST/    vendored ST API core + byte-wise I2C platform layer
  mpu6050.*      register access, scaling, gyro bias calibration
  Attitude.*     complementary-filter roll/pitch (module present, integration pending)
  Oled.*         page framebuffer, text/Chinese glyphs, pixel/line/semicircle primitives
  Uart.*         interrupt RX framing + command retrieval + string transmit
  Key.*          debounce state machine and press-event latch
  Beep.*         buzzer on/off
  BreathLED.*    software-PWM breathing / blink on PC13
Drivers/         CMSIS + STM32F1xx HAL (vendored, unmodified)
MDK-ARM/         Keil project, RTE configuration
cmake/           alternative toolchain files (CMake route work-in-progress)
```

Module responsibilities are deliberately narrow: `Radar` owns *what* was measured and *where* the
servo is; `RadarDisplay` owns *how* it is drawn; `Servo`/`VL53L0X`/`Oled`/`Uart` own the peripheral
protocol. `main.c` only wires them together and schedules them by tick.

### 4.1 Measurement and display pipeline

```mermaid
flowchart TD
    A[Key / boot] --> B{Radar mode}
    B -->|SCAN| C[Advance bearing by 10 deg, drive servo]
    C --> D[Wait servo settle 100 ms]
    D --> E[VL53L0X single-shot range]
    E --> F{valid and <= 400 mm?}
    F -->|no| G[Clear slot, mark invalid]
    F -->|yes| H[Store range in polar table, update sweep minimum]
    H --> I{back at 0 deg after reaching 180 deg?}
    I -->|yes| J[Convert polar -> Cartesian, publish nearest target, set scan-complete]
    I -->|no| C
    B -->|TRACK| K[Range current bearing every 100 ms]
    K --> L[Steer servo to nearest bearing of last completed sweep]
    J --> M[RadarDisplay compose frame]
    G --> M
    L --> M
    M --> N[Single OLED_Refresh per frame]
```

Key timing constants (`Module/Radar.c`): bearing step **10°** (19 slots over 0–180°), servo settle
**100 ms**, inter-step interval **100 ms**, range gate **400 mm**. Nominal one-way sweep is
≈3.6 s (18 steps × 200 ms), derived from these constants rather than measured. The display is
redrawn every **100 ms** from the latest table.

### 4.2 Operating modes (as implemented)

- **SCAN** – the servo sweeps 0°→180°→0° continuously. After each settle period one single-shot
  range is taken and written to the slot for that bearing. When the sweep returns to 0° having
  reached 180°, the polar table is converted to Cartesian map points, the sweep's nearest obstacle
  (distance + bearing) is published, and a scan-complete flag is raised. Invalid readings clear
  their slot so stale returns never persist.
- **TRACK** – entered via the mode key. Ranging continues at the current bearing every 100 ms, and
  `Radar_UpdateTrack()` steers the servo to the **nearest-obstacle bearing of the last completed
  SCAN sweep** (only once a valid sweep minimum exists). The OLED info line switches to the tracked
  target and a larger crosshair marks it on the map.
  *Limitation (honest):* TRACK currently holds the last sweep's nearest bearing; it does not yet
  re-sweep to re-acquire a moving target. Continuous re-acquisition is **Planned**.

### 4.3 Proximity alarm and boot sequence

- The buzzer is driven directly from the live range: valid current distance ≤ **200 mm** → on,
  otherwise off. Because SCAN visits every bearing within one sweep, a new close obstacle is
  reported within a sweep period.
- Boot order: OLED / buzzer / LED / servo / key / radar / display init → UART RX start → three
  breathing cycles → student-ID + Chinese-name identity screen → MPU6050 init → VL53L0X init
  (READY / error code on screen) → gyro bias calibration → UART "Radar System Ready!" banner.

### 4.4 UART command channel

- Receive is interrupt-driven, one byte at a time. A frame is closed either by `\r` / `\n` **or**
  by a **20 ms idle gap** after the last byte, so a host may send a bare command with no terminator.
- On a complete frame the firmware replies `<cmd> is ok` over UART and shows `<cmd> is ok!` on the
  OLED, holding that screen for **1 s** (radar redraw suspended) before returning to the live map.
- Example: send `SCAN` → receive `SCAN is ok`; the OLED holds `SCAN is ok!` for one second.

## 5. Directory structure

```
.
├── Core/                  # CubeMX generated + application main
│   ├── Inc/
│   └── Src/
├── Module/                # application modules (see architecture)
│   └── VL53L0X_ST/        # vendored ST API (Core/ + platform/)
├── Drivers/               # CMSIS + STM32F1xx HAL (vendored)
├── MDK-ARM/               # Keil µVision project (Lidar.uvprojx) + RTE
├── cmake/                 # alternative toolchain / CMake files (WIP)
├── APP/  System/          # reserved application / system folders (currently empty)
├── Lidar.ioc              # STM32CubeMX configuration
├── CMakeLists.txt / CMakePresets.json
├── startup_stm32f103xb.s  # startup assembly
├── STM32F103xx_FLASH.ld   # linker script (GCC route)
└── README.md
```

Build artefacts (`MDK-ARM/Lidar/` objects/listings, `*.axf/.hex/.o/.d/.crf/.map/.lst`, `build/`,
IDE caches) are excluded by `.gitignore` and are **not** part of the repository.

## 6. Build and flash

**Primary path – Keil MDK-ARM:**

1. Open `MDK-ARM/Lidar.uvprojx` in µVision.
2. Confirm the include paths cover `Core/Inc`, `Module`, `Module/VL53L0X_ST/Core`,
   `Module/VL53L0X_ST/platform` and the HAL/CMSIS headers (already set in the project).
3. *Rebuild all target files*, then *Download* to the target via ST-Link.

> If you edit sources outside µVision, close the project (decline saving stale editor buffers)
> and reopen before rebuilding, so the on-disk files are the ones compiled.

**Optional host-side syntax check (arm-none-eabi-gcc):**

```
arm-none-eabi-gcc -fsyntax-only -DSTM32F103xB -DUSE_HAL_DRIVER -mcpu=cortex-m3 -std=gnu11 -Wall \
  -ICore/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc/Legacy \
  -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/CMSIS/Include \
  -IModule -IModule/VL53L0X_ST/Core -IModule/VL53L0X_ST/platform \
  Core/Src/main.c Module/Radar.c Module/RadarDisplay.c Module/Uart.c
```

**CMake route:** present but not yet functional against the current tree (stale source paths);
treat Keil as the reference build until reconciled.

## 7. Project status

**Implemented and wired into the firmware:**

- Servo sweep 0–180° (10° step) with settle-gated single-shot ranging.
- Polar range table with explicit invalidation; polar→Cartesian map conversion per completed sweep.
- OLED live map: mode line, IMU accel line, distance/bearing info line, graticule, point cloud,
  TRACK crosshair; single refresh per frame.
- SCAN / TRACK toggle via debounced key; mode shown on screen.
- Nearest-obstacle publication and TRACK servo locking to that bearing.
- Proximity buzzer below 200 mm.
- MPU6050 init + gyro calibration; scaled accel displayed on OLED.
- Boot breathing LED + student-ID / Chinese-name identity screen.
- UART command echo with idle-gap framing (no terminator required) and 1 s OLED hold.

**In progress:**

- `Attitude` complementary-filter roll/pitch module exists but is **not yet called** from the main
  loop; attitude display is therefore not active.
- CMake / arm-clang build reconciliation.

**Planned (not implemented):**

- Continuous target re-acquisition in TRACK (re-sweep while tracking a moving obstacle).
- Obstacle shape reconstruction / mapping of irregular solids from the point cloud.
- IMU-based motion trajectory rendering on the OLED.
- Host-side visualisation / logging tooling.

## 8. Media (placeholders)

| Asset | Location | Status |
|---|---|---|
| Hardware photo | `docs/media/hardware.jpg` | _to be added_ |
| OLED running screenshot | `docs/media/oled_scan.png` | _to be added_ |
| TRACK mode screenshot | `docs/media/oled_track.png` | _to be added_ |
| Demonstration video | `docs/media/demo.mp4` | _to be added_ |

## 9. License

See [LICENSE](LICENSE).