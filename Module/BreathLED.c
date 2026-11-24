
// 板载LED PC13 低电平点亮

#include "BreathLED.h"

#define BREATHLED_PWM_STEPS 10
#define BREATHLED_LEVEL_HOLD 3
#define BREATHLED_BLINK_TIME 120

// 软件PWM 一个周期10ms
static void BreathLED_PwmCycle(uint8_t duty) {
    uint8_t i;

    for (i = 0; i < BREATHLED_PWM_STEPS; i++) {
        if (i < duty) {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
        }
        else {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
        }

        HAL_Delay(1);
    }
}

void BreathLED_Init(void) {
    BreathLED_Off();
}

void BreathLED_On(void) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
}

void BreathLED_Off(void) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
}

void BreathLED_Breath(uint8_t times) {
    uint8_t n;
    uint8_t level;
    uint8_t hold;

    for (n = 0; n < times; n++) {
        // 渐亮
        for (level = 0; level <= BREATHLED_PWM_STEPS; level++) {
            for (hold = 0; hold < BREATHLED_LEVEL_HOLD; hold++) {
                BreathLED_PwmCycle(level);
            }
        }

        // 渐暗
        for (level = BREATHLED_PWM_STEPS; level > 0; level--) {
            for (hold = 0; hold < BREATHLED_LEVEL_HOLD; hold++) {
                BreathLED_PwmCycle(level - 1);
            }
        }
    }

    BreathLED_Off();
}
