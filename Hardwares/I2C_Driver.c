#include "I2C_Driver.h"

/*核心数据结构与管理表定义*/
struct I2C_DriverTypeDef{
	/*硬件外设与初始状态*/
	SH_I2C* I2Cx;
	I2C_InitTypeDef init;
	
	/*设备状态*/
	I2C_TASK_STATUS Task;
	I2C_TASK_STATUS lastTask;
	I2C_TIME_STATUS Time;
	I2C_TIME_STATUS lastTime;
	
	/*当前交互的设备地址与所有交互地址*/
	uint8_t nDevAddr;
	uint8_t DeviceAddrs[I2C_MAX_DEVNUM];
	uint8_t DevNum;
	
	/*软复位次数，最多为I2C_MAX_SOFTRESTNUM，硬复位时清零*/
	uint8_t softresetnum;
	
	/*硬复位次数*/
	uint8_t hardresetnum;
	
	/*缓冲区*/
	Queue_Typedef RX_ByteQueue;
	Queue_Typedef TX_FrameQueue;
	Queue_Typedef RX_FrameQueue;
	
	/*看门狗，用于监测通信超时*/
	#ifdef I2C_USE_WWDG
	SoftWWDG_Handle* I2C_WWDG;
	#endif
	
	/*推进信号来源和当前是否需要开中断*/
	I2C_SIGNAL_SOURCE signalsource;
	bool needisr;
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
static void read_rdata(I2C_DriverHandle* I2Ch);
static void read_stop(I2C_DriverHandle* I2Ch);

/*错误状态*/
static void take_err(I2C_DriverHandle* I2Ch);

/*看门狗超时直接进err*/
static void i2c_wwdg_timeout(void* avg);

static I2C_Action I2C_Actions[I2C_T_MAX][I2C_R_MAX] = {
	/*I2C_R_START,I2C_R_WRITEADDR,I2C_R_WRITEDATA,I2C_R_RESTART,I2C_R_READDATA,I2C_R_STOP*/
	{		empty,			empty,			empty,		empty,			empty,		empty},//设备空闲
	{write_start,		write_addr,	  write_wdata,	i2c_to_err,		i2c_to_err,	write_stop},//写状态
	{read_start,		read_addr,		read_wdata, read_restart,   read_rdata, read_stop},//读状态
	{take_err,			take_err,		take_err,	take_err,		take_err,	take_err}	//错误状态
};



static inline void next_dev_check(I2C_DriverHandle* I2Ch,I2C_Frame* next){//检查下一个帧并切换到对应状态（外部提供用于检查的内存来节省栈内存）
	if(I2C_TX_NextFrame_Valid(I2Ch,next)){
		if(next->des == WRITE_REQUEST){
			i2c_changestatu(I2Ch,I2C_T_WRITE,I2C_R_START);//下一次是写
		}else if(next->des == READ_REQUEST){
			i2c_changestatu(I2Ch,I2C_T_READ,I2C_R_START);//下一次是读
		}
	}else{
		if(Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
			i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
		}else{
			Queue_Out(&(I2Ch->TX_FrameQueue),next);//无效帧，转error
			i2c_changetask(I2Ch,I2C_T_ERROR);
		}
	}
}

I2C_DriverHandle* I2C_Driver_Init(SH_I2C* I2Cx,uint8_t* RX_Byte_Arr,uint16_t RX_ByteLen,//接收字节流缓冲，要求为字节流队列
									I2C_Frame* TX_Frame_Arr,uint16_t TX_FrameLen,		//发送帧缓冲，帧缓冲类型要求为I2C_Frame
										I2C_Frame* RX_Frame_Arr,uint16_t RX_FrameLen,	//接收帧缓冲，放从接收字节流里解析出的帧
										I2C_InitTypeDef init,I2C_SIGNAL_SOURCE source							//硬件初始状态，硬复位用
										#ifdef I2C_USE_WWDG
										,timebase_callback timebase
										#endif
									)
{
	I2C_DriverHandle* h = NULL;
    if(I2Cx == NULL || RX_ByteLen == 0 || TX_FrameLen == 0 || RX_FrameLen == 0 || I2C_nowidx >= I2C_NUM) {
        return h;
    }
    
    h = &I2C_List[I2C_nowidx];
    h->I2Cx = I2Cx;
	h->nDevAddr = 0x00;
	h->DevNum = 0;
    h->softresetnum = 0;
	h->hardresetnum = 0;
	h->init = init;
	h->lastTask = I2C_T_IDLE;
	h->Task = I2C_T_IDLE;
	h->lastTime = I2C_R_STOP;
	h->Time = I2C_R_STOP;
	h->signalsource = source;
	h->needisr = false;
	
    // 字节流缓冲：使用字节流接口，传入长度
    Queue_InitByte(&(h->RX_ByteQueue), RX_Byte_Arr, RX_ByteLen);
    
    // 发送帧缓冲：使用通用接口，传入长度和元素大小
    Queue_Init(&(h->TX_FrameQueue), TX_Frame_Arr, TX_FrameLen, sizeof(I2C_Frame));
    
    // 接收帧缓冲：使用通用接口，传入长度和元素大小
    Queue_Init(&(h->RX_FrameQueue), RX_Frame_Arr, RX_FrameLen, sizeof(I2C_Frame));
	
	// 看门狗初始化
	#ifdef I2C_USE_WWDG
	SoftWWDG_Config WWDG_Cfg;
	WWDG_Cfg.timebase = timebase;
	WWDG_Cfg.avg = (void*)h;
	WWDG_Cfg.timeouttick = I2C_MAX_SOFTRESTNUM;
	WWDG_Cfg.mode = SOFTWWDG_TRIGGERMODE_SINGLE;
	h->I2C_WWDG = SoftWWDG_Init(&WWDG_Cfg,i2c_wwdg_timeout,false);
	#endif
    
	I2C_Init(I2Cx,&init);
	I2C_nowidx++;
    return h;
}

//校验地址是否存在于总线中
bool I2C_CheckAddrExsit(I2C_DriverHandle* I2Ch,uint8_t Addr){
	if(I2Ch == NULL){return false;}
	bool exist = false;
	if(I2Ch->DevNum == 0){return false;}
	for(uint8_t i = 0;i < I2Ch->DevNum;i++){
		if(I2Ch->DeviceAddrs[i] == Addr){exist = true;}
	}
	return exist;
}

//I2C总线添加一个可访问地址
bool I2C_AddAddr(I2C_DriverHandle* I2Ch,uint8_t Addr){
	if(I2Ch == NULL){return false;}
	if(I2Ch->DevNum >= I2C_MAX_DEVNUM || I2C_CheckAddrExsit(I2Ch,Addr)){return false;}
	I2Ch->DeviceAddrs[I2Ch->DevNum++] = Addr;
	return true;
}

//I2C总线删除一个可访问地址
bool I2C_DeletAddr(I2C_DriverHandle* I2Ch,uint8_t Addr){
	if(I2Ch == NULL){return false;}
	bool hasfined = false;
	for(uint8_t i = 0;i < I2Ch->DevNum;i++){
		if(hasfined){
			I2Ch->DeviceAddrs[i - 1] = I2Ch->DeviceAddrs[i];
			I2Ch->DeviceAddrs[i] = 0;
		}else{
			if(I2Ch->DeviceAddrs[i] == Addr){
				hasfined = true;
			}
		}
	}
	if(hasfined){
		I2Ch->DevNum--;
	}
	return hasfined;
}

//I2C实例时序推进一步
void I2C_PushStep(I2C_DriverHandle* I2Ch){
	if(I2Ch == NULL){return;}
	I2C_Actions[I2Ch->Task][I2Ch->Time](I2Ch);//无脑调用一次
	if(I2Ch->signalsource == ISR && I2Ch->needisr){
		SH_I2C_ALL_ISR_Enable(I2Ch->I2Cx);
	}else{
		SH_I2C_ALL_ISR_Disable(I2Ch->I2Cx);
	}
	if(I2Ch->Task == I2C_T_IDLE && !Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){//总线空闲且队列非空
		I2C_Frame next;
		next_dev_check(I2Ch,&next);
		I2C_Actions[I2Ch->Task][I2Ch->Time](I2Ch);//再次调用触发起始信号或ERR处理
		if(I2Ch->signalsource == ISR && I2Ch->needisr){
			SH_I2C_ALL_ISR_Enable(I2Ch->I2Cx);
		}else{
			SH_I2C_ALL_ISR_Disable(I2Ch->I2Cx);
		}
	}
}

//用指定实例写一个帧
bool I2C_WriteFrame(I2C_DriverHandle* I2Ch,uint8_t addr,DataFrame_t Frame){
	if(!I2C_CheckAddrExsit(I2Ch,addr)){return false;}
	I2C_Frame f;
	f.addr = addr;
	f.base = Frame;
	f.des = WRITE_REQUEST;
	f.n = 0;
	f.pos = 0;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	bool ok = Queue_Add(&(I2Ch->TX_FrameQueue),&f);
	if(!ok){
		__set_PRIMASK(primask);
		return false;
	}else{
		I2C_PushStep(I2Ch);
		__set_PRIMASK(primask);
		return true;
	}
}

//用指定实例把一段字节流发送到指定地址（组帧进TX）
bool I2C_WriteDatas(I2C_DriverHandle* I2Ch,uint8_t addr,uint8_t* Data,uint8_t len){
	if(!I2C_CheckAddrExsit(I2Ch,addr)){return false;}
	
	I2C_Frame f;
	f.addr = addr;
	f.base.CheckType = FRAME_CHECK_SUM8;
	f.base.DataNum = len;
	memcpy(&(f.base.Datas[0]),&Data[0],len);
	f.base.FrameHead = 0;
	f.base.FrameTail=  0;
	f.base.SendMask = FRAME_SEND_RAW;
	f.base.valid = true;
	f.des = WRITE_REQUEST;
	f.n = 0;
	f.pos = 0;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	bool ok = Queue_Add(&(I2Ch->TX_FrameQueue),&f);
	if(!ok){
		__set_PRIMASK(primask);
		return false;
	}else{
		I2C_PushStep(I2Ch);
		__set_PRIMASK(primask);
		return true;
	}
}

//按帧模板读字节流并组帧入接收帧缓冲
bool I2C_Read(I2C_DriverHandle* I2Ch,uint8_t addr,FrameHandle_t* Handle,uint8_t* reg_addr,uint8_t len){
	
	if(!I2C_CheckAddrExsit(I2Ch,addr)){return false;}
	I2C_Frame f;
	f.addr = addr;
	DataFrame_Creat(&(f.base),Handle);
	f.des = READ_REQUEST;
	f.n = (len > 0) ? len : 0;
	f.pos = 0;
	bool ok = false;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	if(len > 0){ok = DataFrame_SetData(&(f.base),reg_addr,0,len);}
	else{ok = true;}
	if(!ok){
		__set_PRIMASK(primask);
		return false;
	}
	ok = Queue_Add(&(I2Ch->TX_FrameQueue),&f);
	if(ok){
		I2C_PushStep(I2Ch);
	}
	__set_PRIMASK(primask);
	return ok;
}

//接收帧出队
bool I2C_RXFrameOut(I2C_DriverHandle* I2Ch,I2C_Frame* out){
	return Queue_Out(&(I2Ch->RX_FrameQueue),out);
}

/*检查TX里下一帧的有效性，TX空也返回false（外部提供用于检查的内存来节省栈内存，结束时外部内存里是下一帧的拷贝，帧未出队），不校验地址存在性*/
bool I2C_TX_NextFrame_Valid(I2C_DriverHandle* I2Ch,I2C_Frame* next){
	if(!Queue_Check(&(I2Ch->TX_FrameQueue),next,0)){return false;}
	if(next->des == READED_DATA || !(next->base.valid)){return false;}
	return true;
}

/*检查RX里下一帧的有效性，RX空也返回false（外部提供用于检查的内存来节省栈内存，结束时外部内存里是下一帧的拷贝，帧未出队），不校验地址存在性*/
bool I2C_RX_NextFrame_Valid(I2C_DriverHandle* I2Ch,I2C_Frame* next){
	if(!Queue_Check(&(I2Ch->RX_FrameQueue),next,0)){return false;}
	if(next->des != READED_DATA || !(next->base.valid)){return false;}
	return true;
}

/*检查RX里下一帧的来源地址*/
bool I2C_RX_CheckNextComeFrom(I2C_DriverHandle* I2Ch,uint8_t* out){
	I2C_Frame f;
	if(!I2C_RX_NextFrame_Valid(I2Ch,&f)){return false;}
	*out = f.addr;
	return true;
}

/*尝试从队列里取出对应地址的帧（查一个帧，不对就返回）*/
bool I2C_RX_GetFrameFromAddr(I2C_DriverHandle* I2Ch,I2C_Frame* out,uint8_t addr){
	if(!I2C_RX_NextFrame_Valid(I2Ch,out)){return false;}
	if(out->addr != addr){return false;}
	return Queue_Out(&(I2Ch->RX_FrameQueue),out);
}

bool I2C_IsBUSY(I2C_DriverHandle* I2Ch){
	return ((SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BUSY)) || (I2Ch->Task != I2C_T_IDLE));
}

