# RRAM 共享存储模块使用指南

## 概述

本模块实现了 CM33 和 CM55 双核之间的数据共享功能，采用**双缓冲机制**确保读写操作不会冲突。

## 特性

- ✅ **双缓冲机制**：读写互不干扰，避免数据不一致
- ✅ **访问控制**：
  - `RRAM_cm33_write` 区域：仅 CM33 写，CM55 读
  - `RRAM_cm55_write` 区域：仅 CM55 写，CM33 读
- ✅ **数据验证**：魔数 + 版本号 + 写入计数三重验证
- ✅ **灵活数据区**：支持自定义数据存储（最大约 3.7KB/缓冲区）

## 内存布局

```
RRAM 内部存储 (512KB)
├── 0x00000000 - 0x00078FFF  其他分区
├── 0x00079000 - 0x0007C7FF  RRAM_cm33_write (14KB) ← CM33 写，CM55 读
│   ├── 缓冲区 0 (7KB): header(16B) + status(40B) + data(3704B)
│   └── 缓冲区 1 (7KB): header(16B) + status(40B) + data(3704B)
└── 0x0007C800 - 0x0007FFFF  RRAM_cm55_write (14KB) ← CM55 写，CM33 读
    ├── 缓冲区 0 (7KB): header(16B) + status(24B) + data(3736B)
    └── 缓冲区 1 (7KB): header(16B) + status(24B) + data(3736B)
```

## 双缓冲工作原理

```
写操作 (以 CM33 为例):
1. 写入数据到缓冲区 A
2. 切换标志，激活缓冲区 A
3. 下次写入使用缓冲区 B
4. 读取方始终从激活的缓冲区读取

读操作:
1. 检查写入计数是否变化
2. 如果变化，从激活的缓冲区读取
3. 更新本地记录的写入计数

优点：
- 读取方永远不会读到"半更新"的数据
- 写入方总有干净的缓冲区可用
- 无需锁机制，效率高
```

## 使用方法

### CM33 侧代码示例

#### 1. 初始化 (在 main 或系统初始化时)

```c
#include "rram_shared.h"

int main(void)
{
    /* 系统初始化 */
    cybsp_init();
    
    /* 初始化 RRAM 共享存储 */
    uint32_t ret = rram_shared_cm33_init();
    if (ret != 0)
    {
        printf("RRAM CM33 init failed: %lu\n", ret);
        CY_ASSERT(0);
    }
    
    /* 初始化读取器 (用于读取 CM55 数据) */
    static rram_reader_ctrl_t g_cm55_reader;
    rram_reader_init(&g_cm55_reader);
    
    /* 继续其他初始化... */
}
```

#### 2. 写入系统状态 (关机前保存信息)

```c
#include "rram_shared.h"

void system_shutdown_prepare(uint32_t shutdown_reason)
{
    /* 准备关机数据 */
    uint32_t status = SYS_STATUS_SHUTDOWN_PENDING;
    uint32_t error_code = 0;
    
    /* 自定义数据：保存关键信息 */
    uint8_t custom_data[64];
    memset(custom_data, 0, sizeof(custom_data));
    
    /* 例如：保存电池电量、系统配置等 */
    uint32_t battery_level = get_battery_level();
    memcpy(custom_data, &battery_level, sizeof(battery_level));
    
    /* 写入 RRAM */
    bool ret = rram_cm33_write_status(status, shutdown_reason, error_code, 
                                       custom_data, sizeof(custom_data));
    if (!ret)
    {
        printf("RRAM write failed!\n");
    }
    
    /* 等待写入完成 (可选，根据实际需求) */
    Cy_SysLib_Delay(10);
    
    /* 执行关机操作... */
}
```

#### 3. 读取 CM55 数据

```c
#include "rram_shared.h"

extern rram_reader_ctrl_t g_cm55_reader;

void check_cm55_status(void)
{
    uint32_t ui_status;
    uint32_t touch_time;
    bool updated;
    
    /* 读取 CM55 状态 */
    bool ret = rram_cm33_read_cm55_status(&g_cm55_reader, &ui_status, 
                                           &touch_time, &updated);
    
    if (ret && updated)
    {
        printf("CM55 status updated: ui=%lu, touch=%lu\n", ui_status, touch_time);
        
        /* 根据 UI 状态做相应处理 */
        if (ui_status == 1)  /* 显示中 */
        {
            /* ... */
        }
    }
}

/* 或者读取自定义数据 */
void read_cm55_custom_data(void)
{
    uint8_t buffer[256];
    uint32_t len;
    bool updated;
    
    len = rram_cm33_read_cm55_data(&g_cm55_reader, buffer, sizeof(buffer), &updated);
    
    if (len > 0 && updated)
    {
        printf("Received %lu bytes from CM55\n", len);
        /* 处理数据... */
    }
}
```

