#include "Key.h"

#define KEY_DEBOUNCE_COUNT 3

static Key_State_t key_state = KEY_RELESED;
static uint8_t debounce_count = 0;
static Key_Event_t key_event = KEY_EVENT_NONE;

void Key_Init(void) {
    key_state = KEY_RELESED;
    debounce_count = 0;
    key_event = KEY_EVENT_NONE;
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
            key_event = KEY_EVENT_PRESS;
        }
    }
    else {
        if (debounce_count > 0) {
            debounce_count--;
        }
        if (debounce_count == 0) {
            key_state = KEY_RELESED;
        }
    }
}

Key_Event_t Key_GetEvent(void) {
    Key_Event_t event = key_event;
    key_event = KEY_EVENT_NONE;
    return event;
}
