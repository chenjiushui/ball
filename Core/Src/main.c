/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "headfile.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t mode=0;
char g_OLED_dist[20];
char g_OLED_Adist[20];
char g_OLED_Tdist[20];
char g_OLED_PWM[20];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int _write(int file, char *ptr, int len)		// printf → USART3 (HC-05 / VOFA+)
{
  HAL_UART_Transmit(&huart3, (uint8_t*)ptr, len, 0xFFFF);
  return len;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_USART3_UART_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  OLED_Init();
  PID_init();
  if (TOF_Init() != 0) printf("[MAIN] TOF Init FAIL!\r\n");
  VOFA_Init();
  AI_Tune_Init();                               // AI调参模块 (USART2 / CH340)
  Motor_SetFAN(0);                             // 风机关闭，安全初始状态
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);   // 启动风扇PWM（TIM1仅输出PWM，无中断）
  HAL_TIM_Base_Start_IT(&htim2);             // 启动TIM2周期中断（控制循环定时，50Hz）
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t tick = HAL_GetTick();  // 缓存一次，本循环内复用

    /* ── 20ms节拍：中断置pid_flag，主循环消费 ── */
    if (pid_flag)
    {
        pid_flag = 0;               // 立刻清零，避免重复进入

        TOF_UpdateDistance();
        Adist = tof_distance;

        if (mode == 1 || mode == 2 || mode == 3)
        {
            Motor_ControlLoop();
            VOFA_SendWave(Adist, pidHeight.target_val,
                          pidHeight.Kp, pidHeight.Ki, pidHeight.Kd);
            AI_Tune_SendCSV(Adist, pidHeight.target_val,
                            pidHeight.Kp, pidHeight.Ki, pidHeight.Kd,
                            g_CurrentPWM);
        }
    }

    VOFA_Process();
    AI_Tune_Process();

    /* ── Mode 调度 ── */
    if      (mode == 0) { Carstart_M0(); }
    else if (mode == 1) { Carstart_M1(); }
    else if (mode == 2) { Carstart_M2(); }
    else if (mode == 3) { Carstart_M3(); }

    /* ── OLED 显示（每100ms刷新一次，减少I2C阻塞）── */
    if (mode <= 3)
    {
        static uint32_t last_oled = 0;
        if (tick - last_oled >= 100)
        {
            last_oled = tick;

            /* ── OLED 数值显示 ── */
            OLED_ShowString(1, 1, "Mode:");
            OLED_ShowNum(1, 6, mode, 1);
            sprintf(g_OLED_Adist, "H:%.1fcm", (double)tof_distance);
            OLED_ShowString(2, 1, g_OLED_Adist);
            float t_height = pidHeight.target_val;
            sprintf(g_OLED_Tdist, "T:%.1fcm", (double)t_height);
            OLED_ShowString(3, 1, g_OLED_Tdist);
            sprintf(g_OLED_PWM, "PWM:%-4d %3d%%", g_CurrentPWM, (g_CurrentPWM * 100) / 2879);
            OLED_ShowString(4, 1, g_OLED_PWM);
            OLED_ShowString(4, 14, "   ");
        }
    }
  }




    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
