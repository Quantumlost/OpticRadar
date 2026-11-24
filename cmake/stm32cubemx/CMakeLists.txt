cmake_minimum_required(VERSION 3.22)
# Enable CMake support for ASM and C languages
enable_language(C ASM)
# STM32CubeMX generated symbols (macros)
set(MX_Defines_Syms 
	USE_HAL_DRIVER 
	STM32F103xB
    $<$<CONFIG:Debug>:DEBUG>
)

# STM32CubeMX generated include paths
set(MX_Include_Dirs
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/CMSIS/Device/ST/STM32F1xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/CMSIS/Include
)

# STM32CubeMX generated application sources
set(MX_Application_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/gpio.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/i2c.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/tim.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/usart.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/stm32f1xx_it.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/stm32f1xx_hal_msp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/sysmem.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/syscalls.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../startup_stm32f103xb.s
)

# STM32 HAL/LL Drivers
set(STM32_Drivers_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/system_stm32f1xx.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_i2c.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_dma.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_cortex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_pwr.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_flash.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_flash_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_exti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_uart.c
)

# 用户自写业务模块 + VL53L0X 驱动（仅 STM32 平台层，不含 Windows PC 通信文件）
# 用户自写业务模块
set(MODULE_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Beep.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/BreathLED.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Key.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Laser_diode.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Map.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Mpu6050.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Oled.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Radar.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Rotating.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/Serial.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/View.c
)

# VL53L0X 第三方测距驱动（独立目标，仅抑制第三方风格告警，不改动库源码）
set(VL53L0X_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_api.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_api_calibration.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_api_core.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_api_ranging.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_api_strings.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl530x_api_port.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Module/VL53L0X/vl53l0x_stm32.c
)

# Drivers Midllewares



# Link directories setup
set(MX_LINK_DIRS

)
# Project static libraries
set(MX_LINK_LIBS 
    STM32_Drivers
    ${TOOLCHAIN_LINK_LIBRARIES}
    
)
# Interface library for includes and symbols
add_library(stm32cubemx INTERFACE)
target_include_directories(stm32cubemx INTERFACE ${MX_Include_Dirs})
target_compile_definitions(stm32cubemx INTERFACE ${MX_Defines_Syms})

# Create STM32_Drivers static library
add_library(STM32_Drivers OBJECT)
target_sources(STM32_Drivers PRIVATE ${STM32_Drivers_Src})
target_link_libraries(STM32_Drivers PUBLIC stm32cubemx)

# VL53L0X 第三方驱动静态目标：对库源码抑制 -Wextra 下的风格类告警
add_library(VL53L0X_Drivers OBJECT)
target_sources(VL53L0X_Drivers PRIVATE ${VL53L0X_Src})
target_link_libraries(VL53L0X_Drivers PUBLIC stm32cubemx)
target_compile_options(VL53L0X_Drivers PRIVATE
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-absolute-value
)


# Add STM32CubeMX generated application sources to the project
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${MX_Application_Src} ${MODULE_Src})

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE ${MX_LINK_DIRS})

# Add libraries to the project
target_link_libraries(${CMAKE_PROJECT_NAME} ${MX_LINK_LIBS} VL53L0X_Drivers)

# Add the map file to the list of files to be removed with 'clean' target
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map)

# Validate that STM32CubeMX code is compatible with C standard
if((CMAKE_C_STANDARD EQUAL 90) OR (CMAKE_C_STANDARD EQUAL 99))
    message(ERROR "Generated code requires C11 or higher")
endif()