bool I2C_TXFull(I2C_DriverHandle* I2Ch){
	return Queue_IsFull(&(I2Ch->TX_FrameQueue));
}

/* 阻塞式写一帧：内部自驱状态机，直到本帧完整发出（或超时/出错）返回。
 * 返回 true=发送完成，false=出错/超时。
 * 注意：调用期间会自行反复 I2C_PushStep，不依赖外部调度。 */
bool I2C_WriteFrameBlocking(I2C_DriverHandle* I2Ch, uint8_t addr, DataFrame_t Frame, uint32_t timeout_tick){
	uint32_t t = timeout_tick;
	I2C_WriteFrame(I2Ch,addr,Frame);
	while(I2C_IsBUSY(I2Ch) && t--){I2C_PushStep(I2Ch);}
	if(t == 0){
		return false;
	}else{
		return true;
	}
}

/* 阻塞式写一段原始字节流（内部组帧后阻塞发送） */
bool I2C_WriteDatasBlocking(I2C_DriverHandle* I2Ch, uint8_t addr, uint8_t* Data, uint8_t len, uint32_t timeout_tick){
	uint32_t t = timeout_tick;
	I2C_WriteDatas(I2Ch,addr,Data,len);
	while(I2C_IsBUSY(I2Ch) && t--){I2C_PushStep(I2Ch);}
	if(t == 0){
		return false;
	}else{
		return true;
	}
}

