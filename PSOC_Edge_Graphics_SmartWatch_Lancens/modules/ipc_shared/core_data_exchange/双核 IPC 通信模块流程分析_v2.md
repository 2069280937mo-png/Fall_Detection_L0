# PSOC Edge E84 双核 IPC 通信模块流程分析 (v2)

> **版本**: v2.0  
> **日期**: 2026-03-01  
> **更新内容**: 修复 epIntrmask 配置、ISR 数据复制、消息格式优化

---

## 一、模块概述

### 1.1 硬件架构

```mermaid
graph TB
    subgraph PSOC_Edge_E84["PSOC Edge E84"]
        CM33["CM33NS<br/>(Always-On)"]
        CM55["CM55<br/>(High Performance)"]
        CM33 <-->|IPC Pipes<br/>CH4 & CH15| CM55
    end
```

### 1.2 关键修复（v2 版本）

| 问题 | v1 版本 | v2 修复 |
|------|---------|---------|
| **永久 BUSY** | epIntrmask 配置为各自通道 (0x10/0x8000) | **统一配置为 0x8010** (组合掩码) |
| **cmd=0 错误** | ISR 中直接访问 msgData 指针 | **立即复制到本地变量** |
| **消息格式** | 使用结构体 (可能对齐问题) | **使用 uint32_t[2] 数组** |
| **intr_mask** | 使用中断号 (4/5) | **使用通道掩码 (0x10/0x8000)** |

---

## 二、核心数据结构

### 2.1 IPC 消息格式（8 字节）

**关键变化**: 从结构体改为 `uint32_t msgData[2]` 数组，避免编译器对齐问题！

```c
/* 内存布局（小端）:
 * msgData[0]:
 *   bit 0-7:   client_id    - 目标 Client ID (CM33=3, CM55=5)
 *   bit 8-15:  intr_mask    - 发送方通道掩码 (0x10 或 0x8000)
 *   bit 16-31: release mask - 英飞凌驱动自动写入！
 * 
 * msgData[1]:
 *   bit 0-7:   cmd          - 消息类型
 *   bit 8-31:  data         - 实际数据
 */

/* 打包函数 */
static inline void ipc_pack_msg(uint32_t *msgData, uint8_t client_id, 
                                 uint8_t intr_mask, uint8_t cmd, uint32_t data)
{
    msgData[0] = ((uint32_t)client_id) | (((uint32_t)intr_mask) << 8);
    msgData[1] = ((data << 8) | (uint32_t)cmd);
}

/* 解包函数 */
static inline uint8_t ipc_unpack_cmd(uint32_t word1) { 
    return (uint8_t)(word1 & 0xFF); 
}
static inline uint32_t ipc_unpack_data(uint32_t word1) { 
    return (word1 >> 8); 
}
```

### 2.2 消息类型定义

```c
/* 系统消息 (0x00 - 0x0F) - 双向 */
#define CORE_MSG_HEARTBEAT          0x03U   /* 心跳消息 */
#define CORE_MSG_ACK                0x04U   /* 通用 ACK */

/* 下行消息：CM55 → CM33 (0x10 - 0x3F) */
#define CORE_MSG_POWER_STATE        0x10U   /* 功耗状态通知 */
#define CORE_MSG_POWER_REQ          0x11U   /* 功耗状态请求 */
```

### 2.3 关键配置（与官方 demo 一致）

```c
/* 端点配置 */
#define CM33_IPC_EP_ADDR            1       /* CM33 接收端点 */
#define CM55_IPC_EP_ADDR            2       /* CM55 接收端点 */

/* 通道配置 */
#define CY_IPC_CHAN_CYPIPE_EP1      4       /* CM33 通道 */
#define CY_IPC_INTR_CYPIPE_EP1      4       /* CM33 中断号 */
#define CY_IPC_CHAN_CYPIPE_EP2      15      /* CM55 通道 */
#define CY_IPC_INTR_CYPIPE_EP2      5       /* CM55 中断号 */

/* 关键修复: epIntrmask 必须同时包含两端通道！ */
#define CY_IPC_CYPIPE_INTR_MASK     (CY_IPC_CH_MASK(4) | CY_IPC_CH_MASK(15))  /* 0x8010 */

/* Client ID */
#define CM33_IPC_CLIENT_ID          3
#define CM55_IPC_CLIENT_ID          5
```

