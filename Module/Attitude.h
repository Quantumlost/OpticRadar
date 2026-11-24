#ifndef __ATTITUDE_H
#define __ATTITUDE_H

#include "mpu6050.h"

typedef struct {
    float Roll;
    float Pitch;
} Attitude_Data;

// 初始化姿态角
void Attitude_Init(MPU6050_ScaledData *mpu);
// 更新姿态角
void Attitude_Update(MPU6050_ScaledData *mpu, float dt);
Attitude_Data Attitude_GetData(void);

#endif
