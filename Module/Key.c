#include "Key.h"
#include <stdint.h>

#define KEY_DEBOUNCE_COUNT 3
#define KEY_LONG_PRESS_TIME 1000

static Key_State_t key_state = KEY_RELESED;
static uint8_t debounce_count = 0;
static Key_Event_t key_event = KEY_EVENT_NONE;

static uint32_t key_press_tick = 0;
static uint8_t long_press_triggered = 0;
static uint8_t key_pressed_confirmed = 0;

void Key_Init(void) {
    key_state = KEY_RELESED;
    debounce_count = 0;
    key_event = KEY_EVENT_NONE;

    key_press_tick = 0;
    long_press_triggered = 0;
    key_pressed_confirmed = 0;
}

void Key_Scan(void) {
    GPIO_PinState pin;

    pin = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12);

    if (pin == GPIO_PIN_RESET) {
        if (debounce_count < KEY_DEBOUNCE_COUNT) {
            debounce_count++;
        }

        if ((debounce_count >= KEY_DEBOUNCE_COUNT) && (key_state == KEY_RELESED)) {
            key_state = KEY_PRESSED;
            key_press_tick = HAL_GetTick();
            long_press_triggered = 0;
            key_pressed_confirmed = 1;
        }

        if (key_pressed_confirmed && !long_press_triggered && (HAL_GetTick() - key_press_tick >= KEY_LONG_PRESS_TIME)) {
            key_event = KEY_EVENT_LONG_PRESS;
            long_press_triggered = 1;
        }
    }
    else {

        if (debounce_count > 0) {
            debounce_count--;
        }

        if (debounce_count == 0) {
            if (key_state == KEY_PRESSED) {
                if (!long_press_triggered) {
                    key_event = KEY_EVENT_PRESS;
                }
            }

            key_state = KEY_RELESED;
            key_pressed_confirmed = 0;
            long_press_triggered = 0;
        }
    }
}

Key_Event_t Key_GetEvent(void) {
    Key_Event_t event = key_event;
    key_event = KEY_EVENT_NONE;
    return event;
}
