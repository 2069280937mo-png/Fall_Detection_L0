# Bootloader UART 时钟补丁

## 问题

CM33S Bootloader 串口输出乱码，原因是 UART 时钟分频值不正确。

## 解决方案

动态读取 CLK_HF10 实际频率，自动计算正确的 UART 分频值。

## 使用方法

### 配置bootloader为dbg

先在Device Configurator 5.6里面配置bootloader的Logging level为dbg，然后save一下。

### 应用补丁

```powershell
.\Auto_Patch_Bootloader_UART_Clock.ps1
```

### 移除补丁

```powershell
.\Auto_Patch_Bootloader_UART_Clock.ps1 -Remove
```

## 补丁原理

```c
// 读取实际时钟频率
uint32_t hf10_freq = Cy_SysClk_ClkHfGetFrequency(10U);

// 自动计算分频值
uint32_t div_val = (hf10_freq + (115200 * 14 / 2)) / (115200 * 14) - 1;
```

支持任意 CLK_HF10 频率（100MHz/200MHz/12.5MHz 等），自动适配。

## 文件位置

* 脚本：`PSOC_Edge_Graphics_SmartWatch_Lancens\Auto_Patch_Bootloader_UART_Clock.ps1`

* 目标：`mtb_shared\ifx-mcuboot-pse84\release-v1.1.0\boot\platforms\COMPONENT_PSE84\platform_common.c`

