#include "OLED.h"
#include "OLED_Font.h"
#include "string.h"

/* 宏固定分配实例池 */
#ifndef OLED_MAX_NUM
#define OLED_MAX_NUM 1
#endif

static OLED_Driver OLED_DriverPool[OLED_MAX_NUM];
static uint8_t     OLED_DriverCnt = 0;

/* ========== Config ========== */
OLED_Driver *OLED_Config(uint8_t I2C_Addr,
                         OLED_CB_SendBuf  sendbuf,
                         OLED_CB_SendByte sendbyte,
                         OLED_CB_IsBusy   isbusy)
{
    if (sendbuf == NULL && sendbyte == NULL) return NULL;   /* 至少要有一个发送通道 */
    if (OLED_DriverCnt >= OLED_MAX_NUM) return NULL;

    OLED_Driver *pDrv = &OLED_DriverPool[OLED_DriverCnt];
    memset(pDrv, 0, sizeof(OLED_Driver));

    pDrv->i2c_addr = I2C_Addr;
    pDrv->sendbuf  = sendbuf;
    pDrv->sendbyte = sendbyte;
	pDrv->isbusy = isbusy;
    pDrv->inited   = false;

    /* 虚拟显存初始化为空格 */
    for (uint8_t l = 0; l < OLED_CHAR_LINES; l++)
        for (uint8_t c = 0; c < OLED_CHAR_COLS; c++)
            pDrv->Vram[l][c] = ' ';

    OLED_DriverCnt++;
    return pDrv;
}

/* ========== 底层：发一段命令字节流 ========== */
static void OLED_SendCmdBuf(OLED_Driver *pDrv, const uint8_t* cmds, uint16_t len)
{
    if (pDrv->sendbuf){
        pDrv->sendbuf(0x00, cmds, len);       /* 控制字节 0x00 = 命令 */
    }else{
        for (uint16_t i = 0; i < len; i++){
            pDrv->sendbyte(0x00);
            pDrv->sendbyte(cmds[i]);
        }
    }
}

/* ========== 底层：定位光标到某页某列（返回 3 字节命令） ========== */
static void OLED_MakeCursorCmd(uint8_t page, uint8_t col, uint8_t out[3])
{
    out[0] = 0xB0 | page;                    /* 页地址 */
    out[1] = 0x10 | ((col & 0xF0) >> 4);     /* 列高 4 位 */
    out[2] = 0x00 | (col & 0x0F);            /* 列低 4 位 */
}

/* 等待 I2C 总线空闲：在需要"大量连续写"前调用，防止队列被灌爆。
 * 带超时保护，避免从机异常导致死等。 */
static void OLED_WaitBusIdle(OLED_Driver *pDrv)
{
    if (pDrv->isbusy == NULL) return;          /* 没接忙查询回调，退化为不等待 */
    uint32_t timeout = 1000;                 /* 可调：超时上限 */
    while (pDrv->isbusy() && timeout--) { }    /* 忙则空转等待，直到空闲或超时 */
}

/* ========== OLED_Init（初始化序列合并成一条命令字节流，只 START 一次） ========== */
void OLED_Init(OLED_Driver *pDrv)
{
    if (pDrv == NULL) return;

    static const uint8_t init_cmds[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x30, 0xA4, 0xA6,
        0x2E, 0xAF
    };
	for(int i = 0;i < 1000000;i++){__NOP();}
    OLED_WaitBusIdle(pDrv);                       /* 发之前确保总线空 */

    OLED_SendCmdBuf(pDrv, init_cmds, sizeof(init_cmds));
    OLED_WaitBusIdle(pDrv);                       /* 发完 26 字节等总线消化 */

    pDrv->dirty_chars = ~(uint64_t)0;
    pDrv->inited = true;

    /* 清屏：全量刷新，因为帧多，靠 WaitBusIdle 逐帧背压 */
    OLED_Refresh(pDrv);
}
/* ========== OLED_Clear（只清 Vram + 标记全脏） ========== */
void OLED_Clear(OLED_Driver *pDrv)
{
    if (pDrv == NULL) return;
    for (uint8_t l = 0; l < OLED_CHAR_LINES; l++)
        for (uint8_t c = 0; c < OLED_CHAR_COLS; c++)
            pDrv->Vram[l][c] = ' ';
    pDrv->dirty_chars = ~(uint64_t)0;
}

/* ========== 字符索引 → 字模（OLED_F8x16 从 ' ' 起） ========== */
static inline const uint8_t* OLED_GetGlyph(char Char)
{
    if (Char < ' ' || Char > '~') Char = ' ';     /* 越界归空格 */
    return OLED_F8x16[Char - ' '];
}

/* ========== 脏字符位图辅助：置位 ========== */
static inline void OLED_MarkDirty(OLED_Driver *pDrv, uint8_t Line, uint8_t Column)
{
    pDrv->dirty_chars |= ((uint64_t)1 << (Line * OLED_CHAR_COLS + Column));
}

/* ========== 脏字符位图辅助：取某 bit ========== */
static inline bool OLED_IsDirty(const OLED_Driver *pDrv, uint8_t Line, uint8_t Column)
{
    return (pDrv->dirty_chars >> (Line * OLED_CHAR_COLS + Column)) & 1u;
}

