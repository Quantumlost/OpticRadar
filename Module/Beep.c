
// 蜂鸣器低电平触发

#include "Beep.h"

void Beep_Init(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);        // 上电先不响
}

void Beep_On(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);      // 低电平响
}

void Beep_Off(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
}

