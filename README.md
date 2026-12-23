# STM32F401 FreeRTOS 平衡车 / STM32F401 FreeRTOS Self-Balancing Car

> **说明 / Note**：本 README 由 AI 生成，并经作者检查，基本符合本工程实际情况；具体参数以代码为准。
> **Note**: this README is AI-generated and reviewed by the author; it broadly matches this project. Refer to the source code for exact values.

> 一个以「模块化公共库 + 控制链路数据流调度」为核心的双轮自平衡小车工程。
> A two-wheel self-balancing car built around a modular common library and a control-link dataflow scheduler.

基于 STM32F401 的 FreeRTOS 平衡车项目。本项目把可复用的软件基础设施抽离成**公共库（Public）**，再以**控制链路（ControlLink/CtrlNode）**为核心组织控制律，最后在平衡车工程里组装成一个完整的控制闭环。

This is a FreeRTOS-based self-balancing car on the STM32F401. This project extracts reusable infrastructure into a **common library (`Public`)**, organizes control laws around a **control link (`ControlLink`/`CtrlNode`)**, and assembles them into a full closed loop in the top-level project.

---

## 目录结构 / Directory Layout

```
stm32f401-balancecar/          # 平衡车（本仓库）/ top-level project (this repo)
├── Start/                     # 启动 / 时钟 / 复位 / startup, clock, reset
├── User/                      # main.c + FreeRTOSConfig.h
├── Hardwares/                 # 设备驱动 / device drivers
│   ├── I2C_Driver.c/.h        #   自研 I2C 中间件 / self-made I2C middleware
│   ├── QMI8658.c/.h           #   六轴 IMU / 6-axis IMU
│   ├── OLED.c/.h              #   OLED 显示 / OLED display
│   ├── motor.c/.h             #   电机底层（PWM）/ motor low-level (PWM)
│   ├── motor_cl.c/.h          #   电机闭环（级联）/ motor closed loop (cascade)
│   ├── key.c/.h               #   按键（EXTI）/ key (EXTI)
│   ├── EXTI_Manager.c/.h      #   EXTI 线管理器 / EXTI line manager
│   └── *_RecommandHWConfig.h  #   推荐硬件配置封装 / recommended HW config
├── Works/                     # RTOS 任务层（业务组装 + 控制环）/ task layer
│   ├── HW_Config.c/.h         #   硬件初始化 / hardware init
│   ├── Works.c/.h             #   任务/队列集中定义 / task & queue central defs
│   ├── Task_PostureCtrl.c     #   姿态控制（直立环）/ posture control (balance loop)
│   ├── Task_MotorControl.c    #   电机闭环调度 / motor closed-loop scheduling
│   ├── Task_QMI8658Read.c     #   IMU 采样 + 滤波 + 零偏 / IMU sampling + filter + bias
│   ├── Task_OLEDDisplay.c     #   显示刷新 / display refresh
│   ├── Task_SoftDogs.c/.h     #   软看门狗轮询 / software watchdog polling
│   └── PageManage.c/.h        #   页面管理（调试页）/ page manager (debug pages)
└── project.uvprojx            # Keil MDK 工程 / Keil MDK project
```

> `Public`（`stm32f4-Public`）与本工程**平级**，是作为本工程依赖**额外开源**的公共库仓库，**请自行拉取**：
> 🔗 https://github.com/Cu-281/stm32f4-Public
>
> `Public` (`stm32f4-Public`) sits **alongside** this project as an **independently open-sourced** common-library dependency — **please pull it yourself**:
> 🔗 https://github.com/Cu-281/stm32f4-Public

### 两个仓库的关系 / Relationship Between the Two Repositories

本项目由**两个仓库**组成，二者是「上层工程 ↔ 公共库」的关系：

This project consists of **two repositories** in an "upper-level project ↔ common library" relationship:

