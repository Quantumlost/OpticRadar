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

// 加速度死区，小于这个值当静止
#define DEAD_BAND 0.04f

// 速度泄漏，防止积分一直漂
#define LEAK_TIME 0.25f

#define CALIBRATION_COUNT 15

// 轨迹绘制区域
#define LIMIT_LEFT 2
#define LIMIT_RIGHT 125
#define LIMIT_TOP 18
#define LIMIT_BOTTOM 63

// 相对中心点的坐标上下限，保证轨迹不出屏幕
#define REL_X_MIN (LIMIT_LEFT - CENTER_X)
#define REL_X_MAX (LIMIT_RIGHT - CENTER_X)
#define REL_Y_MIN (CENTER_Y - LIMIT_BOTTOM)
#define REL_Y_MAX (CENTER_Y - LIMIT_TOP)

typedef struct {
  int16_t x;
  int16_t y;
} MotionPoint;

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

static uint32_t last_update_tick = 0;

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

// 把相对坐标限制在绘制区域内
static int16_t Motion_LimitX(int16_t x) {
  if (x < REL_X_MIN) {
    return REL_X_MIN;
  }

  if (x > REL_X_MAX) {
    return REL_X_MAX;
  }

  return x;
}

static int16_t Motion_LimitY(int16_t y) {
  if (y < REL_Y_MIN) {
    return REL_Y_MIN;
  }

  if (y > REL_Y_MAX) {
    return REL_Y_MAX;
  }

  return y;
}

// 保存一个轨迹点
static void Motion_SavePoint(void) {
  int16_t x = Motion_LimitX(Motion_ToPixel(position_x));
  int16_t y = Motion_LimitY(Motion_ToPixel(position_y));

  // 和上一个点重合就不存
  if ((track_count > 0) && (x == last_point_x) && (y == last_point_y)) {
    return;
  }

  last_point_x = x;
  last_point_y = y;

  // 满了就丢最早的点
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

  last_point_x = 0;
  last_point_y = 0;

  track_count = 0;

  last_update_tick = HAL_GetTick();

  Motion_SavePoint();
}

void Motion_Init(void) {
  Motion_Clear();
}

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

  // 开机先静止采几次做零偏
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

  ax = mpu.Accel_X - offset_ax;
  ay = mpu.Accel_Y - offset_ay;

  // 低通一下
  filtered_ax += 0.4f * (ax - filtered_ax);
  filtered_ay += 0.4f * (ay - filtered_ay);

  ax = filtered_ax;
  ay = filtered_ay;

  // 死区
  if (fabsf(ax) < DEAD_BAND) {
    ax = 0.0f;
  }

  if (fabsf(ay) < DEAD_BAND) {
    ay = 0.0f;
  }

  // 静止就把速度清掉
  if ((ax == 0.0f) && (ay == 0.0f)) {
    velocity_x = 0.0f;
    velocity_y = 0.0f;
    return;
  }

  ax *= GRAVITY;
  ay *= GRAVITY;

  // 速度泄漏
  keep = 1.0f - (dt / LEAK_TIME);

  if (keep < 0.0f) {
    keep = 0.0f;
  }

  velocity_x = velocity_x * keep + ax * dt;
  velocity_y = velocity_y * keep + ay * dt;

  // 积分出位置
  position_x += velocity_x * dt;
  position_y += velocity_y * dt;

  Motion_SavePoint();
}

void Motion_Display(void) {
  char str[32];

  int16_t current_x;
  int16_t current_y;

  OLED_Clear();

  if (!calibration_done) {
    OLED_ShowString(0, 0, "MOTION CAL...");
    OLED_ShowString(0, 2, "Keep still");
    OLED_Refresh();
    return;
  }

  sprintf(str, "MOTION X:%d Y:%d", (int)(position_x * 100), (int)(position_y * 100));

  OLED_ShowString(0, 0, str);

  // XY 参考轴
  OLED_DrawLine(LIMIT_LEFT, CENTER_Y, LIMIT_RIGHT, CENTER_Y, 1);
  OLED_DrawLine(CENTER_X, LIMIT_TOP, CENTER_X, LIMIT_BOTTOM, 1);

  // 历史轨迹，点都已经限制在屏幕内
  for (uint16_t i = 1; i < track_count; i++) {
    int16_t x0 = CENTER_X + track_points[i - 1].x;
    int16_t y0 = CENTER_Y - track_points[i - 1].y;

    int16_t x1 = CENTER_X + track_points[i].x;
    int16_t y1 = CENTER_Y - track_points[i].y;

    OLED_DrawLine(x0, y0, x1, y1, 1);
  }

  // 当前位置加粗一点
  current_x = CENTER_X + Motion_LimitX(Motion_ToPixel(position_x));
  current_y = CENTER_Y - Motion_LimitY(Motion_ToPixel(position_y));

  OLED_DrawPixel(current_x, current_y, 1);
  OLED_DrawPixel(current_x - 1, current_y, 1);
  OLED_DrawPixel(current_x + 1, current_y, 1);
  OLED_DrawPixel(current_x, current_y - 1, 1);
  OLED_DrawPixel(current_x, current_y + 1, 1);

  OLED_Refresh();
}
