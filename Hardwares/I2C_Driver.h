#ifndef __I2C_DRIVER_H
#define __I2C_DRIVER_H
#include "SH_i2c.h"
#include "DataFrame.h"
#include "I2C_RecommandHWConfig.h"

//#define I2C_USE_WWDG
#ifdef I2C_USE_WWDG
#include "soft_WWDG.h"
#endif
#define I2C_NUM 3

#ifdef I2C_USE_WWDG
#ifndef I2C_OUTTIME
#define I2C_OUTTIME 1	//默认1ms，如果你的时基不是ms，外部或在这里把值改为对应1~5ms时长的tick数
#endif
#if I2C_OUTTIME < 1
#error "I2C_OUTTIME must greater than 0!"
#endif
#endif

#ifndef I2C_MAX_DEVNUM
#define I2C_MAX_DEVNUM 5
#endif
#if I2C_MAX_DEVNUM > 12 || I2C_MAX_DEVNUM < 1
#error "I2C_MAX_DEVNUM must between 1 and 12!"
#endif

#ifndef I2C_MAX_SOFTRESTNUM
#define I2C_MAX_SOFTRESTNUM 3 
#endif

/*I2C时序推进信号的来源*/
typedef enum{
	ISR = 0,		//中断
	POLL = 1		//阻塞或非阻塞轮询
} I2C_SIGNAL_SOURCE;

/*核心正交状态机定义*/
typedef enum{
	I2C_T_IDLE = 0,
	I2C_T_WRITE = 1,
	I2C_T_READ,
	I2C_T_ERROR,
	I2C_T_MAX
} I2C_TASK_STATUS;//宏观外设状态

typedef enum{
	//I2C_R_IDLE = 0,
	I2C_R_START = 0,
	I2C_R_WRITEADDR = 1,
	I2C_R_WRITEDATA,
	I2C_R_RESTART,
	I2C_R_READDATA,
	I2C_R_STOP,
	/*I2C_R_ACK,
	I2C_R_NACK,*/
	I2C_R_MAX
} I2C_TIME_STATUS;//运行时序状态

typedef enum{
	
	READ_REQUEST = 0,	//读请求
	WRITE_REQUEST = 1,	//写请求
	READED_DATA			//读到的帧
} I2C_FRAME_DES;

/*I2C帧抽象*/
typedef struct {
	DataFrame_t base;	//基础帧类型
	uint8_t addr;		//发送目标/来源地址
	I2C_FRAME_DES des;
	
	/*pos为流转标识，读状态启用，语义为：当前发到了base在完全发送情况下所有所需字节的第几个，
	当某一字节不需要发送时，会+1并检查下一个需要发送的字节发送，每次发送完一字节也+1，
	n在*/
	uint16_t pos;
	uint8_t n;
} I2C_Frame;

/*I2C外设句柄（前向声明）*/
typedef struct I2C_DriverTypeDef I2C_DriverHandle;

I2C_DriverHandle* I2C_Driver_Init(SH_I2C* I2Cx,uint8_t* RX_Byte_Arr,uint16_t RX_ByteLen,//接收字节流缓冲，要求为字节流队列
									I2C_Frame* TX_Frame_Arr,uint16_t TX_FrameLen,		//发送帧缓冲，帧缓冲类型要求为I2C_Frame
										I2C_Frame* RX_Frame_Arr,uint16_t RX_FrameLen,	//接收帧缓冲，放从接收字节流里解析出的帧
										I2C_InitTypeDef init,I2C_SIGNAL_SOURCE source							//硬件初始状态，硬复位用
										#ifdef I2C_USE_WWDG
										,timebase_callback timebase
										#endif
									);
#ifdef I2C_USE_WWDG
    // 带超时回调的版本
    #define I2C_Driver_InitFast(handle, I2C, rx_barr, tx_farr, rx_farr, init, sour, timebase) \
    do { \
        (handle) = I2C_Driver_Init((I2C), (rx_barr), sizeof(rx_barr)/sizeof(uint8_t), \
                                   (tx_farr), sizeof(tx_farr)/sizeof(I2C_Frame), \
                                   (rx_farr), sizeof(rx_farr)/sizeof(I2C_Frame), \
                                   (init), (sour), (timebase)); \
    } while(0)
