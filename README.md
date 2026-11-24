# LumiRadar / 光雷达

[English](#english) | [中文](#中文)

An open-loop mechanical scanning lidar prototype on **STM32F103C8T6** / 基于 **STM32F103C8T6** 的开环机械扫描激光雷达原型。
Repository 仓库: `Quantumlost/OpticRadar` · Firmware name 固件名: **LumiRadar**

---

<a id="english"></a>
## English

### 1. Background and design goals

Mechanical scanning lidars rotate a single ranging element to sample the environment bearing by
bearing, trading update rate for simplicity and cost — a suitable teaching / competition platform.
LumiRadar implements the whole signal chain on one low-cost MCU:

- **Actuation** – position-controlled hobby servo, 50 Hz PWM, sweeping 0–180°.
- **Ranging** – ST VL53L0X time-of-flight sensor over I²C, single-shot per bearing.
- **Perception** – per-bearing range table, nearest-obstacle extraction, polar→Cartesian mapping.
- **Visualisation** – framebuffer OLED driver: graticule, point cloud, target mark.
- **Interaction** – mode key, proximity buzzer, boot identity screen, UART command channel.

Design goals: one firmware image (no host processing for basic operation); non-blocking super-loop
(all timing from `HAL_GetTick()`); explicit invalidation of stale returns; exactly one OLED refresh
per display frame.

### 2. Hardware composition

| Item | Part / interface | Notes |
|---|---|---|
| MCU | STM32F103C8T6 (Cortex-M3, 72 MHz) | HSE 8 MHz ×9 PLL; APB1 = 36 MHz |
| Laser ranger | ST VL53L0X, I²C `0x52` (8-bit) | single-shot; returns > 400 mm gated invalid |
| Scan actuator | Hobby servo, TIM3_CH1 | 50 Hz PWM, 500–2500 µs ↔ 0–180° |
| IMU | MPU6050, I²C `0x68<<1` | accel/gyro; gyro bias calibrated at boot |
| Display | 128×64 OLED, I²C `0x78` | page-framebuffer driver |
| Proximity alarm | Active buzzer, active-low | on below 200 mm |
| Mode key | Tactile switch, pull-up, active-low | debounced, toggles SCAN/TRACK |
| Status LED | On-board LED, active-low | software-PWM breathing at boot |
| Host link | USART1, 115200 8N1 | command echo |

Pin map 引脚:

| Peripheral | Pin | Configuration |
|---|---|---|
| I²C1 (VL53L0X / MPU6050 / OLED) | PB6 / PB7 | SCL / SDA, 100 kHz |
| Servo PWM | PA6 | TIM3_CH1, PSC=71 (1 MHz), ARR=19999 (20 ms) |
| Buzzer | PB0 | GPIO out, active-low |
| Mode key | PB12 | GPIO in, pull-up, active-low |
| USART1 | PA9 / PA10 | TX / RX, 115200 8N1 |
| Status LED | PC13 | GPIO out, active-low |

### 3. Software environment and toolchain

- **STM32CubeMX** – pin/clock/peripheral config (`Lidar.ioc`).
- **STM32F1xx HAL Driver** – peripheral abstraction.
- **Keil MDK-ARM (µVision, ARMCC)** – primary build & flash (`MDK-ARM/Lidar.uvprojx`).
- **ST VL53L0X API** – vendored under `Module/VL53L0X_ST/`.
- **arm-none-eabi-gcc** – optional host-side syntax check (not the shipping build).
- CMake / arm-clang files exist under `cmake/` but the CubeMX CMake project is **not yet reconciled**
  with the current tree (see status).

### 4. Software architecture

```
Core/            CubeMX startup, clock, peripheral init, IRQ plumbing; main.c = super-loop
Module/          one module per concern
  Radar.*        scan/track state machine, range table, nearest target, polar->Cartesian map
  RadarDisplay.* OLED frame composition (mode / IMU / info lines, graticule, points, target)
  Servo.*        angle->pulse + TIM3 compare update
  VL53L0X.*      wrapper over ST API (init, single-shot, median-filter helper)
  VL53L0X_ST/    vendored ST API core + byte-wise I2C platform
  mpu6050.*      register access, scaling, gyro bias calibration
  Attitude.*     complementary-filter roll/pitch (present, integration pending)
  Oled.*         page framebuffer, text/Chinese glyphs, pixel/line/semicircle primitives
  Uart.*         interrupt RX framing + command retrieval + transmit
  Key.*          debounce state machine + press latch
  Beep.*         buzzer on/off
  BreathLED.*    software-PWM breathing / blink on PC13
Drivers/         CMSIS + STM32F1xx HAL (vendored, unmodified)
MDK-ARM/         Keil project + RTE
cmake/           alternative toolchain files (WIP)
```

`Radar` owns *what/where*; `RadarDisplay` owns *how drawn*; peripheral modules own the protocol;
`main.c` only wires and schedules by tick.

#### 4.1 Measurement & display pipeline

```mermaid
flowchart TD
    A[Key / boot] --> B{Radar mode}
    B -->|SCAN| C[Advance bearing 10 deg, drive servo]
    C --> D[Servo settle 100 ms]
    D --> E[VL53L0X single-shot range]
    E --> F{valid and <= 400 mm?}
    F -->|no| G[Clear slot, mark invalid]
    F -->|yes| H[Store polar range, update sweep minimum]
    H --> I{back at 0 deg after reaching 180 deg?}
    I -->|yes| J[polar->Cartesian, publish nearest, scan-complete]
    I -->|no| C
    B -->|TRACK| K[Range current bearing every 100 ms]
    K --> L[Steer to nearest bearing of last completed sweep]
    J --> M[RadarDisplay compose frame]
    G --> M
    L --> M
    M --> N[Single OLED_Refresh per frame]
```

Constants (`Module/Radar.c`): step **10°** (19 slots, 0–180°), settle **100 ms**, interval **100 ms**,
range gate **400 mm**. Nominal one-way sweep ≈3.6 s (18×200 ms, derived not measured). Display redraw
every **100 ms**.

#### 4.2 Operating modes (as implemented)

- **SCAN** – continuous 0°→180°→0° sweep; one settled single-shot range per bearing. On return to 0°
  after reaching 180°, convert polar→Cartesian, publish sweep nearest obstacle, raise scan-complete.
  Invalid readings clear their slot (no stale returns).
- **TRACK** – via mode key; ranges current bearing every 100 ms and steers servo to the **nearest
  bearing of the last completed SCAN sweep** (once a valid minimum exists). OLED shows tracked target
  + larger crosshair. *Limitation:* holds last sweep's nearest bearing; no re-sweep for moving targets
  yet → continuous re-acquisition **Planned**.

#### 4.3 Alarm & boot sequence

Buzzer from live range: valid ≤ **200 mm** → on, else off; SCAN covers all bearings within one sweep.
Boot: OLED/buzzer/LED/servo/key/radar/display init → UART RX → 3 breathing cycles → student-ID +
Chinese-name screen → MPU6050 init → VL53L0X init (READY/error) → gyro calibration → UART
"Radar System Ready!".

#### 4.4 UART command channel

Interrupt RX, one byte at a time; frame closed by `\r`/`\n` **or 20 ms idle gap** (bare command OK).
Reply `<cmd> is ok` over UART; OLED shows `<cmd> is ok!` held **1 s** then returns to live map.
Example: send `SCAN` → `SCAN is ok`.

### 5. Directory structure

```
.
├── Core/  Inc/ Src/        # CubeMX + application main
├── Module/                # application modules; VL53L0X_ST/ vendored ST API
├── Drivers/               # CMSIS + HAL (vendored)
├── MDK-ARM/               # Keil project + RTE
├── cmake/                 # alternative toolchain (WIP)
├── APP/  System/          # reserved, currently empty
├── Lidar.ioc              # CubeMX config
├── CMakeLists.txt / CMakePresets.json
├── startup_stm32f103xb.s
├── STM32F103xx_FLASH.ld
└── README.md
```

Build artefacts (`MDK-ARM/Lidar/`, `*.axf/.hex/.o/.d/.crf/.map/.lst/.bin/.elf`, `build/`, IDE caches)
are git-ignored, not in the repo.

### 6. Build and flash

**Keil MDK-ARM (primary):** open `MDK-ARM/Lidar.uvprojx`; include paths already cover `Core/Inc`,
`Module`, `Module/VL53L0X_ST/Core|platform`, HAL/CMSIS; *Rebuild all* then *Download* via ST-Link.
If editing outside µVision, close (decline stale buffers) and reopen before rebuilding.

**Optional gcc syntax check:**

```
arm-none-eabi-gcc -fsyntax-only -DSTM32F103xB -DUSE_HAL_DRIVER -mcpu=cortex-m3 -std=gnu11 -Wall \
  -ICore/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc -IDrivers/STM32F1xx_HAL_Driver/Inc/Legacy \
  -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/CMSIS/Include \
  -IModule -IModule/VL53L0X_ST/Core -IModule/VL53L0X_ST/platform \
  Core/Src/main.c Module/Radar.c Module/RadarDisplay.c Module/Uart.c
```

**CMake route:** present but stale source paths; Keil is the reference build until reconciled.

### 7. Project status

**Implemented:** servo sweep 0–180° (10°) settle-gated ranging; polar table + invalidation +
polar→Cartesian per sweep; OLED live map (mode/IMU/info lines, graticule, points, TRACK crosshair,
single refresh); SCAN/TRACK key toggle; nearest publication + TRACK servo lock; buzzer <200 mm;
MPU6050 init+calib, accel on OLED; boot breathing + ID/name screen; UART echo (idle framing, 1 s hold).

**In progress:** `Attitude` roll/pitch module not yet called from main loop; CMake/arm-clang
reconciliation.

**Planned:** TRACK continuous re-acquisition of moving targets; obstacle shape reconstruction;
IMU motion-trajectory rendering; host-side visualisation/logging.

### 8. Media (placeholders)

| Asset | Location | Status |
|---|---|---|
| Hardware photo | `docs/media/hardware.jpg` | to be added |
| OLED SCAN screenshot | `docs/media/oled_scan.png` | to be added |
| OLED TRACK screenshot | `docs/media/oled_track.png` | to be added |
| Demo video | `docs/media/demo.mp4` | to be added |

### 9. License

See [LICENSE](LICENSE).

---

<a id="中文"></a>
## 中文

### 1. 背景与设计目标

机械扫描激光雷达通过旋转单一测距元件逐方位采样环境，以更新率换取简单与低成本，适合作教学/竞赛平台。
LumiRadar 在单颗低成本 MCU 上实现完整信号链：

- **执行** – 位置控制舵机，50 Hz PWM，0–180° 往复扫描。
- **测距** – ST VL53L0X 飞行时间传感器，I²C，每方位单次测距。
- **感知** – 逐方位距离表、最近障碍提取、极坐标→直角坐标映射。
- **显示** – 帧缓冲 OLED 驱动：刻度网、点云、目标标记。
- **交互** – 模式按键、近距蜂鸣、开机身份屏、串口命令通道。

设计目标：单固件镜像（基本功能无需上位机）；非阻塞主循环（计时全部来自 `HAL_GetTick()`）；
显式失效过期回波；每显示帧仅一次 OLED 刷新。

### 2. 硬件组成

| 部件 | 型号 / 接口 | 说明 |
|---|---|---|
| MCU | STM32F103C8T6 (Cortex-M3, 72 MHz) | HSE 8 MHz ×9 PLL；APB1 = 36 MHz |
| 激光测距 | ST VL53L0X，I²C `0x52`(8位) | 单次测距；>400 mm 判无效 |
| 扫描执行 | 舵机，TIM3_CH1 | 50 Hz PWM，500–2500 µs ↔ 0–180° |
| IMU | MPU6050，I²C `0x68<<1` | 加速度/陀螺；开机陀螺零偏校准 |
| 显示 | 128×64 OLED，I²C `0x78` | 页帧缓冲驱动 |
| 近距报警 | 有源蜂鸣器，低电平响 | <200 mm 响 |
| 模式按键 | 轻触开关，上拉，低电平按下 | 消抖，切换 SCAN/TRACK |
| 状态 LED | 板载 LED，低电平亮 | 开机软件 PWM 呼吸 |
| 上位机链路 | USART1，115200 8N1 | 命令回显 |

引脚表：

| 外设 | 引脚 | 配置 |
|---|---|---|
| I²C1 (VL53L0X / MPU6050 / OLED) | PB6 / PB7 | SCL / SDA，100 kHz |
| 舵机 PWM | PA6 | TIM3_CH1，PSC=71 (1 MHz)，ARR=19999 (20 ms) |
| 蜂鸣器 | PB0 | GPIO 输出，低电平响 |
| 模式按键 | PB12 | GPIO 输入，上拉，低电平按下 |
| USART1 | PA9 / PA10 | TX / RX，115200 8N1 |
| 状态 LED | PC13 | GPIO 输出，低电平亮 |

### 3. 软件环境与工具链

- **STM32CubeMX** – 引脚/时钟/外设配置（`Lidar.ioc`）。
- **STM32F1xx HAL 库** – 外设抽象。
- **Keil MDK-ARM (µVision, ARMCC)** – 主编译与烧录路径（`MDK-ARM/Lidar.uvprojx`）。
- **ST VL53L0X API** – 内置于 `Module/VL53L0X_ST/`。
- **arm-none-eabi-gcc** – 可选上位机语法检查（非交付构建）。
- `cmake/` 下有 CMake / arm-clang 文件，但 CubeMX 生成的 CMake 工程**尚未与当前源码对齐**（见状态）。

### 4. 软件架构

```
Core/            CubeMX 启动、时钟、外设初始化、中断 plumbing；main.c = 主循环
Module/          每模块单一职责
  Radar.*        扫描/跟踪状态机、距离表、最近目标、极坐标->直角坐标映射
  RadarDisplay.* OLED 帧合成（模式/IMU/信息行、刻度网、点云、目标）
  Servo.*        角度->脉宽 + TIM3 比较更新
  VL53L0X.*      ST API 封装（初始化、单次测距、中值滤波辅助）
  VL53L0X_ST/    内置 ST API 核心 + 逐字节 I2C 平台层
  mpu6050.*      寄存器访问、换算、陀螺零偏校准
  Attitude.*     互补滤波 roll/pitch（模块在、接入待做）
  Oled.*         页帧缓冲、中英文字模、像素/线/半圆图元
  Uart.*         中断接收判帧 + 命令提取 + 发送
  Key.*          消抖状态机 + 按下锁存
  Beep.*         蜂鸣器开关
  BreathLED.*    PC13 软件 PWM 呼吸/闪烁
Drivers/         CMSIS + STM32F1xx HAL（内置、未改）
MDK-ARM/         Keil 工程 + RTE
cmake/           备选工具链文件（WIP）
```

`Radar` 负责"测到什么/在哪"；`RadarDisplay` 负责"怎么画"；外设模块负责协议；`main.c` 只接线与按 tick 调度。

#### 4.1 测距与显示流程

```mermaid
flowchart TD
    A[按键 / 开机] --> B{雷达模式}
    B -->|SCAN| C[方位步进 10°，驱动舵机]
    C --> D[舵机稳定 100 ms]
    D --> E[VL53L0X 单次测距]
    E --> F{有效且 <= 400 mm?}
    F -->|否| G[清空槽位，标无效]
    F -->|是| H[存极坐标距离，更新扫描最小值]
    H --> I{到过 180° 后回到 0°?}
    I -->|是| J[极坐标->直角坐标，发布最近目标，扫描完成]
    I -->|否| C
    B -->|TRACK| K[每 100 ms 测当前方位]
    K --> L[舵机指向上一轮完成扫描的最近方位]
    J --> M[RadarDisplay 合成帧]
    G --> M
    L --> M
    M --> N[每帧单次 OLED_Refresh]
```

常量（`Module/Radar.c`）：步进 **10°**（19 槽，0–180°）、稳定 **100 ms**、间隔 **100 ms**、
距离门限 **400 mm**。单程名义 ≈3.6 s（18×200 ms，由常量推得而非实测）。显示每 **100 ms** 重绘。

#### 4.2 工作模式（按实际实现）

- **SCAN** – 0°→180°→0° 连续往复；每方位稳定后单次测距。到过 180° 回到 0° 时：极坐标→直角坐标、
  发布本轮最近障碍、置扫描完成标志。无效读数清空对应槽位（不留过期回波）。
- **TRACK** – 按键进入；每 100 ms 测当前方位，并把舵机指向**上一轮完成 SCAN 的最近方位**
  （存在有效最小值后）。OLED 显示跟踪目标 + 大十字。*局限*：保持上一轮最近方位，尚不对移动目标
  重扫 → 连续重捕获为 **Planned**。

#### 4.3 报警与开机顺序

蜂鸣由实时距离驱动：有效 ≤ **200 mm** → 响，否则停；SCAN 一轮内覆盖所有方位。
开机：OLED/蜂鸣/LED/舵机/按键/雷达/显示初始化 → 串口接收 → 3 次呼吸 → 学号+中文姓名屏 →
MPU6050 初始化 → VL53L0X 初始化（READY/错误码）→ 陀螺校准 → 串口 "Radar System Ready!"。

#### 4.4 串口命令通道

中断接收、逐字节；帧由 `\r`/`\n` **或 20 ms 空闲**闭合（可裸命令）。回 `<cmd> is ok`；
OLED 显示 `<cmd> is ok!` 停留 **1 s** 后恢复实时雷达图。例：发 `SCAN` → 回 `SCAN is ok`。

### 5. 目录结构

```
.
├── Core/  Inc/ Src/        # CubeMX + 应用 main
├── Module/                # 应用模块；VL53L0X_ST/ 内置 ST API
├── Drivers/               # CMSIS + HAL（内置）
├── MDK-ARM/               # Keil 工程 + RTE
├── cmake/                 # 备选工具链（WIP）
├── APP/  System/          # 预留，当前为空
├── Lidar.ioc              # CubeMX 配置
├── CMakeLists.txt / CMakePresets.json
├── startup_stm32f103xb.s
├── STM32F103xx_FLASH.ld
└── README.md
```

编译产物（`MDK-ARM/Lidar/`、`*.axf/.hex/.o/.d/.crf/.map/.lst/.bin/.elf`、`build/`、IDE 缓存）
已被 git 忽略，不在仓库内。

### 6. 编译与烧录

**Keil MDK-ARM（主路径）：** 打开 `MDK-ARM/Lidar.uvprojx`；include 路径已覆盖 `Core/Inc`、`Module`、
`Module/VL53L0X_ST/Core|platform`、HAL/CMSIS；*Rebuild all* 后经 ST-Link *Download*。
若在 µVision 外改源码，先关闭工程（拒绝保存过期缓冲）再重开编译。

**可选 gcc 语法检查：** 见 English §6 命令。

**CMake 路线：** 存在但源路径过期；对齐前以 Keil 为参考构建。

### 7. 项目状态

**已实现：** 舵机 0–180°（10°）稳定门控测距；极坐标表+失效+每轮极坐标→直角坐标；OLED 实时图
（模式/IMU/信息行、刻度网、点云、TRACK 十字、单刷新）；SCAN/TRACK 按键切换；最近目标发布+TRACK 舵机锁定；
<200 mm 蜂鸣；MPU6050 初始化+校准、加速度上屏；开机呼吸+学号姓名屏；串口回显（空闲判帧、1 s 停留）。

**进行中：** `Attitude` roll/pitch 模块尚未被主循环调用；CMake/arm-clang 对齐。

**计划：** TRACK 对移动目标连续重捕获；障碍形状重建；IMU 运动轨迹渲染；上位机可视化/日志。

### 8. 媒体（占位）

| 资产 | 位置 | 状态 |
|---|---|---|
| 实物照片 | `docs/media/hardware.jpg` | 待补 |
| OLED SCAN 截图 | `docs/media/oled_scan.png` | 待补 |
| OLED TRACK 截图 | `docs/media/oled_track.png` | 待补 |
| 演示视频 | `docs/media/demo.mp4` | 待补 |

### 9. 许可

见 [LICENSE](LICENSE)。