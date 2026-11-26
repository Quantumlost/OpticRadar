#ifndef __KEY_H
#define __KEY_H

#include "main.h"

typedef enum {
    KEY_RELESED = 0,
    KEY_PRESSED,
    KEY_LONG_PRESS
} Key_State_t;

typedef enum {
    KEY_EVENT_NONE = 0,
    KEY_EVENT_PRESS,
		KEY_EVENT_LONG_PRESS
} Key_Event_t;

void Key_Init(void);
void Key_Scan(void);
Key_Event_t Key_GetEvent(void);

#endif