---

## 三、ISR 回调修复（关键！）

### 3.1 v1 版本（有问题）

```c
static void ipc_callback(uint32_t *msgData)
{
    if (msgData == NULL) return;
    
    /* ❌ 错误: 直接访问 msgData 指针 */
    g_recv_cmd = ipc_unpack_cmd(msgData[1]);  // 可能已被硬件改写！
    g_recv_value = msgData[1];
    g_msg_received = true;
}
```

### 3.2 v2 版本（修复后）

```c
static void ipc_callback(uint32_t *msgData)
{
    if (msgData == NULL) return;
    
    /* ✅ 关键修复: 立即复制到本地变量！ */
    uint32_t word0 = msgData[0];  // 包含 release mask (高16位)
    uint32_t word1 = msgData[1];  // 包含 cmd 和 data
    
    /* DEBUG: 打印 msg[0] 检查 release mask */
    printf("[CM33-ISR] msg[0]=0x%08X msg[1]=0x%08X\r\n", word0, word1);
    
    g_recv_cmd = ipc_unpack_cmd(word1);
    g_recv_value = word1;
    g_msg_received = true;
}
```

### 3.3 修复原理

- **msgData 是临时指针**: 指向驱动内部缓冲区
- **硬件会修改数据**: 特别是 msgData[0] 的高 16 位 (release mask)
- **必须立即复制**: 在函数返回前复制到本地变量，否则数据可能变化

---

## 四、Pipe 配置修复（关键！）

### 4.1 v1 版本（有问题）

```c
/* CM33 侧配置 */
.epIntrmask = CY_IPC_CH_MASK(CY_IPC_CM33_CHAN),  // = 0x10 (只监听 CH4)

/* CM55 侧配置 */
.epIntrmask = CY_IPC_CH_MASK(CY_IPC_CM55_CHAN),  // = 0x8000 (只监听 CH15)
```

**问题**: 两端只监听自己的通道，Release 事件无法正确路由！

### 4.2 v2 版本（修复后）

```c
/* 两端使用相同的 epIntrmask！ */
.epIntrmask = CY_IPC_CYPIPE_INTR_MASK,  // = 0x8010 (同时监听 CH4 和 CH15)
```

### 4.3 修复原理

| 配置项 | v1 (失败) | v2 (成功) | 说明 |
|--------|-----------|-----------|------|
| CM33 epIntrmask | 0x10 | **0x8010** | 必须同时监听 CH4 和 CH15 |
| CM55 epIntrmask | 0x8000 | **0x8010** | 必须同时监听 CH4 和 CH15 |

**为什么需要 0x8010？**
- CM55 发送消息使用 CH15
- CM33 收到后，需要触发 CH15 的 Release 事件
- CM55 需要收到 CH15 的 Release 中断才能清除 busy
- 如果 epIntrmask 不包含 CH15，Release 中断不会触发

---

## 五、CM55 侧流程分析

### 5.1 发送消息流程

