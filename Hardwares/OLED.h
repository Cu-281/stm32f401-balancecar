#ifndef __OLED_H
#define __OLED_H

#include "stm32f4xx.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

/* ========== 屏幕参数（SSD1306 128x64，8x16 字体） ========== */
#define OLED_PAGE_NUM       8          /* 8 页，每页 8 行像素 */
#define OLED_CHAR_COLS      16         /* 128 / 8 = 16 列字符 */
#define OLED_CHAR_LINES     4          /* 64 / 16 = 4 行字符 */

#define OLED_CHAR_TOTAL     (OLED_CHAR_LINES * OLED_CHAR_COLS)   /* 64 个字符 */

/* ========== I2C 回调函数类型（保留原库的抽象） ========== */
typedef void (*OLED_CB_SendByte)(uint8_t Byte);

/* 段写回调：一次写一段连续字节流（用于 I2C 驱动适配，保证连续不重复 START）
 * ctrl: 0x00 命令段 / 0x40 数据段
 * data: 字节流指针，len: 字节数 */
typedef void (*OLED_CB_SendBuf)(uint8_t ctrl, const uint8_t* data, const uint16_t len);

/* ========== 实例结构 ========== */
typedef struct {
    uint8_t   i2c_addr;                       /* I2C 从机地址 */
    OLED_CB_SendBuf sendbuf;                  /* 段写回调（必填） */
    OLED_CB_SendByte sendbyte;                /* 单字节回调（兼容，可 NULL） */

    /* 虚拟显存：存 ASCII 字符，' '=0x20 为空格基准 */
    uint8_t   Vram[OLED_CHAR_LINES][OLED_CHAR_COLS];

    /* 脏区标记：与 Vram 索引一一对应的字符位图。
     * bit 编号 = Line * OLED_CHAR_COLS + Column
     * 共 64 个字符 -> 8 字节位图（bit0..bit63）。 */
    uint64_t  dirty_chars;

    bool      inited;                         /* 是否已初始化 */
} OLED_Driver;

/* ========== Config ========== */
OLED_Driver *OLED_Config(uint8_t I2C_Addr,
                         OLED_CB_SendBuf  sendbuf,
                         OLED_CB_SendByte sendbyte);

/* ========== 原有 API（只操作 Vram，不碰硬件） ========== */
void OLED_Init(OLED_Driver *pDrv);
void OLED_Clear(OLED_Driver *pDrv);
void OLED_ShowChar(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/* ========== 新增：刷新脏区到硬件 ========== */
void OLED_Refresh(OLED_Driver *pDrv);

#endif
