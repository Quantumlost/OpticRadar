#ifndef __SERVO_H
#define __SERVO_H

#include "main.h"

#define SERVO_MIN_ANGLE 0
#define SERVO_MAX_ANGLE 180

void Servo_Init(void);
void Servo_SetAngle(uint8_t angle);
void Servo_SetPulse(uint16_t pulse);

#endif
