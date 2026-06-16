#ifndef INC_MODE_H_
#define INC_MODE_H_

#include "headfile.h"

void Carstart_M0(void);   // 待机: PWM=0, KEY1→M1(10⇄15), KEY2→M2(手动)
void Carstart_M1(void);   // 自动演示: 10⇄15cm 循环(3s), KEY1→M3, KEY2→M0
void Carstart_M2(void);   // PID闭环: KEY1+2.5 / KEY2-2.5(<8→M0)
void Carstart_M3(void);   // 自动演示: 10⇄20cm 循环(3s,跳变10cm), KEY1→M1, KEY2→M0

#endif /* INC_MODE_H_ */
