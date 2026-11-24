#include "Servo.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include <stdint.h>

#define SERVO_MIN_PULSE 500
#define SERVO_MAX_PULSE 2500

void Servo_Init(void) {
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    Servo_SetAngle(90);
}

void Servo_SetAngle(uint8_t angle) {
    uint16_t pulse;

    if (angle > SERVO_MAX_ANGLE) {
        angle = SERVO_MAX_ANGLE;
    }

    pulse = SERVO_MIN_PULSE + (uint32_t)angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE) / 180;

    Servo_SetPulse(pulse);
}

void Servo_SetPulse(uint16_t pulse) {
    if (pulse < SERVO_MIN_PULSE) {
        pulse = SERVO_MIN_PULSE;
    }    
    if (pulse > SERVO_MAX_PULSE) {
        pulse = SERVO_MAX_PULSE;
    }    

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}
