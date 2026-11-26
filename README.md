# OpticRadar

[English](#english) \| [简体中文](#简体中文)

**OpticRadar** is an STM32F103C8T6-based mechanical-scanning optical
ranging and visualization prototype. It combines servo-controlled
scanning, VL53L0X time-of-flight ranging, OLED visualization, MPU6050
motion sensing, and interactive operating modes.

Repository: `Quantumlost/OpticRadar`\
Firmware / project name: **OpticRadar**

------------------------------------------------------------------------

`<a id="english">`{=html}`</a>`{=html}

## English

### 1. Project overview

OpticRadar is an embedded-system prototype that demonstrates how a
low-cost microcontroller can coordinate ranging, motion sensing,
actuation, data processing, and real-time visualization.

A servo rotates the VL53L0X ranging sensor across a horizontal angular
range. The firmware associates each measurement with its corresponding
bearing, builds a range map, and renders the result on a 128 × 64 OLED.

The project also integrates an MPU6050 inertial measurement unit. In
addition to displaying sensor information, the firmware includes an
experimental Motion mode for drawing a relative movement trace. This
IMU-based trace is intended for demonstration and algorithm development;
it is not a precision displacement measurement system.

Main capabilities:

-   **Mechanical scanning** -- servo-controlled sweep from 0° to 180°
    and back.
-   **Distance measurement** -- VL53L0X time-of-flight ranging over I²C.
-   **Obstacle mapping** -- bearing-indexed range data and
    polar-to-Cartesian conversion.
-   **Target tracking** -- servo points toward the nearest valid target
    found in a completed scan.
-   **Motion sensing** -- MPU6050 accelerometer and gyroscope data
    acquisition.
-   **Motion visualization** -- experimental relative trajectory display
    on the OLED.
-   **User interaction** -- operating-mode key, proximity buzzer, status
    LED, and UART command channel.

### 2. Hardware

  -----------------------------------------------------------------------
  Component               Device / interface      Description
  ----------------------- ----------------------- -----------------------
  MCU                     STM32F103C8T6           ARM Cortex-M3,
                                                  configured for 72 MHz

  Distance sensor         ST VL53L0X              I²C time-of-flight
                                                  ranging

  Servo                   Hobby servo, TIM3_CH1   50 Hz PWM position
                                                  control

  IMU                     MPU6050                 Accelerometer and
                                                  gyroscope

  Display                 128 × 64 OLED           I²C framebuffer display

  Buzzer                  Active buzzer           Active-low proximity
                                                  alarm

  Mode key                Tactile switch          Active-low input with
                                                  pull-up

  Status LED              On-board LED, PC13      Active-low status
                                                  indication

  Host interface          USART1                  115200 baud, 8 data
                                                  bits, no parity, 1 stop
                                                  bit
  -----------------------------------------------------------------------

#### Pin assignment

  Peripheral                       MCU pin      Configuration
  -------------------------------- ------------ ---------------------------------
  I²C1: VL53L0X / MPU6050 / OLED   PB6 / PB7    SCL / SDA
  Servo PWM                        PA6          TIM3_CH1
  Buzzer                           PB0          GPIO output, active-low
  Mode key                         PB12         GPIO input, pull-up, active-low
  USART1 TX / RX                   PA9 / PA10   115200 8N1
  Status LED                       PC13         GPIO output, active-low

The I²C devices share the I²C1 bus. Check the actual module wiring and
device address configuration when reproducing the hardware.

### 3. Development environment

-   **STM32CubeMX** -- clock, pin, and peripheral configuration.
-   **STM32F1xx HAL** -- peripheral driver layer.
-   **Keil MDK-ARM / µVision** -- primary project build and ST-Link
    download workflow.
-   **ST VL53L0X API** -- vendor ranging API integrated into the
    project.
-   **C language** -- application and peripheral modules.

The repository also contains CMake-related files. The Keil project is
the primary build path described by the current project configuration;
treat the alternative CMake route as work in progress until its source
paths and build configuration have been verified.

### 4. Firmware architecture

The firmware is organized into modules with separate responsibilities:

  -----------------------------------------------------------------------
  Module                              Responsibility
  ----------------------------------- -----------------------------------
  `Radar.*`                           Scan/track state, angle and range
                                      data, target selection, coordinate
                                      conversion

  `RadarDisplay.*`                    Radar-screen composition and OLED
                                      rendering

  `Motion.*`                          MPU6050 sampling, relative motion
                                      calculation, trajectory storage and
                                      display

  `Servo.*`                           Servo angle-to-PWM control

  `VL53L0X.*`                         Ranging sensor wrapper and
                                      measurement interface

  `VL53L0X_ST/`                       ST vendor API and platform I²C
                                      layer

  `mpu6050.*`                         MPU6050 register access, data
                                      conversion and calibration

  `Attitude.*`                        Roll/pitch estimation module;
                                      integration status should be
                                      checked against the current source

  `Oled.*`                            OLED framebuffer, text, pixel and
                                      line drawing primitives

  `Uart.*`                            UART receive framing, command
                                      retrieval and transmission

  `Key.*`                             Key scanning, debounce and event
                                      generation

  `Beep.*`                            Buzzer control

  `BreathLED.*`                       LED blink and breathing effects
  -----------------------------------------------------------------------

`Radar` manages radar data and operating logic. `RadarDisplay` handles
radar-screen rendering. `Motion` handles the experimental motion view.
Peripheral modules encapsulate their corresponding hardware interfaces,
while `main.c` initializes the modules and schedules periodic work.

### 5. Operating modes

The firmware includes three operating modes.

#### SCAN -- mechanical scanning

-   The servo sweeps between 0° and 180°.
-   The sensor takes a distance measurement at each scan bearing after
    the servo has settled.
-   Measurements are associated with their corresponding angles.
-   Invalid or out-of-range measurements are treated as invalid rather
    than being retained as valid obstacle points.
-   The completed scan data is converted from polar coordinates to
    screen coordinates for display.

The current project configuration describes a 10° scan step and a 400 mm
display/range validity threshold. Confirm these values against the
current source if they have been changed.

#### TRACK -- target tracking

-   The firmware uses the nearest valid target from the most recently
    completed scan.
-   The servo is commanded toward that target's bearing.
-   The OLED indicates the tracking state and target position.

This mode follows the target information available from the completed
scan. Continuous reacquisition of a moving target depends on the current
tracking implementation and should not be assumed unless it has been
tested.

#### MOTION -- experimental movement trace

-   The MPU6050 provides accelerometer data for the motion calculation.
-   The firmware estimates relative movement in the sensor's X/Y plane.
-   The OLED displays the estimated coordinates and a stored trajectory.
-   The display uses a scrolling coordinate window when the trace moves
    beyond the active screen area.

**Important limitation:** accelerometer-only double integration
accumulates bias and drift. Sensor tilt also changes the gravity
components measured on the X/Y axes. Therefore, this mode is an
experimental visualization of relative motion, not a calibrated or
reliable measurement of real-world displacement. Accurate planar
tracking would require additional sensing, such as an optical-flow
sensor or an external reference.

#### Mode-key interaction

The current application logic uses key events to switch between radar
modes and enter Motion mode. Check the key-event handling in `main.c`
and `Key.*` for the exact short-press and long-press behavior of the
firmware version being built.

### 6. Measurement and display flow

``` mermaid
flowchart TD
    A[System initialization] --> B{Operating mode}
    B -->|SCAN| C[Move servo to scan bearing]
    C --> D[Wait for servo to settle]
    D --> E[Read VL53L0X]
    E --> F[Validate and store range]
    F --> G{Scan completed?}
    G -->|No| C
    G -->|Yes| H[Update radar map and nearest target]
    H --> I[Render radar display]
    B -->|TRACK| J[Use nearest target from completed scan]
    J --> K[Command servo toward target]
    K --> I
    B -->|MOTION| L[Read MPU6050]
    L --> M[Update relative motion estimate]
    M --> N[Store and render trajectory]
```

### 7. UART interface

The firmware includes a USART1 command/echo channel.

-   Interface: USART1, 115200 8N1.
-   Commands are received through the UART module.
-   The firmware returns an acknowledgement in the form `<cmd> is ok`.
-   The OLED can temporarily display the received command response
    before returning to the normal application view.

The exact frame termination and display-hold behavior should be checked
against the current `Uart.*` and `main.c` implementation.

### 8. Build and flash

1.  Open the Keil project in the repository.
2.  Check that the device is configured as STM32F103C8T6 / STM32F103xB
    as appropriate for the target board.
3.  Build or rebuild the project.
4.  Connect the board using ST-Link.
5.  Download the firmware and reset the board.
6.  Verify the OLED, sensor initialization, servo movement, key input,
    buzzer, and UART output.

The original project tree uses the following Keil project path:

``` text
MDK-ARM/Lidar.uvprojx
```

The internal project filename may retain the earlier `Lidar` name; the
repository and firmware project identity is **OpticRadar**. Do not
rename project files or paths unless the corresponding Keil references
and build configuration are updated as well.

### 9. Project status

The status below distinguishes the established radar functions from the
experimental motion feature. Update it as hardware tests and source
changes are completed.

  -----------------------------------------------------------------------
  Feature                             Status
  ----------------------------------- -----------------------------------
  STM32F103C8T6 HAL-based firmware    Implemented

  VL53L0X initialization and ranging  Implemented
  integration                         

  Servo-controlled mechanical         Implemented
  scanning                            

  Radar range data and map rendering  Implemented

  SCAN / TRACK operating logic        Implemented; tracking limitations
                                      remain

  OLED text and graphics primitives   Implemented

  MPU6050 data acquisition            Implemented

  UART command/echo                   Implemented

  Buzzer and status LED control       Implemented

  Motion-mode relative trajectory     Under development / requires
  display                             continued validation

  Reliable metric-accurate planar     Not implemented
  displacement                        

  Continuous moving-target            Planned / implementation-dependent
  reacquisition                       

  Host-side visualization and data    Planned
  logging                             
  -----------------------------------------------------------------------

### 10. Repository structure

The following is the structure documented by the current project README.
Check the actual repository tree before relying on every path.

``` text
.
├── Core/
│   ├── Inc/
│   └── Src/
├── Module/
│   ├── Radar.*
│   ├── RadarDisplay.*
│   ├── Motion.*
│   ├── Servo.*
│   ├── VL53L0X.*
│   ├── VL53L0X_ST/
│   ├── mpu6050.*
│   ├── Attitude.*
│   ├── Oled.*
│   ├── Uart.*
│   ├── Key.*
│   ├── Beep.*
│   └── BreathLED.*
├── Drivers/
├── MDK-ARM/
├── cmake/
├── APP/
├── System/
├── Lidar.ioc
├── CMakeLists.txt
├── CMakePresets.json
├── startup_stm32f103xb.s
├── STM32F103xx_FLASH.ld
└── README.md
```

### 11. Future work

-   Improve Motion-mode display and trajectory continuity.
-   Evaluate motion-estimation drift and investigate sensor-fusion or
    optical-flow solutions.
-   Improve tracking behavior for moving targets.
-   Add host-side visualization and measurement logging.
-   Reconcile and verify the alternative CMake build configuration.
-   Add hardware photographs, OLED screenshots, and a demonstration
    video.

### 12. License

See [LICENSE](LICENSE).

------------------------------------------------------------------------

`<a id="简体中文">`{=html}`</a>`{=html}

## 简体中文

### 1. 项目简介

**OpticRadar** 是一个基于 STM32F103C8T6
的机械扫描式光学测距与可视化原型项目。项目将舵机控制、VL53L0X
飞行时间测距、MPU6050 惯性传感、OLED
图形显示和串口交互整合在同一套嵌入式固件中。

系统通过舵机带动 VL53L0X
在一定角度范围内扫描，将每个测距结果与对应角度关联，形成距离数据，并在
128 × 64 OLED 上绘制雷达地图。

项目同时集成 MPU6050。除传感器数据读取与显示外，固件还包含实验性的
Motion 运动轨迹模式，用于在 OLED
上绘制相对运动轨迹。该功能主要用于嵌入式开发与算法验证，**不属于高精度位移测量系统**。

主要功能：

-   **机械扫描**：舵机带动测距模块在 0°～180° 范围内往复扫描。
-   **距离测量**：通过 I²C 读取 VL53L0X 飞行时间测距数据。
-   **障碍物建图**：按角度保存距离数据，并进行极坐标到屏幕坐标的转换。
-   **目标跟踪**：根据最近一次完整扫描得到的最近有效目标，控制舵机转向对应角度。
-   **运动传感**：读取 MPU6050 加速度计和陀螺仪数据。
-   **运动轨迹显示**：实验性地估算平面相对运动，并在 OLED 上绘制轨迹。
-   **人机交互**：模式按键、近距离蜂鸣报警、状态 LED 和 UART
    串口命令通道。

### 2. 硬件组成

  部件           型号 / 接口      说明
  -------------- ---------------- --------------------------------------
  主控 MCU       STM32F103C8T6    ARM Cortex-M3，系统时钟配置为 72 MHz
  激光测距模块   ST VL53L0X       I²C 飞行时间测距
  扫描执行机构   舵机，TIM3_CH1   50 Hz PWM 位置控制
  惯性传感器     MPU6050          加速度计与陀螺仪
  显示模块       128 × 64 OLED    I²C 帧缓冲显示
  蜂鸣器         有源蜂鸣器       低电平触发的近距离报警
  模式按键       轻触按键         上拉输入，低电平有效
  状态 LED       板载 LED，PC13   低电平点亮
  上位机通信     USART1           115200 波特率，8N1

#### 引脚分配

  外设                             MCU 引脚     配置
  -------------------------------- ------------ -----------------------------
  I²C1：VL53L0X / MPU6050 / OLED   PB6 / PB7    SCL / SDA
  舵机 PWM                         PA6          TIM3_CH1
  蜂鸣器                           PB0          GPIO 输出，低电平触发
  模式按键                         PB12         GPIO 输入，上拉，低电平有效
  USART1 TX / RX                   PA9 / PA10   115200 8N1
  状态 LED                         PC13         GPIO 输出，低电平点亮

VL53L0X、MPU6050 和 OLED 共用 I²C1
总线。复现硬件时，应根据实际模块检查接线、电平和设备地址配置。

### 3. 开发环境

-   **STM32CubeMX**：时钟、引脚和外设配置。
-   **STM32F1xx HAL**：STM32 外设驱动抽象层。
-   **Keil MDK-ARM / µVision**：主要编译、构建和 ST-Link 烧录环境。
-   **ST VL53L0X API**：集成的 ST 官方测距 API。
-   **C 语言**：应用程序与外设模块开发。

仓库中还保留了 CMake 相关文件。目前 README 所依据的工程配置以 Keil
为主要构建路径；在 CMake
的源码路径和构建配置完成核对前，应将其视为待完善的备选构建方案。

### 4. 软件架构

项目采用模块化结构，各模块负责相对独立的功能：

  ----------------------------------------------------------------------------------------
  模块                                主要职责
  ----------------------------------- ----------------------------------------------------
  `Radar.*`                           扫描与跟踪状态、角度和距离数据、目标选择、坐标转换

  `RadarDisplay.*`                    雷达界面组织与 OLED 绘制

  `Motion.*`                          MPU6050 采样、相对运动计算、轨迹保存与显示

  `Servo.*`                           舵机角度与 PWM 脉宽控制

  `VL53L0X.*`                         测距模块封装与测量接口

  `VL53L0X_ST/`                       ST 官方 API 及底层 I²C 平台接口

  `mpu6050.*`                         MPU6050 寄存器访问、数据换算与校准

  `Attitude.*`                        横滚角 /
                                      俯仰角估算模块，是否已接入主循环需以当前源码为准

  `Oled.*`                            OLED 帧缓冲、文字、像素和直线绘制

  `Uart.*`                            串口接收判帧、命令提取与发送

  `Key.*`                             按键扫描、消抖和事件生成

  `Beep.*`                            蜂鸣器控制

  `BreathLED.*`                       LED 闪烁与呼吸灯效果
  ----------------------------------------------------------------------------------------

其中，`Radar` 负责雷达数据和工作逻辑，`RadarDisplay`
负责雷达界面绘制，`Motion`
负责实验性的运动轨迹界面。外设模块封装各自的硬件接口，`main.c`
负责模块初始化和周期调度。

### 5. 工作模式

固件包含三种工作模式。

#### SCAN ------ 机械扫描模式

-   舵机在 0°～180° 范围内往复运动。
-   舵机到达扫描角度并稳定后，VL53L0X 执行测距。
-   每个测量值与对应的扫描角度关联保存。
-   无效或超出有效范围的测量结果按无效数据处理，不作为有效障碍物点保留。
-   完成一轮扫描后，将极坐标测量数据转换为屏幕坐标并绘制雷达地图。

当前项目配置文档记录的扫描步进为 10°，距离有效范围门限为 400
mm。若源码中的参数已经调整，应以当前实际代码为准。

#### TRACK ------ 目标跟踪模式

-   使用最近一次完整扫描得到的最近有效目标。
-   控制舵机转向该目标对应的角度。
-   OLED 显示跟踪状态和目标位置。

当前模式依据已完成扫描的数据确定目标。是否能够持续重新识别移动目标，取决于当前跟踪代码的实现和实测结果，不能默认视为已经具备连续动态重捕获能力。

#### MOTION ------ 实验性运动轨迹模式

-   使用 MPU6050 获取加速度数据。
-   估算传感器在 X/Y 平面内的相对运动。
-   OLED 显示估算坐标和保存的运动轨迹。
-   当轨迹超出屏幕活动区域时，通过滚动显示窗口继续绘制。

**重要限制：**
仅依靠加速度计进行二次积分会受到零偏和噪声影响，误差会随时间累积；传感器姿态变化也会改变
X/Y
轴上的重力分量。因此，该模式目前属于相对运动轨迹的实验性可视化，不能作为真实位移的精确测量结果。若要实现可靠的桌面平面轨迹测量，需要考虑光流传感器或外部定位等额外测量手段。

#### 按键交互

当前应用通过按键事件切换雷达模式并进入 Motion
模式。短按、长按的具体行为应以当前构建版本中的 `main.c` 和 `Key.*`
实现为准。

### 6. 测距与显示流程

``` mermaid
flowchart TD
    A[系统初始化] --> B{当前工作模式}
    B -->|SCAN| C[舵机转到扫描角度]
    C --> D[等待舵机稳定]
    D --> E[读取 VL53L0X]
    E --> F[判断有效性并保存距离]
    F --> G{是否完成一轮扫描}
    G -->|否| C
    G -->|是| H[更新雷达地图与最近目标]
    H --> I[绘制雷达界面]
    B -->|TRACK| J[读取最近一次扫描的目标]
    J --> K[控制舵机转向目标]
    K --> I
    B -->|MOTION| L[读取 MPU6050]
    L --> M[更新相对运动估算]
    M --> N[保存并绘制运动轨迹]
```

### 7. UART 串口通信

项目包含基于 USART1 的串口命令与回显通道。

-   接口：USART1，115200 8N1。
-   通过 UART 模块接收命令。
-   固件返回 `<cmd> is ok` 格式的确认信息。
-   OLED 可以短暂显示收到的命令及响应，之后恢复正常界面。

具体的命令结束判定方式和 OLED 显示保持时间，应以当前 `Uart.*` 和
`main.c` 的实现为准。

### 8. 编译与烧录

1.  使用 Keil 打开仓库中的工程文件。
2.  检查目标芯片是否配置为 STM32F103C8T6 / STM32F103xB。
3.  执行 Build 或 Rebuild。
4.  使用 ST-Link 连接开发板。
5.  下载固件并复位开发板。
6.  依次检查 OLED、传感器初始化、舵机运动、按键、蜂鸣器和串口输出。

原始工程目录中记录的 Keil 工程路径为：

``` text
MDK-ARM/Lidar.uvprojx
```

Keil 工程文件可能仍保留早期的 `Lidar` 文件名；仓库及固件项目名称为
**OpticRadar**。除非同步更新 Keil
工程引用和构建配置，否则不要仅为了统一名称而直接重命名工程文件或目录。

### 9. 项目进度

下表将已经建立的雷达功能与仍在完善的运动轨迹功能区分开。随着代码修改和实物测试推进，应及时更新状态。

  功能                           当前状态
  ------------------------------ ---------------------------
  STM32F103C8T6 + HAL 固件框架   已实现
  VL53L0X 初始化与测距集成       已实现
  舵机机械扫描                   已实现
  雷达距离数据管理与地图显示     已实现
  SCAN / TRACK 工作逻辑          已实现，跟踪能力仍有局限
  OLED 文字与图形绘制            已实现
  MPU6050 数据读取               已实现
  UART 命令与回显                已实现
  蜂鸣器与状态 LED 控制          已实现
  Motion 模式相对轨迹显示        开发与验证中
  高精度平面位移测量             尚未实现
  移动目标连续重捕获             计划完善 / 取决于当前实现
  上位机可视化与数据记录         计划中

### 10. 仓库目录

以下为原 README 记录的工程结构。具体目录和文件应以当前仓库实际内容为准。

``` text
.
├── Core/
│   ├── Inc/
│   └── Src/
├── Module/
│   ├── Radar.*
│   ├── RadarDisplay.*
│   ├── Motion.*
│   ├── Servo.*
│   ├── VL53L0X.*
│   ├── VL53L0X_ST/
│   ├── mpu6050.*
│   ├── Attitude.*
│   ├── Oled.*
│   ├── Uart.*
│   ├── Key.*
│   ├── Beep.*
│   └── BreathLED.*
├── Drivers/
├── MDK-ARM/
├── cmake/
├── APP/
├── System/
├── Lidar.ioc
├── CMakeLists.txt
├── CMakePresets.json
├── startup_stm32f103xb.s
├── STM32F103xx_FLASH.ld
└── README.md
```

### 11. 后续计划

-   完善 Motion 模式的界面布局与轨迹连续性。
-   评估运动估算的漂移问题，研究姿态补偿、传感器融合或光流位移测量方案。
-   改进 TRACK 模式对移动目标的跟踪能力。
-   增加上位机可视化和测量数据记录。
-   核对并完善 CMake 构建配置。
-   补充硬件实物照片、OLED 运行截图和项目演示视频。

### 12. 许可证

许可证信息见 [LICENSE](LICENSE)。
