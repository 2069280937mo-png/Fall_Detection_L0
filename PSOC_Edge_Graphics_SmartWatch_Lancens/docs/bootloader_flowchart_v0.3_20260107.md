### bootloader流程

| 历史修改版本 | 时间       | 修改内容                                            | 作者          |
| :----- | :------- | :---------------------------------------------- | :---------- |
| 0.1    | 无记录      | 创建bootloader流程图                                 | liangxiaohu |
| 0.2    | 20251230 | 详细描述bootloader硬件初始化内容，以及mcuboot初始化内容，加入电池电量检查流程 | liangxiaohu |
| 0.3    | 20260106 | 加入“流程与函数对应表”                                    | liangxiaohu |
|        |          |                                                 |             |

##### mermain使用方法

###### 方法一：

mermaid流程图代码，可以复制去

1. https://www.momeitubiao.com/editor

2. https://mermaid.live/edit

等在线Mermaid网站显示。

###### 方法二：

亦可以到有道云笔记Markdown笔记页面中插入“流程图”显示

###### 方法三：

下载win11下的“怡氧”（思维导图、大纲笔记、流程图、Markdown、Office、PDF标注集于一身的办公工具套件）

https://www.eo2suite.cn/home/index

```mermaid
flowchart TD
    A[上电复位] --> B{检测唤醒原因}
    B -->|Hibernate唤醒| C[GPIO解冻]
    B -->|冷启动看门狗| D[硬件初始化]
    C --> D

    D --> D1[初始化信号量]
    D1 --> D2[配置时钟引脚]
    D2 --> D3[配置安全单元]
    D3 --> D4[初始化外设数据]
    D4 --> D5[初始化保护配置]
    D5 --> D6[启用全局中断]

    D6 --> E[检测按键状态]
    E -->|长按大于等于3秒| F[标记开机启动]
    E -->|未长按| G[判断升级重启]
    G -->|是| H[进入升级模式]
    G -->|否| I[保持休眠]

    H --> H1{检查电池电量}
    H1 -->|电量不足| H2[提示电量不足请充电]
    H1 -->|电量充足| Q[OTA升级流程]
    H2 --> H1

    F --> J[读取系统数据]
    J --> K[MCUboot初始化]
    K --> K1[时间戳日志初始化]
    K1 --> K2[PSA加密初始化]
    K2 --> K3[平台模块初始化]
    K3 --> K4[故障注入延迟初始化]

    K4 --> L[MCUboot主流程]
    L --> L1[执行镜像验证]
    L1 --> L2[处理RAM加载镜像]
    L2 --> L3[设置XIP加密区域]
    L3 --> L4[初始化看门狗]
    L4 --> L5[验证应用完整性]

    L5 -->|验证成功| M[跳转至应用程序]
    L5 -->|验证失败| N[进入恢复模式]
    N --> O[尝试回滚或等待OTA]
    O -->|有备份镜像| M
    O -->|无备份| P[错误提示]

    M --> M1[计算应用地址]
    M1 --> M2[验证对齐方式]
    M2 --> M3[硬件去初始化]
    M3 --> M4[跳转到应用入口]

    Q --> R[更新标记并重启]

    I --> S[再次进入Hibernate]
```

### Bootloader 流程与函数对应表

