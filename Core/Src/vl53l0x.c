#include "vl53l0x.h"
#include <string.h>
#include <stdio.h>

/* 私有函数声明 */
static HAL_StatusTypeDef VL53L0X_WriteReg(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint8_t value);
static HAL_StatusTypeDef VL53L0X_ReadReg(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint8_t *value);
static HAL_StatusTypeDef VL53L0X_ReadReg16(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint16_t *value);


/* ==================== 公开函数 ==================== */

HAL_StatusTypeDef VL53L0X_Init(VL53L0X_HandleTypeDef *vl53l0x, I2C_HandleTypeDef *hi2c)
{
    uint8_t model_id = 0;
    uint8_t byte_data = 0;

    vl53l0x->hi2c = hi2c;
    vl53l0x->addr = VL53L0X_ADDR;
    vl53l0x->is_ready = 0;

    /* 第1步：读型号ID */
    if (VL53L0X_ReadReg(vl53l0x, VL53L0X_REG_IDENTIFICATION_MODEL_ID, &model_id) != HAL_OK)
    {
        printf("[VL53] Read ID FAIL\r\n");
        return HAL_ERROR;
    }
    printf("[VL53] ID=0x%02X\r\n", model_id);

    if (model_id != 0xEE)
    {
        printf("[VL53] ID mismatch (want 0xEE)\r\n");
        return HAL_ERROR;
    }

    /* 第2步：标准初始化序列 */
    if (VL53L0X_WriteReg(vl53l0x, 0x88, 0x00) != HAL_OK) { printf("[VL53] W 0x88 fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, 0x80, 0x01) != HAL_OK) { printf("[VL53] W 0x80 fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, 0xFF, 0x01) != HAL_OK) { printf("[VL53] W 0xFF fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, 0x00, 0x00) != HAL_OK) { printf("[VL53] W 0x00 fail\r\n"); return HAL_ERROR; }

    if (VL53L0X_ReadReg(vl53l0x, 0x91, &byte_data) != HAL_OK)
    {
        printf("[VL53] R 0x91 fail\r\n");
        return HAL_ERROR;
    }
    printf("[VL53] 0x91=0x%02X\r\n", byte_data);

    if (VL53L0X_WriteReg(vl53l0x, 0x00, 0x01) != HAL_OK) { printf("[VL53] W 0x00b fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, 0xFF, 0x00) != HAL_OK) { printf("[VL53] W 0xFFb fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, 0x80, 0x00) != HAL_OK) { printf("[VL53] W 0x80b fail\r\n"); return HAL_ERROR; }

    if (VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERRUPT_CONFIG, 0x00) != HAL_OK) { printf("[VL53] W INT fail\r\n"); return HAL_ERROR; }
    if (VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR, 0x01) != HAL_OK) { printf("[VL53] W CLR fail\r\n"); return HAL_ERROR; }

    /* 第3步：精度配置（默认33ms） */
    if (VL53L0X_SetAccuracy(vl53l0x, VL53L0X_ACCURACY_DEFAULT) != HAL_OK)
    {
        printf("[VL53] Accuracy fail\r\n");
        return HAL_ERROR;
    }

    vl53l0x->is_ready = 1;
    printf("[VL53] Init OK\r\n");
    return HAL_OK;
}

HAL_StatusTypeDef VL53L0X_SetAccuracy(VL53L0X_HandleTypeDef *vl53l0x, VL53L0X_Accuracy accuracy)
{
    switch (accuracy)
    {
        case VL53L0X_ACCURACY_DEFAULT:
            VL53L0X_WriteReg(vl53l0x, 0x50, 0x0A);
            VL53L0X_WriteReg(vl53l0x, 0x70, 0x04);
            vl53l0x->measurement_timing_budget_us = 33000;
            break;

        case VL53L0X_ACCURACY_HIGH:
            VL53L0X_WriteReg(vl53l0x, 0x20, 0x01);  // 提高信号阈值
            VL53L0X_WriteReg(vl53l0x, 0x21, 0x02);  // 增加脉冲周期
            VL53L0X_WriteReg(vl53l0x, 0x50, 0x0E);
            VL53L0X_WriteReg(vl53l0x, 0x70, 0x08);
            vl53l0x->measurement_timing_budget_us = 200000;
            break;

        case VL53L0X_ACCURACY_LONG_RANGE:
            VL53L0X_WriteReg(vl53l0x, 0x21, 0x02);  // 长距离脉冲
            VL53L0X_WriteReg(vl53l0x, 0x50, 0x12);
            VL53L0X_WriteReg(vl53l0x, 0x70, 0x03);
            vl53l0x->measurement_timing_budget_us = 33000;
            break;

        case VL53L0X_ACCURACY_HIGH_SPEED:
            VL53L0X_WriteReg(vl53l0x, 0x50, 0x06);
            VL53L0X_WriteReg(vl53l0x, 0x70, 0x03);
            vl53l0x->measurement_timing_budget_us = 20000;
            break;

        default:
            break;
    }
    return HAL_OK;
}

