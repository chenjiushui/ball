# ball - STM32 风机悬浮球项目指令

## 项目概览
这是一个基于 STM32F103 的**风机悬浮球（ball levitation）**控制系统，使用 VL53L0X 激光测距测量球的高度，通过 PID 算法调节 12V 风机 PWM 占空比，使球稳定悬浮在目标高度。使用 STM32CubeMX + CMake + GCC + Ninja 工具链。
本项目所有对话都应该基于这个背景展开。

## 硬件
- MCU: STM32F103 (Cortex-M3)，72MHz，通过 ST-LINK SWD 调试
- 串口: CH340 (USART2/USART3)，用于与上位机通信
- 传感器: VL53L0X TOF 激光测距模块 (I2C1)，测量球的高度
- 显示: 0.96" OLED 显示屏 (I2C1)，显示模式、高度、PWM 等信息
- 执行器: **12V PWM 风机**（不是直流电机），PA11/TIM1_CH4 驱动

## 代码结构
- `Core/Src/main.c` — 主循环，50Hz 控制节拍调度
- `Core/Src/motor.c` — **风机驱动 + PID 悬浮控制逻辑**（单路 PWM，无方向控制）
- `Core/Src/pid.c` — PID 控制器实现（位置式，含低通滤波 + 微分限幅）
- `Core/Src/usart.c` — 串口数据收发，接收 VOFA+ 上位机调参指令
- `Core/Src/vofa.c` — VOFA+ 上位机波形输出（高度、目标、Kp/Ki/Kd）
- `Core/Src/tim.c` — TIM1 (PWM 输出) + TIM2 (50Hz 控制中断)
- `Core/Src/i2c.c` — I2C1 总线初始化
- `Core/Src/OLED.c` — OLED 屏幕驱动（文本/曲线双模式）
- `Core/Src/vl53l0x.c` + `tof.c` — VL53L0X 激光测距驱动（测球高度）
- `Core/Src/key.c` — 按键扫描（模式切换）
- `Core/Src/mode.c` — 运行模式切换（M0~M3）
- `Core/Src/curve.c` — 环形缓冲曲线数据采集
- `Core/Inc/headfile.h` — 全局头文件包含 + 外部变量声明
- `Core/Inc/pid.h` — PID 参数结构体 `tPid` 定义
- `Core/Inc/motor.h` — 风机控制接口 + 可调参数宏声明

## 构建系统
- CMake Preset: `Debug` (使用 Ninja 构建)
- 编译命令: `cmake --build --preset Debug`
- 烧录命令: `STM32_Programmer_CLI -c port=SWD -w build/Debug/ball.elf 0x08000000 -s`
- 链接脚本: `STM32F103XX_FLASH.ld`
- 启动文件: `startup_stm32f103xb.s`

## 对话约定
- 当用户提到"工程"、"项目"、"代码"时，默认指本项目
- 当用户提到文件/变量/函数名时，优先在本项目中查找
- 回答应给出可直接在当前工程中使用的代码片段
- 审查代码时，基于以上项目背景进行分析

## 关键规则（重要）
- **每次讨论具体代码逻辑时，必须重新读取对应的源文件（.c/.h），禁止依赖记忆中的旧版本**
- 用户修改代码后，不会主动告知，但我需要以实际文件内容为准
- 如果不确定代码是否已变更，优先读文件再回答
