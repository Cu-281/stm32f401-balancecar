#ifndef __QMI8658_H
#define __QMI8658_H

#include "stm32f4xx.h"
#include <stdint.h>
#include <stdbool.h>

/* ================= QMI8658 器件参数 ================= */
#define QMI8658_REG_WHO_AM_I     0x00   /* 芯片 ID 寄存器（应读回 0x05） */
#define QMI8658_REG_REV_ID       0x01
#define QMI8658_REG_CTRL1        0x02   /* 串口接口与地址配置 */
#define QMI8658_REG_CTRL2        0x03   /* 加速度计使能/量程/ODR */
#define QMI8658_REG_CTRL3        0x04   /* 陀螺仪使能/量程/ODR */
#define QMI8658_REG_CTRL5        0x06   /* 低通/数据就绪配置 */
#define QMI8658_REG_CTRL7        0x08   /* 使能传感器 + 同步采样 */
#define QMI8658_REG_CTRL8        0x09   /* 数据格式（分辨率） */
#define QMI8658_REG_CTRL9        0x0A   /* 命令寄存器 */

#define QMI8658_REG_TEMP_L       0x33   /* 温度低字节 */
#define QMI8658_REG_TEMP_H       0x34   /* 温度高字节 */
#define QMI8658_REG_AX_L         0x35   /* 加速度计 X 低字节（起） */
#define QMI8658_REG_AX_H         0x36
#define QMI8658_REG_AY_L         0x37
#define QMI8658_REG_AY_H         0x38
#define QMI8658_REG_AZ_L         0x39
#define QMI8658_REG_AZ_H         0x3A
#define QMI8658_REG_GX_L         0x3B   /* 陀螺仪 X 低字节 */
#define QMI8658_REG_GX_H         0x3C
#define QMI8658_REG_GY_L         0x3D
#define QMI8658_REG_GY_H         0x3E
#define QMI8658_REG_GZ_L         0x3F
#define QMI8658_REG_GZ_H         0x40

/* 数据就绪状态寄存器（可选校验） */
#define QMI8658_REG_STATUSINT    0x2E   /* 数据就绪标志位 */

#define QMI8658_WHO_AM_I_VALUE   0x05

/* 6 轴原始数据总字节数（AX..GZ 连续 12 字节，从 0x35 起） */
#define QMI8658_RAW_DATA_LEN     12

/* ================= I2C 回调类型（与 OLED 一致，抽象硬件） ================= */
/* 发起"写一段字节流到寄存器"（首字节为寄存器起始地址，其后为数据） */
typedef void (*QMI8658_CB_WriteReg)(uint8_t dev_addr, const uint8_t* data, uint16_t len);

/* 发起"读请求"：先写 reg_addr 定位寄存器，再申请读 len 字节 */
typedef void (*QMI8658_CB_ReadRegs)(uint8_t dev_addr, uint8_t reg_addr, uint8_t len);

/* 轮询：取回读结果帧。返回 true 表示取到一帧，buf 中为读回字节流 */
typedef bool (*QMI8658_CB_Poll)(uint8_t* buf, uint8_t len);

/* 查询 I2C 总线是否忙（背压等待，可选传 NULL） */
typedef bool (*QMI8658_CB_IsBusy)(void);

/* ================= 原始数据（结构体，每个 uint16_t 命名一个成员） ================= */
typedef struct {
    uint16_t ax;   /* 加速度计 X 原始值 */
    uint16_t ay;   /* 加速度计 Y 原始值 */
    uint16_t az;   /* 加速度计 Z 原始值 */
    uint16_t gx;   /* 陀螺仪 X 原始值 */
    uint16_t gy;   /* 陀螺仪 Y 原始值 */
    uint16_t gz;   /* 陀螺仪 Z 原始值 */
    uint16_t temp; /* 温度原始值（可选，默认不读） */
} QMI8658_RawData;

/* ================= 实例结构 ================= */
typedef struct {
    uint8_t             dev_addr;    /* 7 位 I2C 地址，运行时可配置 */
    QMI8658_CB_WriteReg write_reg;   /* 发起写寄存器 */
    QMI8658_CB_ReadRegs read_regs;   /* 发起读请求 */
    QMI8658_CB_Poll     poll;        /* 取回读结果帧 */
    QMI8658_CB_IsBusy   isbusy;      /* 总线忙查询（可 NULL） */

    QMI8658_RawData     data;        /* 当前读到的原始数据 */
    bool                ready;       /* 数据状态：true=已准备，false=请求中 */

    uint8_t             rxbuf[QMI8658_RAW_DATA_LEN]; /* 读回字节缓冲 */
    bool                inited;      /* 是否已完成初始化 */
} QMI8658_Driver;

/* ================= Config ================= */
QMI8658_Driver* QMI8658_Config(uint8_t I2C_Addr,
                               QMI8658_CB_WriteReg write_reg,
                               QMI8658_CB_ReadRegs read_regs,
                               QMI8658_CB_Poll     poll,
                               QMI8658_CB_IsBusy   isbusy);

/* ================= API ================= */
/* 初始化：发送初始化字节序列（只发一次命令流） */
void QMI8658_Init(QMI8658_Driver* pDrv);

/* 发起一次采样读取：置 ready=false（请求中） */
bool QMI8658_RequestSample(QMI8658_Driver* pDrv);

/* 采样回调：轮询取回 RX 帧，校验并解析填充 data，置 ready=true */
bool QMI8658_SamplePoll(QMI8658_Driver* pDrv);

/* 取最新已就绪的数据（ready=true 时返回 true，否则 false） */
bool QMI8658_GetData(const QMI8658_Driver* pDrv, QMI8658_RawData* out);

/* 原始值转物理量（可选工具函数） */
int16_t QMI8658_RawToSigned(uint16_t raw);
float   QMI8658_AccelToG(uint16_t raw, uint8_t range_g);   /* range_g: 2/4/8/16 */
float   QMI8658_GyroToDps(uint16_t raw, uint16_t range_dps); /* range_dps: 16/32/.../2048 */

#endif /* __QMI8658_H */
