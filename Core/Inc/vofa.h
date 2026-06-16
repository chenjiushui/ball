#ifndef INC_VOFA_H_
#define INC_VOFA_H_

#include "headfile.h"

/*============================ 宏定义 ============================*/
#define USART_RX_BUFFER_SIZE    32     // 接收缓冲区大小
#define USART_CMD_BUFFER_SIZE   32     // 命令缓冲区大小

/*============================ 外部变量声明 ============================*/
extern uint8_t usart_rx_buffer[USART_RX_BUFFER_SIZE];
extern volatile uint16_t usart_rx_index;
extern volatile uint8_t usart_rx_proc_flag;  // 接收完成标志

/*============================ 函数声明 ============================*/
void VOFA_Init(void);                                      // 初始化VOFA模块
void VOFA_Process(void);                                   // 处理接收命令（主循环调用）
void VOFA_SendWave(float actual_val1, float target_val1, float Kp, float Ki, float Kd);

#endif /* INC_VOFA_H_ */
