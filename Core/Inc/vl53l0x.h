#ifndef __VL53L0X_H
#define __VL53L0X_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* VL53L0X 默认I2C地址 */
#define VL53L0X_ADDR            (0x52)

/* VL53L0X 寄存器定义 */
#define VL53L0X_REG_IDENTIFICATION_MODEL_ID         0xC0
#define VL53L0X_REG_SYSRANGE_START                  0x00
#define VL53L0X_REG_SYSTEM_INTERRUPT_CONFIG         0x0B
#define VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR          0x0B
#define VL53L0X_REG_SYSTEM_INTERMEASUREMENT_PERIOD  0x3C
#define VL53L0X_REG_RESULT_RANGE_STATUS             0x14

/* 精度等级 */
typedef enum {
    VL53L0X_ACCURACY_DEFAULT = 0,
    VL53L0X_ACCURACY_HIGH,
    VL53L0X_ACCURACY_LONG_RANGE,
    VL53L0X_ACCURACY_HIGH_SPEED
} VL53L0X_Accuracy;

/* VL53L0X句柄结构体 */
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t addr;
    uint32_t measurement_timing_budget_us;
    uint8_t is_ready;
} VL53L0X_HandleTypeDef;

/* 公开函数声明 */
HAL_StatusTypeDef VL53L0X_Init(VL53L0X_HandleTypeDef *vl53l0x, I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef VL53L0X_SetAccuracy(VL53L0X_HandleTypeDef *vl53l0x, VL53L0X_Accuracy accuracy);
HAL_StatusTypeDef VL53L0X_StartContinuous(VL53L0X_HandleTypeDef *vl53l0x, uint32_t period_ms);
HAL_StatusTypeDef VL53L0X_ReadRange(VL53L0X_HandleTypeDef *vl53l0x, uint16_t *distance_mm);
uint8_t VL53L0X_IsRangeReady(VL53L0X_HandleTypeDef *vl53l0x);
HAL_StatusTypeDef VL53L0X_ReadRangeNonBlocking(VL53L0X_HandleTypeDef *vl53l0x, uint16_t *distance_mm);
HAL_StatusTypeDef VL53L0X_StopContinuous(VL53L0X_HandleTypeDef *vl53l0x);

#endif
