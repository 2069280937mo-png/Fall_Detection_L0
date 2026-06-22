# PSOC Edge E84 双核 IPC 通信模块流程分析

## 一、模块概述

本文档详细分析 PSOC Edge E84 智能手表项目中 **CM33NS** 与 **CM55** 双核之间的 IPC（核间通信）模块流程。

### 1.1 硬件架构

```mermaid
graph TB
    subgraph PSOC_Edge_E84["PSOC Edge E84"]
        CM33["CM33NS<br/>(安全侧)"]
        CM55["CM55<br/>(高性能侧)"]
        CM33 <-->|IPC Pipes| CM55
    end
```

### 1.2 模块层次结构

```mermaid
graph TB
    subgraph 应用层["应用层"]
        ASM["app_state_manager.c"]
        OTHER["(其他应用模块)"]
        CDE["core_data_exchange_cm55<br/>(新方案)"]
        PSP["power_state_publisher<br/>(旧方案)"]
    end

    subgraph 中间层["中间层"]
        DE["data_exchange_cm55 / ipc_communication<br/>(底层 IPC 封装)"]
    end

    subgraph 硬件层["硬件抽象层"]
        IPC["Cy_IPC_Pipe API<br/>(英飞凌官方 IPC Pipes 驱动)"]
    end

    ASM --> CDE
    OTHER --> CDE
    CDE --> DE
    PSP --> DE
    DE --> IPC
```

---

## 二、核心数据结构

### 2.1 IPC 消息结构体（8 字节）

所有 IPC 通信都基于这个核心结构体：

```c
/*******************************************************************************
 * 核心 IPC 消息结构体 (8 字节) - 与英飞凌官方 demo 完全一致
 *
 * 内存布局（小端）：
 *  偏移 0: client_id (1 byte)  - 目标 Client ID
 *  偏移 1-2: intr_mask (2 bytes) - 中断掩码（硬件会修改这里）
 *  偏移 3: cmd (1 byte)        - 消息类型
 *  偏移 4-7: value (4 bytes)   - 数据/序列号
 ******************************************************************************/
typedef struct {
    uint8_t  client_id;    /* 目标 Client ID (1 byte) */
    uint16_t intr_mask;    /* 中断掩码 (2 bytes) - 硬件修改 */
    uint8_t  cmd;          /* 消息类型 (1 byte) */
    uint32_t value;        /* 数据/序列号 (4 bytes) */
} ipc_core_msg_t;          /* Total: 8 字节 */
```

### 2.2 消息类型定义

```c
/* 系统消息 (0x00 - 0x0F) - 双向 */
#define CORE_MSG_HANDSHAKE_REQ      0x01U   /* 握手请求 */
#define CORE_MSG_HANDSHAKE_ACK      0x02U   /* 握手确认 */
#define CORE_MSG_HEARTBEAT          0x03U   /* 心跳消息 */
#define CORE_MSG_ACK                0x04U   /* 通用 ACK */

/* 下行消息：CM55 → CM33 (0x10 - 0x3F) */
#define CORE_MSG_POWER_STATE        0x10U   /* 功耗状态通知 */
#define CORE_MSG_POWER_REQ          0x11U   /* 功耗状态请求 */

/* 上行消息：CM33 → CM55 (0x40 - 0x7F) */
#define CORE_MSG_HR_DATA            0x40U   /* 心率数据 */
#define CORE_MSG_STEPS_DATA         0x50U   /* 步数数据 */
```

### 2.3 功耗状态消息（4 字节精简版）

功耗状态消息打包到 `value` 字段（4 字节）：

```
value[7:0]   = new_state (core_power_state_t)   - 新功耗状态
value[15:8]  = old_state (core_power_state_t)   - 原功耗状态
value[31:16] = uart_divider (uint16_t)          - UART 分频器
```

```c
typedef enum {
    CORE_POWER_STATE_HP         = 0x00,  /* High Performance, 400MHz */
    CORE_POWER_STATE_LP         = 0x01,  /* Low Power, 140MHz */
    CORE_POWER_STATE_ULP        = 0x02,  /* Ultra Low Power, 50MHz */
    CORE_POWER_STATE_DEEP_SLEEP = 0x03,  /* Deep Sleep */
    CORE_POWER_STATE_HIBERNATE  = 0x04,  /* Hibernate */
    CORE_POWER_STATE_INVALID    = 0xFF
} core_power_state_t;
```

