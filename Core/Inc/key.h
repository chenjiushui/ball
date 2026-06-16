#ifndef __KEY_H__
#define __KEY_H__

#include "main.h"

typedef struct key_str
{
    uint8_t key_sta;  // 状态: 0等待按下, 1消抖, 2等待松开
    uint8_t key_flag; // 动作标志: 1表示有一次完整按下
    uint8_t key_now;  // 当前电平
} key_str;

extern volatile key_str key[2];

void Key_Scan(void);

#endif
