#ifndef __RADAR_H
#define __RADAR_H

#include <stdint.h>

#define RADAR_SCAN_STEP 10
#define RADAR_SCAN_POINT_COUNT 19

typedef enum { 
  RADAR_MODE_SCAN = 0, 
  RADAR_MODE_TRACK,
  RADAR_MODE_MOTION
} Radar_Mode;

typedef struct {
  uint16_t distance;
  uint8_t valid;
} Radar_Point_t;

typedef struct {
  int16_t x;
  int16_t y;
  uint8_t valid;
} Radar_MapPoint_t;

void Radar_Init(void);
void Radar_SetMode(Radar_Mode mode);
Radar_Mode Radar_GetMode(void);

void Radar_UpdateScanAngle(void);
uint8_t Radar_GetCurrentAngle(void);

uint8_t Radar_ReadCurrentDistance(void);
uint16_t Radar_GetCurrentDistance(void);
uint8_t Radar_IsCurrentDistanceValid(void);

uint8_t Radar_GetPointData(uint8_t index, uint16_t *distance, uint8_t *valid);
uint16_t Radar_GetMinDistance(void);
uint8_t Radar_GetMinDistanceAngle(void);

void Radar_ConvertToMap(void);

uint8_t Radar_GetMapPointData(uint8_t index, int16_t *x, int16_t *y, uint8_t *valid);

uint8_t Radar_GetScanComplete(void);
void Radar_ClearScanComplete(void);

void Radar_UpdateTrack(void);

uint8_t Radar_GetMinDistanceValid(void);

#endif
