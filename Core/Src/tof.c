#include "tof.h"
#include "i2c.h"
#include "vl53l0x.h"

/* I2C1 软件复位：解决 STM32F1 I2C BUSY 卡死问题 */
static void I2C1_Recover(void)
{
    /* 方法：关闭I2C1时钟 → 短暂延时 → 重新初始化，强制清空所有状态 */
    __HAL_RCC_I2C1_CLK_DISABLE();
    for (volatile int i = 0; i < 100; i++) { __NOP(); }
    __HAL_RCC_I2C1_CLK_ENABLE();
    MX_I2C1_Init();
}

static VL53L0X_HandleTypeDef g_vl53 = {0};

volatile float tof_distance = 0.0f;  // 球心距管底高度(cm)
volatile float g_tof_raw_cm  = 0.0f;  // TOF原始读数(cm)，调试用

/* 连续失败计数器（用于自动恢复） */
static uint8_t g_tof_fail_cnt = 0;
#define TOF_MAX_FAIL     5       // 连续失败5次后自动重新初始化

uint8_t TOF_Init(void)
{
    uint8_t ret;

    /* 初始化VL53L0X（内部已设默认精度） */
    ret = VL53L0X_Init(&g_vl53, &hi2c1);
    if (ret != HAL_OK)
    {
        printf("[TOF] Init FAIL ret=%d\r\n", ret);
        return 1;
    }

    /* 先不额外切换精度，用 Init 里自带的默认配置测试 */
    // VL53L0X_SetAccuracy(&g_vl53, VL53L0X_ACCURACY_HIGH);

    /* 启动连续背靠背模式 */
    ret = VL53L0X_StartContinuous(&g_vl53, 0);
    if (ret != HAL_OK)
    {
        printf("[TOF] Start FAIL ret=%d\r\n", ret);
        return 2;
    }

    /* 等待第一次测量完成 */
    HAL_Delay(100);
    printf("[TOF] Init OK!\r\n");
    return 0;
}

/* ==================== TOF 更新（混合模式） ====================
   策略：
     1. 非阻塞 IsRangeReady 检查 → 数据就绪直接非阻塞读
     2. 未就绪跳过 1~2 周期（正常，33ms测量 vs 20ms轮询）
     3. 连续跳过 ≥3 周期（60ms > 33ms）→ 短阻塞读取兜底（≤50ms）
     4. 仍失败 → I2C 复位 + 重初始化
   相比旧版（500ms阻塞），最长仅阻塞 50ms，90% 改进。         */
/* ============================================================== */

/* 跳过周期追踪（与 I2C 故障计数分开） */
static uint8_t g_tof_skip_cnt = 0;
#define TOF_MAX_SKIP     3       // 连续跳过 ≥3 周期(60ms)后阻塞读取
#define TOF_BLOCK_TMO    50      // 阻塞读取超时次数（50×1ms=50ms）

void TOF_UpdateDistance(void)
{
    uint16_t dist_mm;

    /* ── 第1步：非阻塞检查数据是否就绪 ── */
    if (!VL53L0X_IsRangeReady(&g_vl53))
    {
        g_tof_skip_cnt++;

        /* 跳过次数内 → 正常，不阻塞 */
        if (g_tof_skip_cnt < TOF_MAX_SKIP)
            return;

        /* 跳过太多 → 短阻塞读取兜底（最多50ms，远优于旧版500ms） */
        uint32_t tmo = TOF_BLOCK_TMO;
        while (tmo--)
        {
            if (VL53L0X_IsRangeReady(&g_vl53))
                break;
            HAL_Delay(1);
        }
        if (tmo == 0)
        {
            /* 阻塞读取也失败 → I2C 故障，触发恢复 */
            g_tof_fail_cnt++;
            if (g_tof_fail_cnt >= TOF_MAX_FAIL)
            {
                printf("[TOF] Block read timeout, reset I2C1 & re-init...\r\n");
                VL53L0X_StopContinuous(&g_vl53);
                HAL_Delay(10);
                I2C1_Recover();
                HAL_Delay(10);
                g_vl53.is_ready = 0;
                TOF_Init();
                g_tof_fail_cnt = 0;
            }
            g_tof_skip_cnt = 0;
            return;
        }
        /* 阻塞读取成功，继续走下面的距离读取流程 */
    }

    /* 数据就绪，清零计数 */
    g_tof_fail_cnt = 0;
    g_tof_skip_cnt = 0;

    /* ── 第2步：非阻塞读取距离值 ── */
    if (VL53L0X_ReadRangeNonBlocking(&g_vl53, &dist_mm) != HAL_OK)
    {
        /* I2C 通信瞬间失败（罕见），标记无效值，下个周期重试 */
        tof_distance   = -404.0f;
        g_tof_raw_cm   = -404.0f;
        g_tof_fail_cnt = TOF_MAX_FAIL;  // 下次触发恢复
        return;
    }

    /* 有效值才计算球心高度，异常统一输出-404 */
    // dist_mm<20: VL53L0X最近量程~3cm，返回0或极小值说明传感器卡死/状态异常
    if (dist_mm >= 8190 || dist_mm < 20)
    {
        tof_distance = -404.0f;
        g_tof_raw_cm  = -404.0f;
        g_tof_fail_cnt++;                // 累加失败计数，触发自动恢复
        if (g_tof_fail_cnt >= TOF_MAX_FAIL)
            g_tof_fail_cnt = TOF_MAX_FAIL;  // 防止溢出
    }
    else
    {
        // D_cm = TOF到球顶面距离（减去传感器内部偏移）
        // 底部实测57.8 → 期望51.8，偏移=6cm
#define TOF_RAW_OFFSET_CM   6.0f
        float D_cm = (float)dist_mm / 10.0f - TOF_RAW_OFFSET_CM;
        g_tof_raw_cm = D_cm;

        // 球心距管底高度 = TOF到管底 - 到球面 - 球半径
        // 底部校准: D=51.8 → H = 55.3-51.8-2.0 = 1.5cm → 实测微调至2.0
        tof_distance = TOF_TO_BOTTOM_CM - D_cm - BALL_RADIUS_CM;

        // H<0 clamp到0
        if (tof_distance < 0.0f)
        {
            tof_distance = 0.0f;
        }
    }
}
