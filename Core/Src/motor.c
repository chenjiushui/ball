#include "motor.h"

/* ==================== 12V PWM风机 ====================
   PA11/TIM1_CH4, PWM=0停转, PWM>0调速                */
/* ======================================================= */

volatile int g_CurrentPWM = 0;
int   g_PWM_BASE      = 2275;   // VOFA: B=x
int   g_PWM_SLEW_RATE = 230;    // VOFA: S=x (恢复原值)
float g_VEL_DAMP      = 55.0f;  // VOFA: V=x 45→42，微降（Ki减半后积分出力变小，阻尼可略降）

/* ── 风机PWM直驱（仅调速，无方向）── */
void Motor_SetFAN(int pwm)
{
    if (pwm > 2879)  pwm = 2879;        // 限制在TIM1 Period范围
    if (pwm < 0)     pwm = 0;

    __HAL_TIM_SetCompare(&htim1, TIM_CHANNEL_4, pwm);
    g_CurrentPWM = pwm;
}



/* ── PID控制循环 ── */
void Motor_ControlLoop(void)
{
    if (tof_distance < 0 ) return;  // 异常值不跑PID

    static int   last_pwm    = -1;
    static float last_height = 0;
    static uint8_t first_run = 1;
    // 助推阶段(2500)结束后，PWM已有初值，避免PID从0跳变
    if (last_pwm < 0) last_pwm = g_CurrentPWM;

    float current_height = tof_distance;  // tof_distance 即球心距管底高度

    /* ── 球速度计算（cm/s），2帧移动平均，延迟仅1帧 ── */
    float velocity = 0;
    static float last_raw_vel = 0;
    static uint32_t last_tick = 0;
    if (!first_run)
    {
        float dt = (HAL_GetTick() - last_tick) * 0.001f;
        if (dt > 0.001f)
        {
            float raw_vel = (current_height - last_height) / dt;
            velocity = (raw_vel + last_raw_vel) * 0.5f;  // 2帧平均，降噪不延迟
            last_raw_vel = raw_vel;
        }
    }
    else
    {
        first_run = 0;
        last_raw_vel = 0;
    }
    last_tick   = HAL_GetTick();
    last_height = current_height;

    /* ── 位置环PID → PWM修正量（50Hz = 20ms周期）── */
    float pid_out = PID_realize(&pidHeight, current_height, 0.02f);

    /* ── 速度阻尼：球上升减力，球下降加力 ── */
    pid_out -= g_VEL_DAMP * velocity;

    // 分段前馈：球越高离风扇越近，风力越强 → 反而需要更少PWM
    // T=20基准:2275，高位斜率-7.0（实测≈-8.5 PWM/cm，保守取-7）
    float ff_base;
    if (pidHeight.target_val <= 20.0f)
        ff_base = g_PWM_BASE + (pidHeight.target_val - 20.0f) * 5.0f;
    else
        ff_base = g_PWM_BASE + (pidHeight.target_val - 20.0f) * (-7.0f);
    int pwm_target = (int)(ff_base + pid_out + (pid_out > 0 ? 0.5f : -0.5f));  // 四舍五入

    // 限幅
    if (pwm_target > PWM_MAX) pwm_target = PWM_MAX;
    if (pwm_target < PWM_MIN) pwm_target = PWM_MIN;

    // 变化率限制（平滑过渡）
    int delta = pwm_target - last_pwm;
    if (delta >  g_PWM_SLEW_RATE) delta =  g_PWM_SLEW_RATE;
    if (delta < -g_PWM_SLEW_RATE) delta = -g_PWM_SLEW_RATE;
    last_pwm += delta;

    Motor_SetFAN(last_pwm);
}
