#include "Attitude.h"
#include "stm32f1xx_hal_def.h"
#include <assert.h>
#include <math.h>

#define RAD_TO_DEG 57.2957795f
#define FILTER_ALPHA 0.98f

static Attitude_Data attitude;

void Attitude_Init(MPU6050_ScaledData *mpu) {
    // 加速度计计算初始横滚角
    attitude.Roll = atan2f(mpu->Accel_Y, mpu->Accel_Z) * RAD_TO_DEG;
   
    // 加速度计计算初始俯仰角
    attitude.Pitch = atan2f(-mpu->Accel_X, sqrtf(mpu->Accel_Y * mpu->Accel_Y + mpu->Accel_Z * mpu->Accel_Z)) * RAD_TO_DEG;
}

// 角度限制 +/-180°
static float Attitude_WrapAngle(float angle) {
    while (angle > 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }

    return angle;
}

// 更新姿态角
void Attitude_Update(MPU6050_ScaledData *mpu, float dt) {
    float acc_roll, acc_pitch;

    float roll_predict, pitch_predict;

    if (mpu == NULL || dt <= 0.0f) {
        return;
    }

    // 加速度计计算横滚角
    acc_roll = atan2f(mpu->Accel_Y, mpu->Accel_Z) * RAD_TO_DEG;
    // 加速度计计算俯仰角
    acc_pitch = atan2f(-mpu->Accel_X, sqrtf(mpu->Accel_Y * mpu->Accel_Y + mpu->Accel_Z * mpu->Accel_Z)) * RAD_TO_DEG;

    // 陀螺仪积分预测
    roll_predict = attitude.Roll + mpu->Gyro_X * dt;
    pitch_predict = attitude.Pitch + mpu->Gyro_Y * dt;

    // 互补滤波
    attitude.Roll = roll_predict + (1.0f - FILTER_ALPHA) * Attitude_WrapAngle(acc_roll - roll_predict);
    attitude.Pitch = pitch_predict + (1.0f - FILTER_ALPHA) * Attitude_WrapAngle(acc_pitch - pitch_predict);

    // 限制角度范围
    attitude.Roll = Attitude_WrapAngle(attitude.Roll);
    attitude.Pitch = Attitude_WrapAngle(attitude.Pitch);
}

// 获取姿态数据
Attitude_Data Attitude_GetData(void) {
    return attitude;
}