#else
    // 不带超时回调的版本
    #define I2C_Driver_InitFast(handle, I2C, rx_barr, tx_farr, rx_farr, init, sour) \
    do { \
        (handle) = I2C_Driver_Init((I2C), (rx_barr), sizeof(rx_barr)/sizeof(uint8_t), \
                                   (tx_farr), sizeof(tx_farr)/sizeof(I2C_Frame), \
                                   (rx_farr), sizeof(rx_farr)/sizeof(I2C_Frame), \
                                   (init), (sour)); \
    } while(0)
#endif

//校验地址是否存在于总线中
bool I2C_CheckAddrExsit(I2C_DriverHandle* I2Ch,uint8_t Addr);

//I2C总线添加一个可访问地址
bool I2C_AddAddr(I2C_DriverHandle* I2Ch,uint8_t Addr);

//I2C总线删除一个可访问地址
bool I2C_DeletAddr(I2C_DriverHandle* I2Ch,uint8_t Addr);

//I2C实例时序推进一步
void I2C_PushStep(I2C_DriverHandle* I2Ch);

//用指定实例写一个帧
bool I2C_WriteFrame(I2C_DriverHandle* I2Ch,uint8_t addr,DataFrame_t Frame);

//用指定实例把一段字节流发送到指定地址（组帧进TX）
bool I2C_WriteDatas(I2C_DriverHandle* I2Ch,uint8_t addr,uint8_t* Data,uint8_t len);

//按帧模板读字节流并组帧入接收帧缓冲
bool I2C_Read(I2C_DriverHandle* I2Ch,uint8_t addr,FrameHandle_t* Handle,uint8_t* reg_addr,uint8_t len);

//接收帧出队
bool I2C_RXFrameOut(I2C_DriverHandle* I2Ch,I2C_Frame* out);

/*检查TX里下一帧的有效性，TX空也返回false（外部提供用于检查的内存来节省栈内存，结束时外部内存里是下一帧的拷贝，帧未出队），不校验地址存在性*/
bool I2C_TX_NextFrame_Valid(I2C_DriverHandle* I2Ch,I2C_Frame* next);

/*检查RX里下一帧的有效性，RX空也返回false（外部提供用于检查的内存来节省栈内存，结束时外部内存里是下一帧的拷贝，帧未出队），不校验地址存在性*/
bool I2C_RX_NextFrame_Valid(I2C_DriverHandle* I2Ch,I2C_Frame* next);

/*检查RX里下一帧的来源地址*/
bool I2C_RX_CheckNextComeFrom(I2C_DriverHandle* I2Ch,uint8_t* out);

/*尝试从队列里取出对应地址的帧（查一个帧，不对就返回）*/
bool I2C_RX_GetFrameFromAddr(I2C_DriverHandle* I2Ch,I2C_Frame* out,uint8_t addr);

bool I2C_IsBUSY(I2C_DriverHandle* I2Ch);

bool I2C_TXFull(I2C_DriverHandle* I2Ch);

/*阻塞式读写，填帧并轮询占线直到总线空闲*/

/* 阻塞式写一帧：内部自驱状态机，直到本帧完整发出（或超时/出错）返回。
 * 返回 true=发送完成，false=出错/超时。
 * 注意：调用期间会自行反复 I2C_PushStep，不依赖外部调度。 */
bool I2C_WriteFrameBlocking(I2C_DriverHandle* I2Ch, uint8_t addr, DataFrame_t Frame, uint32_t timeout_tick);

/* 阻塞式写一段原始字节流（内部组帧后阻塞发送） */
bool I2C_WriteDatasBlocking(I2C_DriverHandle* I2Ch, uint8_t addr, uint8_t* Data, uint8_t len, uint32_t timeout_tick);

/*阻塞式读取并直接返回一帧*/
bool I2C_ReadDataBlocking(I2C_DriverHandle* I2Ch,uint8_t addr,FrameHandle_t* out,uint8_t* reg_addr,uint8_t len, uint32_t timeout_tick);

#endif
