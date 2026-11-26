#ifndef __MPU6050_H
#define __MPU6050_H

#include "main.h"
#include "stm32f1xx_hal_def.h"

#define MPU6050_ADDR    (0x68 << 1)
#define MPU6050_WHO_AM_I    0x75

typedef struct {
    int16_t Accel_X;
    int16_t Accel_Y;
    int16_t Accel_Z;

    int16_t Gyro_X;
    int16_t Gyro_Y;
    int16_t Gyro_Z;
} MPU6050_Data;

typedef struct {
    float Accel_X;
    float Accel_Y;
    float Accel_Z;

    float Gyro_X;
    float Gyro_Y;
    float Gyro_Z;
} MPU6050_ScaledData;

HAL_StatusTypeDef MPU6050_Init(void);
HAL_StatusTypeDef MPU6050_ReadRawData(MPU6050_Data *data);

void MPU6050_CalibrateGyro(void);
void MPU6050_CalibrateAccel(void);

HAL_StatusTypeDef MPU6050_GetScaledData(MPU6050_ScaledData *data);

#endif
