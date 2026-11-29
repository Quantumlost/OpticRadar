#ifndef __RADAR_H
#define __RADAR_H

#include <stdint.h>

// 每次扫描步进10°
#define RADAR_SCAN_STEP 10
// 共19个采样点
#define RADAR_SCAN_POINT_COUNT 19

// 工作模式
typedef enum { 
  RADAR_MODE_SCAN = 0,   // 扫描
  RADAR_MODE_TRACK,      // 跟踪
  RADAR_MODE_MOTION      // MPU6050运动轨迹
} Radar_Mode;

// 极坐标采样点
typedef struct {
  uint16_t distance;   
  uint8_t valid;       // 本次测距有效性
} Radar_Point_t;

// 建图坐标点
typedef struct {
  int16_t x;
  int16_t y;
  uint8_t valid;
} Radar_MapPoint_t;

void Radar_Init(void);
void Radar_SetMode(Radar_Mode mode);
Radar_Mode Radar_GetMode(void);

// 推进扫描角度 到点稳定后测距
void Radar_UpdateScanAngle(void);
uint8_t Radar_GetCurrentAngle(void);

// 单次测距并写入对应角度地址
uint8_t Radar_ReadCurrentDistance(void);
uint16_t Radar_GetCurrentDistance(void);
uint8_t Radar_IsCurrentDistanceValid(void);

// 取某个角度的采样点
uint8_t Radar_GetPointData(uint8_t index, uint16_t *distance, uint8_t *valid);
// 上一轮扫描的最近障碍
uint16_t Radar_GetMinDistance(void);
uint8_t Radar_GetMinDistanceAngle(void);

// 极坐标转直角坐标
void Radar_ConvertToMap(void);

uint8_t Radar_GetMapPointData(uint8_t index, int16_t *x, int16_t *y, uint8_t *valid);

// 一轮往返扫描完成标志
uint8_t Radar_GetScanComplete(void);
void Radar_ClearScanComplete(void);

// TRACK模式下把舵机指向最近目标
void Radar_UpdateTrack(void);

uint8_t Radar_GetMinDistanceValid(void);


// 报警距离阈值（单位 mm）
void Radar_SetAlarmDistance(uint16_t distance);
uint16_t Radar_GetAlarmDistance(void);

#endif