### CM55 侧代码示例

#### 1. 初始化

```c
#include "rram_shared.h"

void smartwatch_app_task(void *pvParameters)
{
    /* 初始化 RRAM 共享存储 */
    uint32_t ret = rram_shared_cm55_init();
    if (ret != 0)
    {
        printf("RRAM CM55 init failed: %lu\n", ret);
        CY_ASSERT(0);
    }
    
    /* 初始化读取器 (用于读取 CM33 数据) */
    static rram_reader_ctrl_t g_cm33_reader;
    rram_reader_init(&g_cm33_reader);
    
    /* 继续主任务... */
}
```

#### 2. 写入 UI 状态

```c
#include "rram_shared.h"

void update_ui_status(uint32_t status)
{
    static uint32_t last_touch_time = 0;
    
    /* 更新触摸时间 */
    last_touch_time = get_system_tick();
    
    /* 写入 RRAM */
    bool ret = rram_cm55_write_status(status, last_touch_time, NULL, 0);
    if (!ret)
    {
        printf("RRAM CM55 write failed!\n");
    }
}

/* 写入自定义数据 (如触摸事件) */
void send_touch_event_to_cm33(uint8_t *touch_data, uint32_t len)
{
    if (len > RRAM_BUFFER_DATA_SIZE)
    {
        len = RRAM_BUFFER_DATA_SIZE;
    }
    
    bool ret = rram_cm55_write_data(touch_data, len);
    if (!ret)
    {
        printf("RRAM CM55 data write failed!\n");
    }
}
```

#### 3. 读取 CM33 系统状态

```c
#include "rram_shared.h"

extern rram_reader_ctrl_t g_cm33_reader;

void check_system_status(void)
{
    uint32_t status;
    uint32_t shutdown_reason;
    uint32_t boot_count;
    bool updated;
    
    /* 读取 CM33 状态 */
    bool ret = rram_cm55_read_cm33_status(&g_cm33_reader, &status, 
                                           &shutdown_reason, &boot_count, &updated);
    
    if (ret && updated)
    {
        printf("CM33 status: 0x%08lx, reason=%lu, boots=%lu\n", 
               status, shutdown_reason, boot_count);
        
        /* 检查是否有关机标志 */
        if (status & SYS_STATUS_SHUTDOWN_PENDING)
        {
            printf("System shutting down, reason: %lu\n", shutdown_reason);
            /* 保存 UI 状态、清理资源等 */
        }
        
        /* 检查低电量 */
        if (status & SYS_STATUS_LOW_BATTERY)
        {
            /* 显示低电量警告 */
            show_low_battery_warning();
        }
    }
}

/* 读取自定义数据 */
void read_cm33_custom_data(void)
{
    uint8_t buffer[256];
    uint32_t len;
    bool updated;
    
    len = rram_cm55_read_cm33_data(&g_cm33_reader, buffer, sizeof(buffer), &updated);
    
    if (len > 0 && updated)
    {
        printf("Received %lu bytes from CM33\n", len);
        /* 处理数据... */
    }
}
```

## 系统状态标志位说明

| 标志位 | 值 | 说明 |
|--------|-----|------|
| `SYS_STATUS_SHUTDOWN_PENDING` | bit 0 | 系统正在关机 |
| `SYS_STATUS_CHARGING` | bit 1 | 正在充电 |
| `SYS_STATUS_LOW_BATTERY` | bit 2 | 低电量警告 |
| `SYS_STATUS_ALARM_SET` | bit 3 | 闹钟已设置 |
| `SYS_STATUS_BT_CONNECTED` | bit 4 | 蓝牙已连接 |
| `SYS_STATUS_WIFI_CONNECTED` | bit 5 | WiFi 已连接 |
| `SYS_STATUS_SENSOR_READY` | bit 6 | 传感器就绪 |

## 关机原因说明

