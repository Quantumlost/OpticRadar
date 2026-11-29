#ifndef __BREATHLED_H
#define __BREATHLED_H

#include "main.h"

void BreathLED_Init(void);
void BreathLED_On(void);
void BreathLED_Off(void);

// 呼吸灯实现
void BreathLED_Breath(uint8_t times);

#endif
