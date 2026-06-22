# IPC 看门狗心跳独立通道 — 代码审查材料

## 变更概述

**方案**: 方案A — 将 IPC 看门狗心跳从业务管道 (CH4/CH15) 迁移到独立管道 (CH6/CH14, INTR6/INTR7)

**目标**: 消除业务管道 BUSY 冲突，确保看门狗心跳零延迟、零丢包

---

## 新增文件

### 1. `modules/ipc_shared/ipc_watchdog_pipe.h`
- **功能**: 定义看门狗独立通道的配置常量和 API 接口
- **关键配置**:
  - CM33: CH6, INTR6, epAddress=3, Client=7
  - CM55: CH14, INTR7, epAddress=3, Client=7
  - epIntrmask = 0x4040 (`CY_IPC_CH_MASK(6) | CY_IPC_CH_MASK(14)`)
  - NVIC: `CY_IPC0_INTR_MUX(6)` / `CY_IPC0_INTR_MUX(7)`
  - Priority: 3 (高于业务通道 5)
- **API**:
  - `ipc_watchdog_pipe_cm33_init()` / `ipc_watchdog_pipe_cm55_init()`
  - `ipc_watchdog_pipe_cm55_send_hb(uint32_t seq_num)`

### 2. `modules/ipc_shared/ipc_watchdog_pipe_cm33ns.c`
- **功能**: CM33 侧看门狗通道实现
- **ISR**: `Cy_SysIpcPipeIsrWdogCm33()` → `Cy_IPC_Pipe_ExecuteCallback()`
- **回调**: `wdog_hb_callback()` — 极简 ISR，仅 `g_connected = true; ipc_wdog_feed();`
- **无**: tx_mutex, delay ACK, 任务通知

### 3. `modules/ipc_shared/ipc_watchdog_pipe_cm55.c`
- **功能**: CM55 侧看门狗通道实现
- **发送**: `ipc_watchdog_pipe_cm55_send_hb()` — 封装消息格式 (word0: client+intr_mask, word1: cmd+seq)
- **无**: tx_mutex（专用通道无竞争）

---

## 修改文件

### 4. `modules/ipc_shared/core_data_exchange/core_data_exchange_cm33ns.c`
- **移除**: 业务管道 `CORE_MSG_HEARTBEAT` case 中的 `ipc_wdog_feed()`
- **保留**: 心跳 ACK 逻辑（连接检测）
- **新增**: `ipc_watchdog_pipe_cm33_init()` 在 `core_data_exchange_cm33ns_init()` 中调用
- **变更**: `g_connected` 从 `static` 改为 `volatile bool`（供 ISR 访问）

### 5. `modules/ipc_shared/core_data_exchange/core_data_exchange_cm33ns.h`
- **新增**: `extern volatile bool g_connected;`

### 6. `modules/ipc_shared/core_data_exchange/core_data_exchange_cm55.c`
- **替换**: `send_message(CORE_MSG_HEARTBEAT, ...)` → `ipc_watchdog_pipe_cm55_send_hb()`
- **新增**: `ipc_watchdog_pipe_cm55_init()` 在 `core_data_exchange_cm55_init()` 中调用
- **保留**: `send_message()` 中 `CORE_MSG_HEARTBEAT` 的特殊处理（max_retry=2）用于兼容性

### 7. `proj_cm33_ns/Makefile`
- **新增**: `../modules/ipc_shared/ipc_watchdog_pipe_cm33ns.c`

### 8. `proj_cm55/Makefile`
- **新增**: `../modules/ipc_shared/ipc_watchdog_pipe_cm55.c`

---

## 编译验证

| 目标 | 状态 | 时间 |
|------|------|------|
| CM33 (proj_cm33_ns) | ✅ 成功 | 2026-05-27 |
| CM55 (proj_cm55) | ✅ 成功 | 2026-05-27 |

---

## 风险与兼容性

| 项目 | 状态 | 说明 |
|------|------|------|
| 向后兼容 | ✅ 保持 | `ipc_watchdog.h` API 不变 |
| 业务管道 | ✅ 无影响 | WDOG_PAUSE/RESUME 继续走业务管道 |
| CH6/CH14 冲突 | ✅ 已检查 | 项目中无其他模块使用 |
| 内存占用 | ⚠️ 轻微增加 | 新增 2 个 ISR + 少量静态变量 |

---

## 审查重点

1. **通道选择**: CH6/CH14 是否与其他模块冲突？
2. **消息格式**: `ipc_watchdog_pipe_cm55_send_hb()` 的 word0/word1 封装是否正确？
3. **ISR 极简原则**: 回调中是否只做了必要操作？
4. **连接状态**: `g_connected` 在 ISR 中设置是否安全？
5. **初始化顺序**: 看门狗通道是否在业务通道之后初始化？
