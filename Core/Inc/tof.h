#ifndef INC_TOF_H_
#define INC_TOF_H_

#include "headfile.h"

#define TOF_ADDR            0x52    // VL53L0X I2C地址 (8位: 0x29<<1)

/* ── 测距几何参数 ── */
#define PIPE_HEIGHT_CM      50.0f   // 通风管总高度(cm)
#define TOF_ABOVE_TOP_CM     3.7f   // TOF传感器在管顶部上方距离(cm)
#define BALL_RADIUS_CM       2.0f   // 乒乓球半径(40mm直径)
// TOF到管底有效距离: 实测底H=2.6→目标2.0, 55.3-0.6=54.7
#define TOF_TO_BOTTOM_CM     54.7f

#define TOF_XSHUT_Pin   GPIO_PIN_4
#define TOF_XSHUT_Port  GPIOA

extern volatile float tof_distance;   // 球心距管底高度(cm)
extern volatile float g_tof_raw_cm;   // TOF原始读数(cm)，调试用

uint8_t TOF_Init(void);            // 初始化，返回0=成功
void    TOF_UpdateDistance(void);   // 更新距离（内部读I2C，刷新tof_distance）

#endif /* INC_TOF_H_ */