/*阻塞式读取并直接返回一字节*/
bool I2C_ReadDataBlocking(I2C_DriverHandle* I2Ch,uint8_t addr,FrameHandle_t* out,uint8_t* reg_addr,uint8_t len, uint32_t timeout_tick){
	uint32_t t = timeout_tick;
	if(!I2C_Read(I2Ch,addr,out,reg_addr,len)){return false;}
	while(I2C_IsBUSY(I2Ch) && t--){I2C_PushStep(I2Ch);}
	if(t == 0){
		return false;
	}else{
		return Queue_Out(&(I2Ch->RX_FrameQueue),out);
	}
}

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
	if(I2Ch->lastTime != I2C_R_STOP){
		i2c_changetask(I2Ch,I2C_T_ERROR);//时序错误
		return;
	}
	if(I2Ch->lastTask != I2C_T_IDLE){
		i2c_changetask(I2Ch,I2C_T_ERROR);//只允许空闲切入
		return;
	}
	I2C_Frame sendf;
	if(!Queue_Check(&(I2Ch->TX_FrameQueue),&sendf,0)){
		i2c_changetask(I2Ch,I2C_T_IDLE);//TX帧缓冲空
		return;
	}
	I2Ch->nDevAddr = sendf.addr;
	if(!sendf.base.valid || sendf.des != WRITE_REQUEST || !I2C_CheckAddrExsit(I2Ch,I2Ch->nDevAddr)){				//无效帧/非写帧/当前交互地址不存在
		Queue_Out(&(I2Ch->TX_FrameQueue),&sendf);
		next_dev_check(I2Ch,&sendf);
		return;
	}
	while(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BUSY)){__NOP();}
	SH_I2C_Start(I2Ch->I2Cx);							//产生start时序
	i2c_changestatu(I2Ch,I2C_T_WRITE,I2C_R_WRITEADDR);	//推进状态
	I2Ch->needisr = true;
}
static void write_addr(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_WRITE){					//只允许连续写状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_MODE_SELECT)){return;}
	SH_I2C_Send7BitADDR(I2Ch->I2Cx,I2Ch->nDevAddr,I2C_Direction_Transmitter);//发送地址
	i2c_changestatu(I2Ch,I2C_T_WRITE,I2C_R_WRITEDATA);	//推进状态
}
static void write_wdata(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_WRITE){					//只允许连续写状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	
	if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_AF)){	//从机异常，未收到应答
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(I2Ch->lastTime == I2C_R_WRITEADDR){
		if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)){return;}//检查事件：地址发送完成且收到应答
	}else if(I2Ch->lastTime == I2C_R_WRITEDATA){
		if(!SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_TXE)){return;}//检查事件：TX空
	}else{
		i2c_changetask(I2Ch,I2C_T_ERROR);//时序错乱
		I2Ch->needisr = true;
		return;
	}
	
	I2C_Frame sendf;
	Queue_Out(&(I2Ch->TX_FrameQueue),&sendf);//已在start校验
	uint8_t senddata = 0;
	if(sendf.des == WRITE_REQUEST){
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
				SH_I2C_SendData(I2Ch->I2Cx,senddata);
				i2c_changetime(I2Ch,I2C_R_STOP);
				I2Ch->needisr = true;
				return;
			}else{
				i2c_changetime(I2Ch,I2C_R_STOP);//游标走完
				I2Ch->needisr = true;
				return;
			}
		}
		SH_I2C_SendData(I2Ch->I2Cx,senddata);
		sendf.pos++;
		Queue_Put(&(I2Ch->TX_FrameQueue),&sendf);
		I2Ch->needisr = true;
		i2c_changetime(I2Ch,I2C_R_WRITEDATA);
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
	I2Ch->needisr = false;
	i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
}




