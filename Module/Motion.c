
#include "Motion.h"
#include "mpu6050.h"
#include "Oled.h"
#include "stm32f1xx_hal.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define CENTER_X 64
#define CENTER_Y 45

#define TRACK_MAX_POINTS 120
#define PIXELS_PER_METER 300.0f
#define GRAVITY 9.8f

// 加速度死区
#define DEAD_BAND 0.04f

// 速度泄漏时间常数
#define LEAK_TIME 0.25f

// 校准采样次数
#define CALIBRATION_COUNT 15

// OLED轨迹绘制区域
#define LIMIT_LEFT 2
#define LIMIT_RIGHT 125
#define LIMIT_TOP 18
#define LIMIT_BOTTOM 63

typedef struct {
    int16_t x;
    int16_t y;
} MotionPoint;

// 保存相对于起点的绝对像素坐标
static MotionPoint track_points[TRACK_MAX_POINTS];
static uint16_t track_count = 0;

static float offset_ax = 0.0f;
static float offset_ay = 0.0f;

static float calibration_sum_x = 0.0f;
static float calibration_sum_y = 0.0f;

static uint16_t calibration_count = 0;
static uint8_t calibration_done = 0;

static float filtered_ax = 0.0f;
static float filtered_ay = 0.0f;

static float velocity_x = 0.0f;
static float velocity_y = 0.0f;

static float position_x = 0.0f;
static float position_y = 0.0f;

// 屏幕滚动偏移
static int16_t scroll_x = 0;
static int16_t scroll_y = 0;

static uint32_t last_update_tick = 0;

// 上一个保存点的绝对坐标
static int16_t last_point_x = 0;
static int16_t last_point_y = 0;


// 位置换算成像素
static int16_t Motion_ToPixel(float position) {
    float pixel = position * PIXELS_PER_METER;

    if (pixel > 10000.0f) {
        pixel = 10000.0f;
    }

    if (pixel < -10000.0f) {
        pixel = -10000.0f;
    }

    return (int16_t)pixel;
}


// 当前点超出活动范围时调整屏幕偏移
static void Motion_Scroll(int16_t x, int16_t y) {
    int16_t screen_x;
    int16_t screen_y;

    screen_x = CENTER_X + x - scroll_x;
    screen_y = CENTER_Y - y + scroll_y;

    // 水平方向滚动
    if (screen_x > LIMIT_RIGHT) {
        scroll_x += screen_x - LIMIT_RIGHT;
    } else if (screen_x < LIMIT_LEFT) {
        scroll_x -= LIMIT_LEFT - screen_x;
    }

    // 垂直方向滚动
    if (screen_y < LIMIT_TOP) {
        scroll_y += LIMIT_TOP - screen_y;
    } else if (screen_y > LIMIT_BOTTOM) {
        scroll_y -= screen_y - LIMIT_BOTTOM;
    }
}


// 保存当前轨迹点
static void Motion_SavePoint(void) {
    int16_t x;
    int16_t y;

    x = Motion_ToPixel(position_x);
    y = Motion_ToPixel(position_y);

    // 根据当前位置调整屏幕偏移
    Motion_Scroll(x, y);

    // 同一个绝对像素不重复保存
    if ((track_count > 0) &&
        (x == last_point_x) &&
        (y == last_point_y)) {
        return;
    }

    last_point_x = x;
    last_point_y = y;

    // 点数达到上限，删除最早的点
    if (track_count >= TRACK_MAX_POINTS) {
        for (uint16_t i = 1; i < TRACK_MAX_POINTS; i++) {
            track_points[i - 1] = track_points[i];
        }

        track_count--;
    }

    track_points[track_count].x = x;
    track_points[track_count].y = y;

    track_count++;
}


// 获取线段端点相对于绘制区域的位置
static uint8_t Motion_GetOutCode(float x, float y) {
    uint8_t code = 0;

    if (x < LIMIT_LEFT) {
        code |= 0x01;
    } else if (x > LIMIT_RIGHT) {
        code |= 0x02;
    }

    if (y < LIMIT_TOP) {
        code |= 0x04;
    } else if (y > LIMIT_BOTTOM) {
        code |= 0x08;
    }

    return code;
}


