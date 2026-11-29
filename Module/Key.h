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

// 按键编号
typedef enum {
    KEY_MODE = 0,   // PB12 模式切换
    KEY_DIST,       // PB14 报警距离切换
    KEY_COUNT
} Key_Id_t;

void Key_Init(void);
void Key_Scan(void);
Key_Event_t Key_GetEvent(Key_Id_t key);

#endif
