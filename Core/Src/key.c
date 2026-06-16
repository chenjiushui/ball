//按键的软件消抖,给出key[i].key_flag = 1
#include "key.h"

// 定义两个按键，所有成员初始值默认为0
volatile key_str key[2];

void Key_Scan(void){
	 // 1. 读取当前电平（假设按下为低电平0）
	        key[0].key_now = HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin);
	        key[1].key_now = HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);

	        for(uint8_t i = 0; i < 2; i++)
	        {
	            // 状态机核心
	            switch(key[i].key_sta)
	            {
	                case 0: // 等待按下
	                    if(key[i].key_now == 0) // 检测到低电平
	                    {
	                        key[i].key_sta = 1; // 进入消抖确认状态
	                    }
	                    break; // C语言break只跳出switch

	                case 1: // 消抖确认
	                    if(key[i].key_now == 0) // 再次确认仍是低电平，确认为"按下"
	                    {
	                        key[i].key_sta = 2; // 进入等待松开状态
	                        key[i].key_flag = 1; // 成功触发一次按键动作
	                    }
	                    else // 否则是抖动，回退到等待按下
	                    {
	                        key[i].key_sta = 0;
	                    }
	                    break;

	                case 2: // 等待松开
	                    if(key[i].key_now == 1) // 检测到高电平，说明按键已松开
	                    {
	                        key[i].key_sta = 0; // 回到初始等待状态
	                    }
	                    break;

	                default:
	                    key[i].key_sta = 0;
	                    break;
	            }
	        }
}


/*
中断代替轮询 HAL_Delay()来消抖
每10ms硬件自动调用，不占用主循环任何时间
只在单片机内部产生定时中断	只需要 Internal Clock + NVIC 中断
被调换到xx_it.c文件
*/
