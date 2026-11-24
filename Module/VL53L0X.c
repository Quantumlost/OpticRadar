#include "VL53L0X.h"
#include "stm32f1xx_hal_def.h"
#include "vl53l0x_platform.h"
#include "i2c.h"
#include <stdint.h>

static VL53L0X_Dev_t VL53L0X_Dev;

static VL53L0X_Error vl53_status = VL53L0X_ERROR_NONE;

static uint8_t vl53_init_stage = 0;

// 测量数据
static VL53L0X_RangingMeasurementData_t VL53L0X_Measurement;

VL53L0X_Error VL53L0X_Init(void) {
    uint8_t VhvSettings = 0;
    uint8_t PhaseCal = 0;
    // 外设
    VL53L0X_Dev.I2cHandle = &hi2c1;
    VL53L0X_Dev.I2cDevAddr = 0x52;

    // 数据初始化
    vl53_init_stage = 1;

    vl53_status = VL53L0X_DataInit(&VL53L0X_Dev);

    if (vl53_status != VL53L0X_ERROR_NONE) {
        return vl53_status;
    }

    // 静态初始化
    vl53_init_stage = 2;

    vl53_status = VL53L0X_StaticInit(&VL53L0X_Dev);

    if (vl53_status != VL53L0X_ERROR_NONE) {
        return vl53_status;
    }

    // 参考校准
    vl53_init_stage = 3;

    vl53_status = VL53L0X_PerformRefCalibration(&VL53L0X_Dev, &VhvSettings, &PhaseCal);

    if (vl53_status != VL53L0X_ERROR_NONE) {
        return vl53_status;
    }

    // 设置单次测距模式
    vl53_init_stage = 4;

    vl53_status = VL53L0X_SetDeviceMode(&VL53L0X_Dev, VL53L0X_DEVICEMODE_SINGLE_RANGING);

    if (vl53_status != VL53L0X_ERROR_NONE) {
        return vl53_status;
    }

    // 初始化成功
    vl53_init_stage = 5;

    return VL53L0X_ERROR_NONE;
}

VL53L0X_Error VL53L0X_ReadDistance(uint16_t *distance, uint8_t *range_status) {
    // 检查传入指针是否有效
    if (distance == NULL || range_status == NULL) {
        return VL53L0X_ERROR_INVALID_PARAMS;
    }

    // 调用API测距
    vl53_status = VL53L0X_PerformSingleRangingMeasurement(&VL53L0X_Dev, &VL53L0X_Measurement);

    // 检查API是否成功调用
    if (vl53_status != VL53L0X_ERROR_NONE) {
        return vl53_status;
    }

    // 获取距离
    *distance = VL53L0X_Measurement.RangeMilliMeter;

    // 获取测距状态
    *range_status = VL53L0X_Measurement.RangeStatus;

    return VL53L0X_ERROR_NONE;
    
}

// 滤波(五个数据排序取中值) 
uint16_t VL53L0X_MedianFilter(uint16_t new_value) {
    static uint16_t buffer[5] = {0};
    static uint8_t index = 0;
    static uint8_t count = 0;

    uint16_t temp[5], t;
    uint8_t i, j;

    buffer[index] = new_value;

    index = (index + 1) % 5;

    if (count < 5) {
        count++;
    }

    for (i = 0; i < count; i++) {
        temp[i] = buffer[i];
    }

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i; j++) {
            if (temp[j] > temp[j + 1]) {
                t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    return temp[count / 2];
}

uint8_t VL53L0X_GetInitStatus(void) {
    return vl53_init_stage;
}
