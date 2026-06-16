#ifndef INC_AI_TUNE_H_
#define INC_AI_TUNE_H_

#include "headfile.h"

/*============================ 宏定义 ============================*/
#define AI_RX_BUFFER_SIZE    64    // AI命令接收缓冲区
#define AI_CMD_BUFFER_SIZE   64    // AI命令拷贝缓冲区

/*============================ 外部变量声明 ============================*/
extern uint8_t  ai_rx_buffer[AI_RX_BUFFER_SIZE];
extern volatile uint16_t ai_rx_index;
extern volatile uint8_t  ai_rx_proc_flag;

/*============================ 函数声明 ============================*/
void AI_Tune_Init(void);
void AI_Tune_Process(void);
void AI_Tune_SendCSV(float actual, float target,
                     float Kp, float Ki, float Kd, int pwm);

#endif /* INC_AI_TUNE_H_ */
