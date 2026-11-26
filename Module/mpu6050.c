#include "i2c.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_def.h"
#include "stm32f1xx_hal_i2c.h"
#include <assert.h>
#include <stdint.h>
#include "mpu6050.h"

static HAL_StatusTypeDef MPU6050_WriteReg(uint8_t reg, uint8_t data) {
    return HAL_I2C_Mem_Write(&hi2c1,  MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

static HAL_StatusTypeDef MPU6050_ReadReg(uint8_t reg, uint8_t *data) {
    return HAL_I2C_Mem_Read(&hi2c1,  MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data, 1, 100);
}

HAL_StatusTypeDef MPU6050_Init(void) {
    uint8_t id;
    
    if (MPU6050_ReadReg(MPU6050_WHO_AM_I, &id) != HAL_OK) {
        return HAL_ERROR;
    }

    if (id != 0x68) {
        return HAL_ERROR;
    }

    if (MPU6050_WriteReg(0x6B, 0x00) != HAL_OK) {
        return HAL_ERROR;
    }

    HAL_Delay(100);

    // 采样率分频
    MPU6050_WriteReg(0x19, 0x07);
    // 数字低通滤波
    MPU6050_WriteReg(0x1A, 0x06);
    // 陀螺仪量程：+/-250°/s
    MPU6050_WriteReg(0x1B, 0x00);
    // 加速计量程：+/-2g
    MPU6050_WriteReg(0x1C, 0x00);
    
    return HAL_OK;
}

HAL_StatusTypeDef MPU6050_ReadRawData(MPU6050_Data *data) {
    uint8_t buffer[64];

    if (data == NULL) {
        return HAL_ERROR;
    }

    if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, 0x3B, I2C_MEMADD_SIZE_8BIT, buffer, 14, 100) != HAL_OK) {
        return HAL_ERROR;
    }

    //  加速度计
    data -> Accel_X = (int16_t)((buffer[0] << 8) | buffer[1]);
    data -> Accel_Y = (int16_t)((buffer[2] << 8) | buffer[3]);
    data -> Accel_Z = (int16_t)((buffer[4] << 8) | buffer[5]);

    // 陀螺仪
    data -> Gyro_X = (int16_t)((buffer[8] << 8) | buffer[9]);
    data -> Gyro_Y = (int16_t)((buffer[10] << 8) | buffer[11]);
    data -> Gyro_Z = (int16_t)((buffer[12] << 8) | buffer[13]);

    return HAL_OK;
}

// 校准陀螺仪零偏
static int32_t Gyro_X_Offset = 0;
static int32_t Gyro_Y_Offset = 0;
static int32_t Gyro_Z_Offset = 0;

static float Accel_X_Offset = 0.0f;
static float Accel_Y_Offset = 0.0f;

void MPU6050_CalibrateGyro(void) {
    MPU6050_Data data;

    int32_t sum_x = 0;
    int32_t sum_y = 0;
    int32_t sum_z = 0;

    uint16_t count = 0;

    for (uint16_t i = 0; i< 500; i++) {
        if (MPU6050_ReadRawData(&data) == HAL_OK) {
            sum_x += data.Gyro_X;
            sum_y += data.Gyro_Y;
            sum_z += data.Gyro_Z;
            count++;
        }

        HAL_Delay(2);

        if (count > 0) {
            Gyro_X_Offset = sum_x / count;
            Gyro_Y_Offset = sum_y / count;
            Gyro_Z_Offset = sum_z / count;
        }
    }
}

void MPU6050_CalibrateAccel(void) {
    MPU6050_Data raw;

    float sum_x = 0.0f;
    float sum_y = 0.0f;

    uint16_t count = 0;

    for (uint16_t i = 0; i < 500; i++) {
        if (MPU6050_ReadRawData(&raw) == HAL_OK) {
            sum_x += raw.Accel_X / 16384.0f;
            sum_y += raw.Accel_Y / 16384.0f;

            count++;
        }
        
        HAL_Delay(2);
    }

    if (count > 0) {
        Accel_X_Offset = sum_x / count;
        Accel_Y_Offset = sum_y / count;
    }
}

// 经过换算和零偏补偿的六轴数据
HAL_StatusTypeDef MPU6050_GetScaledData(MPU6050_ScaledData *data) {
    MPU6050_Data raw;

    if (data == NULL) {
        return HAL_ERROR;
    }

    if (MPU6050_ReadRawData(&raw) != HAL_OK) {
        return HAL_ERROR;
    }

    //  加速度 (g)
    data -> Accel_X = raw.Accel_X / 16384.0f - Accel_X_Offset;
    data -> Accel_Y = raw.Accel_Y / 16384.0f - Accel_Y_Offset;
    data -> Accel_Z = raw.Accel_Z / 16384.0f;

    // 角速度 (°/s)
    data -> Gyro_X = (raw.Gyro_X - Gyro_X_Offset) / 131.0f;
    data -> Gyro_Y = (raw.Gyro_Y - Gyro_Y_Offset) / 131.0f;
    data -> Gyro_Z = (raw.Gyro_Z - Gyro_Z_Offset) / 131.0f;

    return HAL_OK;
}