### 2.4 Client ID 配置

| 核心 | Client ID | 说明 |
|------|-----------|------|
| CM33 | 3 | 安全侧核心 |
| CM55 | 5 | 高性能侧核心 |

---

## 三、CM55 侧流程分析

### 3.1 模块初始化流程

**文件**: `core_data_exchange_cm55.c`

```c
cy_rslt_t core_data_exchange_cm55_init(void)
{
    if (g_initialized) {
        return CY_RSLT_SUCCESS;
    }

    printf("[CORE_DE_CM55] Initializing...\r\n");

    /* 初始化统计 */
    memset(&g_stats, 0, sizeof(g_stats));
    g_stats.last_tx_seq = CORE_IPC_STATS_INVALID_SEQ;
    g_stats.last_rx_seq = CORE_IPC_STATS_INVALID_SEQ;

    /* 创建数据交换任务 */
    BaseType_t result = xTaskCreate(
        core_data_exchange_task,
        CORE_DE_CM55_TASK_NAME,       /* 任务名："CoreDE_CM55" */
        CORE_DE_CM55_TASK_STACK_SIZE, /* 1024 字节 */
        NULL,
        CORE_DE_CM55_TASK_PRIORITY,   /* 优先级：4 */
        &g_task_handle
    );

    if (result != pdPASS) {
        printf("[CORE_DE_CM55] ERROR: Failed to create task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    Cy_SysLib_Delay(100);
    g_initialized = true;
    g_connect_time = xTaskGetTickCount();

    printf("[CORE_DE_CM55] Initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}
```

**调用位置**: `proj_cm55/source/main.c` 的 `main()` 函数

### 3.2 数据交换任务流程（CM55）

```mermaid
flowchart TD
    Start([任务启动]) --> InitIPC[初始化底层 IPC<br/>ipc_communication_cm55_init]
    InitIPC --> RegCB[注册 IPC 回调<br/>Cy_IPC_Pipe_RegisterCallback]
    RegCB --> Delay1[延时 2 秒<br/>等待 CM33 准备]
    Delay1 --> SendHB[发送 HEARTBEAT<br/>建立连接]
    SendHB --> WaitACK{等待 CM33 ACK<br/>最多 3 秒}
    
    WaitACK -->|超时 | Warn[打印警告]
    WaitACK -->|收到 | SendPS[发送初始 POWER_STATE<br/>解决 CM33 UART 分频器]
    
    Warn --> SendPS
    SendPS --> WaitPSAck{等待 ACK<br/>最多 2 秒}
    
    WaitPSAck -->|超时 | TimeoutWarn[打印超时警告]
    WaitPSAck -->|收到 | MainLoop
    
    TimeoutWarn --> MainLoop[主循环]
    
    MainLoop --> CheckMsg{有消息？}
    
    CheckMsg -->|是 | ProcMsg[处理消息]
    ProcMsg --> Switch{消息类型}
    
    Switch -->|HEARTBEAT| SendACK1[回复 ACK<br/>g_connected=true]
    Switch -->|ACK| SetConn[g_connected=true<br/>g_power_state_ack_received=true]
    Switch -->|POWER_REQ| SendPS2[发送 POWER_STATE]
    
    SendACK1 --> MainLoop
    SetConn --> MainLoop
    SendPS2 --> MainLoop
    
    CheckMsg -->|否 | CheckTO[连接超时检测<br/>10 秒无消息则断开]
    CheckTO --> WaitConn{已连接？}
    
    WaitConn -->|否 | Retry[5 秒超时重发 HEARTBEAT]
    WaitConn -->|是 | SendHB2[每秒发送心跳]
    
    Retry --> Print[每秒打印状态]
    SendHB2 --> Print
    Print --> MainLoop
```

### 3.3 IPC 中断回调

```c
static void ipc_callback(uint32_t *msgData)
{
    if (msgData == NULL) {
        return;
    }

    ipc_core_msg_t *msg = (ipc_core_msg_t *)msgData;
    g_stats.rx_total++;
    
    printf("[CORE_DE_CM55-ISR] Recv cmd=%d, value=%lu\r\n", msg->cmd, (unsigned long)msg->value);

    /* 复制消息到本地缓冲区 - 回调只做最简单的事情 */
    g_recv_msg.client_id = msg->client_id;
    g_recv_msg.intr_mask = msg->intr_mask;
    g_recv_msg.cmd = msg->cmd;
    g_recv_msg.value = msg->value;
    g_msg_received = true;
}
```

