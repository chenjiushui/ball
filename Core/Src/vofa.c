/**
 * @file vofa.c
 * @brief VOFA+ 串口调试助手通信协议实现
 * @note  支持PID参数在线调节 + FireWater波形显示
 */

#include "headfile.h"

/*============================ 静态变量 ============================*/
uint8_t usart_rx_buffer[USART_RX_BUFFER_SIZE];
uint8_t usart_rx_cmd[USART_CMD_BUFFER_SIZE];
volatile uint16_t usart_rx_index = 0;
volatile uint8_t usart_rx_proc_flag = 0;

/*============================ 函数实现 ============================*/

/**
 * @brief VOFA模块初始化
 */
void VOFA_Init(void)
{
    memset(usart_rx_buffer, 0, USART_RX_BUFFER_SIZE);
    memset(usart_rx_cmd, 0, USART_CMD_BUFFER_SIZE);
    usart_rx_index = 0;
    usart_rx_proc_flag = 0;

    // 启动串口接收中断
    HAL_UART_Receive_IT(&huart3, &usart_rx_buffer[0], 1);
}

/**
 * @brief VOFA命令处理函数（在主循环中调用）
 * @note  支持命令格式：
 *        P=x/I=x/D=x  PID参数 (float)
 *        T=x          目标高度cm 8-40 (float)
 *        B=x          PWM_BASE (int)
 *        V=x          VEL_DAMP 速度阻尼 (float)
 *        S=x          PWM_SLEW_RATE (int)
 *        W0=x/W1=x/W2=x  M1三档PWM (int)
 */
void VOFA_Process(void)
{
    // 检查是否有新命令
    if (!usart_rx_proc_flag) return;
    usart_rx_proc_flag = 0;

    // 安全拷贝命令
    strncpy((char*)usart_rx_cmd, (char*)usart_rx_buffer, USART_CMD_BUFFER_SIZE - 1);
    usart_rx_cmd[USART_CMD_BUFFER_SIZE - 1] = '\0';

    // 回显命令
    printf("CMD: %s\r\n", usart_rx_cmd);

    // ── 命令解析（VOFA+ 单字母格式: P=x I=x D=x T=x V=x B=x S=x C=x）──
    {
        char *p = (char*)usart_rx_cmd;
        float fval = 0.0f;
        int   ival = 0;
        char  cmd  = 0;

        if (p[0] && p[1] == '=')
        {
            cmd  = p[0];
            if (cmd=='B' || cmd=='S' || cmd=='C')
                ival = (int)strtof(p+2, NULL);
            else
                fval = strtof(p+2, NULL);
        }

        if (cmd)
        {

            switch (cmd)
            {
                case 'P':
                    pidHeight.Kp = fval;
                    printf("Kp = %.3f\r\n", pidHeight.Kp);
                    break;
                case 'I':
                    pidHeight.Ki = fval;
                    printf("Ki = %.3f\r\n", pidHeight.Ki);
                    break;
                case 'D':
                    pidHeight.Kd = fval;
                    printf("Kd = %.3f\r\n", pidHeight.Kd);
                    break;
                case 'T':
                    if (fval < 8.0f) fval = 8.0f;
                    if (fval > 40.0f) fval = 40.0f;
                    pidHeight.target_val = fval;
                    printf("Target = %.1f cm\r\n", pidHeight.target_val);
                    break;
                case 'V':
                    g_VEL_DAMP = fval;
                    printf("VEL_DAMP = %.3f\r\n", g_VEL_DAMP);
                    break;
                case 'B':
                    if (ival < 0)    ival = 0;
                    if (ival > 2879) ival = 2879;
                    g_PWM_BASE = ival;
                    printf("PWM_BASE = %d\r\n", g_PWM_BASE);
                    break;
                case 'S':
      
                if (ival < 1)   ival = 1;
                    if (ival > 500) ival = 500;
                    g_PWM_SLEW_RATE = ival;
                    printf("SLEW_RATE = %d\r\n", g_PWM_SLEW_RATE);
                    break;

                default:
                    printf("Unknown cmd: %c\r\n", cmd);
                    break;
            }
        }
    }
    // 清理缓冲区
    memset(usart_rx_buffer, 0, USART_RX_BUFFER_SIZE);
    usart_rx_index = 0;
}

/**
 * @brief 发送波形数据到VOFA+（FireWater模式，USART3）
 */
void VOFA_SendWave(float actual_val1, float target_val1, float Kp, float Ki, float Kd)
{
    printf("%.2f,%.2f,%.3f,%.3f,%.3f\r\n", actual_val1, target_val1, Kp, Ki, Kd);
}