| 原因 | 值 | 说明 |
|------|-----|------|
| `SHUTDOWN_REASON_NORMAL` | 0 | 正常用户关机 |
| `SHUTDOWN_REASON_LOW_BATTERY` | 1 | 低电量自动关机 |
| `SHUTDOWN_REASON_LONG_PRESS` | 2 | 长按强制关机 |
| `SHUTDOWN_REASON_WATCHDOG` | 3 | 看门狗复位 |
| `SHUTDOWN_REASON_ERROR` | 4 | 系统错误关机 |

## 注意事项

### 1. 时间戳函数

`rram_get_timestamp_ms()` 是弱定义函数，需要根据实际系统实现：

```c
/* 在 CM33 或 CM55 侧实现 */
uint32_t rram_get_timestamp_ms(void)
{
    /* 使用 FreeRTOS */
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    
    /* 或使用硬件定时器 */
    /* return Cy_SysTimer_GetCount(); */
}
```

### 2. 数据一致性

- 写入操作会自动切换到未使用的缓冲区
- 读取操作始终从激活的缓冲区读取
- 通过写入计数检测数据更新

### 3. 性能考虑

- 写入操作是异步的，不需要等待
- 读取操作只复制需要的数据
- 双缓冲避免了锁开销

### 4. 调试技巧

```c
/* 检查 RRAM 区域是否有效 */
void debug_rram_status(void)
{
    volatile rram_cm33_area_t *cm33_area = 
        (rram_cm33_area_t *)RRAM_CM33_WRITE_ADDR;
    volatile rram_cm55_area_t *cm55_area = 
        (rram_cm55_area_t *)RRAM_CM55_WRITE_ADDR;
    
    printf("CM33 Area:\n");
    printf("  Buf0: magic=0x%08lx, count=%lu, active=%lu\n",
           cm33_area->buf[0].header.magic,
           cm33_area->buf[0].header.write_count,
           cm33_area->buf[0].header.active_buf);
    printf("  Buf1: magic=0x%08lx, count=%lu, active=%lu\n",
           cm33_area->buf[1].header.magic,
           cm33_area->buf[1].header.write_count,
           cm33_area->buf[1].header.active_buf);
    
    printf("CM55 Area:\n");
    printf("  Buf0: magic=0x%08lx, count=%lu, active=%lu\n",
           cm55_area->buf[0].header.magic,
           cm55_area->buf[0].header.write_count,
           cm55_area->buf[0].header.active_buf);
    printf("  Buf1: magic=0x%08lx, count=%lu, active=%lu\n",
           cm55_area->buf[1].header.magic,
           cm55_area->buf[1].header.write_count,
           cm55_area->buf[1].header.active_buf);
}
```

## 常见问题

### Q1: 双缓冲会不会浪费空间？

A: 每个区域 14KB，双缓冲后每侧可用约 7KB 数据区。对于系统状态共享来说足够，且避免了复杂的同步机制。

### Q2: 如果写入频率很高怎么办？

A: 双缓冲设计就是为了应对频繁写入。如果还不够，可以考虑：
1. 增加缓冲区数量（修改 `RRAM_BUFFER_COUNT`）
2. 减少写入频率，批量写入
3. 使用专用共享内存区域（如 m33_m55_shared）

### Q3: 如何确保写入完成？

A: RRAM 写入是同步操作，函数返回即表示写入完成。如果需要确保数据持久化，可以在写入后短暂延时。

### Q4: 重启后数据会丢失吗？

A: 不会。RRAM 是非易失性存储器，重启后数据仍然存在。但需要注意：
- 重启后需要重新初始化
- 可以通过检查魔数判断数据是否有效
- 建议定期清理过期数据

## 文件清单

```
modules/rram_shared/
├── rram_shared.h          # 头文件（数据结构、API 声明）
├── rram_shared_cm33.c     # CM33 侧实现
└── rram_shared_cm55.c     # CM55 侧实现
```

## 编译集成

在对应的 Makefile 中添加源文件：

```makefile
# proj_cm33_ns/Makefile
SRCS += $(PROJ_DIR)/../modules/rram_shared/rram_shared_cm33.c

# proj_cm55/Makefile  
SRCS += $(PROJ_DIR)/../modules/rram_shared/rram_shared_cm55.c
```

或在 IDE 中添加源文件路径。