```c
static cy_rslt_t send_message(uint8_t msg_type, uint32_t data)
{
    uint32_t msg_buffer[2];
    
    /* ✅ 使用通道掩码 (0x8000) 而非中断号 (5) */
    ipc_pack_msg(msg_buffer, CM33_IPC_CLIENT_ID, CY_IPC_CYPIPE_CHAN_MASK_EP2, 
                 msg_type, data);
    
    for (int retry = 0; retry < 10; retry++) {
        cy_en_ipc_pipe_status_t status = Cy_IPC_Pipe_SendMessage(
            CM33_IPC_EP_ADDR,      /* 目标端点: 1 */
            CM55_IPC_EP_ADDR,      /* 源端点: 2 */
            (void *)msg_buffer, 
            NULL
        );
        
        if (status == CY_IPC_PIPE_SUCCESS) {
            /* ✅ 发送成功后延时 50ms，让通道完成 release */
            vTaskDelay(pdMS_TO_TICKS(50));
            return CY_RSLT_SUCCESS;
        }
        
        if (status == CY_IPC_PIPE_ERROR_SEND_BUSY) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
    return CY_RSLT_TYPE_ERROR;
}
```

### 5.2 任务启动流程

```mermaid
flowchart TD
    Start([任务启动]) --> InitIPC[初始化 IPC<br/>ipc_communication_cm55_init]
    InitIPC --> RegCB[注册回调<br/>Cy_IPC_Pipe_RegisterCallback]
    RegCB --> Delay2s[延时 2 秒<br/>等待 CM33 准备好]
    Delay2s --> SendHB[发送 HEARTBEAT]
    SendHB --> WaitACK{等待 ACK<br/>最多 5 秒}
    
    WaitACK -->|收到 | Connected[g_connected = true]
    WaitACK -->|超时 | TimeoutWarn[打印超时警告]
    TimeoutWarn --> SendHB
    
    Connected --> Delay500[延时 500ms<br/>确保通道 release]
    Delay500 --> SendPS[发送 POWER_STATE]
    SendPS --> WaitPSAck{等待 ACK}
    
    WaitPSAck -->|收到 | MainLoop[进入主循环]
    WaitPSAck -->|超时 | MainLoop
    
    MainLoop --> CheckMsg{有消息?}
    CheckMsg -->|是 | ProcMsg[处理消息]
    ProcMsg --> CheckMsg
    
    CheckMsg -->|否 | Heartbeat{5秒超时?}
    Heartbeat -->|是 | SendHB2[发送 HEARTBEAT]
    SendHB2 --> CheckMsg
    Heartbeat -->|否 | CheckMsg
```

---

## 六、CM33 侧流程分析

### 6.1 消息处理流程