/*读状态*/
static void read_start(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTime != I2C_R_STOP){
		i2c_changetask(I2Ch,I2C_T_ERROR);//时序错误
		return;
	}
	I2C_Frame sendf;
	if(!Queue_Check(&(I2Ch->TX_FrameQueue),&sendf,0)){
		i2c_changetask(I2Ch,I2C_T_IDLE);//TX帧缓冲空
		return;
	}
	I2Ch->nDevAddr = sendf.addr;
	if(!sendf.base.valid || sendf.des != READ_REQUEST || !I2C_CheckAddrExsit(I2Ch,I2Ch->nDevAddr)){				//无效帧/非读帧/当前交互地址不存在
		Queue_Out(&(I2Ch->TX_FrameQueue),&sendf);
		next_dev_check(I2Ch,&sendf);
		return;
	}
	while(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BUSY)){__NOP();}
	SH_I2C_Start(I2Ch->I2Cx);							//产生start时序
	i2c_changestatu(I2Ch,I2C_T_READ,I2C_R_WRITEADDR);	//推进状态
	I2Ch->needisr = true;
}
static void read_addr(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_READ){					//只允许连续读状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_MODE_SELECT)){return;}
	if(I2Ch->lastTime == I2C_R_START){
		SH_I2C_Send7BitADDR(I2Ch->I2Cx,I2Ch->nDevAddr,I2C_Direction_Transmitter);//发送写方向地址
		i2c_changestatu(I2Ch,I2C_T_READ,I2C_R_WRITEDATA);	//推进状态
		I2Ch->needisr = true;
	}else if(I2Ch->lastTime == I2C_R_RESTART){
		I2C_Frame readf;
		if(!Queue_Check(&(I2Ch->TX_FrameQueue),&readf,0)){
			i2c_changetask(I2Ch,I2C_T_ERROR);
			I2Ch->needisr = true;
			return;
		}
		SH_I2C_Send7BitADDR(I2Ch->I2Cx,I2Ch->nDevAddr,I2C_Direction_Receiver);//发送读方向地址
		if(DataFrame_StreamLen(&(readf.base)) == 1){	//只有1字节，直接进stop读最后一个字节
			while(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)){__NOP();}//等上读方向地址彻底发完
			SH_I2C_NACK(I2Ch->I2Cx);
			SH_I2C_Stop(I2Ch->I2Cx);
			Queue_Clear(&(I2Ch->RX_ByteQueue));				//清除读缓冲
			i2c_changetime(I2Ch,I2C_R_STOP);
			I2Ch->needisr = true;
			return;
		}
		i2c_changestatu(I2Ch,I2C_T_READ,I2C_R_READDATA);	//推进状态
	}
	
}
static void read_restart(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_READ){					//只允许连续读状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_BYTE_TRANSMITTED)){return;}//与从机的读设置或其他协议确认完成，可以restart（第一次start已经完成的帧校验无需重复）
	//while(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BUSY)){__NOP();}
	if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_AF)){	// 从机NACK
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
		return;
	}
	SH_I2C_Start(I2Ch->I2Cx);							//产生start时序
	i2c_changestatu(I2Ch,I2C_T_READ,I2C_R_WRITEADDR);//推进状态
	I2Ch->needisr = true;
}
static void read_wdata(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_READ){					//只允许连续读状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
		return;
	}
	
	if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_AF)){	//从机异常，未收到应答
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
		return;
	}
	if(I2Ch->lastTime == I2C_R_WRITEADDR){
		if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)){return;}//检查事件：地址发送完成且收到应答
	}else if(I2Ch->lastTime == I2C_R_WRITEDATA){
		if(!SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_TXE)){return;}//检查事件：TX空
	}else{
		i2c_changetask(I2Ch,I2C_T_ERROR);//时序错乱
		return;
	}
	
	I2C_Frame sendf;
	if(Queue_Out(&(I2Ch->TX_FrameQueue),&sendf)){
		if(sendf.pos < sendf.n - 1){
			SH_I2C_SendData(I2Ch->I2Cx,sendf.base.Datas[sendf.pos++]);
		}else{															
			SH_I2C_SendData(I2Ch->I2Cx,sendf.base.Datas[sendf.pos]);	//最后一个
			i2c_changetime(I2Ch,I2C_R_RESTART);
			I2Ch->needisr = true;
			Queue_Put(&(I2Ch->TX_FrameQueue),&sendf);
			return;
		}
		Queue_Put(&(I2Ch->TX_FrameQueue),&sendf);
		i2c_changetime(I2Ch,I2C_R_WRITEDATA);
		I2Ch->needisr = true;
	}
}
static void read_rdata(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_READ){					//只允许连续读状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
		return;
	}
	I2C_Frame readf;
	if(!Queue_Check(&(I2Ch->TX_FrameQueue),&readf,0)){	//帧丢失应显式进ERROR，而不是静默
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
		return;
	}
	if(I2Ch->lastTime == I2C_R_WRITEADDR){				//首次读：先等+清ADDR(EV6)，再清缓冲，只一次
		if(!SH_I2C_CheckEvent(I2Ch->I2Cx,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)){return;} //读SR1+SR2会顺带清ADDR
		Queue_Clear(&(I2Ch->RX_ByteQueue));
		i2c_changetime(I2Ch,I2C_R_READDATA);			//★推进lastTime，保证只清一次
	}
	if(!SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_RXNE)){return;}

	uint16_t need = DataFrame_StreamLen(&(readf.base));
	uint16_t have = Queue_Get_count(&(I2Ch->RX_ByteQueue));

	if(need > have + 2){									//DR里不是倒数第二个/最后一个字节：正常ACK读
		Queue_AddByte(&(I2Ch->RX_ByteQueue),SH_I2C_ReceiveData(I2Ch->I2Cx));
	}else if(need == have + 2){								//DR里是倒数第二个字节：读完→NACK+STOP，交read_stop读最后一字节
		Queue_AddByte(&(I2Ch->RX_ByteQueue),SH_I2C_ReceiveData(I2Ch->I2Cx));
		SH_I2C_NACK(I2Ch->I2Cx);							//★在最后一字节到达前置NACK
		SH_I2C_Stop(I2Ch->I2Cx);							//★STOP在最后一字节后生成
		i2c_changetime(I2Ch,I2C_R_STOP);
		I2Ch->needisr = true;
	}
	/* need == have+1 的情况由 read_stop 处理，不会进入本函数 */
}
static void read_stop(I2C_DriverHandle* I2Ch){
	if(I2Ch->lastTask != I2C_T_READ){					//只允许连续读状态
		i2c_changetask(I2Ch,I2C_T_ERROR);
		return;
	}
	if(!SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_RXNE)){return;}//等待最后一个字节收到
	Queue_AddByte(&(I2Ch->RX_ByteQueue),SH_I2C_ReceiveData(I2Ch->I2Cx));
	I2C_Frame dataf;
	Queue_Out(&(I2Ch->TX_FrameQueue),&dataf);						//出队帧作为模板
	/*if(!DataFrame_UnpackByFrame(&(dataf.base),&(I2Ch->RX_ByteQueue))){//填数据作为有效帧（暂时不用，无效帧外部处理）
		i2c_changetask(I2Ch,I2C_T_ERROR);
		I2Ch->needisr = true;
	}*/
	SH_I2C_ACK(I2Ch->I2Cx);
	dataf.des = READED_DATA;
	DataFrame_UnpackByFrame(&(dataf.base),&(I2Ch->RX_ByteQueue));
	Queue_Add(&(I2Ch->RX_FrameQueue),&dataf);						//入帧RX
	i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
	
	I2Ch->needisr = false;
}


