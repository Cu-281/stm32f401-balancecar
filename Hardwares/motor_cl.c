#include "motor_cl.h"

struct Motor_cl_TypeDef {
    int32_t lastcntgeted;
    speedcrl speedcrl;
    poscrl poscrl;
    encoder_cntget cntget;
    motorcontrol_callback basespeedsetcallback;
    CtrlLink_TypeDef ctrllink;
    CtrlNode_TypeDef nodes[2];
    ctrl_data_t posin[2];   /* {当前位置, 目标位置} 单位 cnt */
    ctrl_data_t posout;     /* 目标速度 cnt/s */
    ctrl_data_t spdin[2];   /* {当前速度, 目标速度} 单位 cnt/s */
    ctrl_data_t spdout;     /* 目标速度 cnt/s */
    Motor_cl_Param Param;
};

Motor_cl_Handle MotorCtrlerList[MAX_MOTOR_CL_NUM] = {0};
uint8_t motorctrlernum = 0;

/* ============ 位置环 ============ */
static inline void poscontrollaw(void* arg, ctrl_data_t* data, ctrl_data_t* out) {
    Motor_cl_Handle* M = (Motor_cl_Handle*)arg;
    if (M->poscrl == NULL || M->Param.mode == MOTOR_CL_ONLYSPD) {
        /* 无位置环：直通，位置环输出 = 目标位置（单位 cnt，本不应进速度环，由 posout 拦截） */
        *out = data[1];
    } else {
        int64_t err = (int64_t)data[0] - (int64_t)data[1];   /* now - target */
        int64_t aerr = (err > 0) ? err : -err;
        if (aerr > M->Param.posdeadnum) {
            int32_t spd = (int32_t)M->poscrl((int32_t)data[0], (int32_t)data[1]);  /* cnt/s */
            /* 限幅到速度区间（对称） */
            if (spd > M->Param.max_out_speed) spd = M->Param.max_out_speed;
            if (spd < -(int32_t)M->Param.max_out_speed) spd = -(int32_t)M->Param.max_out_speed;
            *out = spd;
        } else {
            *out = 0;   /* 死区内，位置环输出 0 */
        }
    }
}

static inline void posout(void* arg, ctrl_data_t* data) {
    Motor_cl_Handle* M = (Motor_cl_Handle*)arg;
    /* 只有真正的位置环模式才把位置环输出喂给速度环 */
    if (M->poscrl == NULL || M->Param.mode == MOTOR_CL_ONLYSPD) return;
    M->spdin[1] = M->posout;   /* 位置环输出(cnt/s) → 速度环目标 */
}

/* ============ 速度环 ============ */
static inline void spdcontrollaw(void* arg, ctrl_data_t* data, ctrl_data_t* out) {
    Motor_cl_Handle* M = (Motor_cl_Handle*)arg;
    if (M->speedcrl == NULL || M->Param.mode == MOTOR_CL_ONLYPOS) {
        /* 无速度环：目标速度直通 */
        *out = data[1];
    } else {
        *out = M->speedcrl((int32_t)data[0], (int32_t)data[1]);
    }
}

static inline void speedout(void* arg, ctrl_data_t* data) {
    Motor_cl_Handle* M = (Motor_cl_Handle*)arg;
    int64_t spd = (int64_t)M->spdout;   /* cnt/s */

    /* 业务限幅 */
    if (spd > M->Param.max_out_speed) spd = M->Param.max_out_speed;
    if (spd < -(int64_t)M->Param.max_out_speed) spd = -(int64_t)M->Param.max_out_speed;

    /* 速度(cnt/s) → 占空比指令：线性，满占空比 = max_motor_speed 对应 spdcmdlimit */
    int64_t cmd = spd * M->Param.spdcmdlimit / M->Param.max_motor_speed;
    M->basespeedsetcallback((int16_t)cmd);
}

/* ============ 初始化 ============ */
Motor_cl_Handle* Motor_cl_Init(encoder_cntget cntget,
                               motorcontrol_callback basespeedsetcallback,
                               speedcrl speedcrl,
                               poscrl poscrl,
                               uint8_t div,
                               Motor_cl_Param Param)
{
    Motor_cl_Handle* out = NULL;
    if (cntget == NULL || basespeedsetcallback == NULL) return out;
    if (Param.max_motor_speed < Param.max_out_speed) return out;   /* 满速必须 >= 业务限幅 */
    if (Param.max_motor_speed == 0) return out;

    out = &MotorCtrlerList[motorctrlernum];
    out->basespeedsetcallback = basespeedsetcallback;
    out->cntget = cntget;
    out->speedcrl = speedcrl;
    out->poscrl = poscrl;
    out->Param = Param;   /* 整块拷，别漏字段 */

    out->lastcntgeted = cntget();
    out->posin[0] = out->lastcntgeted;
    out->posin[1] = out->lastcntgeted;
    out->posout = 0;
    out->spdin[0] = 0;
    out->spdin[1] = 0;
    out->spdout = 0;

    CtrlNodeInit((void*)out, &out->nodes[0],
                 out->posin, 2, &out->posout, 1,
                 poscontrollaw, posout);
    CtrlNodeInit((void*)out, &out->nodes[1],
                 out->spdin, 2, &out->spdout, 1,
                 spdcontrollaw, speedout);

    uint8_t divs[2] = { div, 1 };
    out->ctrllink.Nodes = out->nodes;
    CtrlLink_Init(&out->ctrllink, 2, divs);

    motorctrlernum++;
    return out;
}

/* ============ 周期更新 ============ */
void Motor_cl_Update(Motor_cl_Handle* M) {
    if (M == NULL) return;
    int32_t nowcnt = M->cntget();
    M->posin[0] = nowcnt;                                    /* 位置 cnt */
    M->spdin[0] = (nowcnt - M->lastcntgeted) * 1000 / M->Param.T;  /* 速度 cnt/s */
    M->lastcntgeted = nowcnt;
    CtrlLink_Update(&M->ctrllink);
}

/* ============ 目标设置 ============ */
void Motor_cl_TargetPosSet(Motor_cl_Handle* M, int32_t target) {
    if (M == NULL) return;
    if (M->poscrl == NULL || M->Param.mode == MOTOR_CL_ONLYSPD) return;
    M->posin[1] = target;
}

void Motor_cl_TargetSpdSet(Motor_cl_Handle* M, int32_t target) {
    if (M == NULL) return;
    if (M->speedcrl == NULL || M->Param.mode == MOTOR_CL_ONLYPOS || M->Param.mode == MOTOR_CL_FULLSERVO) return;
    M->spdin[1] = target;
}