```c
static void core_data_exchange_task(void *pvParameters)
{
    for (;;) {
        /* 先处理待发送的 ACK（延迟回复，避免死锁） */
        if (g_need_send_ack) {
            g_need_send_ack = false;
            vTaskDelay(pdMS_TO_TICKS(100));  /* 延迟 100ms */
            send_message(g_pending_ack_cmd, g_pending_ack_data);
        }

        /* 处理接收到的消息 */
        if (g_msg_received) {
            g_msg_received = false;
            
            switch (g_recv_cmd) {
                case CORE_MSG_HEARTBEAT:
                    g_connected = true;
                    g_pending_ack_cmd = CORE_MSG_ACK;
                    g_pending_ack_data = ipc_unpack_data(g_recv_value);
                    g_need_send_ack = true;  /* 标记需要回复 */
                    break;

                case CORE_MSG_POWER_STATE:
                    /* 解析功耗状态 */
                    new_state = core_get_power_state_new(g_recv_value);
                    old_state = core_get_power_state_old(g_recv_value);
                    uart_divider = core_get_uart_divider_from_value(g_recv_value);
                    
                    /* 更新 UART 分频器 */
                    if (g_power_cb != NULL) {
                        g_power_cb(new_state, old_state, uart_divider);
                    }
                    
                    /* 标记需要回复 ACK */
                    g_need_send_ack = true;
                    break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

### 6.2 延迟 ACK 机制

**为什么需要延迟 100ms？**
- CM33 收到 HEARTBEAT 后立即在 ISR 中处理
- 如果立即回复 ACK，可能与 CM55 的下一个发送冲突
- 延迟 100ms 让出时间片，避免 TX/RX 碰撞

---

## 七、完整通信时序

### 7.1 系统启动流程

```mermaid
sequenceDiagram
    participant CM33 as CM33
    participant IPC as IPC 硬件
    participant CM55 as CM55

    Note over CM33,CM55: 系统启动
    
    CM33->>CM33: 初始化 IPC
    CM33->>CM33: epIntrmask = 0x8010
    CM33->>CM33: RegisterCallback(EP1)
    
    CM55->>CM55: 初始化 IPC
    CM55->>CM55: epIntrmask = 0x8010
    CM55->>CM55: RegisterCallback(EP2)
    CM55->>CM55: vTaskDelay(2000ms)
    
    Note over CM55: 发送 HEARTBEAT
    CM55->>IPC: SendMessage(EP1, EP2, msg)
    Note right of CM55: msg[0]=0x0300+release_mask<br/>msg[1]=cmd=3
    IPC-->>CM55: SUCCESS
    CM55->>CM55: busy = true
    
    IPC->>CM33: 触发中断
    CM33->>CM33: ISR: 复制 msgData
    Note right of CM33: msg[0]=0x00200003<br/>高16位=0x0020 (release mask)
    CM33->>CM33: g_msg_received = true
    
    CM33->>CM33: 处理 HEARTBEAT
    CM33->>CM33: vTaskDelay(100ms)
    
    Note over CM33: 回复 ACK
    CM33->>IPC: SendMessage(EP2, EP1, ack)
    IPC-->>CM33: SUCCESS
    
    Note over IPC: CM33 自动写入 RELEASE<br/>触发 CH15 Release 事件
    IPC->>CM55: Release 中断
    CM55->>CM55: busy = false
    
    CM55->>CM55: 收到 ACK
    CM55->>CM55: g_connected = true
    
    Note over CM33,CM55: 连接建立完成！
```

### 7.2 Release Mask 详解

```
msg[0] = 0x00200003  (CM33 收到时的值)
         │││└── client_id = 3 (CM33)
         ││└── intr_mask = 0x00 (被硬件修改)
         │└─ release mask = 0x0020 (bit 5)
         └── 对应 CH15 (CM55 的通道)
