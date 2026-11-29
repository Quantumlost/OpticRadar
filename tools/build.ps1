# OpticRadar GCC 构建脚本（VSCode 任务调用，也可直接在终端运行）
# 用法: pwsh tools/build.ps1 [-Clean] [-Hex]
param(
    [switch]$Clean,
    [switch]$Hex
)

$ErrorActionPreference = "Stop"

$Toolchain = "D:\STM32CubeCLT_1.22.0\GNU-tools-for-STM32\bin"
if (-not (Test-Path $Toolchain)) {
    Write-Host "toolchain not found: $Toolchain" -ForegroundColor Red
    exit 1
}
$env:PATH = "$Toolchain;$env:PATH"

$Out = "build/gcc"
$Name = "OpticRadar"

if ($Clean -and (Test-Path $Out)) {
    Remove-Item $Out -Recurse -Force
}
New-Item -ItemType Directory -Force $Out | Out-Null

$Include = @(
    "Core/Inc",
    "Module",
    "Module/VL53L0X_ST/Core",
    "Module/VL53L0X_ST/platform",
    "Drivers/STM32F1xx_HAL_Driver/Inc",
    "Drivers/STM32F1xx_HAL_Driver/Inc/Legacy",
    "Drivers/CMSIS/Device/ST/STM32F1xx/Include",
    "Drivers/CMSIS/Include"
) | ForEach-Object { "-I$_" }

$Sources = @(
    Get-ChildItem Core/Src/*.c
    Get-ChildItem Module/*.c
    Get-ChildItem Module/VL53L0X_ST/Core/*.c
    Get-ChildItem Module/VL53L0X_ST/platform/*.c
    Get-ChildItem Drivers/STM32F1xx_HAL_Driver/Src/*.c
    Get-Item startup_stm32f103xb.s
) | ForEach-Object { "$_" }

$Flags = @(
    "-mcpu=cortex-m3", "-mthumb", "-Os", "-g",
    "-ffunction-sections", "-fdata-sections",
    "-DUSE_HAL_DRIVER", "-DSTM32F103xB",
    "-std=gnu11", "-Wall"
)

Write-Host "building $Name ($($Sources.Count) files)..." -ForegroundColor Cyan

& arm-none-eabi-gcc @Flags @Include `
    "-TSTM32F103xx_FLASH.ld" `
    "-Wl,--gc-sections" `
    "-Wl,-Map=$Out/$Name.map" `
    "-specs=nano.specs" `
    "-o" "$Out/$Name.elf" `
    @Sources "-lm"

if ($LASTEXITCODE -ne 0) {
    Write-Host "build failed" -ForegroundColor Red
    exit $LASTEXITCODE
}

& arm-none-eabi-size "$Out/$Name.elf"

if ($Hex) {
    & arm-none-eabi-objcopy -O ihex "$Out/$Name.elf" "$Out/$Name.hex"
    Write-Host "hex -> $Out/$Name.hex" -ForegroundColor Green
}