### 3.4 发送消息函数

```c
static cy_rslt_t send_message(uint8_t msg_type, uint32_t value)
{
    g_msg_buffer.client_id = CM33_IPC_CLIENT_ID;  /* 目标：CM33 */
    g_msg_buffer.intr_mask = CY_IPC_CM55_INTR;
    g_msg_buffer.cmd = msg_type;
    g_msg_buffer.value = value;

    printf("[CORE_DE_CM55] Send: client_id=%d, cmd=%d, value=%lu\r\n",
           g_msg_buffer.client_id, g_msg_buffer.cmd, (unsigned long)g_msg_buffer.value);

    cy_en_ipc_pipe_status_t status = Cy_IPC_Pipe_SendMessage(
        CM33_IPC_EP_ADDR,
        CM55_IPC_EP_ADDR,
        (void *)&g_msg_buffer,
        NULL
    );

    return (status == CY_IPC_PIPE_SUCCESS) ? CY_RSLT_SUCCESS : CY_RSLT_TYPE_ERROR;
}
```

### 3.5 功耗状态发送接口

```c
cy_rslt_t core_data_exchange_cm55_send_power_state(core_power_state_t new_state,
                                                    core_power_state_t old_state)
{
    if (!g_initialized) {
        printf("[CORE_DE_CM55] ERROR: Not initialized\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 计算 UART 分频器 */
    uint16_t uart_divider = core_get_uart_divider(new_state);

    /* 打包消息 */
    uint32_t value = core_pack_power_state(new_state, old_state, uart_divider);

    uint32_t sysclk_freq = core_get_sysclk_freq(new_state);

    printf("[CORE_DE_CM55] Send power state: %d -> %d, UART div: %d, SysClk: %lu Hz\r\n",
           old_state, new_state, uart_divider, sysclk_freq);

    /* 发送消息 */
    cy_rslt_t result = send_message(CORE_MSG_POWER_STATE, value);

    if (result != CY_RSLT_SUCCESS) {
        printf("[CORE_DE_CM55] ERROR: Failed to send power state\r\n");
        return result;
    }

    /* 更新本地状态 */
    g_power_state = new_state;

    return CY_RSLT_SUCCESS;
}
```

---

## 四、CM33NS 侧流程分析

### 4.1 模块初始化流程

**文件**: `core_data_exchange_cm33ns.c`

```c
cy_rslt_t core_data_exchange_cm33ns_init(void)
{
    if (g_initialized) {
        return CY_RSLT_SUCCESS;
    }

    printf("[CORE_DE_CM33] Initializing...\r\n");

    /* 初始化统计 */
    memset(&g_stats, 0, sizeof(g_stats));
    g_stats.last_tx_seq = CORE_IPC_STATS_INVALID_SEQ;
    g_stats.last_rx_seq = CORE_IPC_STATS_INVALID_SEQ;

    /* 创建数据交换任务 */
    BaseType_t result = xTaskCreate(
        core_data_exchange_task,
        CORE_DE_CM33_TASK_NAME,       /* 任务名："CoreDE_CM33" */
        CORE_DE_CM33_TASK_STACK_SIZE, /* 1024 字节 */
        NULL,
        CORE_DE_CM33_TASK_PRIORITY,   /* 优先级：4 */
        &g_task_handle
    );

    if (result != pdPASS) {
        printf("[CORE_DE_CM33] ERROR: Failed to create task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    Cy_SysLib_Delay(100);
    g_initialized = true;
    g_connect_time = xTaskGetTickCount();

    printf("[CORE_DE_CM33] Initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}
```

**调用位置**: `proj_cm33_ns/main.c` 的 `main()` 函数

### 4.2 数据交换任务流程（CM33）

