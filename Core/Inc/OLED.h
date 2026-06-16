#ifndef __OLED_H
#define __OLED_H

#include <stdint.h>

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

// 帧缓冲文本绘制（先写入缓冲，再批量刷新，大幅减少I2C阻塞）
void OLED_ShowCharToBuffer(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowStringToBuffer(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNumToBuffer(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

// 图形绘制接口
void OLED_DrawPixel(uint8_t x, uint8_t y, uint8_t state);
void OLED_ClearBuffer(void);
void OLED_Refresh(void);
void OLED_RefreshArea(uint8_t pageStart, uint8_t pageEnd);
void OLED_DrawHLine(uint8_t x0, uint8_t x1, uint8_t y, uint8_t state);
void OLED_DrawVLine(uint8_t x, uint8_t y0, uint8_t y1, uint8_t state);
void OLED_DashedHLine(uint8_t x0, uint8_t x1, uint8_t y, uint8_t state);

// 帧缓冲（供外部绘图模块直接操作）
#define OLED_WIDTH  128
#define OLED_PAGES  8
extern uint8_t OLED_Buffer[OLED_PAGES][OLED_WIDTH];

#endif