HAL_StatusTypeDef VL53L0X_StartContinuous(VL53L0X_HandleTypeDef *vl53l0x, uint32_t period_ms)
{
    if (!vl53l0x->is_ready)
        return HAL_ERROR;

    if (period_ms > 0)
    {
        uint8_t period_reg = (uint8_t)(period_ms / 10);
        if (period_reg < 1) period_reg = 1;
        VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERMEASUREMENT_PERIOD, period_reg);
    }
    else
    {
        VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERMEASUREMENT_PERIOD, 0x00);
    }

    VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSRANGE_START, 0x02);
    return HAL_OK;
}

HAL_StatusTypeDef VL53L0X_ReadRange(VL53L0X_HandleTypeDef *vl53l0x, uint16_t *distance_mm)
{
    uint8_t status = 0;
    uint32_t timeout = 500;

    if (!vl53l0x->is_ready || distance_mm == NULL)
        return HAL_ERROR;

    /* 轮询等待数据就绪 */
    while (timeout--)
    {
        if (VL53L0X_ReadReg(vl53l0x, VL53L0X_REG_RESULT_RANGE_STATUS, &status) != HAL_OK)
            return HAL_ERROR;   // I2C通信失败，立刻退出，不阻塞

        if (status & 0x01)
            break;

        HAL_Delay(1);  // 1ms延时，减少CPU占用
    }

    if (timeout == 0)
        return HAL_TIMEOUT;

    /* 读取距离值（VL53L0X结果块：状态=0x14，距离=0x14+10=0x1E） */
    if (VL53L0X_ReadReg16(vl53l0x, 0x1E, distance_mm) != HAL_OK)
        return HAL_ERROR;

    /* 清除中断标志 */
    VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR, 0x01);

    return HAL_OK;
}

uint8_t VL53L0X_IsRangeReady(VL53L0X_HandleTypeDef *vl53l0x)
{
    uint8_t status = 0;
    if (!vl53l0x->is_ready) return 0;
    VL53L0X_ReadReg(vl53l0x, VL53L0X_REG_RESULT_RANGE_STATUS, &status);
    return (status & 0x01) ? 1 : 0;
}

HAL_StatusTypeDef VL53L0X_ReadRangeNonBlocking(VL53L0X_HandleTypeDef *vl53l0x, uint16_t *distance_mm)
{
    if (!vl53l0x->is_ready || distance_mm == NULL) return HAL_ERROR;
    if (VL53L0X_ReadReg16(vl53l0x, 0x1E, distance_mm) != HAL_OK) return HAL_ERROR;
    VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR, 0x01);
    return HAL_OK;
}

HAL_StatusTypeDef VL53L0X_StopContinuous(VL53L0X_HandleTypeDef *vl53l0x)
{
    if (!vl53l0x->is_ready) return HAL_ERROR;
    VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSRANGE_START, 0x00);
    HAL_Delay(10);
    VL53L0X_WriteReg(vl53l0x, VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR, 0x01);
    return HAL_OK;
}

/* ==================== I2C底层通信函数 ==================== */

static HAL_StatusTypeDef VL53L0X_WriteReg(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return HAL_I2C_Master_Transmit(vl53l0x->hi2c, vl53l0x->addr, data, 2, 100);
}

static HAL_StatusTypeDef VL53L0X_ReadReg(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint8_t *value)
{
    return HAL_I2C_Mem_Read(vl53l0x->hi2c, vl53l0x->addr, reg,
                           I2C_MEMADD_SIZE_8BIT, value, 1, 100);
}

static HAL_StatusTypeDef VL53L0X_ReadReg16(VL53L0X_HandleTypeDef *vl53l0x, uint8_t reg, uint16_t *value)
{
    uint8_t data[2] = {0};
    HAL_StatusTypeDef status;
    status = HAL_I2C_Mem_Read(vl53l0x->hi2c, vl53l0x->addr, reg,
                             I2C_MEMADD_SIZE_8BIT, data, 2, 100);
    *value = ((uint16_t)data[0] << 8) | data[1];
    return status;
}