// 绘制经过边界裁剪的轨迹线段
static void Motion_DrawClippedLine(int16_t x0, int16_t y0,
                                   int16_t x1, int16_t y1) {
    float fx0 = (float)x0;
    float fy0 = (float)y0;

    float fx1 = (float)x1;
    float fy1 = (float)y1;

    float x;
    float y;

    uint8_t code0;
    uint8_t code1;
    uint8_t code;

    while (1) {
        code0 = Motion_GetOutCode(fx0, fy0);
        code1 = Motion_GetOutCode(fx1, fy1);

        // 两个点都在绘制区域内
        if ((code0 | code1) == 0) {
            OLED_DrawLine((int16_t)fx0, (int16_t)fy0,
                          (int16_t)fx1, (int16_t)fy1, 1);
            return;
        }

        // 两个点在同一个外部区域
        if ((code0 & code1) != 0) {
            return;
        }

        code = (code0 != 0) ? code0 : code1;

        // 与上边界相交
        if (code & 0x04) {
            if (fy1 == fy0) {
                return;
            }

            x = fx0 + (fx1 - fx0) *
                (LIMIT_TOP - fy0) / (fy1 - fy0);

            y = LIMIT_TOP;
        }

        // 与下边界相交
        else if (code & 0x08) {
            if (fy1 == fy0) {
                return;
            }

            x = fx0 + (fx1 - fx0) *
                (LIMIT_BOTTOM - fy0) / (fy1 - fy0);

            y = LIMIT_BOTTOM;
        }

        // 与右边界相交
        else if (code & 0x02) {
            if (fx1 == fx0) {
                return;
            }

            y = fy0 + (fy1 - fy0) *
                (LIMIT_RIGHT - fx0) / (fx1 - fx0);

            x = LIMIT_RIGHT;
        }

        // 与左边界相交
        else {
            if (fx1 == fx0) {
                return;
            }

            y = fy0 + (fy1 - fy0) *
                (LIMIT_LEFT - fx0) / (fx1 - fx0);

            x = LIMIT_LEFT;
        }

        // 更新区域外的端点
        if (code == code0) {
            fx0 = x;
            fy0 = y;
        } else {
            fx1 = x;
            fy1 = y;
        }
    }
}


// 清空轨迹
void Motion_Clear(void) {
    offset_ax = 0.0f;
    offset_ay = 0.0f;

    calibration_sum_x = 0.0f;
    calibration_sum_y = 0.0f;

    calibration_count = 0;
    calibration_done = 0;

    filtered_ax = 0.0f;
    filtered_ay = 0.0f;

    velocity_x = 0.0f;
    velocity_y = 0.0f;

    position_x = 0.0f;
    position_y = 0.0f;

    scroll_x = 0;
    scroll_y = 0;

    last_point_x = 0;
    last_point_y = 0;

    track_count = 0;

    last_update_tick = HAL_GetTick();

    // 保存起点
    Motion_SavePoint();
}


// 初始化
void Motion_Init(void) {
    Motion_Clear();
}


