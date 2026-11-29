#ifndef __VL53L0X_H
#define __VL53L0X_H

#include "vl53l0x_api.h"
#include "vl53l0x_platform.h"

VL53L0X_Error VL53L0X_Init(void);
VL53L0X_Error VL53L0X_ReadDistance(uint16_t *distance, uint8_t *range_status);

// 滤波 
uint16_t VL53L0X_MedianFilter(uint16_t new_value);
uint8_t VL53L0X_GetInitStatus(void);  


#endif