/*错误状态*/
static void take_err(I2C_DriverHandle* I2Ch){
	bool hard_defult = false;

	switch((uint8_t)(I2Ch->lastTask)){
		case I2C_T_IDLE:								//地址访问出错或其他软件错误，外部拦截
			i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
			I2Ch->needisr = false;
			return;

		case I2C_T_WRITE:								//写状态错误
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_AF)){	//从机未应答（暂不区分地址/数据，可用lastTime+Time正交细分）
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_AF);
				hard_defult = true;
			}
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BERR)){	//总线错误
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_BERR);
				hard_defult = true;
			}
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_ARLO)){	//仲裁丢失
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_ARLO);
				hard_defult = true;
			}

			if(hard_defult){							//硬件错误：软/硬复位 + 释放总线
				if(I2Ch->softresetnum < I2C_MAX_SOFTRESTNUM){
					SH_I2C_SoftReset(I2Ch->I2Cx);			//软复位并释放总线
					I2Ch->softresetnum++;
				}else{
					SH_I2C_Reset(I2Ch->I2Cx);				//超过软复位上限，硬复位
					I2Ch->softresetnum = 0;
					Queue_Clear(&(I2Ch->RX_ByteQueue));
					Queue_Clear(&(I2Ch->TX_FrameQueue));
					Queue_Clear(&(I2Ch->RX_FrameQueue));
					for(volatile int i = 0; i < 100; i++);
					I2C_Init(I2Ch->I2Cx,&(I2Ch->init));
					I2Ch->hardresetnum++;
				}
				/*复位后：清理队头无效帧，再决定去向 */
				I2C_Frame f;
				while(!Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					if(I2C_TX_NextFrame_Valid(I2Ch,&f)){ break; }	//队头有效，停
					Queue_Out(&(I2Ch->TX_FrameQueue),&f);			//丢弃无效帧
				}
				if(Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);	//空：归位
				}else{
					next_dev_check(I2Ch,&f);						//非空：拉起下一帧
				}
			}else{										//软件错误：TX帧错/时序错，只清无效帧
				I2C_Frame f;
				while(!Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					if(I2C_TX_NextFrame_Valid(I2Ch,&f)){ break; }
					Queue_Out(&(I2Ch->TX_FrameQueue),&f);
				}
				if(Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
				}else{
					next_dev_check(I2Ch,&f);
				}
			}
			I2Ch->needisr = false;						//错误恢复后关闭中断，由PushStep按需重开
			return;

		case I2C_T_READ:								//读状态错误（本次补全的重点）
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_AF)){	//读方向地址/数据NACK
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_AF);
				hard_defult = true;
			}
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_BERR)){
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_BERR);
				hard_defult = true;
			}
			if(SH_I2C_CheckSingleFlag(I2Ch->I2Cx,I2C_FLAG_ARLO)){
				SH_I2C_ClearFlag(I2Ch->I2Cx,I2C_FLAG_ARLO);
				hard_defult = true;
			}

			if(hard_defult){
				/*读方向的硬件错误：先强制STOP释放总线，再复位 */
				SH_I2C_Stop(I2Ch->I2Cx);
				if(I2Ch->softresetnum < I2C_MAX_SOFTRESTNUM){
					SH_I2C_SoftReset(I2Ch->I2Cx);
					I2Ch->softresetnum++;
				}else{
					SH_I2C_Reset(I2Ch->I2Cx);
					I2Ch->softresetnum = 0;
					Queue_Clear(&(I2Ch->RX_ByteQueue));
					Queue_Clear(&(I2Ch->TX_FrameQueue));
					Queue_Clear(&(I2Ch->RX_FrameQueue));
					for(volatile int i = 0; i < 100; i++);
					I2C_Init(I2Ch->I2Cx,&(I2Ch->init));
					I2Ch->hardresetnum++;
				}
				/*读中途出错：本次读帧作废，出队丢弃当前读请求帧 */
				I2C_Frame f;
				Queue_Out(&(I2Ch->TX_FrameQueue),&f);		//丢弃当前读请求帧
				Queue_Clear(&(I2Ch->RX_ByteQueue));			//清掉已读的半截字节流
				while(!Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					if(I2C_TX_NextFrame_Valid(I2Ch,&f)){ break; }
					Queue_Out(&(I2Ch->TX_FrameQueue),&f);
				}
				if(Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
				}else{
					next_dev_check(I2Ch,&f);
				}
			}else{										//读流程的软件/时序错误
				SH_I2C_Stop(I2Ch->I2Cx);
				I2C_Frame f;
				while(!Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					if(I2C_TX_NextFrame_Valid(I2Ch,&f)){ break; }
					Queue_Out(&(I2Ch->TX_FrameQueue),&f);
				}
				if(Queue_IsEmpty(&(I2Ch->TX_FrameQueue))){
					i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
				}else{
					next_dev_check(I2Ch,&f);
				}
			}
			I2Ch->needisr = false;
			return;

		default:										//含 I2C_T_ERROR 自身等未知状态，兜底归位
			i2c_changestatu(I2Ch,I2C_T_IDLE,I2C_R_STOP);
			I2Ch->needisr = false;
			return;
	}
}

/*看门狗超时直接进err*/
static void i2c_wwdg_timeout(void* avg){
	i2c_changetask((I2C_DriverHandle*)avg,I2C_T_ERROR);
}
	
	