```mermaid
flowchart TD
    Start([任务启动]) --> InitIPC[初始化底层 IPC<br/>ipc_communication_cm33ns_init]
    InitIPC --> RegCB[注册 IPC 回调<br/>Cy_IPC_Pipe_RegisterCallback]
    RegCB --> MainLoop[主循环]
    
    MainLoop --> CheckMsg{有消息？}
    
    CheckMsg -->|是 | ProcMsg[处理消息]
    ProcMsg --> Switch{消息类型}
    
    Switch -->|HEARTBEAT| SendACK1[回复 ACK<br/>g_connected=true]
    Switch -->|ACK| SetConn[g_connected=true]
    Switch -->|POWER_STATE| ProcPS[处理功耗状态]
    Switch -->|默认 | Ignore[忽略]
    
    ProcPS --> Unpack[解包消息<br/>new_state, old_state, uart_divider]
    Unpack --> UpdateState[更新本地状态<br/>g_power_state = new_state]
    UpdateState --> CallCB[调用回调<br/>g_power_cb]
    CallCB --> SendACK2[回复 ACK]
    
    SendACK1 --> MainLoop
    SetConn --> MainLoop
    SendACK2 --> MainLoop
    Ignore --> MainLoop
    
    CheckMsg -->|否 | CheckTO[连接超时检测<br/>10 秒无消息则断开]
    CheckTO --> WaitConn{已连接？}
    
    WaitConn -->|否 | Retry[5 秒超时重试]
    WaitConn -->|是 | SendHB[每秒发送心跳]
    
    Retry --> Print[每秒打印状态]
    SendHB --> Print
    Print --> MainLoop
```

### 4.3 UART 分频器更新回调

**这是解决 CM33 UART 乱码的关键函数！**

```c
/* 在 proj_cm33_ns/main.c 中实现 */
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns

static void cm33ns_uart_update_divider(core_power_state_t new_state,
                                        core_power_state_t old_state,
                                        uint16_t uart_divider)
{
    uint32_t sysclk_freq = core_get_sysclk_freq(new_state);

    printf("[CM33] Updating UART divider: %d -> %d (for %lu Hz)\r\n",
           old_state, new_state, sysclk_freq);

    /* 等待当前传输完成 */
    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));

    /* 短暂延时确保数据发送完成 */
    Cy_SysLib_Delay(1);

    /* 更新 UART 分频器 */
    Cy_SysClk_PeriPclkSetDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM,
        uart_divider
    );

    printf("[CM33] UART divider updated successfully\r\n");
}

#endif /* ENABLE_CORE_DATA_EXCHANGE_cm33ns */
```

### 4.4 回调注册函数

```c
cy_rslt_t core_data_exchange_cm33ns_register_power_cb(core_de_power_state_cb_t cb)
{
    if (cb == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    g_power_cb = cb;
    printf("[CORE_DE_CM33] Power callback registered\r\n");

    return CY_RSLT_SUCCESS;
}
```

### 4.5 主动请求功耗状态

```c
cy_rslt_t core_data_exchange_cm33ns_request_power_state(void)
{
    if (!g_initialized) {
        printf("[CORE_DE_CM33] ERROR: Not initialized\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    printf("[CORE_DE_CM33] Requesting power state from CM55...\r\n");

    cy_rslt_t result = send_message(CORE_MSG_POWER_REQ, 0);

    if (result != CY_RSLT_SUCCESS) {
        printf("[CORE_DE_CM33] ERROR: Failed to send request\r\n");
    }
    printf("[CORE_DE_CM33] after send_message\r\n");
    return result;
}
```

---

## 五、app_state_manager.c 中的功耗状态切换流程

### 5.1 整体状态机

```mermaid
stateDiagram-v2
    [*] --> HIGH_PERFORMANCE_STATE: 上电默认
    
    HIGH_PERFORMANCE_STATE : HP 模式\n400MHz, GPU 开启
    LOW_POWER_STATE : LP 模式\n140MHz, CPU 显示
    ULTRA_LOW_POWER_STATE : ULP 模式\n50MHz, 灭屏
    DEEP_SLEEP_STATE : Deep Sleep\n传感器关闭
    HIBERNATE_STATE : Hibernate\n最低功耗
    
    HIGH_PERFORMANCE_STATE --> LOW_POWER_STATE : 30 秒无操作
    LOW_POWER_STATE --> HIGH_PERFORMANCE_STATE : 按键/触摸唤醒
    LOW_POWER_STATE --> ULTRA_LOW_POWER_STATE : LP 持续 10 秒
    ULTRA_LOW_POWER_STATE --> HIGH_PERFORMANCE_STATE : 按键唤醒
    HIGH_PERFORMANCE_STATE --> DEEP_SLEEP_STATE : 按键触发
    DEEP_SLEEP_STATE --> HIBERNATE_STATE : 按键触发
    HIBERNATE_STATE --> HIGH_PERFORMANCE_STATE : 按键唤醒
    DEEP_SLEEP_STATE --> HIGH_PERFORMANCE_STATE : 定期唤醒/按键
```

