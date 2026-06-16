#include "headfile.h"

tPid pidHeight;  // 球高度控制


void PID_init()
{
	pidHeight.actual_val  = 0.0f;
	pidHeight.target_val  = 0.0f;
	pidHeight.err         = 0.0f;
	pidHeight.err_last    = 0.0f;
	pidHeight.err_sum     = 0.0f;
	pidHeight.filt_prev   = 0.0f;
	pidHeight.prev_meas   = 0.0f;
	pidHeight.out_min     = -200.0f;
	pidHeight.out_max     =  200.0f;
	pidHeight.i_min       = -30.0f;
	pidHeight.i_max       =  30.0f;
	pidHeight.first_run   = 1;
	pidHeight.Kp = 10.0f;
	pidHeight.Ki = 1.6f;
	pidHeight.Kd = 0.0f;      // 暂不使用，阻尼由 VEL_DAMP 提供
}


float PID_realize(tPid * pid, float actual_val, float dt)
{
	float p, i_term, d, out;
	float i_candidate;

	if (dt <= 0.0001f) dt = 0.02f;  // 默认50Hz

	/* ── 低通滤波 ── */
	pid->filt_prev = pid->filt_prev * 0.6f + actual_val * 0.4f;
	pid->actual_val = pid->filt_prev;

	pid->err = pid->target_val - pid->actual_val;

	/* ── P项 ── */
	p = pid->Kp * pid->err;

	/* ── D项：对测量值微分（防止目标突变冲击）── */
	d = 0.0f;
	if (!pid->first_run)
		d = -pid->Kd * (actual_val - pid->prev_meas) / dt;

	/* ── I项：先累加，再判断是否冻结 ── */
	i_candidate = pid->err_sum + pid->err;
	i_candidate = (i_candidate > pid->i_max) ? pid->i_max :
	              (i_candidate < pid->i_min) ? pid->i_min : i_candidate;
	i_term = pid->Ki * i_candidate;

	out = p + i_term + d;

	/* ── 条件冻结抗饱和：输出超限且积分在推往更饱和方向 → 冻结 ── */
	if (out > pid->out_max)
	{
		if (pid->err > 0.0f)            /* 积分还在推高 → 不提交 */
			i_candidate = pid->err_sum;
		out = pid->out_max;
	}
	else if (out < pid->out_min)
	{
		if (pid->err < 0.0f)            /* 积分还在推低 → 不提交 */
			i_candidate = pid->err_sum;
		out = pid->out_min;
	}

	/* ── 提交状态 ── */
	pid->err_sum    = i_candidate;
	pid->prev_meas  = actual_val;
	pid->err_last   = pid->err;
	pid->first_run  = 0;

	return out;
}