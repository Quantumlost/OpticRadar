# OpticRadar

**A servo-scanning laser rangefinder and radar display on STM32F103C8T6.**

A hobby servo sweeps a VL53L0X time-of-flight sensor across 180°; every
measurement is bound to its bearing, converted to Cartesian coordinates, and
drawn as a radar picture on a 128×64 OLED. Three operating modes (SCAN / TRACK /
MOTION), two keys, a three-step proximity alarm, and a UART command channel
round out the firmware.

Repository: `Quantumlost/OpticRadar` · Build: Keil MDK-ARM (reference) or GCC via `tools/build.ps1`

[English](#english) | [简体中文](#简体中文)

---

<a id="english"></a>

## English

### 1. Features

- **Mechanical scan** — servo sweeps 0°–180°, 10° per step, 19 bearing samples per sweep.
- **ToF ranging** — VL53L0X over I²C, measurements beyond 400 mm are dropped as invalid.
- **Obstacle map** — polar samples converted to Cartesian and rasterised on the OLED.
- **Target tracking** — servo slews to the nearest valid target of the last completed sweep.
- **Motion trace (experimental)** — MPU6050 accelerometer double-integration drawn as a relative trajectory.
- **Proximity alarm** — buzzer triggers below a threshold that the user can cycle through 10 / 20 / 30 cm.
- **Two-key UI** — one key for operating mode, one for the alarm threshold; the active threshold is shown on screen.
- **UART channel** — USART1 command echo at 115200 8N1.

### 2. Hardware

| Component | Part / interface | Notes |
|---|---|---|
| MCU | STM32F103C8T6 | Cortex-M3, 72 MHz from 8 MHz HSE ×9 |
| Ranging sensor | ST VL53L0X | I²C, up to 400 mm used by this firmware |
| Scan actuator | Hobby servo | TIM3_CH1, 50 Hz PWM (PSC 71, ARR 19999) |
| IMU | MPU6050 | Accelerometer + gyroscope, I²C |
| Display | 128×64 OLED (SSD1306) | I²C address `0x78`, framebuffer in RAM |
| Buzzer | Active buzzer | GPIO output, active-low |
| Mode key | Tactile switch | PB12, internal pull-up, active-low |
| Alarm key | Tactile switch | PB14, active-low, pull-up enabled in firmware |
| Status LED | On-board LED | PC13, active-low |
| Host link | USART1 | 115200 8N1 |

### 3. Pin assignment

| Function | Pin | Configuration |
|---|---|---|
| I²C1 SCL / SDA (VL53L0X, MPU6050, OLED) | PB6 / PB7 | Alternate function, open-drain |
| Servo PWM | PA6 | TIM3_CH1, 50 Hz |
| Buzzer | PB0 | Push-pull output, active-low |
| Mode key | PB12 | Input, pull-up, active-low |
| Alarm-distance key | PB14 | Input, active-low |
| USART1 TX / RX | PA9 / PA10 | 115200 8N1 |
| Status LED | PC13 | Push-pull output, active-low |
| SWD | PA13 / PA14 | SWDIO / SWCLK |

Two hardware notes when reproducing the board:

- All three I²C devices share I²C1. Check module addresses and pull-up resistors on the bus.
- `Lidar.ioc` leaves **PB14 as a floating input** (only PB12 has the internal pull-up configured in CubeMX). The firmware enables the pull-up for both keys inside `Key_Init()`, so the key can be wired straight to GND. If you regenerate the project from CubeMX, keep that in mind — or set `PB14.GPIO_PuPd=GPIO_PULLUP` in the `.ioc`.

### 4. Key mapping

| Key | Action | Effect |
|---|---|---|
| PB12 | Short press | SCAN → TRACK → SCAN; from MOTION back to SCAN |
| PB12 | Hold ≥ 1 s | Enter MOTION mode (from SCAN or TRACK) |
| PB14 | Short press | Alarm threshold 10 cm → 20 cm → 30 cm → 10 cm |

Both keys use 3-count debounce; the scanner runs every 10 ms from the main loop.
The active alarm threshold is always visible as `ALM:xxcm` in the top-right of
the radar screen.

### 5. Operating modes

**SCAN** — the servo steps through 0°–180° in 10° increments, waits 100 ms for
it to settle, takes one measurement, and stores it at the matching bearing index.
When a full there-and-back sweep completes, the polar samples are converted to
screen coordinates and the nearest obstacle of the sweep is latched.

**TRACK** — the servo is commanded to the bearing of the nearest valid target
from the last completed sweep, and re-measures every 100 ms. It follows the
latched target; it does not continuously re-acquire a moving target.

**MOTION** — MPU6050 data is sampled every 20 ms and double-integrated into a
relative X/Y trace. The threshold alarm is disabled in this mode.

> **Limitation:** accelerometer-only double integration accumulates bias, and
> sensor tilt leaks gravity into the X/Y axes. The MOTION view is a
> demonstration of relative movement, not a calibrated displacement measurement.

### 6. Proximity alarm

The alarm threshold lives in `Radar` (`Radar_SetAlarmDistance()` /
`Radar_GetAlarmDistance()`), in millimetres, defaulting to 100 mm (10 cm). In
SCAN and TRACK the main loop compares the current valid measurement against the
threshold and drives the buzzer:

```c
if (Radar_IsCurrentDistanceValid() &&
    Radar_GetCurrentDistance() <= Radar_GetAlarmDistance()) {
    Beep_On();
} else {
    Beep_Off();
}
```

Pressing PB14 advances `dis_index` through `dis_mode[] = {100, 200, 300}` and
pushes the new value into `Radar`. `RadarDisplay` renders the value as
`ALM:10cm` / `ALM:20cm` / `ALM:30cm` on the first OLED page.

### 7. UART

A received command is echoed as `<cmd> is ok\r\n` and the OLED shows
`<cmd> is ok!` for one second before the radar view resumes. Framing details
are in `Uart.*`; the main loop polls it once per iteration.

### 8. Build and flash

Two build paths produce the same firmware. Either one works; use whichever
toolchain you have installed.

#### Keil MDK-ARM (reference)

1. Open `MDK-ARM/Lidar.uvprojx` in µVision (ARMCC, target STM32F103C8).
2. Include paths are already configured: `Core/Inc`, `Module`,
   `Module/VL53L0X_ST/Core`, `Module/VL53L0X_ST/platform`, HAL `Inc` + `Inc/Legacy`,
   and CMSIS `Device/ST/STM32F1xx/Include` + `Include`.
3. *Rebuild all*, then *Download* over ST-Link and reset.

Build output goes to `MDK-ARM/Lidar/` and is not tracked. The Keil project file
keeps its original `Lidar` name because the target, output directory and
`.ioc` all reference it; renaming it buys nothing and risks breaking the build.

#### GCC (arm-none-eabi) — VS Code or terminal

Requires STM32CubeCLT (or any `arm-none-eabi-gcc` on `PATH`). The toolchain
location is set at the top of `tools/build.ps1` and in
`.vscode/tasks.json`.

```powershell
pwsh tools/build.ps1 -Hex          # build + export hex
pwsh tools/build.ps1 -Clean -Hex   # clean rebuild
```

In VS Code: `Ctrl+Shift+B` runs *OpticRadar: Build*; the command palette also
offers *Build + HEX* and *Rebuild*. Output lands in `build/gcc/` (`OpticRadar.elf`,
`.hex`, `.map`) and is not tracked.

The `.vscode/` folder carries IntelliSense settings (`c_cpp_properties.json`),
build task definitions (`tasks.json`), and editor defaults
(`settings.json`). `.clangd` mirrors the same include paths for clangd users.

#### First boot

After flashing, the OLED shows `OpticRadar / Laser Ranging / Initializing` for
one second, then `VL53 READY` (or a VL53L0X error code), then the radar view.

A `cmake/` tree and `CMakeLists.txt` are also present, exported by STM32CubeMX.
They are a **skeleton only**: the CubeMX CMake files reference no sources from
`Module/`, add no include path for it, and do not link `libm` (needed by
`cosf`/`sinf`/`sqrtf`). It does not build this firmware as-is. Use Keil or
`tools/build.ps1` instead.

### 9. Repository layout

```text
.
├── Core/
│   ├── Inc/                  CubeMX-generated headers
│   └── Src/                  main.c, gpio.c, i2c.c, tim.c, usart.c, ...
├── Module/                   Application modules
│   ├── Radar.*               Scan/track state, range data, alarm threshold
│   ├── RadarDisplay.*        Radar screen composition
│   ├── Motion.*              MPU6050 motion trace
│   ├── Servo.*               Angle → PWM
│   ├── VL53L0X.*             Sensor wrapper
│   ├── VL53L0X_ST/           ST vendor API + I²C platform layer
│   ├── mpu6050.*             Register access, scaling, calibration
│   ├── Oled.*                Framebuffer and drawing primitives
│   ├── Uart.*                Command framing and transmit
│   ├── Key.*                 Two-key scan, debounce, events
│   ├── Beep.*                Buzzer control
│   └── BreathLED.*           LED breathing / blink
├── Drivers/
│   ├── STM32F1xx_HAL_Driver/
│   └── CMSIS/                Core, Include, Device only
├── MDK-ARM/                  Keil project (Lidar.uvprojx, RTE, startup)
├── cmake/                    CubeMX CMake skeleton (unused)
├── tools/build.ps1           GCC build script (used by VS Code tasks)
├── .vscode/                  IntelliSense, build tasks, editor settings
├── Lidar.ioc                 STM32CubeMX project
├── startup_stm32f103xb.s     GCC startup file (root) + ARMCC one under MDK-ARM/
├── STM32F103xx_FLASH.ld      GCC linker script
└── README.md
```

### 10. Status

| Item | State |
|---|---|
| HAL firmware, clocks, peripherals | Done |
| VL53L0X init + ranging | Done |
| Servo scan + 19-point map | Done |
| SCAN / TRACK logic | Done, tracking limits noted above |
| OLED text, pixels, lines, arcs | Done |
| MPU6050 acquisition + calibration | Done |
| Two-key UI with 3-step alarm | Done |
| GCC build (`tools/build.ps1`) + VS Code tasks | Done |
| Motion trace accuracy | Experimental |
| CubeMX CMake skeleton | Not usable |
| Host-side visualization / logging | Not started |

### 11. License

No `LICENSE` file is currently included. Add one before distributing the code
publicly — MIT or Apache-2.0 are the usual choices for this kind of firmware.

---

<a id="简体中文"></a>

## 简体中文

### 1. 项目简介

**OpticRadar** 是运行在 STM32F103C8T6 上的舵机扫描式激光测距雷达。舵机带动
VL53L0X 飞行时间测距模块在 0°～180° 范围内往复扫描，每个测距值绑定对应角度，
经极坐标转换后绘制到 128×64 OLED 上。固件包含 SCAN / TRACK / MOTION 三种工作
模式、两路按键、三档近距离报警和一路串口命令通道。

仓库地址：`Quantumlost/OpticRadar`；构建方式：Keil MDK-ARM（参考）或 GCC（`tools/build.ps1`）。

### 2. 主要功能

- **机械扫描**：舵机 0°～180° 往复，步进 10°，一轮 19 个采样点。
- **激光测距**：VL53L0X 走 I²C，超过 400 mm 记为无效。
- **障碍物建图**：极坐标转直角坐标后绘制到 OLED。
- **目标跟踪**：舵机转向上一轮完整扫描中最近的有效目标。
- **运动轨迹（实验性）**：MPU6050 加速度二次积分绘制相对轨迹。
- **近距离报警**：低于阈值时蜂鸣，阈值可按 10 / 20 / 30 cm 三档切换。
- **双按键交互**：模式键、报警距离键，当前档位显示在屏幕上。
- **串口通道**：USART1，115200 8N1，命令回显。

### 3. 硬件组成

| 部件 | 型号 / 接口 | 说明 |
|---|---|---|
| 主控 | STM32F103C8T6 | Cortex-M3，8 MHz HSE ×9 得 72 MHz |
| 测距模块 | ST VL53L0X | I²C，本固件有效范围 400 mm |
| 扫描执行机构 | 舵机 | TIM3_CH1，50 Hz PWM（PSC 71，ARR 19999） |
| 惯性传感器 | MPU6050 | 加速度计 + 陀螺仪，I²C |
| 显示 | 128×64 OLED（SSD1306） | I²C 地址 `0x78`，显存驻留 RAM |
| 蜂鸣器 | 有源蜂鸣器 | GPIO 输出，低电平触发 |
| 模式按键 | 轻触按键 | PB12，内部上拉，低电平有效 |
| 报警距离按键 | 轻触按键 | PB14，低电平有效，上拉由固件使能 |
| 状态 LED | 板载 LED | PC13，低电平点亮 |
| 上位机通信 | USART1 | 115200 8N1 |

### 4. 引脚分配

| 功能 | 引脚 | 配置 |
|---|---|---|
| I²C1 SCL / SDA（VL53L0X、MPU6050、OLED） | PB6 / PB7 | 复用开漏 |
| 舵机 PWM | PA6 | TIM3_CH1，50 Hz |
| 蜂鸣器 | PB0 | 推挽输出，低电平触发 |
| 模式按键 | PB12 | 输入，上拉，低电平有效 |
| 报警距离按键 | PB14 | 输入，低电平有效 |
| USART1 TX / RX | PA9 / PA10 | 115200 8N1 |
| 状态 LED | PC13 | 推挽输出，低电平点亮 |
| SWD 调试 | PA13 / PA14 | SWDIO / SWCLK |

复现硬件时注意两点：

- 三路 I²C 设备共用 I²C1，需确认模块地址与总线上拉电阻。
- `Lidar.ioc` 里 **PB14 是浮空输入**（只有 PB12 在 CubeMX 中配了上拉）。固件在
  `Key_Init()` 内统一使能了 PB12/PB14 的内部上拉，因此按键可以直接一端接 GND、
  一端接 PB14。若从 CubeMX 重新生成工程，记得在 `.ioc` 中给 PB14 设置
  `GPIO_PuPd=GPIO_PULLUP`。

### 5. 按键映射

| 按键 | 动作 | 效果 |
|---|---|---|
| PB12 | 短按 | SCAN → TRACK → SCAN；MOTION 下回到 SCAN |
| PB12 | 长按 ≥ 1 s | 进入 MOTION 模式（SCAN / TRACK 均可） |
| PB14 | 短按 | 报警阈值 10 cm → 20 cm → 30 cm → 10 cm 循环 |

两路按键均为 3 次计数消抖，扫描在主循环中每 10 ms 执行一次。当前报警档位常显在
雷达界面右上角，格式为 `ALM:xxcm`。

### 6. 工作模式

**SCAN**：舵机按 10° 步进在 0°～180° 间往复，每个角度等待 100 ms 稳定后测距一次，
按下标存入对应角度。一轮往返结束后做极坐标到屏幕坐标转换，并锁定本轮最近障碍物。

**TRACK**：舵机转到上一轮扫描中最近有效目标的角度，每 100 ms 复测一次。跟踪的是
已锁定的目标，**不具备连续重新捕获移动目标的能力**。

**MOTION**：MPU6050 每 20 ms 采样一次，二次积分得到相对 X/Y 轨迹；该模式下关闭
蜂鸣报警。

> **限制**：仅用加速度计做二次积分会累积零偏误差，姿态倾斜也会把重力分量泄漏到
> X/Y 轴。该界面是相对运动的演示，不能当作标定过的位移测量结果。

### 7. 报警逻辑

阈值保存在 `Radar` 模块（`Radar_SetAlarmDistance()` / `Radar_GetAlarmDistance()`），
单位 mm，默认 100 mm（10 cm）。SCAN 与 TRACK 下主循环拿当前有效测量值与阈值比较：

```c
if (Radar_IsCurrentDistanceValid() &&
    Radar_GetCurrentDistance() <= Radar_GetAlarmDistance()) {
    Beep_On();
} else {
    Beep_Off();
}
```

按 PB14 时 `dis_index` 在 `dis_mode[] = {100, 200, 300}` 里循环，并把新值写回
`Radar`；`RadarDisplay` 在第 0 页绘制 `ALM:10cm` / `ALM:20cm` / `ALM:30cm`。

### 8. 串口通信

收到命令后回显 `<cmd> is ok\r\n`，同时在 OLED 上显示 `<cmd> is ok!` 并保持 1 秒，
之后恢复雷达界面。具体判帧方式见 `Uart.*`，主循环每轮轮询一次。

### 9. 编译与烧录

两条构建路径产出同一份固件，装了哪套工具链就用哪条。

#### Keil MDK-ARM（参考）

1. 用 µVision 打开 `MDK-ARM/Lidar.uvprojx`（ARMCC，目标 STM32F103C8）。
2. include 路径已配置好：`Core/Inc`、`Module`、`Module/VL53L0X_ST/Core`、
   `Module/VL53L0X_ST/platform`、HAL `Inc` 与 `Inc/Legacy`、CMSIS
   `Device/ST/STM32F1xx/Include` 与 `Include`。
3. *Rebuild all*，再用 ST-Link *Download* 后复位。

编译产物输出到 `MDK-ARM/Lidar/`，不入库。Keil 工程文件保留原名 `Lidar`：Target、
输出目录和 `.ioc` 都引用它，改名没有收益，反而容易把工程弄坏。

#### GCC（arm-none-eabi）—— VS Code 或终端

需要安装 STM32CubeCLT，或 `PATH` 中已有 `arm-none-eabi-gcc`。工具链位置写在
`tools/build.ps1` 顶部；`.vscode/settings.json` 会把它加到 VS Code 终端的 `PATH`。

```powershell
pwsh tools/build.ps1 -Hex          # 编译并导出 hex
pwsh tools/build.ps1 -Clean -Hex   # 清理后重新编译
```

VS Code 里按 `Ctrl+Shift+B` 执行 *OpticRadar: Build*，命令面板里另有
*Build + HEX* 和 *Rebuild*。产物在 `build/gcc/`（`OpticRadar.elf`、`.hex`、
`.map`），不入库。

`.vscode/` 提供 IntelliSense 配置（`c_cpp_properties.json`）、构建任务
（`tasks.json`）和编辑器默认设置（`settings.json`）；`.clangd` 为 clangd 用户
提供同一套 include 路径。

#### 开机画面

烧录后 OLED 先显示 `OpticRadar / Laser Ranging / Initializing`（约 1 秒），随后是
`VL53 READY`（或 VL53L0X 错误码），再进入雷达界面。

仓库里的 `cmake/` 与 `CMakeLists.txt` 是 STM32CubeMX 导出的**骨架**：没有引用
`Module/` 下的业务源文件、没有加入该目录的 include 路径、也没有链接 `libm`
（`cosf`/`sinf`/`sqrtf` 需要）。当前状态下它编译不通过，请使用 Keil 或
`tools/build.ps1`。

### 10. 目录结构

```text
.
├── Core/
│   ├── Inc/                  CubeMX 生成的头文件
│   └── Src/                  main.c、gpio.c、i2c.c、tim.c、usart.c 等
├── Module/                   业务模块
│   ├── Radar.*               扫描/跟踪状态、距离数据、报警阈值
│   ├── RadarDisplay.*        雷达界面绘制
│   ├── Motion.*              MPU6050 运动轨迹
│   ├── Servo.*               角度 → PWM
│   ├── VL53L0X.*             测距模块封装
│   ├── VL53L0X_ST/           ST 官方 API 与 I²C 平台层
│   ├── mpu6050.*             寄存器访问、换算、校准
│   ├── Oled.*                显存与绘图原语
│   ├── Uart.*                命令判帧与发送
│   ├── Key.*                 双按键扫描、消抖、事件
│   ├── Beep.*                蜂鸣器控制
│   └── BreathLED.*           呼吸灯 / 闪烁
├── Drivers/
│   ├── STM32F1xx_HAL_Driver/
│   └── CMSIS/                仅保留 Core、Include、Device
├── MDK-ARM/                  Keil 工程（Lidar.uvprojx、RTE、启动文件）
├── cmake/                    CubeMX 的 CMake 骨架（当前未使用）
├── tools/build.ps1           GCC 构建脚本（VS Code 任务调用）
├── .vscode/                  IntelliSense、构建任务、编辑器设置
├── Lidar.ioc                 STM32CubeMX 工程
├── startup_stm32f103xb.s     GCC 启动文件（根目录），ARMCC 版本在 MDK-ARM/ 下
├── STM32F103xx_FLASH.ld      GCC 链接脚本
└── README.md
```

### 11. 项目状态

| 项目 | 状态 |
|---|------|
| HAL 固件、时钟、外设初始化 | 已完成 |
| VL53L0X 初始化与测距 | 已完成 |
| 舵机扫描与 19 点建图 | 已完成 |
| SCAN / TRACK 逻辑 | 已完成，跟踪存在上述局限 |
| OLED 文字、像素、直线、圆弧 | 已完成 |
| MPU6050 采集与校准 | 已完成 |
| 双按键 + 三档报警 | 已完成 |
| GCC 构建（`tools/build.ps1`）与 VS Code 任务 | 已完成 |
| 运动轨迹精度 | 实验性 |
| CubeMX 导出的 CMake 骨架 | 不可用 |
| 上位机可视化 / 数据记录 | 未开始 |

### 12. 许可证

仓库目前没有 `LICENSE` 文件。公开发布前建议补一份，这类固件常用 MIT 或
Apache-2.0。