### 5.2 状态切换触发机制

#### 5.2.1 超时触发（30 秒无操作）

```c
void input_inactivity_timer_callback(TimerHandle_t timer)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (HIGH_PERFORMANCE_STATE == active_state) {
        active_state = LOW_POWER_STATE;  /* HP → LP */
    } else {
        active_state = HIGH_PERFORMANCE_STATE;  /* 其他 → HP */
    }

    display_active_timeout = true;
    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                       eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

#### 5.2.2 LP 模式 10 秒后进入 ULP

```c
void lp_to_ulp_timer_callback(TimerHandle_t timer)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (LOW_POWER_STATE == active_state) {
        active_state = ULTRA_LOW_POWER_STATE;  /* LP → ULP */
    }

    display_active_timeout = true;
    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                       eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

#### 5.2.3 按键触发

```c
void user_button_1_interrupt_handler(void)
{
    // ... 防抖处理 ...

    switch (active_state) {
        case HIGH_PERFORMANCE_STATE:
            active_state = LOW_POWER_STATE;
            break;
        case LOW_POWER_STATE:
            active_state = ULTRA_LOW_POWER_STATE;
            break;
        case ULTRA_LOW_POWER_STATE:
            active_state = DEEP_SLEEP_STATE;
            break;
        case DEEP_SLEEP_STATE:
            active_state = HIBERNATE_STATE;
            break;
        case HIBERNATE_STATE:
            active_state = HIGH_PERFORMANCE_STATE;
            break;
    }

    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                       eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

### 5.3 app_state_update 函数核心流程

```mermaid
flowchart TD
    Start([app_state_update]) --> SaveOld[保存旧功耗状态]
    SaveOld --> TakeMutex[获取 LVGL 互斥锁]
    
    TakeMutex --> PauseLVGL[暂停 LVGL]
    PauseLVGL --> StateSwitch{状态切换}
    
    StateSwitch -->|HP 模式 | HP[HP 模式处理]
    StateSwitch -->|LP 模式 | LP[LP 模式处理]
    StateSwitch -->|ULP 模式 | ULP[ULP 模式处理]
    StateSwitch -->|DeepSleep | DS[DeepSleep 处理]
    StateSwitch -->|Hibernate | HB[Hibernate 处理]
    
    HP --> HP1[设置 400MHz, HP 电压]
    HP1 --> HP2[初始化 GFXSS, GPU]
    HP2 --> HP3[开启显示，恢复任务]
    HP3 --> HP4[重启输入定时器]
    
    LP --> LP1[关闭 VGLite, GPU]
    LP1 --> LP2[设置 140MHz, LP 电压]
    LP2 --> LP3[初始化 GFXSS, CPU 显示]
    LP3 --> LP4[降低亮度，启动 10 秒 ULP 定时器]
    
    ULP --> ULP1[挂起时钟任务]
    ULP1 --> ULP2[设置 50MHz, ULP 电压]
    ULP2 --> ULP3[灭屏，MIPI DSI ULPM]
    ULP3 --> ULP4[停止 LP→ULP 定时器]
    
    DS --> DS1[挂起传感器任务]
    DS1 --> DS2[设置 50MHz, ULP 电压]
    DS2 --> DS3[配置 DeepSleep 唤醒源]
    DS3 --> DS4[启动定期唤醒定时器]
    
    HB --> HB1[关闭 WiFi/BT 电源]
    HB1 --> HB2[震动提示 500ms]
    HB2 --> HB3[灭屏，禁用中断]
    HB3 --> HB4[打印时间，DeInit UART]
    HB4 --> HB5[配置唤醒源，进入 Hibernate]
    
    HP4 --> ReleaseMutex[释放 LVGL 互斥锁]
    LP4 --> ReleaseMutex
    ULP4 --> ReleaseMutex
    DS4 --> ReleaseMutex
    HB5 --> ReleaseMutex
    
    ReleaseMutex --> NotifyCM33{ENABLE_CORE_DATA_EXCHANGE_cm55?}
    
    NotifyCM33 -->|是 | GetNewState[获取新功耗状态]
    GetNewState --> CheckDiff{状态变化？}
    CheckDiff -->|是 | SendPS[调用 core_data_exchange_cm55_send_power_state]
    CheckDiff -->|否 | End
    SendPS --> End([结束])
    
    NotifyCM33 -->|否 | End