| 流程            | 函数                                                                                            | 状态  |
| ------------- | --------------------------------------------------------------------------------------------- | --- |
| 上电复位          | main()                                                                                        | 已实现 |
| 检测唤醒原因        | Cy_SysLib_GetResetReason()                                                                    | 已实现 |
| GPIO解冻        | Cy_SysPm_IoUnfreeze()                                                                         | 已实现 |
| 硬件初始化         | cybsp_init()                                                                                  | 已实现 |
| 初始化信号量        | _cybsp_global_sema_init() (在 cybsp_init() 中调用)                                                | 已实现 |
| 配置时钟引脚        | init_cycfg_all() (在 cybsp_init() 中调用)                                                         | 已实现 |
| 配置安全单元        | Cy_SauInit() (在 cybsp_init() 中通过 init_cycfg_protection() 调用)                                  | 已实现 |
| 初始化外设数据       | cycfg_config_reservations() (在 cybsp_init() 中调用)                                              | 已实现 |
| 初始化保护配置       | Cy_MPC_Init(), Cy_PPC0_Init(), Cy_PPC1_Init() (在 cybsp_init() 中通过 init_cycfg_protection() 调用) | 已实现 |
| 启用全局中断        | __enable_irq()                                                                                | 已实现 |
| 检测按键状态        | 未在 bootloader 中实现 (在应用层 button.c 中实现)                                                         | 设计中 |
| 长按大于等于3秒      | 未在 bootloader 中实现 (在应用层 button.c 中实现)                                                         | 设计中 |
| 标记开机启动        | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 未长按           | 未在 bootloader 中实现 (在应用层 button.c 中实现)                                                         | 设计中 |
| 判断升级重启        | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 进入升级模式        | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 保持休眠          |                                                                                               | 设计中 |
| 检查电池电量        |                                                                                               | 设计中 |
| 电量不足          |                                                                                               | 设计中 |
| 提示电量不足请充电     |                                                                                               | 设计中 |
| 电量充足          | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| OTA升级流程       | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 读取系统数据        | boot_go_for_image_id() (在 bootloader_run() 中调用，用于读取镜像数据进行验证)                                  | 已实现 |
| MCUboot初始化    | bootloader_init() (在 mcuboot_bootloader.c 中)                                                  | 已实现 |
| 时间戳日志初始化      | log_timestamp_init() (在 bootloader_init() 中调用)                                                | 已实现 |
| PSA加密初始化      | psa_crypto_init() (在 bootloader_init() 中调用)                                                   | 已实现 |
| 平台模块初始化       | platform_init() (在 bootloader_init() 中调用)                                                     | 已实现 |
| 故障注入延迟初始化     | fih_delay_init() (在 bootloader_init() 中调用，如果启用)                                               | 已实现 |
| MCUboot主流程    | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 执行镜像验证        | boot_go_for_image_id() (在 bootloader_run() 中调用)                                               | 已实现 |
| 处理RAM加载镜像     | boot_go_for_image_id_ram() (在 bootloader_run() 中调用，如果启用)                                      | 已实现 |
| 设置XIP加密区域     | ifx_epb_set_xip_crypto_for_image_slot() (在 bootloader_run() 中调用，如果启用)                         | 已实现 |
| 初始化看门狗        | initialize_wdt() (在 bootloader_run() 中调用，如果启用)                                                | 已实现 |
| 验证应用完整性       | boot_go_for_image_id() (在 bootloader_run() 中调用)                                               | 已实现 |
| 验证成功          | boot_go_for_image_id() 返回 FIH_SUCCESS (在 bootloader_run() 中检查)                                | 已实现 |
| 跳转至应用程序       | run_next_app() (在 bootloader_run() 中调用)                                                       | 已实现 |
| 验证失败          | handle_invalid_app() (在 bootloader_run() 中调用)                                                 | 已实现 |
| 进入恢复模式        | handle_invalid_app() (在 bootloader_run() 中调用)                                                 | 已实现 |
| 尝试回滚或等待OTA    | boot_go_for_image_id() (在 bootloader_run() 中调用)                                               | 已实现 |
| 有备份镜像         | boot_go_for_image_id() 返回 FIH_SUCCESS (在 bootloader_run() 中检查)                                | 已实现 |
| 无备份           | boot_go_for_image_id() 返回 NULL (在 bootloader_run() 中检查)                                       | 已实现 |
| 错误提示          | handle_error() (在 mcuboot_bootloader.c 中)                                                     | 已实现 |
| 计算应用地址        | calc_app_addr() (在 run_next_app() 中调用)                                                        | 已实现 |
| 验证对齐方式        | calc_app_addr() 中检查 (在 run_next_app() 中调用)                                                    | 已实现 |
| 硬件去初始化        | hw_deinit() (在 run_next_app() 中调用)                                                            | 已实现 |
| 跳转到应用入口       | cleanup_and_boot() (在 run_next_app() 中调用)                                                     | 已实现 |
| 更新标记并重启       | bootloader_run() (在 mcuboot_bootloader.c 中)                                                   | 已实现 |
| 再次进入Hibernate |                                                                                               | 设计中 |