```

**关键**: `0x0020` = bit 5，对应 **CM55 的中断 5**，这样 Release 事件才能正确路由回 CM55！

---

## 八、调试日志示例

### 8.1 成功通信日志

```
[CM55] IPC init OK
[CORE_DE_CM55] Ready
[CORE_DE_CM55] Send HEARTBEAT...
[CM55-TX] cmd=3
[CM55-TX] OK
[CM33-ISR] msg[0]=0x00200003 msg[1]=0x00000003  ← Release Mask 正确！
[CORE_DE_CM33] Got HB
[CORE_DE_CM33] Send ACK...
[CM33-TX] cmd=4
[CM33-TX] OK
[CM55-ISR] cmd=4
[CORE_DE_CM55] Got ACK, connected!
[CORE_DE_CM55] Send POWER_STATE...
[CM55-TX] cmd=16
[CM55-TX] OK                                     ← 没有 BUSY！
[CM33-ISR] msg[0]=0x00200003 msg[1]=0x00000010
[CORE_DE_CM33] Got PS: 0->0 d=0
[CM33] Updating UART divider
[CORE_DE_CM33] Send ACK...
[CM55-ISR] cmd=4
[CORE_DE_CM55] Got POWER_STATE ACK!
[CORE_DE_CM55] Send HB seq=0
[CM55-TX] cmd=3
[CM55-TX] OK
...
```

### 8.2 失败日志对比

**v1 版本 (失败)**:
```
[CM55-TX] OK
[CORE_DE_CM33-ISR] Recv cmd=0, value=0   ← cmd=0 错误！
...
[CM55-TX] BUSY, wait...                   ← 永久 BUSY
```

**v2 版本 (成功)**:
```
[CM55-TX] OK
[CM33-ISR] msg[0]=0x00200003 msg[1]=0x00000003  ← 数据正确！
...
[CM55-TX] OK                               ← 持续成功
```

---

## 九、后续通信流程

### 9.1 功耗状态切换流程（CM55 → CM33）

当 CM55 切换功耗模式（如 HP→LP）时，需要通知 CM33 同步调整 UART 分频器：

```mermaid
sequenceDiagram
    participant CM33 as CM33
    participant IPC as IPC 硬件
    participant CM55 as CM55
    participant ASM as app_state_manager

    Note over ASM: 检测到状态切换<br/>HP → LP
    
    ASM->>CM55: core_data_exchange_cm55_send_power_state()
    
    CM55->>CM55: 打包消息<br/>value = new_state | old_state<<8 | uart_divider<<16
    
    CM55->>IPC: SendMessage(POWER_STATE)
    Note right of CM55: cmd=16, value=0x00160000+divider
    IPC-->>CM55: SUCCESS
    CM55->>CM55: busy = true
    
    IPC->>CM33: 触发中断
    CM33->>CM33: ISR: 复制 msgData
    Note right of CM33: msg[0]=0x00200003<br/>msg[1]=0x001600XX (XX=divider)
    CM33->>CM33: g_msg_received = true
    
    CM33->>CM33: 处理 POWER_STATE
    CM33->>CM33: 解包 uart_divider
    
    Note over CM33: 更新 UART 分频器
    CM33->>CM33: Cy_SysClk_PeriPclkSetDivider()
    CM33->>CM33: g_power_state_synced = true
    
    CM33->>CM33: vTaskDelay(100ms)
    CM33->>IPC: SendMessage(ACK)
    
    Note over IPC: Release 触发
    IPC->>CM55: Release 中断
    CM55->>CM55: busy = false
    
    CM55->>CM55: 收到 ACK
    CM55->>CM55: g_power_state_ack_received = true
    
    Note over CM33,CM55: 功耗状态同步完成！
```

**关键数据流**:
```
CM55 发送: msg[1] = 0x00160016  (new=LP=1, old=HP=0, divider=22)
           ├─ data[7:0]   = 0x16 = 22 (UART divider)
           ├─ data[15:8]  = 0x00 = 0  (old_state: HP)
           └─ data[23:16] = 0x01 = 1  (new_state: LP)
```

---

### 9.2 心跳维护流程

连接建立后，CM55 每 5 秒发送一次心跳，维持连接状态：

```mermaid
sequenceDiagram
    participant CM33 as CM33
    participant IPC as IPC 硬件
    participant CM55 as CM55

    Note over CM55: 5秒超时
    
    CM55->>CM55: [CORE_DE_CM55] Send HB seq=N
    CM55->>IPC: SendMessage(HEARTBEAT, seq=N)
    IPC-->>CM55: SUCCESS
    CM55->>CM55: busy = true
    
    IPC->>CM33: 触发中断
    CM33->>CM33: ISR: msg[0]=0x00200003<br/>msg[1]=0x00NN0003 (NN=seq)
    CM33->>CM33: [CORE_DE_CM33] Got HB
    
    CM33->>CM33: vTaskDelay(100ms)
    CM33->>IPC: SendMessage(ACK)
    
    IPC->>CM55: Release 中断
    CM55->>CM55: busy = false
    CM55->>CM55: [CORE_DE_CM55] Got ACK
    
    Note over CM33,CM55: 心跳完成，重置超时计数器