/* ========== OLED_ShowChar（只写 Vram + 标脏字符） ========== */
void OLED_ShowChar(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, char Char)
{
    if (pDrv == NULL) return;
    if (Line >= OLED_CHAR_LINES || Column >= OLED_CHAR_COLS) return;

    pDrv->Vram[Line][Column] = Char;

    /* 标脏该字符（与 Vram 一一对应） */
    OLED_MarkDirty(pDrv, Line, Column);
}

/* ========== OLED_ShowString ========== */
void OLED_ShowString(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, char *String)
{
    if (pDrv == NULL || String == NULL) return;
    uint8_t i;
    for (i = 0; String[i] != '\0' && (Column + i) < OLED_CHAR_COLS; i++){
        OLED_ShowChar(pDrv, Line, Column + i, String[i]);
    }
}

/* ========== 次方 ========== */
static uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--) Result *= X;
    return Result;
}

/* ========== OLED_ShowNum（复用 ShowChar，只动 Vram） ========== */
void OLED_ShowNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    if (pDrv == NULL) return;
    uint8_t i;
    for (i = 0; i < Length; i++){
        OLED_ShowChar(pDrv, Line, Column + i,
                      (char)(Number / OLED_Pow(10, Length - i - 1) % 10 + '0'));
    }
}

/* ========== OLED_ShowSignedNum ========== */
void OLED_ShowSignedNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
    if (pDrv == NULL) return;
    uint32_t Number1;
    if (Number >= 0){
        OLED_ShowChar(pDrv, Line, Column, '+');
        Number1 = (uint32_t)Number;
    }else{
        OLED_ShowChar(pDrv, Line, Column, '-');
        Number1 = (uint32_t)(-Number);
    }
    OLED_ShowNum(pDrv, Line, Column + 1, Number1, Length);
}

/* ========== OLED_ShowHexNum ========== */
void OLED_ShowHexNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    if (pDrv == NULL) return;
    uint8_t i, SingleNumber;
    for (i = 0; i < Length; i++){
        SingleNumber = (uint8_t)(Number / OLED_Pow(16, Length - i - 1) % 16);
        if (SingleNumber < 10)
            OLED_ShowChar(pDrv, Line, Column + i, (char)(SingleNumber + '0'));
        else
            OLED_ShowChar(pDrv, Line, Column + i, (char)(SingleNumber - 10 + 'A'));
    }
}

/* ========== OLED_ShowBinNum ========== */
void OLED_ShowBinNum(OLED_Driver *pDrv, uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    if (pDrv == NULL) return;
    uint8_t i;
    for (i = 0; i < Length; i++){
        OLED_ShowChar(pDrv, Line, Column + i,
                      (char)(Number / OLED_Pow(2, Length - i - 1) % 2 + '0'));
    }
}

/* ========== 刷新单个脏字符（上下两页，拆成两次连续写帧） ==========
 * 每个字符 8x16，占上下两页：
 *   上半页 = page = Line*2     （该页 8 行像素）
 *   下半页 = page = Line*2 + 1
 * 每次传输：光标定位命令(3字节) 作为命令段 + 8 字节字模 作为数据段。
 * 共 2 次写帧传输，数据段各 8 字节（远小于 MAX_DATANUM=16，无需调大）。 */
static void OLED_RefreshChar(OLED_Driver *pDrv, uint8_t Line, uint8_t Column)
{
    const uint8_t* glyph = OLED_GetGlyph((char)pDrv->Vram[Line][Column]);

    uint8_t cursor[3];
    uint8_t seg[8];                     /* 单半页 8 字节，极小局部缓冲 */
    uint8_t base_col = Column * 8;      /* 字符起始列（0,8,16,...120） */

    for (uint8_t half = 0; half < 2; half++)          /* half: 0=上半页 1=下半页 */
    {
        uint8_t page = Line * 2 + half;               /* 页地址 0..7 */

        /* 定位光标到该页、该字符起始列 */
        OLED_MakeCursorCmd(page, base_col, cursor);
		OLED_WaitBusIdle(pDrv); 
        OLED_SendCmdBuf(pDrv, cursor, 3);             /* 第一次写帧：命令段 */

        /* 取该半页 8 字节字模 */
        for (uint8_t b = 0; b < 8; b++)
            seg[b] = glyph[half * 8 + b];

        /* 第二次写帧：数据段（8 字节连续） */
		OLED_WaitBusIdle(pDrv); 
        if (pDrv->sendbuf){
            pDrv->sendbuf(0x40, seg, 8);
        }else{
            pDrv->sendbyte(0x40);
            for (uint8_t i = 0; i < 8; i++) pDrv->sendbyte(seg[i]);
        }
    }
}

/* ========== OLED_Refresh：遍历脏字符位图，逐字符刷新 ========== */
void OLED_Refresh(OLED_Driver *pDrv)
{
    if (pDrv == NULL || !pDrv->inited) return;
    if (pDrv->dirty_chars == 0) return;     /* 无脏字符，直接返回 */

    /* 遍历 64 个字符位，只刷脏的 */
    for (uint8_t Line = 0; Line < OLED_CHAR_LINES; Line++){
        for (uint8_t Column = 0; Column < OLED_CHAR_COLS; Column++){
            if (!OLED_IsDirty(pDrv, Line, Column)) continue;

            OLED_RefreshChar(pDrv, Line, Column);

            /* 清除该字符脏标记 */
            pDrv->dirty_chars &= ~((uint64_t)1 << (Line * OLED_CHAR_COLS + Column));
        }
    }
}
