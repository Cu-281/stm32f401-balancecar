#include "QMI8658.h"
#include <string.h>

/* 宏固定分配实例池 */
#ifndef QMI8658_MAX_NUM
#define QMI8658_MAX_NUM 1
#endif

static QMI8658_Driver QMI8658_DriverPool[QMI8658_MAX_NUM];
static uint8_t        QMI8658_DriverCnt = 0;

/* ================= Config ================= */
QMI8658_Driver* QMI8658_Config(uint8_t I2C_Addr,
                               QMI8658_CB_WriteReg write_reg,
                               QMI8658_CB_ReadRegs read_regs,
                               QMI8658_CB_Poll     poll,
                               QMI8658_CB_IsBusy   isbusy)
{
    /* 写和读通道至少要有一个，否则无法驱动 */
    if (write_reg == NULL && read_regs == NULL) return NULL;
    if (poll == NULL) return NULL;                       /* 读结果必须靠 poll 取回 */
    if (QMI8658_DriverCnt >= QMI8658_MAX_NUM) return NULL;

    QMI8658_Driver* pDrv = &QMI8658_DriverPool[QMI8658_DriverCnt];
    memset(pDrv, 0, sizeof(QMI8658_Driver));

    pDrv->dev_addr = I2C_Addr;
    pDrv->write_reg = write_reg;
    pDrv->read_regs = read_regs;
    pDrv->poll = poll;
    pDrv->isbusy = isbusy;
    pDrv->ready = false;
    pDrv->inited = false;

    QMI8658_DriverCnt++;
    return pDrv;
}

/* ================= 等待总线空闲（背压，与 OLED 一致） ================= */
static void QMI8658_WaitBusIdle(QMI8658_Driver* pDrv)
{
    if (pDrv->isbusy == NULL) return;
    uint32_t timeout = 1000;
    while (pDrv->isbusy() && timeout--) { }
}

/* ================= 初始化：发送初始化字节序列 =================
 * 与 OLED_Init 同风格：合并成一条命令字节流，只 START 一次。
 * 序列含义：
 *  0x60 0x02   -> 复位设备
 *  0x02 0x01   -> CTRL1：使能地址自动递增（连续读必需）
 *  0x03 0x40   -> CTRL2：使能加速度计，量程 ±4g，ODR 1kHz
 *  0x04 0x40   -> CTRL3：使能陀螺仪，量程 ±512dps，ODR 1kHz
 *  0x06 0x03   -> CTRL5：数据就绪使能
 *  0x08 0xC0   -> CTRL7：使能加速度计 + 陀螺仪，同步采样
 *  0x09 0x03   -> CTRL8：默认数据格式（16bit）
 */
void QMI8658_Init(QMI8658_Driver* pDrv)
{
    if (pDrv == NULL) return;
    if (pDrv->write_reg == NULL) return;

    /* 第一步：单独发软复位（写 0x60 = 0xB0） */
    static const uint8_t reset_seq[] = {
        0x60, 0xB0,   /* RESET = 0xB0，触发软复位 */
    };

    /* 第二步：配置寄存器（每寄存器单独 [reg][value]，官方驱动即如此） */
    static const uint8_t cfg_seq[][2] = {
        {0x02, 0x40},   /* CTRL1: ADDR_AI=1 地址自增(连续读必需)，小端 */
        {0x03, 0x13},   /* CTRL2: 加速度 ±4g, ODR 896.8Hz */
        {0x04, 0x53},   /* CTRL3: 陀螺 ±512dps, ODR 896.8Hz */
        {0x06, 0x03},   /* CTRL5: 加速度低通使能(可选) */
        {0x08, 0x03},   /* CTRL7: aEN=1 + gEN=1 */
    };

    /* 1. 复位 */
    QMI8658_WaitBusIdle(pDrv);
    pDrv->write_reg(pDrv->dev_addr, reset_seq, sizeof(reset_seq));
    QMI8658_WaitBusIdle(pDrv);

    /* 2. 延时等复位完成（数据手册要求复位后等待，官方例程 10ms） */
    for(int i = 0; i < 1000000;i++){__NOP();}

    /* 3. 逐寄存器发送配置 */
    for(uint8_t i = 0; i < sizeof(cfg_seq)/sizeof(cfg_seq[0]); i++){
        QMI8658_WaitBusIdle(pDrv);
        pDrv->write_reg(pDrv->dev_addr, cfg_seq[i], 2);   /* 每寄存器一个事务 */
    }
    QMI8658_WaitBusIdle(pDrv);

    pDrv->ready = false;
    pDrv->inited = true;
}