```

### 5.4 各模式详细配置

| 模式 | 频率 | UART 分频器 | 电压模式 | 显示状态 |
|------|------|------------|----------|----------|
| HP | 400MHz | 62 | HP | 开启，GPU 渲染 |
| LP | 140MHz | 22 | LP | 开启，CPU 渲染 |
| ULP | 50MHz | 8 | ULP | 灭屏，DSI ULPM |
| DeepSleep | 50MHz | 8 | ULP | 灭屏 |
| Hibernate | - | - | - | 灭屏，关闭电源 |

---

## 六、完整通信流程图

### 6.1 系统启动流程

```mermaid
sequenceDiagram
    participant CM33 as CM33NS
    participant CM55 as CM55
    
    Note over CM33,CM55: 系统上电启动
    
    CM33->>CM33: main()
    CM55->>CM55: main()
    
    CM33->>CM33: core_data_exchange_cm33ns_init()
    CM55->>CM55: core_data_exchange_cm55_init()
    
    Note over CM33: 创建任务 CoreDE_CM33
    Note over CM55: 创建任务 CoreDE_CM55
    
    CM33->>CM33: 初始化 IPC
    CM33->>CM33: 注册回调
    CM33->>CM33: 进入主循环等待
    
    CM55->>CM55: 初始化 IPC
    CM55->>CM55: 注册回调
    CM55->>CM55: 延时 2 秒<br/>确保 CM33 已准备好
    
    CM55->>CM33: 发送 HEARTBEAT
    
    CM33->>CM33: 收到 HEARTBEAT
    CM33->>CM33: g_connected=true
    CM33->>CM55: 回复 ACK
    
    CM55->>CM55: 收到 ACK
    CM55->>CM55: g_connected=true
    
    Note over CM55: 发送初始 POWER_STATE<br/>(解决 CM33 UART 分频器)
    CM55->>CM55: g_power_state_ack_received=false
    CM55->>CM33: 发送 POWER_STATE
    
    CM33->>CM33: 收到 POWER_STATE
    CM33->>CM33: 解包消息
    CM33->>CM33: 更新 UART 分频器<br/>(调用回调)
    CM33->>CM33: g_power_state_synced=true
    CM33->>CM55: 回复 ACK
    
    CM55->>CM55: 收到 ACK
    CM55->>CM55: g_power_state_ack_received=true
    
    Note over CM33,CM55: 连接建立完成
    
    par 每秒心跳 (双核独立发送)
        CM33->>CM55: HEARTBEAT (seq=n)
        CM55->>CM55: 收到 CM33 HEARTBEAT
        CM55->>CM33: ACK (回复 CM33)
    and
        CM55->>CM33: HEARTBEAT (seq=n)
        CM33->>CM33: 收到 CM55 HEARTBEAT
        CM33->>CM55: ACK (回复 CM55)
    end
```

### 6.2 功耗状态切换流程（CM55 → CM33）

```mermaid
sequenceDiagram
    participant CM33 as CM33NS
    participant CM55 as CM55
    
    Note over CM55: app_state_update()
    Note over CM55: 切换时钟/频率
    
    CM55->>CM55: core_data_exchange_cm55_send_power_state()
    
    CM55->>CM33: 发送 POWER_STATE
    
    Note over CM33: 收到 POWER_STATE
    CM33->>CM33: 解包：new_state,<br/>old_state, uart_divider
    
    CM33->>CM33: 调用回调:<br/>cm33ns_uart_update_divider()
    
    Note over CM33: 等待 UART 空闲
    CM33->>CM33: Cy_SysClk_PeriPclkSetDivider()
    
    CM33->>CM55: 回复 ACK
    
    Note over CM55: 收到 ACK
    Note over CM55: 更新 g_power_state
    
    Note over CM33,CM55: 同步完成
```

### 6.3 主动请求功耗状态流程（CM33 → CM55）

```mermaid
sequenceDiagram
    participant CM33 as CM33NS
    participant CM55 as CM55
    
    Note over CM33: 启动后主动请求
    CM33->>CM33: core_data_exchange_cm33ns_request_power_state()
    
    CM33->>CM55: 发送 POWER_REQ
    
    Note over CM55: 收到 POWER_REQ
    CM55->>CM55: 获取当前状态
    CM55->>CM55: 打包 POWER_STATE
    
    CM55->>CM33: 发送 POWER_STATE
    
    Note over CM33: 收到 POWER_STATE
    CM33->>CM33: 更新 UART 分频器
    CM33->>CM55: 回复 ACK
    
    Note over CM55: 收到 ACK
    
    Note over CM33,CM55: 同步完成
