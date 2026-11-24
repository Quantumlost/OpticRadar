#ifndef __OLED_H
#define __OLED_H

#include "main.h"

#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_I2C_ADDR 0x78

/* 初始化、清屏（清显存）、刷新到屏幕 */
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);

/* 文字：x 是列（像素），page 是页（0~7，每页 8 像素高） */
void OLED_ShowChar(uint8_t x, uint8_t page, char ch);
void OLED_ShowString(uint8_t x, uint8_t page, const char *str);

/* 图形 */
void OLED_DrawPixel(int16_t x, int16_t y, uint8_t color);
void OLED_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
void OLED_DrawSemiCircle(int16_t cx, int16_t cy, int16_t r, uint8_t color);

#endif
