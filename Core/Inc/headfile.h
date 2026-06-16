#ifndef INC_HEADFILE_H_
#define INC_HEADFILE_H_


#include "main.h"
#include "stdlib.h"
#include "tim.h"
#include "stdio.h"
#include "math.h"
#include "string.h"
#include "usart.h"

#include "key.h"
#include "OLED.h"
#include "mode.h"
#include "motor.h"
#include "pid.h"
#include "tof.h"
#include "vofa.h"
#include "ai_tune.h"


//全局变量

//main.c
extern uint8_t mode;

//pid.c
extern tPid pidHeight;


//tof.c
extern volatile float tof_distance;

//it.c
extern float Adist;
extern volatile uint8_t pid_flag;     // TIM2中断置1，主循环消费

#endif /* INC_HEADFILE_H_ */