```

---

## 七、旧方案：power_state_publisher 模块

### 7.1 模块对比

| 特性 | power_state_publisher (旧) | core_data_exchange (新) |
|------|---------------------------|------------------------|
| 消息结构体 | 16 字节 (ipc_pipe_msg_t) | 8 字节 (ipc_core_msg_t) |
| 功耗状态消息 | 4 字节 | 4 字节 |
| 与 ipc_task 兼容性 | 不一致 | 完全一致 |
| 复杂度 | 高（队列 + 信号量） | 低（直接 ISR 处理） |
| 扩展性 | 复杂 | 简单，预留传感器接口 |

### 7.2 旧方案调用位置

**文件**: `proj_cm55/source/app_state_manager.c`

```c
/* 通知 CM33NS 功耗状态变更 (旧方案) */
#if ENABLE_DATA_EXCHANGE_cm55 && ENABLE_POWER_STATE_PUBLISHER_cm55
if (power_state_publisher_is_initialized()) {
    power_state_t new_power_state =
        (state == HIGH_PERFORMANCE_STATE) ? POWER_STATE_HP :
        (state == LOW_POWER_STATE) ? POWER_STATE_LP :
        (state == ULTRA_LOW_POWER_STATE) ? POWER_STATE_ULP :
        POWER_STATE_HP;

    if (new_power_state != old_power_state) {
        printf("[APP_STATE] Notifying power state: %d -> %d\r\n",
               old_power_state, new_power_state);

        cy_rslt_t result = power_state_publisher_notify(
            new_power_state, old_power_state, false);

        if (result != CY_RSLT_SUCCESS) {
            printf("[APP_STATE] ERROR: Failed to notify: 0x%08lX\r\n", result);
        }
    }
}
#endif
```

---

## 八、关键配置宏

### 8.1 CM55 侧配置

**文件**: `proj_cm55/include/main.h`

```c
/* 核心数据交换模块开关 */
#define ENABLE_CORE_DATA_EXCHANGE_cm55      1

