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
typedef void (*OLED_CB_SendBuf)(uint8_t ctrl, const uint8_t* data, const uint16_t len);

/* 新增：查询 I2C 总线是否忙（返回 true = 忙，用于背压等待） */
typedef bool (*OLED_CB_IsBusy)(void);

/* ========== 实例结构 ========== */
typedef struct {
    uint8_t   i2c_addr;
    OLED_CB_SendBuf  sendbuf;
    OLED_CB_SendByte sendbyte;
    OLED_CB_IsBusy   isbusy;                 /* 新增：总线忙查询回调 */
    uint8_t   Vram[OLED_CHAR_LINES][OLED_CHAR_COLS];
    uint64_t  dirty_chars;
    bool      inited;
} OLED_Driver;

/* Config 函数 */
OLED_Driver *OLED_Config(uint8_t I2C_Addr,
                         OLED_CB_SendBuf  sendbuf,
                         OLED_CB_SendByte sendbyte,
                         OLED_CB_IsBusy   isbusy);   /* 新增参数 */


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