| 仓库 / Repo | 定位 / Role | 内容 / Contents | 许可协议 / License |
|---|---|---|---|
| **`stm32f401-balancecar`**（本仓库 / this repo） | 顶层工程 / top-level project | 平衡车业务、RTOS 任务、控制环组装 / business logic, RTOS tasks, control-loop assembly | **GPLv3** |
| **`stm32f4-Public`** | 公共库 / common library | 控制链路、数据帧、优先级队列、软看门狗、PID、`self_HAL`、FreeRTOS、CMSIS、STM32 标准库 / control link, data frame, priority queue, software watchdog, PID, `self_HAL`, FreeRTOS, CMSIS, STM32 std periph | **MIT** |

> 两个仓库采用**不同许可**：顶层工程（本仓库）用 **GPLv3** 保护完整实现；公共库 `Public` 用 **MIT**，以便被更多工程（含商用）自由复用。请分别遵守各自仓库内的 `LICENSE` / 许可声明。
> The two repositories use **different licenses**: the top-level project (this repo) is **GPLv3** to protect the full implementation, while the common library `Public` is **MIT** so it can be freely reused (including commercially). Please follow each repository's own `LICENSE` / license notice respectively.

**公共库仓库地址 / Common library repository**：

- 🔗 [stm32f4-Public — https://github.com/Cu-281/stm32f4-Public](https://github.com/Cu-281/stm32f4-Public)

- `Public` 是**可独立复用**的公共库，与具体业务解耦，可被多个工程共享。
- 本工程将 `Public` 作为**平级依赖**引用（Keil 工程中为 `..\Public\`）。**克隆/下载本工程后，需自行拉取上述 `Public` 仓库到本工程上级目录（即与本工程平级的 `..\Public`）方可编译。**

> - `Public` is an **independently reusable** common library, decoupled from business logic and shareable across projects.
> - This project references `Public` as a **sibling dependency** (`..\Public\` in the Keil project). **After cloning/downloading this project, pull the `Public` repository above to the parent directory (i.e. `..\Public`, alongside this project) to build.**

---

## 物料清单 / Bill of Materials (BOM)

| 物料 / Component | 数量 / Qty | 说明 / Notes |
|---|---|---|
| STM32F401RCT6 最小系统板 | 1 | 主控，FreeRTOS 运行其上 / main MCU |
| TB6612FNG 电机驱动模块 | 1 | 双路 H 桥，驱动两个 370 编码电机 / dual H-bridge motor driver |
| 370 编码电机 | 2 | 带正交编码器（AB 相），编码器挂 TIM5/TIM2 / with quadrature encoder |
| QMI8658 六轴 IMU 模块 | 1 | 姿态传感器，**引脚需与 MPU6050 兼容** / 6-axis IMU, **MPU6050-pin-compatible** |
| 0.96 寸 OLED 模块 | 1 | SSD1306，I2C 接口，调试显示 / I2C OLED display |
| LM2596 DC-DC 稳压模块 | 1 | 12V → 5V/3.3V 降压 / buck regulator |
| 12V 锂电池（DC 公头接口） | 1 | 供电 / power supply, DC barrel jack |
| JDY-31 蓝牙串口透传模块 | 1 | **暂未接入**，后续速度环/转向环再加入 / not yet wired, reserved for speed/steering loop |
| 其他板载电子元件 | 若干 | 电阻/电容/接插件等 / resistors, caps, connectors, etc. |

> 注：QMI8658 模块选型时需确认与 MPU6050 的引脚兼容（VCC/GND/SCL/SDA/INT/AD0 等），以便直接替换或复用既有 MPU6050 底板。
> Note: when choosing the QMI8658 module, confirm MPU6050 pin compatibility (VCC/GND/SCL/SDA/INT/AD0, etc.) for drop-in replacement or reuse of existing MPU6050 baseboards.

---

## 硬件设计说明 / Hardware Design Notes

### 引脚分配 / Pin Mapping

| 功能 / Function | 引脚 / Pin | 外设 / Peripheral |
|---|---|---|
| 电机1 PWM | PA8 | TIM1_CH1 |
| 电机1 IN1 / IN2 | PA10 / PA11 | GPIO 推挽输出 |
| 电机2 PWM | PA9 | TIM1_CH2 |
| 电机2 IN1 / IN2 | PB4 / PB5 | GPIO 推挽输出 |
| 编码器1（左） | PA0 / PA1 | TIM5 正交编码（32 位） |
| 编码器2（右） | PA5 / PB3 | TIM2 正交编码（32 位） |
| IMU I2C（QMI8658） | PB6 (SCL) / PB7 (SDA) | I2C1 |
| OLED I2C | PB6 (SCL) / PB7 (SDA) | I2C1（与 IMU 同总线，地址区分） |
| 蓝牙串口 | PA2 (TX) / PA3 (RX) | USART2 |
| 按键 KEY1~KEY4 | PC15 / PB8 / PA6 / PB2 | EXTI 线 |

### 关键设计点 / Key Design Points

- **双编码器 32 位计数**：TIM5、TIM2 均为 STM32F4 的 32 位定时器，`ARR = 0xFFFFFFFF`，编码器模式下满量程防溢出，速度环直接差分 `CNT` 即可，无需回绕处理。
- **PWM 定时器**：TIM1（高级定时器）CH1/CH2 输出 PWM，`ARR=999`、`PSC=83`，约 2kHz 载波；高级定时器需使能主输出（MOE）位。
- **IMU 与 OLED 共用 I2C1**：QMI8658（`0x6B`）与 SSD1306（`0x3C`）挂同一条 I2C 总线，由 `I2C_Driver` 的多地址帧队列统一调度。
- **供电链路**：12V 锂电池 → LM2596 降压 → 主控 / 电机驱动（TB6612FNG 的 VM 直接由 12V 供电）。

---

## 核心设计思想 / Core Design Idea

**把「数据流」和「控制流」分离，用可组合的小模块搭出完整闭环。**
**Separate "data flow" from "control flow", and compose small modules into a full loop.**

```
                          ┌───────────────────────────────────────────────┐
                          │                公共库 Public                   │
                          │                                               │
  ┌───────────┐    I2C    │  ┌─────────────┐   帧     ┌─────────────────┐  │
  │  QMI8658   │──────────┼─▶│  I2C_Driver  │────────▶ │    DataFrame     │  │
  │ (六轴 IMU) │  状态机    │  │  (非阻塞)    │  字节流   │  (组帧/拆帧/校验) │  │
  └───────────┘            │  └─────────────┘          └────────┬────────┘  │
                           │                                    │ Queue      │
                           │  ┌─────────────────────────┐        ▼           │
                           │  │  ControlLink / CtrlNode  │◀── 姿态解算/滤波    │
                           │  │  ┌──────┐   ┌──────┐     │   (pose/filter)   │
                           │  │  │节点1  │──▶│节点2  │     │                   │
                           │  │  └──────┘   └──────┘     │   节点 = 控制律    │
                           │  └────────────┬─────────────┘   链路 = 分频调度  │
                           │               │ 串级控制 / cascade              │
                           │  ┌────────────▼─────────────┐                   │
                           │  │         motor_cl          │  位置环▶速度环    │
                           │  └────────────┬─────────────┘                   │
                           └───────────────┼─────────────────────────────────┘
                                           │ PWM 占空比 / duty
        ┌──────────┐              ┌────────▼────────┐
        │  编码器   │◀────────────│      motor      │   电机底层（PWM）
        │ (正交编码) │   反馈 cnt   │   (PWM 驱动)     │
        └──────────┘              └─────────────────┘
```

---

## 值得单独介绍的模块 / Modules Worth Highlighting

### 1. 自研 I2C 中间件 `I2C_Driver` ⭐

**用「正交状态机」重写 STM32 的 I2C，彻底告别阻塞卡死。**
**A non-blocking I2C driver rebuilt on an orthogonal state machine — no more blocking deadlocks.**

- **二维正交状态机**：宏观任务态 `IDLE/WRITE/READ/ERROR` × 微观时序态 `START/WRITEADDR/WRITEDATA/RESTART/READDATA/STOP`，用一个二维动作表 `I2C_Actions[Task][Time]` 驱动，每次 `I2C_PushStep()` 推进一步。
- **双驱动源**：`ISR`（中断推进）或 `POLL`（轮询推进），同一套状态机，外部按需选择。
- **帧队列抽象**：`I2C_Frame`（`DataFrame` 基础帧 + 目标地址 + 读写方向 + 游标）入队/出队，收发异步解耦。
- **可选软件看门狗超时**：`I2C_USE_WWDG` 宏开关，配合软复位计数（`softresetnum`）与硬复位（`hardresetnum`）分级自恢复，总线卡死自动软复位，不再死等 `while(READY)`。
- **错误分级处理**：区分 `AF`（无应答）/`BERR`（总线错误）/`ARLO`（仲裁丢失），读方向出错先强制 STOP 释放总线再复位。
- **阻塞/非阻塞双接口**：`I2C_WriteFrame` / `I2C_WriteDatas` / `I2C_Read`（非阻塞）+ `*Blocking` 系列（阻塞）。

> **Two-dimensional orthogonal state machine**: macro task state `IDLE/WRITE/READ/ERROR` × micro timing state `START/WRITEADDR/WRITEDATA/RESTART/READDATA/STOP`, driven by a 2D action table `I2C_Actions[Task][Time]`, one step per `I2C_PushStep()`.
> **Dual drive source**: `ISR` (interrupt-driven) or `POLL` (poll-driven), one state machine, user-selected.
> **Frame queue**: `I2C_Frame` (a `DataFrame` base + target address + direction + cursor) enqueued/dequeued, fully async.
> **Optional software-watchdog timeout**: gated by `I2C_USE_WWDG`, with soft-reset (`softresetnum`) and hard-reset (`hardresetnum`) tiered self-recovery — a stuck bus soft-resets instead of hanging on `while(READY)`.
> **Tiered error handling**: distinguishes `AF`/`BERR`/`ARLO`; on a read-direction error it forces STOP to release the bus before resetting.
> **Blocking & non-blocking APIs**: `I2C_WriteFrame`/`I2C_WriteDatas`/`I2C_Read` (non-blocking) plus the `*Blocking` family.

---

### 2. 控制链路数据流调度器 `ControlLink` / `CtrlNode` ⭐

**把「控制律」抽象成「节点」，把「串级结构」抽象成「链路」。**
**Control laws become "nodes"; cascade structures become a "link".**

- `CtrlNode`：一个控制节点 = 一段输入数据 + 一个控制律回调 + 一段输出缓冲，自带**分频**（`div`）与**上下文**（`arg`）。
- `CtrlLink`：把多个节点串成一条链路，`CtrlLink_Update` 按各自分频周期推进。
- **节点之间通过共享缓冲区传递数据**：上游节点的 `out_callback` 直接写入下游节点的输入，实现级联（如角度环输出 → 角速度环目标）。

```c
// 角度环节点：输入{目标角, 当前角} → 输出{目标角速度, 过零标志, 失稳标志}，每 5 拍执行 1 次
CtrlNodeInit(&xAngle, &xAngleNode, xAngleIN, 2, xAngleOut, 3, xAnglelaw, xAngleout);
// 角速度环节点：输入{目标角速度, 当前角速度, 过零, 失稳} → 输出占空比指令，每拍执行
CtrlNodeInit(Queue_PostCmdToMotor, &xAngleSpdNode, xAngleSpdIN, 4, &xAngleSpdOut, 1, xAngleSpdlaw, xAngleSpdout);
CtrlLink_Init(&PostCtrlLink, 2, (uint8_t[]){5, 1});   // 角度环 5 拍一次，角速度环 1 拍一次
```

> `CtrlNode`: one node = input data + a control-law callback + an output buffer, with its own **divider** (`div`) and **context** (`arg`).
> `CtrlLink`: chains nodes into a link; `CtrlLink_Update` advances each node by its own divider period.
> **Nodes pass data through shared buffers**: an upstream `out_callback` writes directly into a downstream node's input, forming a cascade (angle-loop output → angular-velocity-loop target).

---

### 3. 软看门狗延时调度器 `soft_WWDG` ⭐

**其实不只是看门狗——可用于一切需要延时执行的任务。**
**Not just a watchdog — a generic deferred-execution scheduler.**

- 纯 C、无硬件依赖，基于**时基回调**（`timebase`）+ **超时回调**（`timeout`）。
- 两种触发模式：`SINGLE`（单次）与 `LOOP`（循环）。
- 轻量实现：一个静态句柄表 + 位图（`enabled_softwwdg`）记录活跃项，`SoftWWDG_Check()` 统一轮询。
- 在本工程中承担**按键延时防抖**与（计划中的）**I2C 超时监测**两类职责。

```c
SoftWWDG_Config cfg = {
    .timebase   = tick_ms,     // 时基回调 / timebase callback
    .timeouttick = 30,         // 超时阈值 / timeout threshold
    .mode       = SOFTWWDG_TRIGGERMODE_SINGLE,
    .avg        = NULL,        // 上下文 / context
};
SoftWWDG_Handle* dog = SoftWWDG_Init(&cfg, on_timeout, false);
// 周期调用 / call periodically:
SoftWWDG_Check();
```

> Pure C, no hardware dependency, based on a **timebase callback** + a **timeout callback**.
> Two trigger modes: `SINGLE` and `LOOP`.
> Lightweight: a static handle table + a bitmap (`enabled_softwwdg`) tracking active entries, polled by `SoftWWDG_Check()`.
> In this project it serves both **key debounce** and (planned) **I2C timeout monitoring**.

---

### 4. 优先级队列 `PrioQueue` ⭐

**带「活跃/冻结」周期调度的多优先级队列，防止高优先级饿死低优先级。**
**A multi-priority queue with active/frozen cycle scheduling, preventing low-priority starvation.**

- 内部是 `PRIONUM` 条 `s_Queue`，下标即优先级。
- **活跃周期**（`ac_cnt`）：高优先级连续霸占多少拍后让路；**冻结周期**（`fre_cnt`）：让路多少拍后恢复。
- 提供 `PrioQueue_Add` / `PrioQueue_Out` / `PrioQueue_PeekLink`（多元素序列预览，状态不变）。

> Internally `PRIONUM` `s_Queue`s, with the index being the priority.
> **Active cycle** (`ac_cnt`): how many beats a high priority keeps the bus before yielding; **frozen cycle** (`fre_cnt`): how many beats it yields before resuming.
> Provides `PrioQueue_Add` / `PrioQueue_Out` / `PrioQueue_PeekLink` (multi-element sequence preview without mutating state).

---

### 5. 数据帧引擎 `DataFrame` 与队列 `s_Queue`

- `DataFrame`：通用协议帧组包/拆包，帧头/帧尾/数据数/校验任意组合（`SendMask` 位掩码），三种校验（SUM8/XOR8/CRC8），`FrameHandle`（模板）与 `DataFrame`（实例）分离，支持流式扫描。
- `s_Queue`：字节流队列与通用队列两种接口，供 `I2C_Driver` / `PrioQueue` 复用。

> `DataFrame`: generic framing engine — header/tail/count/checksum in any combination (`SendMask` bitmask), three checksums (SUM8/XOR8/CRC8), `FrameHandle` (template) separated from `DataFrame` (instance), streaming scan support.
> `s_Queue`: byte-stream queue and generic queue, reused by `I2C_Driver` and `PrioQueue`.

---

### 6. 其它 / Others

- **`pid`**：定点 PID，位置式 + 增量式，带积分限幅与输出限幅，`shift` 支持定点缩放。
- **`Manager` / `mode_manager` / `page_manager`**：模块（init/refresh/exit）注册与切换框架，用于按键切换多模式、多调试页。
- **`self_HAL`（`SH_*`）**：时钟/GPIO/I2C/TIM/UART/SPI/ADC/CAN/NVIC 的薄封装，配合 `*_RecommandHWConfig.h` 提供推荐默认配置。

> `pid`: fixed-point PID, positional + incremental, with integral & output limiting and `shift` fixed-point scaling.
> `Manager`/`mode_manager`/`page_manager`: module (init/refresh/exit) registration & switching, used for key-driven mode/page switching.
> `self_HAL` (`SH_*`): thin wrappers over clock/GPIO/I2C/TIM/UART/SPI/ADC/CAN/NVIC, paired with `*_RecommandHWConfig.h` recommended defaults.

---

## 当前控制链路运行情况 / Current Control Loop Status

**已跑通的闭环 / Working closed loop：**

| 环节 / Stage | 状态 / Status | 说明 / Notes |
|---|---|---|
| IMU 采样 | ✅ | QMI8658 六轴采样 + IIR 低通滤波 + 上电零偏标定（`Z`） |
| 电机闭环 | ✅ | `motor_cl` 位置环/速度环级联，编码器正交计数反馈 |
| 直立环（姿态） | ⚠️ 部分可用 | 角度环 → 角速度环串级（`Task_PostureCtrl`），静止初始化下需手动扶正后可短暂维持，尚未长期稳定 |
| 转向环 / 速度环 | ⏳ | 尚未接入直立环，预留目标速度通道（`basespdcmd`/`diffspdcmd`） |
| 姿态解算（真角度） | ⏳ | 目前直接用 `ay` 原始值当角度，未做互补滤波/卡尔曼/四元数 |

**当前直立环的关键现状 / Key facts of the balance loop：**
- 平衡目标角为一个**安装偏置经验值**（存于 `xAngleIN[0]`，对应 ±4g 量程下的机械安装偏置，实际值随硬件装配而定）。
- 控制结构为**角度环 → 角速度环串级**，均采用定点 PID（`shift=10`），角度环输出目标角速度、角速度环输出速度指令。
- 电机速度环左右轮**分别整定**（早期增益过大导致超调，压低后稳定性改善）。
- 角速度环含过零检测、失稳强推（满速补偿）等实验性补偿逻辑。
- **已知局限**：直接用 `ay` 当倾角（被线加速度污染）+ 每层线性假设，导致模型在"静止稳定"与"大扰动抗扰"两种工况下难以兼顾，存在正反馈隐患；这些问题将在四元数姿态解算 + LQR 阶段解决。

> **Working closed loop:**
> - IMU sampling ✅: QMI8658 6-axis sampling + IIR low-pass + power-on bias calibration (`Z`).
> - Motor closed loop ✅: `motor_cl` position/speed cascade with quadrature-encoder feedback.
> - Balance loop ⚠️ (partially usable): angle-loop → angular-velocity-loop cascade (`Task_PostureCtrl`); after manual righting under static init it holds only briefly, not yet long-term stable.
> - Steering/speed loop ⏳: not yet wired into the balance loop; target-speed channels reserved.
> - True attitude estimation ⏳: currently raw `ay` is used as the angle; no complementary/Kalman/quaternion filter yet.
>
> **Key facts of the balance loop:**
> - The balance target angle is an **empirical mounting-bias value** (stored in `xAngleIN[0]`, corresponding to the mechanical mounting bias at ±4g range; the actual value depends on hardware assembly).
> - Control structure is an **angle-loop → angular-velocity-loop cascade**, both fixed-point PID (`shift=10`); the angle loop outputs a target angular velocity, the angular-velocity loop outputs a speed command.
> - The motor speed loop is **tuned separately for left/right wheels** (early over-gain caused overshoot; lowering it improved stability).
> - The angular-velocity loop contains experimental compensation such as zero-crossing detection and instability forcing (full-speed compensation).
> - **Known limitation**: using raw `ay` as the tilt angle (contaminated by linear acceleration) plus per-stage linear assumptions makes it hard to cover both "static stabilization" and "large-disturbance rejection"; there is a positive-feedback hazard. These will be addressed in the quaternion attitude estimation + LQR stage.

---

## 未来可能做的工作 / Possible Future Work

### 中间件补全 / Middleware completion
- **优先级队列 + 软看门狗在 I2C 驱动的集成**：`PrioQueue` 与 `soft_WWDG` 已完成底层框架，待把 I2C 发送队列从单一 FIFO 升级为优先级调度，并将 `soft_WWDG` 超时监测真正接入 `I2C_Driver`（当前 `I2C_USE_WWDG` 框架已搭好但未启用）。
- **SH 库 API 与宏补全**：目前业务层部分直接使用库宏（如 `TIM_CHANNEL_x`/`RCC_APBxPeriph`），待把 `self_HAL` 的 API 与宏封装补全，统一走 `SH_*` 层。
- **多平台支持（小概率）**：`self_HAL` 已按 `src/stm32f4` 分目录，未来可能在极小概率下补充其它 STM32 系列或其它 MCU 的移植层。

### 控制与估计升级 / Control & estimation upgrade
- **卡尔曼等更好的滤波与估计**：引入互补滤波、卡尔曼滤波，融合 `ay/gx` 得到更干净、抗扰的姿态角。
- **姿态解算与更好的控制算法**：实现 Mahony/四元数等姿态解算，替换当前"直接用 ay 当角度"的做法；探索 LQR 等更优控制律。

> **Middleware completion:**
> - **Priority-queue + software-watchdog integration into `I2C_Driver`**: `PrioQueue` and `soft_WWDG` low-level frameworks are ready; the I2C TX queue is to be upgraded from a single FIFO to priority scheduling, and `soft_WWDG` timeout monitoring is to be wired into `I2C_Driver` (the `I2C_USE_WWDG` scaffold exists but is not yet enabled).
> - **SH library API/macro completion**: some business code still uses library macros directly (`TIM_CHANNEL_x`/`RCC_APBxPeriph`); the `self_HAL` API and macros are to be completed so everything routes through the `SH_*` layer.
> - **Multi-platform support (low probability)**: `self_HAL` is already laid out under `src/stm32f4`; in rare cases other STM32 series or MCU ports may be added.
>
> **Control & estimation upgrade:**
> - **Better filtering/estimation (e.g. Kalman)**: introduce complementary/Kalman filters to fuse `ay/gx` into a cleaner, disturbance-resistant attitude angle.
> - **Attitude solving & better control algorithms**: implement Mahony/quaternion attitude estimation to replace raw-`ay`-as-angle; explore LQR and other superior control laws.

---

## 演示 / Demo

v1.0 版本控制效果演示（静止初始化、手动扶正后短暂直立）：

v1.0 control demo (briefly upright after manual righting under static init):

<video src="项目演示视频.mp4" controls width="100%"></video>

---

## 构建 / Build

- **工具链 / Toolchain**：Keil MDK（`project.uvprojx`）
- **目标 / Target**：STM32F401RCT6
- **RTOS**：FreeRTOS（`FreeRTOSConfig.h` 见 `User/`）

## 许可 / License

本工程采用 [GNU General Public License v3.0 (GPLv3)](https://www.gnu.org/licenses/gpl-3.0.html)。

This project is licensed under the [GNU General Public License v3.0 (GPLv3)](https://www.gnu.org/licenses/gpl-3.0.html).