/* 旧方案开关（可共存）*/
#define ENABLE_DATA_EXCHANGE_cm55           1
#define ENABLE_POWER_STATE_PUBLISHER_cm55   1
```

### 8.2 CM33NS 侧配置

**文件**: `proj_cm33_ns/include/main.h`

```c
/* 核心数据交换模块开关 */
#define ENABLE_CORE_DATA_EXCHANGE_cm33ns    1
```

---

## 九、调试日志示例

### 9.1 系统启动日志

**CM55 侧:**
```
[CORE_DE_CM55] Task started
[CORE_DE_CM55] Initializing...
[CORE_DE_CM55] Initialized successfully
[CORE_DE_CM55] Sending heartbeat to establish connection...
[CORE_DE_CM55] Send: client_id=3, cmd=3, value=0
[CORE_DE_CM55] CM33 connected! Now sending power state...
[CORE_DE_CM55] Sending initial power state: 0, UART div: 62
[CORE_DE_CM55] Send: client_id=3, cmd=16, value=3874816
[CORE_DE_CM55] Waiting for ACK from CM33...
[CORE_DE_CM55] ✓ Received ACK from CM33 for power state!
[CORE_DE_CM55] Send HB seq=0
[CORE_DE_CM55] Send HB seq=1
...
```

**CM33 侧:**
```
[CORE_DE_CM33] Task started
[CORE_DE_CM33] Initializing IPC...
[CORE_DE_CM33] IPC init OK
[CORE_DE_CM33] Registering callback...
[CORE_DE_CM33] Callback registered
[CORE_DE_CM33] CM55 connected!
[CORE_DE_CM33] Power state: 0 -> 0, UART div: 62
[CM33] Updating UART divider: 0 -> 0 (for 400000000 Hz)
[CM33] UART divider updated successfully
[CORE_DE_CM33] Send HB seq=0
[CORE_DE_CM33] Send HB seq=1
...
```

### 9.2 功耗状态切换日志

**CM55 侧（HP → LP）:**
```
[APP_STATE] Notifying power state change: 0 -> 1
[CORE_DE_CM55] Send power state: 0 -> 1, UART div: 22, SysClk: 140000000 Hz
[CORE_DE_CM55] Send: client_id=3, cmd=16, value=1441793
[CORE_DE_CM55] ACK recv
```

**CM33 侧:**
```
[CORE_DE_CM33] Power state: 0 -> 1, UART div: 22
[CM33] Updating UART divider: 0 -> 1 (for 140000000 Hz)
[CM33] UART divider updated successfully
```

---

## 十、注意事项

### 10.1 时序要求

1. **CM33 必须先初始化 IPC 并注册回调**，否则 CM55 发送的消息可能丢失
2. **启动延时 2 秒**：确保 CM33 有足够时间完成 IPC 初始化
3. **ACK 等待超时 2 秒**：避免无限等待

### 10.2 UART 分频器配置

| 模式 | 频率 | UART 分频器 |
|------|------|------------|
| HP | 400MHz | 62 |
| LP | 140MHz | 22 |
| ULP | 50MHz | 8 |

**重要**: CM33 必须在收到功耗状态消息后立即更新 UART 分频器，否则打印会乱码！

### 10.3 中断优先级

- IPC 中断优先级配置为 **5**
- 确保不低于其他关键中断的优先级

### 10.4 共享内存对齐

- 消息结构体使用 `CY_SECTION_SHAREDMEM` 属性
- 确保 8 字节对齐，避免访问错误

---

## 十一、后续扩展计划

### 11.1 传感器数据上行（CM33 → CM55）

在 `core_data_exchange_cm33ns.c` 中添加：

```c
cy_rslt_t core_data_exchange_cm33ns_send_hr_data(const core_hr_data_t *hr_data);
cy_rslt_t core_data_exchange_cm33ns_send_steps_data(const core_steps_data_t *steps_data);
```

### 11.2 电池信息下行（CM55 → CM33）

在 `core_data_exchange_cm55.c` 中添加：

```c
cy_rslt_t core_data_exchange_cm55_send_battery_info(const core_battery_info_t *bat_info);
cy_rslt_t core_data_exchange_cm55_send_charger_status(const core_charger_status_t *chg_status);
```

---

## 十二、故障排查

### 问题 1: CM33 收不到功耗状态消息

**检查项:**
1. CM55 侧 `core_data_exchange_cm55_send_power_state()` 是否被调用
2. IPC 中断优先级是否正确配置（应为 5）
3. CM33 侧回调是否注册成功
4. 检查 `g_msg_received` 标志是否被置位

### 问题 2: UART 仍有乱码

**检查项:**
1. UART 分频器回调是否注册
2. 回调中是否正确调用 `Cy_SysClk_PeriPclkSetDivider()`
3. 功耗状态消息中的 `uart_divider` 值是否正确
4. 等待 UART 传输完成的延时是否足够

### 问题 3: 心跳测试失败

**检查项:**
1. 双核 IPC 端点配置是否一致
2. Client ID 配置是否正确（CM33=3, CM55=5）
3. 中断掩码配置是否正确
4. 共享内存是否正确对齐

---

## 十三、总结

### 13.1 设计亮点

1. **保守策略**: 完全复用现有 `ipc_task` 心跳测试成功设计，避免大范围重构
2. **精简消息**: 功耗状态消息从 24 字节压缩到 4 字节
3. **查表法**: 系统时钟通过查表获得，不传输，减少带宽占用
4. **回调机制**: CM33 侧使用回调更新 UART 分频器，解耦设计

### 13.2 核心价值

- **解决 CM33 UART 乱码问题**: 通过功耗状态同步，CM33 能实时调整 UART 分频器
- **双核功耗协同**: CM55 切换功耗模式时，CM33 能同步调整，避免通信失败
- **可扩展架构**: 预留传感器数据上行、电池信息下行接口

### 13.3 文件索引

| 文件 | 说明 |
|------|------|
| `core_data_exchange_types.h` | 类型定义（消息结构、功耗状态等） |
| `core_data_exchange_cm55.c/h` | CM55 侧实现 |
| `core_data_exchange_cm33ns.c/h` | CM33 侧实现 |
| `app_state_manager.c` | 功耗状态切换主逻辑 |
| `power_state_publisher.c/h` | 旧方案（可共存） |

---

**文档版本**: v1.1  
**更新日期**: 2026-03-01  
**作者**: liangxiaohu
