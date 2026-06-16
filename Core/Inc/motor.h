#ifndef INC_MOTOR_H_
#define INC_MOTOR_H_

#include "headfile.h"

#define PWM_MAX    2504   // PID输出最大值 (原87, 按ARR=2879缩放)
#define PWM_MIN    2000   // PID输出最小值 (原73, 按ARR=2879缩放)

extern int   g_PWM_BASE;        // 风扇稳态基础占空比 (VOFA: B=x)
extern int   g_PWM_SLEW_RATE;   // PWM变化率限制  (VOFA: S=x)
extern float g_VEL_DAMP;        // 速度阻尼系数    (VOFA: V=x)
extern volatile int g_CurrentPWM;  // 当前PWM值（显示用）

void motorstop(void);
void Motor_SetFAN(int pwm);                    // 风机直驱（仿 IT25_I Motor_Set 风格）
void Motor_SetTargetDistance(float target_cm); // 设目标高度
void Motor_ControlLoop(void);                  // PID控制循环

#endif /* INC_MOTOR_H_ */
