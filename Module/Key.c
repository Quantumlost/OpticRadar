#include "Key.h"
#include <stdint.h>

#define KEY_DEBOUNCE_COUNT 3
#define KEY_LONG_PRESS_TIME 1000

// 按键所在的端口和引脚
#define KEY_PORT GPIOB
#define KEY_PIN_MODE GPIO_PIN_12
#define KEY_PIN_DIST GPIO_PIN_14

// 每路按键各自一套状态，互不干扰
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;

    Key_State_t state;
    Key_Event_t event;

    uint32_t press_tick;
    uint8_t debounce_count;
    uint8_t long_press_triggered;
    uint8_t pressed_confirmed;
} Key_Handle_t;

static Key_Handle_t key_handle[KEY_COUNT] = {
    { KEY_PORT, KEY_PIN_MODE, KEY_RELESED, KEY_EVENT_NONE, 0, 0, 0, 0 },
    { KEY_PORT, KEY_PIN_DIST, KEY_RELESED, KEY_EVENT_NONE, 0, 0, 0, 0 }
};

void Key_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint8_t i;

    // 两路按键都按上拉输入配置，PB14 在 CubeMX 里没有给上拉
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = KEY_PIN_MODE | KEY_PIN_DIST;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY_PORT, &GPIO_InitStruct);

    for (i = 0; i < KEY_COUNT; i++) {
        key_handle[i].state = KEY_RELESED;
        key_handle[i].event = KEY_EVENT_NONE;

        key_handle[i].press_tick = 0;
        key_handle[i].debounce_count = 0;
        key_handle[i].long_press_triggered = 0;
        key_handle[i].pressed_confirmed = 0;
    }
}

void Key_Scan(void) {
    GPIO_PinState pin;
    Key_Handle_t *key;
    uint8_t i;

    for (i = 0; i < KEY_COUNT; i++) {
        key = &key_handle[i];

        pin = HAL_GPIO_ReadPin(key->port, key->pin);

        if (pin == GPIO_PIN_RESET) {
            if (key->debounce_count < KEY_DEBOUNCE_COUNT) {
                key->debounce_count++;
            }

            if ((key->debounce_count >= KEY_DEBOUNCE_COUNT) && (key->state == KEY_RELESED)) {
                key->state = KEY_PRESSED;
                key->press_tick = HAL_GetTick();
                key->long_press_triggered = 0;
                key->pressed_confirmed = 1;
            }

            if (key->pressed_confirmed && !key->long_press_triggered && (HAL_GetTick() - key->press_tick >= KEY_LONG_PRESS_TIME)) {
                key->event = KEY_EVENT_LONG_PRESS;
                key->long_press_triggered = 1;
            }
        }
        else {
            if (key->debounce_count > 0) {
                key->debounce_count--;
            }
            if (key->debounce_count == 0) {
                if (key->state == KEY_PRESSED) {
                    if (!key->long_press_triggered) {
                        key->event = KEY_EVENT_PRESS;
                    }
                }

                key->state = KEY_RELESED;
                key->pressed_confirmed = 0;
                key->long_press_triggered = 0;
            }
        }
    }
}

Key_Event_t Key_GetEvent(Key_Id_t key) {
    Key_Event_t event;

    if ((uint8_t)key >= (uint8_t)KEY_COUNT) {
        return KEY_EVENT_NONE;
    }

    event = key_handle[key].event;
    key_handle[key].event = KEY_EVENT_NONE;

    return event;
}
