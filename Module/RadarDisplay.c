
#include "RadarDisplay.h"
#include "Radar.h"
#include "Oled.h"
#include "mpu6050.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>

#define OLED_WIDTH 128
#define OLED_HEIGHT 64

#define RADAR_ORIGIN_X 64
#define RADAR_ORIGIN_Y 63
#define RADAR_MAX_RADIUS 43

#define RADAR_SCALE 6

#define RADAR_PI 3.1415926f

static void RadarDisplay_DrawMode(void) {
    Radar_Mode mode = Radar_GetMode();

    if (mode == RADAR_MODE_SCAN) {
        OLED_ShowString(0, 0, "Mode:SCAN");
    }
    else {
        OLED_ShowString(0, 0, "Mode:TRACK");
    }
}

static void RadarDisplay_DrawAlarm(void) {
    char str[24];

    sprintf(str, "ALM:%dcm", (int)(Radar_GetAlarmDistance() / 10));

    OLED_ShowString(64, 0, str);
}

static void RadarDisplay_DrawMpu(void) {
//    MPU6050_ScaledData mpu;
//    char str[24];
    /*
    if (MPU6050_GetScaledData(&mpu) != HAL_OK) {
        OLED_ShowString(66, 0, "MPU ERR");
        return;
    }
    
    sprintf(str, "X:%d Y:%d", (int)(mpu.Accel_X * 1000), (int)(mpu.Accel_Y * 1000));
    OLED_ShowString(66, 0, str);
    */
}

static void RadarDisplay_DrawInfo(void) {
    uint16_t distance;
    uint16_t angle;
    uint8_t valid;
    char str[24];

    if (Radar_GetMode() == RADAR_MODE_SCAN) {
        angle = Radar_GetCurrentAngle();
        distance = Radar_GetCurrentDistance();
        valid = Radar_IsCurrentDistanceValid();
    }
    else {
        angle = Radar_GetMinDistanceAngle();
        distance = Radar_GetMinDistance();
        valid = Radar_GetMinDistanceValid();
    }

    if (valid) {
        sprintf(str, "D:%umm A:%d", (unsigned int)distance, (int)angle);
    }
    else {
        sprintf(str, "D:--mm A:%d", (int)angle);
    }

    OLED_ShowString(0, 1, str);
}

static void RadarDisplay_Point(uint8_t angle, uint16_t distance, int16_t *x, int16_t *y) {
    float radian;

    radian = angle * RADAR_PI / 180.0f;

    *x = (int16_t)(RADAR_ORIGIN_X + distance * cosf(radian) / 10.0f);
    *y = (int16_t)(RADAR_ORIGIN_Y - distance * sinf(radian) / 10.0f);
}

static void RadarDisplay_DrawPoint(void) {
    uint8_t angle;
    uint8_t valid;
    uint16_t distance;
    int16_t x;
    int16_t y;

    for (uint8_t i = 0; i < RADAR_SCAN_POINT_COUNT; i++) {
        // 获取数据
        if (!Radar_GetPointData(i, &distance, &valid)) {
            continue;
        }

        // 数据是否有效
        if (!valid) {
            continue;
        }

        angle = i * RADAR_SCAN_STEP;

        // 转换为坐标
        RadarDisplay_Point(angle, distance, &x, &y);

        // 检查是否超界
        if (x > 0 && x < 128 && y >= 18 && y < 64) {
            OLED_DrawPixel(x, y, 1);
            OLED_DrawPixel(x - 1, y, 1);
            OLED_DrawPixel(x + 1, y, 1);
            OLED_DrawPixel(x, y - 1, 1);
            OLED_DrawPixel(x, y + 1, 1);
        }
    }
}

static void RadarDisplay_DrawTrack(void) {
    uint8_t angle;
    uint16_t distance;
    int16_t x;
    int16_t y;

    if (Radar_GetMode() != RADAR_MODE_TRACK) {
        return;
    }

    if (!Radar_GetMinDistanceValid()) {
        return;
    }

    angle = Radar_GetMinDistanceAngle();
    distance = Radar_GetMinDistance();

    // 转换为坐标
    RadarDisplay_Point(angle, distance, &x, &y);

    // 点为3*3 更明显一点
    if (x > 1 && x < 126 && y >= 19 && y < 63) {
        OLED_DrawPixel(x, y, 1);

        OLED_DrawPixel(x - 1, y, 1);
        OLED_DrawPixel(x + 1, y, 1);
        OLED_DrawPixel(x, y - 1, 1);
        OLED_DrawPixel(x, y + 1, 1);
        OLED_DrawPixel(x - 2, y, 1);
        OLED_DrawPixel(x + 2, y, 1);
        OLED_DrawPixel(x, y - 2, 1);
        OLED_DrawPixel(x, y + 2, 1);
    }
}

void RadarDisplay_Init(void) {
    OLED_Clear();

    OLED_Refresh();
}

void RadarDisplay_Draw(void) {
    OLED_Clear();

    RadarDisplay_DrawMpu();
    RadarDisplay_DrawMode();
    RadarDisplay_DrawAlarm();
    RadarDisplay_DrawInfo();

    OLED_DrawLine(0, 17, 127, 17, 1);

    // 半圆弧刻度
    OLED_DrawSemiCircle(RADAR_ORIGIN_X, RADAR_ORIGIN_Y, 10, 1);
    OLED_DrawSemiCircle(RADAR_ORIGIN_X, RADAR_ORIGIN_Y, 20, 1);
    OLED_DrawSemiCircle(RADAR_ORIGIN_X, RADAR_ORIGIN_Y, 30, 1);
    OLED_DrawSemiCircle(RADAR_ORIGIN_X, RADAR_ORIGIN_Y, 40, 1);

    // 角度参考线
    OLED_DrawLine(64, 63, 64, 23, 1);
    OLED_DrawLine(64, 63, 36, 34, 1);
    OLED_DrawLine(64, 63, 92, 34, 1);
    OLED_DrawLine(64, 63, 24, 63, 1);
    OLED_DrawLine(64, 63, 104, 63, 1);

    RadarDisplay_DrawPoint();

    RadarDisplay_DrawTrack();

    OLED_Refresh();
}
