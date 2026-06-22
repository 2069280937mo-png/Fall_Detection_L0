# AT 指令手册

本文档详细介绍了智能手表项目中支持的所有 AT 指令及其用法。

## 目录
1. [基本指令](#基本指令)
2. [GPIO 控制指令](#gpio-控制指令)
3. [日志控制指令](#日志控制指令)
4. [电池指令](#电池指令)
5. [BQ27426 学习指令](#bq27426-学习指令)
6. [生产测试指令](#生产测试指令)

## 基本指令

### AT
- **功能**: 测试 AT 指令响应
- **用法**: `AT`
- **示例**: 
  ```
  AT
  OK
  ```

### AT+TEST
- **功能**: 进入/退出生产测试模式
- **用法**: 
  - `AT+TEST=0` - 退出生产测试模式
  - `AT+TEST=1` - 进入生产测试模式
  - `AT+TEST?` - 查询当前模式
- **示例**:
  ```
  AT+TEST=1
  +TEST: ENTER_PRODUCTION_MODE
  OK
  ```

### AT+VER
- **功能**: 查询固件版本
- **用法**: `AT+VER?`
- **示例**:
  ```
  AT+VER?
  +VER: "SW_V1.0.2_20251007"
  OK
  ```

### AT+SN
- **功能**: 查询设备序列号
- **用法**: `AT+SN?`
- **示例**:
  ```
  AT+SN?
  +SN: "EW2025001001"
  OK
  ```

### AT+MAC
- **功能**: 设置/查询 MAC 地址
- **用法**:
  - `AT+MAC?` - 查询 MAC 地址
  - `AT+MAC=<XX:XX:XX:XX:XX:XX>` - 设置 MAC 地址
- **示例**:
  ```
  AT+MAC?
  +MAC: "AA:BB:CC:DD:EE:FF"
  OK
  ```

### AT+STATUS
- **功能**: 查询系统状态
- **用法**: `AT+STATUS`
- **示例**:
  ```
  AT+STATUS
  +STATUS: MODE=NORMAL,UPTIME=12345ms,FW=SW_V1.0.2_20251007,SN=EW2025001001
  OK
  ```

### AT+HELP
- **功能**: 显示所有 AT 指令帮助信息
- **用法**: `AT+HELP`
- **示例**:
  ```
  AT+HELP
  === AT Command Help ===
  ...
  OK
  ```

### AT+RST
- **功能**: 软件复位
- **用法**: `AT+RST`
- **示例**:
  ```
  AT+RST
  +RST: RESETTING_SYSTEM
  OK
  ```

### AT+RESTART
- **功能**: 系统重启
- **用法**: `AT+RESTART`
- **示例**:
  ```
  AT+RESTART
  +RESTART: SYSTEM_RESTARTING
  OK
  ```

## GPIO 控制指令

### AT+GPIO_SET
- **功能**: 设置 GPIO 引脚电平
- **用法**: `AT+GPIO_SET=<pin>,<value>`
- **参数**:
  - `<pin>`: 引脚编号
  - `<value>`: 引脚值 (0 或 1)
- **示例**:
  ```
  AT+GPIO_SET=5,1
  +GPIO_SET: PIN=5,VALUE=1
  OK
  ```

### AT+GPIO_GET
- **功能**: 读取 GPIO 引脚电平
- **用法**: `AT+GPIO_GET=<pin>`
- **参数**:
  - `<pin>`: 引脚编号
- **示例**:
  ```
  AT+GPIO_GET=5
  +GPIO_GET: PIN=5,VALUE=1
  OK
  ```

## 日志控制指令

### AT+LOG_LEVEL
- **功能**: 设置/查询日志级别
- **用法**:
  - `AT+LOG_LEVEL?` - 查询当前日志级别
  - `AT+LOG_LEVEL=<level>` - 设置日志级别
  - `AT+LOG_LEVEL=?` - 显示支持的日志级别
- **参数**:
  - `<level>`: 日志级别，支持以下值：
    - `OFF` 或 `0` - 关闭所有日志
    - `ERROR` 或 `1` - 仅错误级别
    - `WARNING` 或 `2` - 警告和错误级别
    - `INFO` 或 `3` - 信息、警告和错误级别（默认）
    - `DEBUG` 或 `4` - 所有级别包括调试
- **示例**:
  ```
  AT+LOG_LEVEL=DEBUG
  +LOG_LEVEL: SET TO DEBUG (4)
  OK

  AT+LOG_LEVEL?
  +LOG_LEVEL: CURRENT=DEBUG (4)
  OK
  ```

## PPG传感器测试指令

### AT+PPG_TEST_START
- **功能**: 启动PPG传感器测试
- **用法**:
  - `AT+PPG_TEST_START` - 执行所有灰卡测试（默认）
  - `AT+PPG_TEST_START=<mode>` - 执行指定模式的测试
  - `AT+PPG_TEST_START=?` - 显示支持的测试模式
- **参数**:
  - `<mode>`: 测试模式，支持以下值：
    - `0` 或 `LIGHT_LEAK` - 漏光测试
    - `1` 或 `ALL` - 执行所有灰卡测试
    - `2` 或 `SIDE_A` - Side A 灰卡测试
    - `3` 或 `SIDE_B` - Side B 灰卡测试
- **示例**:
  ```
  AT+PPG_TEST_START=LIGHT_LEAK
  +PPG_TEST_START: PPG test task created and started
  +PPG_TEST_START: Test mode: LIGHT_LEAK (0)
  OK

  AT+PPG_TEST_START=2
  +PPG_TEST_START: PPG test task created and started
  +PPG_TEST_START: Test mode: GRAYCARD_SIDE_A (2)
  OK
  ```

### AT+PPG_TEST_STOP
- **功能**: 停止当前PPG传感器测试
- **用法**: `AT+PPG_TEST_STOP`
- **示例**:
  ```
  AT+PPG_TEST_STOP
  +PPG_TEST_STOP: Test task stopped and deleted
  OK
  ```

### AT+PPG_TEST_STATUS
- **功能**: 查询PPG传感器测试状态
- **用法**: `AT+PPG_TEST_STATUS`
- **示例**:
  ```
  AT+PPG_TEST_STATUS
  +PPG_TEST_STATUS: running=true, task_handle=0x12345678
  OK
  ```

## 电池指令

### AT+BAT_INFO
- **功能**: 获取完整电池信息
- **用法**: `AT+BAT_INFO`

### AT+BAT_VOLTAGE
- **功能**: 读取电池电压
- **用法**: `AT+BAT_VOLTAGE`
- **单位**: mV

### AT+BAT_CURRENT
- **功能**: 读取电池电流
- **用法**: `AT+BAT_CURRENT`
- **单位**: mA

### AT+BAT_SOC
- **功能**: 读取充电状态
- **用法**: `AT+BAT_SOC`
- **单位**: %

### AT+BAT_TEMP
- **功能**: 读取电池温度
- **用法**: `AT+BAT_TEMP`
- **单位**: °C

### AT+BAT_REM_CAP
- **功能**: 读取剩余容量
- **用法**: `AT+BAT_REM_CAP`
- **单位**: mAh

### AT+BAT_FULL_CAP
- **功能**: 读取满充容量
- **用法**: `AT+BAT_FULL_CAP`
- **单位**: mAh

### AT+BAT_FLAGS
- **功能**: 读取电池状态标志
- **用法**: `AT+BAT_FLAGS`

### AT+BAT_DEVICE_ID
- **功能**: 读取 BQ27426 设备 ID
- **用法**: `AT+BAT_DEVICE_ID`

### AT+BAT_FW_VER
- **功能**: 读取 BQ27426 固件版本
- **用法**: `AT+BAT_FW_VER`

## BQ27426 学习指令

### AT+BAT_QMAX
- **功能**: 读取 Qmax 学习状态
- **用法**: `AT+BAT_QMAX`

### AT+BAT_LEARNING
- **功能**: 检查学习周期状态
- **用法**: `AT+BAT_LEARNING`

### AT+BAT_HEALTH
- **功能**: 读取电池健康和老化状态
- **用法**: `AT+BAT_HEALTH`

### AT+BAT_STATUS
- **功能**: 获取完整学习状态报告
- **用法**: `AT+BAT_STATUS`

### AT+BAT_UPDATE_STATUS
- **功能**: 读取更新状态寄存器
- **用法**: `AT+BAT_UPDATE_STATUS`

### AT+BAT_INIT_CONFIG
- **功能**: 初始化电池配置
- **用法**: `AT+BAT_INIT_CONFIG`

## 生产测试指令

> **注意**: 以下指令仅在生产测试模式下可用 (`AT+TEST=1`)

### AT+AUTO_TEST
- **功能**: 运行自动化综合测试
- **用法**: `AT+AUTO_TEST`

### AT+TEST_REPORT
- **功能**: 生成测试报告
- **用法**: `AT+TEST_REPORT`

### AT+FACTORY_RESET
- **功能**: 恢复出厂设置
- **用法**: `AT+FACTORY_RESET`

### AT+BAT_CHEMID
- **功能**: 设置化学 ID
- **用法**: `AT+BAT_CHEMID=<n>`
- **参数**: 
  - `0` = 4.35V
  - `1` = 4.2V
  - `2` = 4.4V

### AT+BAT_DESIGN
- **功能**: 设置设计容量
- **用法**: `AT+BAT_DESIGN=<n>`
- **参数**: 容量 (mAh)

## AT 指令格式说明

AT 指令支持以下格式：

- **执行指令**: `AT+CMD` - 执行某个操作
- **设置指令**: `AT+CMD=param` - 设置参数
- **查询指令**: `AT+CMD?` - 查询当前值
- **测试指令**: `AT+CMD=?` - 显示帮助信息

## 响应格式

- **成功响应**: `OK`
- **错误响应**: `ERROR` 或 `+CME ERROR: <error_code>`

## 错误码

- `0`: `AT_ERROR_OK` - 成功
- `1`: `AT_ERROR_INVALID_COMMAND` - 无效指令
- `2`: `AT_ERROR_INVALID_PARAMETER` - 无效参数
- `3`: `AT_ERROR_OPERATION_FAILED` - 操作失败
- `4`: `AT_ERROR_NOT_SUPPORTED` - 不支持
- `5`: `AT_ERROR_TIMEOUT` - 超时
- `6`: `AT_ERROR_HARDWARE_FAULT` - 硬件故障