```

**心跳作用**:
1. **维持连接状态**: 双方通过心跳确认对方存活
2. **检测断线**: 连续 3 次心跳无响应，标记为断开
3. **同步序列号**: 用于丢包检测和重传

---

### 9.3 主动请求功耗状态流程（CM33 → CM55）

CM33 启动后可以主动请求当前功耗状态（用于 UART 初始化）：

```mermaid
sequenceDiagram
    participant CM33 as CM33
    participant IPC as IPC 硬件
    participant CM55 as CM55

    Note over CM33: 启动后 UART 乱码<br/>需要获取当前分频器
    
    CM33->>CM33: core_data_exchange_cm33ns_request_power_state()
    CM33->>IPC: SendMessage(POWER_REQ, 0)
    Note right of CM33: cmd=17 (POWER_REQ)
    IPC-->>CM33: SUCCESS
    
    IPC->>CM55: 触发中断
    CM55->>CM55: ISR: cmd=17
    CM55->>CM55: [CORE_DE_CM55] Send POWER_STATE (req)
    
    CM55->>IPC: SendMessage(POWER_STATE)
    IPC-->>CM55: SUCCESS
    
    IPC->>CM33: 触发中断
    CM33->>CM33: ISR: cmd=16
    CM33->>CM33: 解包 divider
    CM33->>CM33: 更新 UART 分频器
    
    CM33->>CM33: vTaskDelay(100ms)
    CM33->>IPC: SendMessage(ACK)
    
    IPC->>CM55: Release 中断
    CM55->>CM55: 收到 ACK
    
    Note over CM33: UART 正常，打印不再乱码
```

**使用场景**:
- CM33 启动时 CM55 已经在 LP/ULP 模式
- CM33 复位后重新连接
- CM33 需要确认当前时钟配置

---

### 9.4 错误重传流程

当发送遇到 BUSY 或失败时，自动重传机制：

```mermaid
flowchart TD
    Start([发送消息]) --> Send[Cy_IPC_Pipe_SendMessage]
    Send --> Status{状态?}
    
    Status -->|SUCCESS| Delay50[延时 50ms]
    Delay50 --> End([成功])
    
    Status -->|BUSY| RetryCount{重试次数<10?}
    Status -->|ERROR| LogError[打印错误码]
    LogError --> EndFail([失败])
    
    RetryCount -->|是| Delay100[延时 100ms]
    Delay100 --> Send
    
    RetryCount -->|否| LogFail[打印失败日志]
    LogFail --> EndFail
```

**重传策略**:
- **最大重试**: 10 次
- **BUSY 延时**: 100ms
- **成功延时**: 50ms（确保通道 release 完成）

---

## 十、关键总结

### 9.1 三个关键修复

| 序号 | 问题 | 修复方法 |
|------|------|---------|
| 1 | **永久 BUSY** | epIntrmask 配置为 **0x8010** (同时监听 CH4 和 CH15) |
| 2 | **cmd=0 错误** | ISR 中**立即复制** msgData 到本地变量 |
| 3 | **消息格式** | 使用 **uint32_t[2] 数组** 替代结构体 |

### 9.2 配置检查清单

- [ ] CM33 和 CM55 的 epIntrmask 都是 **0x8010**
- [ ] 发送时的 intr_mask 是 **0x10** (CM33) 或 **0x8000** (CM55)
- [ ] ISR 中先复制 msgData，再访问
- [ ] 发送成功后延时 **50ms**
- [ ] 回复 ACK 前延时 **100ms**

### 9.3 文件索引

| 文件 | 说明 |
|------|------|
| `core_data_exchange_types.h` | 类型定义、打包/解包函数 |
| `core_data_exchange_cm55.c/h` | CM55 侧实现 |
| `core_data_exchange_cm33ns.c/h` | CM33 侧实现 |
| `ipc_communication_cm55.h` | IPC 配置（CH15, INTR5, EP2） |
| `ipc_communication_cm33ns.h` | IPC 配置（CH4, INTR4, EP1） |

---

**文档版本**: v2.0  
**更新日期**: 2026-03-01  
**主要更新**: 修复 epIntrmask 配置、ISR 数据复制、消息格式优化
