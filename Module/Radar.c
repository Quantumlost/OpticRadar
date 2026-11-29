
#include "Radar.h"
#include "Servo.h"
#include "VL53L0X.h"
#include "stm32f1xx_hal.h"
#include <math.h>
#include <stdint.h>

#define RADAR_MIN_ANGLE 0
#define RADAR_MAX_ANGLE 180

#define RADAR_SCAN_INTERVAL 100
#define RADAR_SERVO_SETTLE_TIME 100

#define RADAR_MAX_DISTANCE 400

// 上电默认报警距离 10cm
#define RADAR_ALARM_DISTANCE_DEFAULT 100

#define RADAR_PI 3.1415926f

typedef struct {
  Radar_Mode mode;

  int16_t current_angle;
  int16_t target_angle;

  uint16_t current_distance;
  uint16_t min_distance;
  uint8_t min_distance_angle;
  uint8_t min_distance_valid;

  int8_t scan_direction;

  uint8_t current_distance_valid;

  uint16_t scan_min_distance;
  uint8_t scan_min_distance_angle;
  uint8_t scan_min_distance_valid;

} Radar_State;

static Radar_State radar;

static Radar_Point_t radar_points[RADAR_SCAN_POINT_COUNT];

static Radar_MapPoint_t radar_map[RADAR_SCAN_POINT_COUNT];

static uint32_t radar_last_scan_tick = 0;
static uint32_t radar_move_start_tick = 0;

static uint8_t radar_servo_moving = 0;

// 是否已经到达过180°，用于判断一轮扫描是否完成
static uint8_t radar_has_reached_max = 0;

// 一轮扫描完成标志
static uint8_t radar_scan_complete = 0;


void Radar_Init(void) {
  uint8_t i;

  radar.mode = RADAR_MODE_SCAN;

  radar.current_angle = RADAR_MIN_ANGLE;
  radar.target_angle = RADAR_MIN_ANGLE;

  radar.current_distance = 0;
  radar.current_distance_valid = 0;

  radar.min_distance = RADAR_MAX_DISTANCE;
  radar.min_distance_angle = 0;
  radar.min_distance_valid = 0;

  radar.scan_direction = 1;

  radar.scan_min_distance = RADAR_MAX_DISTANCE;
  radar.scan_min_distance_angle = 0;
  radar.scan_min_distance_valid = 0;

  radar_has_reached_max = 0;
  radar_scan_complete = 0;

  radar_servo_moving = 1;

  radar_move_start_tick = HAL_GetTick();
  radar_last_scan_tick = HAL_GetTick();

  // 清空19个扫描点
  for (i = 0; i < RADAR_SCAN_POINT_COUNT; i++) {
    radar_points[i].distance = 0;
    radar_points[i].valid = 0;

    radar_map[i].x = 0;
    radar_map[i].y = 0;
    radar_map[i].valid = 0;
  }

  Servo_SetAngle(RADAR_MIN_ANGLE);
}

void Radar_SetMode(Radar_Mode mode) { 
	radar.mode = mode; 
}

Radar_Mode Radar_GetMode(void) { 
  return radar.mode; 
}

uint8_t Radar_GetCurrentAngle(void) { 
  return (uint8_t)radar.current_angle; 
}

uint16_t Radar_GetCurrentDistance(void) { 
  return radar.current_distance; 
}

uint8_t Radar_IsCurrentDistanceValid(void) { 
  return radar.current_distance_valid; 
}

uint8_t Radar_ReadCurrentDistance(void) {
  uint16_t distance = 0;
  uint8_t range_status = 0;
  uint8_t index;

  VL53L0X_Error result;

  // 根据当前角度计算数组下标
  index = (uint8_t)(radar.current_angle / RADAR_SCAN_STEP);

  if (index >= RADAR_SCAN_POINT_COUNT) {
    return 0;
  }

  // 默认标记为无效
  radar.current_distance = 0;
  radar.current_distance_valid = 0;

  radar_points[index].distance = 0;
  radar_points[index].valid = 0;

  // 调用VL53L0X单次测距
  result = VL53L0X_ReadDistance(&distance, &range_status);

  // 检查API执行结果
  if (result != VL53L0X_ERROR_NONE) {
    return 0;
  }

  // 检查测量状态
  if (range_status != 0) {
    return 0;
  }

  // 超过400mm视为无效
  if (distance > RADAR_MAX_DISTANCE) {
    return 0;
  }

  // 保存当前距离
  radar.current_distance = distance;
  radar.current_distance_valid = 1;

  // 保存对应角度的数据
  radar_points[index].distance = distance;
  radar_points[index].valid = 1;

  // 更新最近障碍物距离
  if (!radar.scan_min_distance_valid || distance < radar.scan_min_distance) {
    radar.scan_min_distance = distance;
    radar.scan_min_distance_angle = radar.current_angle;
    radar.scan_min_distance_valid = 1;  
  }

  return 1;
}

