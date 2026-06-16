#include "headfile.h"
#include <stdio.h>

/* ==================== Mode 0: 待机 ==================== */
void Carstart_M0(void)
{
    Motor_SetFAN(0);   // 强制PWM=0

    if (key[0].key_flag)
    {
        key[0].key_flag = 0;
        mode = 1;
        pidHeight.target_val = 10.0f;
        Motor_SetFAN(PWM_MAX);
    }
    else if (key[1].key_flag)
    {
        key[1].key_flag = 0;
        mode = 1;
        pidHeight.target_val = 20.0f;
        Motor_SetFAN(PWM_MAX);
    }
}

/* ==================== Mode 1: 手动切换 10/15/20cm ============ */
void Carstart_M1(void)
{
    static const float presets[3] = {10.0f, 15.0f, 20.0f};
    static uint8_t m1_idx = 0;

    if (key[0].key_flag)
    {
        key[0].key_flag = 0;
        mode = 2;
        pidHeight.target_val = 20.0f;
    }
    else if (key[1].key_flag)
    {
        key[1].key_flag = 0;
        m1_idx = (m1_idx + 1) % 3;
        pidHeight.target_val = presets[m1_idx];
    }
}

/* ==================== Mode 2: 手动±2.5, ≤3→M3 =============== */
void Carstart_M2(void)
{
    if (key[0].key_flag)
    {
        key[0].key_flag = 0;
        pidHeight.target_val += 2.5f;
        if (pidHeight.target_val > 40.0f) pidHeight.target_val = 40.0f;
    }
    else if (key[1].key_flag)
    {
        key[1].key_flag = 0;
        pidHeight.target_val -= 2.5f;
        if (pidHeight.target_val < 8.0f || pidHeight.target_val >= 40.0f)
        {
            mode = 3;                      // → M3(±10)
            pidHeight.target_val = 20.0f;
        }
    }
}

/* ==================== Mode 3: 手动±10cm, <8→M0 ============= */
void Carstart_M3(void)
{
    if (key[0].key_flag)
    {
        key[0].key_flag = 0;
        pidHeight.target_val += 10.0f;
        if (pidHeight.target_val > 40.0f) pidHeight.target_val = 40.0f;
    }
    else if (key[1].key_flag)
    {
        key[1].key_flag = 0;
        pidHeight.target_val -= 10.0f;
        if (pidHeight.target_val < 8.0f || pidHeight.target_val >= 40.0f)
        {
            mode = 0;                      // → 待机
        }
    }
}
