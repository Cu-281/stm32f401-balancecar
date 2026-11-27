#include "I2C_Driver.h"

/*核心数据结构与管理表定义*/
struct I2C_DriverTypeDef{
	/*硬件外设*/
	SH_I2C* I2Cx;
	
	/*设备状态*/
	I2C_TASK_STATUS Task;
	I2C_TASK_STATUS lastTask;
	I2C_TIME_STATUS Time;
	I2C_TIME_STATUS lastTime;
	
	/*缓冲区*/
	Queue_Typedef RX_ByteQueue;
	Queue_Typedef TX_FrameQueue;
	Queue_Typedef RX_FrameQueue;
	
	/*当前交互的设备地址*/
	uint8_t DeviceAddr;
};

static I2C_DriverHandle I2C_List[I2C_NUM] = {0};
static uint8_t I2C_nowidx = 0;

/*I2C动作函数定义*/
typedef void (*I2C_Action)(I2C_DriverHandle* I2Ch);

/*内部工具函数*/
static inline void i2c_changetask(I2C_DriverHandle* I2Ch,I2C_TASK_STATUS newtask){
	I2Ch->lastTask = I2Ch->Task;
	I2Ch->Task = newtask;
}

static inline void i2c_changetime(I2C_DriverHandle* I2Ch,I2C_TIME_STATUS newtime){
	I2Ch->lastTime = I2Ch->Time;
	I2Ch->Time = newtime;
}

static inline void i2c_changestatu(I2C_DriverHandle* I2Ch,I2C_TASK_STATUS newtask,I2C_TIME_STATUS newtime){
	I2Ch->lastTask = I2Ch->Task;
	I2Ch->lastTime = I2Ch->Time;
	I2Ch->Task = newtask;
	I2Ch->Time = newtime;
}

/*非法状态统一进error，暂时只支持轮询手动恢复或中断恢复，后续集成软件看门狗*/
static void i2c_to_err(I2C_DriverHandle* I2Ch);

/*空闲状态（空闲忽略）*/
static void empty(I2C_DriverHandle* I2Ch);

/*写状态*/
static void write_start(I2C_DriverHandle* I2Ch);
static void write_addr(I2C_DriverHandle* I2Ch);
static void write_wdata(I2C_DriverHandle* I2Ch);
static void write_stop(I2C_DriverHandle* I2Ch);

/*读状态*/
static void read_start(I2C_DriverHandle* I2Ch);
static void read_addr(I2C_DriverHandle* I2Ch);
static void read_restart(I2C_DriverHandle* I2Ch);
static void read_wdata(I2C_DriverHandle* I2Ch);
static void read_ack(I2C_DriverHandle* I2Ch);
static void read_rdata(I2C_DriverHandle* I2Ch);
static void read_stop(I2C_DriverHandle* I2Ch);
static void read_nack(I2C_DriverHandle* I2Ch);

/*错误状态*/
static void take_err(I2C_DriverHandle* I2Ch);

static I2C_Action I2C_Actions[I2C_T_MAX][I2C_R_MAX] = {
	/*I2C_R_START,I2C_R_WRITEADDR,I2C_R_WRITEDATA,I2C_R_RESTART,I2C_R_READDATA,I2C_R_STOP,I2C_R_ACK,I2C_R_NACK*/
	{		empty,			empty,			empty,		empty,			empty,		empty,	empty,		empty},//设备空闲
	{write_start,		write_addr,	  write_wdata,	i2c_to_err,		i2c_to_err,	write_stop, i2c_to_err, i2c_to_err},//写状态
	{read_start,		read_addr,		read_wdata, read_restart,   read_rdata, read_stop,  read_ack,  read_nack},//读状态
	{take_err,			take_err,		take_err,	take_err,		take_err,	take_err,	take_err,	take_err}	//错误状态
};



I2C_DriverHandle* I2C_Driver_Init(SH_I2C* I2Cx,uint8_t* RX_Byte_Arr,uint16_t RX_ByteLen,//接收字节流缓冲，要求为字节流队列
									I2C_Frame* TX_Frame_Arr,uint16_t TX_FrameLen,		//发送帧缓冲，帧缓冲类型要求为I2C_Frame
										I2C_Frame* RX_Frame_Arr,uint16_t RX_FrameLen)	//接收帧缓冲，放从接收字节流里解析出的帧
{
	I2C_DriverHandle* h = NULL;
    if(I2Cx == NULL || RX_ByteLen == 0 || TX_FrameLen == 0 || RX_FrameLen == 0) {
        return h;
    }
    
    h = &I2C_List[I2C_nowidx];
    h->I2Cx = I2Cx;
	h->DeviceAddr = 0x00;
    
    // 字节流缓冲：使用字节流接口，传入长度
    Queue_InitByte(&(h->RX_ByteQueue), RX_Byte_Arr, RX_ByteLen);
    
    // 发送帧缓冲：使用通用接口，传入长度和元素大小
    Queue_Init(&(h->TX_FrameQueue), TX_Frame_Arr, TX_FrameLen, sizeof(I2C_Frame));
    
    // 接收帧缓冲：使用通用接口，传入长度和元素大小
    Queue_Init(&(h->RX_FrameQueue), RX_Frame_Arr, RX_FrameLen, sizeof(I2C_Frame));
    
    return h;
}