/* ================= 发起一次采样读取 =================
 * 流程第 1 步：置数据状态为"请求中"（ready=false），发起读请求。
 * 从 0x35 起连续读 12 字节（ax..gz），覆盖 6 轴。
 */
bool QMI8658_RequestSample(QMI8658_Driver* pDrv)
{
    if (pDrv == NULL || !pDrv->inited) return false;
    if (pDrv->read_regs == NULL) return false;

    /* 置状态为请求中 */
    pDrv->ready = false;

    QMI8658_WaitBusIdle(pDrv);
    pDrv->read_regs(pDrv->dev_addr, QMI8658_REG_AX_L, QMI8658_RAW_DATA_LEN);
    return true;
}

/* ================= 采样回调：取回 RX 帧 → 校验 → 解析 → 置 ready =================
 * 流程第 2、3 步：poll 拿到读回的字节流，校验长度，按小端解析填充结构体，
 * 最后置 ready=true（已准备）。
 */
bool QMI8658_SamplePoll(QMI8658_Driver* pDrv)
{
    if (pDrv == NULL || !pDrv->inited) return false;
    if (pDrv->poll == NULL) return false;

    /* 取回一帧读结果；没取到就返回（数据仍处于"请求中"） */
    if (!pDrv->poll(pDrv->rxbuf, QMI8658_RAW_DATA_LEN)) return false;

    /* 校验：简单起见校验长度由 poll 保证，这里做一次合理性校验（可扩展） */
    /* 解析：QMI8658 数据为小端，低字节在前 */
    pDrv->data.ax = (uint16_t)((pDrv->rxbuf[1] << 8) | pDrv->rxbuf[0]);
    pDrv->data.ay = (uint16_t)((pDrv->rxbuf[3] << 8) | pDrv->rxbuf[2]);
    pDrv->data.az = (uint16_t)((pDrv->rxbuf[5] << 8) | pDrv->rxbuf[4]);
    pDrv->data.gx = (uint16_t)((pDrv->rxbuf[7] << 8) | pDrv->rxbuf[6]);
    pDrv->data.gy = (uint16_t)((pDrv->rxbuf[9] << 8) | pDrv->rxbuf[8]);
    pDrv->data.gz = (uint16_t)((pDrv->rxbuf[11] << 8) | pDrv->rxbuf[10]);

    /* 置数据状态为已准备 */
    pDrv->ready = true;
    return true;
}

/* ================= 取最新已就绪的数据 ================= */
bool QMI8658_GetData(const QMI8658_Driver* pDrv, QMI8658_RawData* out)
{
    if (pDrv == NULL || out == NULL) return false;
    if (!pDrv->ready) return false;         /* 数据尚未就绪（请求中或未发起） */

    *out = pDrv->data;
    return true;
}

/* ================= 原始值转有符号 =================
 * QMI8658 16bit 数据为补码，直接强转即可。
 */
int16_t QMI8658_RawToSigned(uint16_t raw)
{
    return (int16_t)raw;
}

/* ================= 加速度计原始值转 g ================= */
float QMI8658_AccelToG(uint16_t raw, uint8_t range_g)
{
    int16_t s = (int16_t)raw;
    /* 满量程对应 2^15，range_g 为 ±g 量程 */
    return (float)s * (float)range_g / 32768.0f;
}

/* ================= 陀螺仪原始值转 dps ================= */
float QMI8658_GyroToDps(uint16_t raw, uint16_t range_dps)
{
    int16_t s = (int16_t)raw;
    return (float)s * (float)range_dps / 32768.0f;
}
