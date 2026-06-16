/**
 * @file ai_tune.c
 * @brief AI 自动调参模块 (USART2 / CH340)
 * @note  独立于 VOFA (USART3)，专为 llm-pid-tuner 上位机设计
 *        数据格式: timestamp,setpoint,input,pwm,error,p,i,d
 *        命令格式: SET P:x I:y D:z
 */

#include "headfile.h"

/*============================ 静态变量 ============================*/
uint8_t  ai_rx_buffer[AI_RX_BUFFER_SIZE];
uint8_t  ai_cmd_buffer[AI_CMD_BUFFER_SIZE];
volatile uint16_t ai_rx_index = 0;
volatile uint8_t  ai_rx_proc_flag = 0;

/*============================ 函数实现 ============================*/

/**
 * @brief AI调参模块初始化 (启动USART2接收中断)
 */
void AI_Tune_Init(void)
{
    memset(ai_rx_buffer, 0, AI_RX_BUFFER_SIZE);
    memset(ai_cmd_buffer, 0, AI_CMD_BUFFER_SIZE);
    ai_rx_index = 0;
    ai_rx_proc_flag = 0;

    HAL_UART_Receive_IT(&huart2, &ai_rx_buffer[0], 1);
}

/**
 * @brief 解析上位机下发的 PID 命令
 * @note  支持格式: SET P:4.5 I:2.0 D:0.03
 */
void AI_Tune_Process(void)
{
    if (!ai_rx_proc_flag) return;
    ai_rx_proc_flag = 0;

    strncpy((char*)ai_cmd_buffer, (char*)ai_rx_buffer, AI_CMD_BUFFER_SIZE - 1);
    ai_cmd_buffer[AI_CMD_BUFFER_SIZE - 1] = '\0';

    // 回显到 USART2 (上位机查看)
    HAL_UART_Transmit(&huart2, (uint8_t*)"CMD: ", 5, 100);
    HAL_UART_Transmit(&huart2, ai_cmd_buffer, strlen((char*)ai_cmd_buffer), 100);
    HAL_UART_Transmit(&huart2, (uint8_t*)"\r\n", 2, 100);

    char *p = (char*)ai_cmd_buffer;
    float fval_p = 0.0f, fval_i = 0.0f, fval_d = 0.0f;
    int got_p = 0, got_i = 0, got_d = 0;

    // 解析: SET P:x I:y D:z
    if (strncmp(p, "SET ", 4) == 0 || strncmp(p, "set ", 4) == 0)
    {
        p += 4;
        while (*p)
        {
            if (*p == 'P' || *p == 'p')
            {
                if (p[1] == ':' || p[1] == '=')
                {
                    fval_p = strtof(p + 2, &p);
                    got_p = 1;
                }
                else p++;
            }
            else if (*p == 'I' || *p == 'i')
            {
                if (p[1] == ':' || p[1] == '=')
                {
                    fval_i = strtof(p + 2, &p);
                    got_i = 1;
                }
                else p++;
            }
            else if (*p == 'D' || *p == 'd')
            {
                if (p[1] == ':' || p[1] == '=')
                {
                    fval_d = strtof(p + 2, &p);
                    got_d = 1;
                }
                else p++;
            }
            else p++;
        }

        char buf[64];
        if (got_p) { pidHeight.Kp = fval_p;
            snprintf(buf, sizeof(buf), "Kp = %.3f\r\n", (double)fval_p);
            HAL_UART_Transmit(&huart2, (uint8_t*)buf, strlen(buf), 100); }
        if (got_i) { pidHeight.Ki = fval_i;
            snprintf(buf, sizeof(buf), "Ki = %.3f\r\n", (double)fval_i);
            HAL_UART_Transmit(&huart2, (uint8_t*)buf, strlen(buf), 100); }
        if (got_d) { pidHeight.Kd = fval_d;
            snprintf(buf, sizeof(buf), "Kd = %.3f\r\n", (double)fval_d);
            HAL_UART_Transmit(&huart2, (uint8_t*)buf, strlen(buf), 100); }
    }

    memset(ai_rx_buffer, 0, AI_RX_BUFFER_SIZE);
    ai_rx_index = 0;
}

/**
 * @brief 发送8列CSV数据到AI上位机 (USART2)
 * @note  格式: timestamp,setpoint,input,pwm,error,p,i,d
 */
void AI_Tune_SendCSV(float actual, float target,
                     float Kp, float Ki, float Kd, int pwm)
{
    char buf[128];
    float err = target - actual;
    int len = snprintf(buf, sizeof(buf),
        "%lu,%.2f,%.2f,%d,%.2f,%.3f,%.3f,%.3f\r\n",
        HAL_GetTick(), (double)target, (double)actual,
        pwm, (double)err, (double)Kp, (double)Ki, (double)Kd);
    HAL_UART_Transmit(&huart2, (uint8_t*)buf, len, 100);
}