//I2C实例时序推进一步
void I2C_PushStep(I2C_DriverHandle* I2Ch){
	I2C_Actions[I2Ch->Task][I2Ch->Time](I2Ch);
}

//用指定实例写一个帧
void I2C_WriteFrame(I2C_DriverHandle* I2Ch,uint8_t addr,DataFrame_t Frame);

//用指定实例把一段字节流发送到指定地址（组帧进TX）
void I2C_WriteDatas(I2C_DriverHandle* I2Ch,uint8_t addr,uint8_t* Data,uint8_t len);

//按帧模板读字节流并组帧入接收帧缓冲
void I2C_Read(I2C_DriverHandle* I2Ch,uint8_t addr,FrameHandle_t* Handle);

//接收帧出队
bool I2C_RXFrameOut(I2C_DriverHandle* I2Ch,I2C_Frame* out);



/*非法状态统一进error，暂时只支持轮询手动恢复或中断恢复，后续集成软件看门狗*/
static void i2c_to_err(I2C_DriverHandle* I2Ch){
	i2c_changetask(I2Ch,I2C_T_ERROR);
}

/*空闲状态（空闲忽略）*/
static void empty(I2C_DriverHandle* I2Ch){
	(void)I2Ch;
}

/*写状态*/
static void write_start(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_IDLE){					//只允许从空闲状态切入
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	SH_I2C_Start(I2Ch->I2Cx);							//产生start时序
	i2c_changestatu(I2Ch,I2C_T_WRITE,I2C_R_WRITEADDR);	//推进状态
}
static void write_addr(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_WRITE){					//只允许连续写状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_MODE_SELECT)){return;}
	SH_I2C_Send7BitADDR(I2Ch->I2Cx,I2Ch->DeviceAddr,I2C_Direction_Transmitter);//发送地址
	i2c_changestatu(I2Ch,I2C_T_WRITE,I2C_R_WRITEDATA);	//推进状态
}
static void write_wdata(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_WRITE){					//只允许连续写状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_BYTE_TRANSMITTING)){return;}
	
	I2C_Frame sendf;
	if(!Queue_Check(&(I2Ch->TX_FrameQueue),&sendf,0)){
		i2c_changetime(I2Ch,I2C_R_STOP);
		return;
	}
	if(!sendf.base.valid){
		Queue_Out(&(I2Ch->TX_FrameQueue),&sendf);
		i2c_changetime(I2Ch,I2C_R_STOP);
		return;
	}
	uint8_t senddata = 0;
	if(sendf.w_or_r == 1){
		if(sendf.pos == 0){
			if(sendf.base.SendMask & FRAME_FIELD_HEAD){
				senddata = sendf.base.FrameHead;
			}else{
				sendf.pos++;
			}
		}
		if(sendf.pos == 1){
			if(sendf.base.SendMask & FRAME_FIELD_NUM){
				senddata = sendf.base.DataNum;
			}else{
				sendf.pos++;
			}
		}
		if(sendf.pos > 1 && sendf.pos < (sendf.base.DataNum + 2)){
			senddata = sendf.base.Datas[sendf.pos - 2];
		}
		if(sendf.pos == (sendf.base.DataNum + 2)){
			if(sendf.base.SendMask & FRAME_FIELD_CHECK){
				senddata = Chack_Data(&(sendf.base));
			}else{
				sendf.pos++;
			}
		}
		if(sendf.pos == (sendf.base.DataNum + 3)){
			if(sendf.base.SendMask & FRAME_FIELD_TAIL){
				senddata = sendf.base.FrameTail;
				i2c_changetime(I2Ch,I2C_R_STOP);
			}else{
				i2c_changetime(I2Ch,I2C_R_STOP);//游标走完
				return;
			}
		}
		SH_I2C_SendData(I2Ch->I2Cx,senddata);
	}else{
		Queue_Out(&(I2Ch->TX_FrameQueue),&sendf);
		i2c_changetime(I2Ch,I2C_R_STOP);
	}
}
static void write_stop(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_WRITE){					//只允许连续写状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_BYTE_TRANSMITTED)){return;}
	SH_I2C_Stop(I2Ch->I2Cx);
	i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_START);
}

/*读状态*/
static void read_start(I2C_DriverHandle* I2Ch);
static void read_addr(I2C_DriverHandle* I2Ch);
static void read_restart(I2C_DriverHandle* I2Ch);
static void read_wdata(I2C_DriverHandle* I2Ch);
static void read_ack(I2C_DriverHandle* I2Ch);
static void read_rdata(I2C_DriverHandle* I2Ch);
static void read_stop(I2C_DriverHandle* I2Ch);
static void read_nack(I2C_DriverHandle* I2Ch);

/*错误状态*/
static void take_err(I2C_DriverHandle* I2Ch);

	
	