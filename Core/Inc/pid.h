#ifndef INC_PID_H_
#define INC_PID_H_

#include "headfile.h"

//声明一个结构体类型
typedef struct
{
	float target_val;   // 目标值
	float actual_val;   // 实际值（滤波后）
	float err;          // 当前偏差
	float err_last;     // 上次偏差
	float err_sum;      // 误差累计值
	float filt_prev;    // 滤波历史
	float prev_meas;    // 上次测量值（微分用，未滤波）
	float out_min;      // PID输出下限
	float out_max;      // PID输出上限
	float i_min;        // 积分项下限
	float i_max;        // 积分项上限
	uint8_t first_run;  // 首次运行标志
	float Kp,Ki,Kd;     // 比例，积分，微分系数
} tPid;

void PID_init(void);
float PID_realize(tPid * pid, float actual_val, float dt);
#endif /* INC_PID_H_ */