// 更新运动数据
void Motion_Update(void) {
    MPU6050_ScaledData mpu;

    uint32_t now = HAL_GetTick();

    float dt = (now - last_update_tick) / 1000.0f;

    float ax;
    float ay;
    float keep;

    last_update_tick = now;

    if (dt <= 0.0f) {
        return;
    }

    if (dt > 0.2f) {
        dt = 0.2f;
    }

    if (MPU6050_GetScaledData(&mpu) != HAL_OK) {
        return;
    }

    // 静止校准
    if (!calibration_done) {
        calibration_sum_x += mpu.Accel_X;
        calibration_sum_y += mpu.Accel_Y;

        calibration_count++;

        if (calibration_count >= CALIBRATION_COUNT) {
            offset_ax = calibration_sum_x / CALIBRATION_COUNT;
            offset_ay = calibration_sum_y / CALIBRATION_COUNT;

            calibration_done = 1;
        }

        return;
    }

    // 扣除校准偏移
    ax = mpu.Accel_X - offset_ax;
    ay = mpu.Accel_Y - offset_ay;

    // 低通滤波
    filtered_ax += 0.4f * (ax - filtered_ax);
    filtered_ay += 0.4f * (ay - filtered_ay);

    ax = filtered_ax;
    ay = filtered_ay;

    // 加速度死区
    if (fabsf(ax) < DEAD_BAND) {
        ax = 0.0f;
    }

    if (fabsf(ay) < DEAD_BAND) {
        ay = 0.0f;
    }

    // 静止时速度清零
    if ((ax == 0.0f) && (ay == 0.0f)) {
        velocity_x = 0.0f;
        velocity_y = 0.0f;
        return;
    }

    // 加速度转换为 m/s²
    ax *= GRAVITY;
    ay *= GRAVITY;

    // 速度泄漏
    keep = 1.0f - (dt / LEAK_TIME);

    if (keep < 0.0f) {
        keep = 0.0f;
    }

    velocity_x = velocity_x * keep + ax * dt;
    velocity_y = velocity_y * keep + ay * dt;

    // 位置积分
    position_x += velocity_x * dt;
    position_y += velocity_y * dt;

    // 保存轨迹
    Motion_SavePoint();
}


// 显示运动轨迹
void Motion_Display(void) {
    char str[32];

    int16_t origin_x;
    int16_t origin_y;

    int16_t current_x;
    int16_t current_y;

    OLED_Clear();

    // 校准期间显示提示
    if (!calibration_done) {
        OLED_ShowString(0, 0, "MOTION CAL...");
        OLED_ShowString(0, 2, "Keep still");
        OLED_Refresh();
        return;
    }

    // 显示当前位置
    sprintf(str, "MOTION X:%d Y:%d",
            (int)(position_x * 100),
            (int)(position_y * 100));

    OLED_ShowString(0, 0, str);

    // 计算起点在屏幕上的位置
    origin_x = CENTER_X - scroll_x;
    origin_y = CENTER_Y + scroll_y;

    // 绘制起点十字
    if ((origin_x >= LIMIT_LEFT + 2) &&
        (origin_x <= LIMIT_RIGHT - 2) &&
        (origin_y >= LIMIT_TOP + 2) &&
        (origin_y <= LIMIT_BOTTOM - 2)) {

        OLED_DrawLine(origin_x - 2, origin_y,
                      origin_x + 2, origin_y, 1);

        OLED_DrawLine(origin_x, origin_y - 2,
                      origin_x, origin_y + 2, 1);
    }

    // 绘制历史轨迹
    for (uint16_t i = 1; i < track_count; i++) {
        int16_t x0;
        int16_t y0;

        int16_t x1;
        int16_t y1;

        // 绝对坐标转换为屏幕坐标
        x0 = CENTER_X + track_points[i - 1].x - scroll_x;
        y0 = CENTER_Y - track_points[i - 1].y + scroll_y;

        x1 = CENTER_X + track_points[i].x - scroll_x;
        y1 = CENTER_Y - track_points[i].y + scroll_y;

        Motion_DrawClippedLine(x0, y0, x1, y1);
    }

    // 当前点转换为屏幕坐标
    current_x = CENTER_X +
                Motion_ToPixel(position_x) - scroll_x;

    current_y = CENTER_Y -
                Motion_ToPixel(position_y) + scroll_y;

    // 绘制当前位置
    if ((current_x >= LIMIT_LEFT) &&
        (current_x <= LIMIT_RIGHT) &&
        (current_y >= LIMIT_TOP) &&
        (current_y <= LIMIT_BOTTOM)) {

        OLED_DrawPixel(current_x, current_y, 1);
        OLED_DrawPixel(current_x - 1, current_y, 1);
        OLED_DrawPixel(current_x + 1, current_y, 1);
        OLED_DrawPixel(current_x, current_y - 1, 1);
        OLED_DrawPixel(current_x, current_y + 1, 1);
    }

    OLED_Refresh();
}