void Radar_ConvertToMap(void) {
  uint8_t i;

  float radian;

  for (i = 0; i < RADAR_SCAN_POINT_COUNT; i++) {
    // 无效数据不参与建图
    if (radar_points[i].valid == 0) {
      radar_map[i].x = 0;
      radar_map[i].y = 0;
      radar_map[i].valid = 0;

      continue;
    }

    // 计算当前角度对应的弧度
    radian = (float)(i * RADAR_SCAN_STEP) * RADAR_PI / 180.0f;

    // 极坐标转换为直角坐标
    radar_map[i].x = (int16_t)(radar_points[i].distance * cosf(radian));
    radar_map[i].y = (int16_t)(radar_points[i].distance * sinf(radian));
    radar_map[i].valid = 1;
  }
}

uint8_t Radar_GetPointData(uint8_t index, uint16_t *distance, uint8_t *valid) {
  if (index >= RADAR_SCAN_POINT_COUNT) {
    return 0;
  }

  if (distance == 0 || valid == 0) {
    return 0;
  }

  *distance = radar_points[index].distance;
  *valid = radar_points[index].valid;

  return 1;
}

uint16_t Radar_GetMinDistance(void) {
  return radar.min_distance;
}

uint8_t Radar_GetMinDistanceAngle(void) {
  return radar.min_distance_angle;
}

uint8_t Radar_GetMapPointData(uint8_t index, int16_t *x, int16_t *y, uint8_t *valid) {
  if (index >= RADAR_SCAN_POINT_COUNT) {
    return 0;
  }

  if (x == 0 || y == 0 || valid == 0) {
    return 0;
  }

  *x = radar_map[index].x;
  *y = radar_map[index].y;
  *valid = radar_map[index].valid;

  return 1;
}

uint8_t Radar_GetScanComplete(void) { 
  return radar_scan_complete; 
}

void Radar_ClearScanComplete(void) { 
  radar_scan_complete = 0; 
}

void Radar_UpdateScanAngle(void) {
  uint32_t current_tick;

  if (radar.mode == RADAR_MODE_TRACK) {
    if ((HAL_GetTick() - radar_last_scan_tick) >= RADAR_SCAN_INTERVAL) {
      radar_last_scan_tick = HAL_GetTick();

      Radar_ReadCurrentDistance();
    }

    return;
  }

  current_tick = HAL_GetTick();

  // 等待舵机稳定
  if (radar_servo_moving) {
    if ((current_tick - radar_move_start_tick) >= RADAR_SERVO_SETTLE_TIME) {
      radar_servo_moving = 0;

      // 当前角度稳定 进行一次测距
      Radar_ReadCurrentDistance();

      radar_last_scan_tick = HAL_GetTick();

      // 已经完成一轮往返
      if (radar.current_angle == RADAR_MIN_ANGLE && radar_has_reached_max) {
        Radar_ConvertToMap();

        radar.min_distance = radar.scan_min_distance;
        radar.min_distance_angle = radar.scan_min_distance_angle;
        radar.min_distance_valid = radar.scan_min_distance_valid;

        radar.scan_min_distance = RADAR_MAX_DISTANCE;
        radar.scan_min_distance_angle = 0;
        radar.scan_min_distance_valid = 0;

        radar_scan_complete = 1;
        radar_has_reached_max = 0;
      }
    }

    return;
  }

  // 等待下一次扫描时间

  if ((current_tick - radar_last_scan_tick) < RADAR_SCAN_INTERVAL) {
    return;
  }

  radar_last_scan_tick = current_tick;

  // 计算下一个扫描角度

  radar.current_angle += radar.scan_direction * RADAR_SCAN_STEP;

  // 反向扫描
  if (radar.current_angle >= RADAR_MAX_ANGLE) {
    radar.current_angle = RADAR_MAX_ANGLE;

    radar.scan_direction = -1;
    radar_has_reached_max = 1;
  }

  // 正向扫描
  if (radar.current_angle <= RADAR_MIN_ANGLE) {
    radar.current_angle = RADAR_MIN_ANGLE;

    radar.scan_direction = 1;
  }

  // 控制舵机

  radar.target_angle = radar.current_angle;

  Servo_SetAngle((uint8_t)radar.current_angle);

  // 记录舵机开始移动的时间
  radar_move_start_tick = HAL_GetTick();

  radar_servo_moving = 1;
}


void Radar_UpdateTrack(void) {
  if (radar.mode != RADAR_MODE_TRACK) {
    return;
  }
  // 必须有一轮完整扫描数据
  if (!radar.min_distance_valid) {
    return;
  }

  radar.target_angle = radar.min_distance_angle;

  if (radar.target_angle != radar.current_angle) {
    radar.current_angle = radar.target_angle;

    Servo_SetAngle((uint8_t)radar.target_angle);
  }

}

uint8_t Radar_GetMinDistanceValid(void) {
  return radar.min_distance_valid;
}






static uint16_t alarm_distance = RADAR_ALARM_DISTANCE_DEFAULT;

void Radar_SetAlarmDistance(uint16_t distance) {
  alarm_distance = distance;
}

uint16_t Radar_GetAlarmDistance(void) {
  return alarm_distance;
}
