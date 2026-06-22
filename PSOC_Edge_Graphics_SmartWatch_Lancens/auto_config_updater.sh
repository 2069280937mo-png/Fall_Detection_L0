#!/bin/bash
# Shell脚本：根据 main.h 中的 ENABLE_20260113_BUTTON_HARDWARE 宏
# 在 cycfg_system.c 中的适当位置插入休眠唤醒源配置

echo "开始执行预构建配置更新..."

# 项目根目录
PROJECT_ROOT=$(pwd)

# 文件路径
MAIN_H_PATH="$PROJECT_ROOT/proj_cm55/include/main.h"
CYCFG_SYSTEM_PATH="$PROJECT_ROOT/bsps/TARGET_APP_KIT_PSE84_EVAL_EPC2/config/GeneratedSource/cycfg_system.c"

# 检查 main.h 是否存在
if [ ! -f "$MAIN_H_PATH" ]; then
    echo "错误: 找不到 main.h 文件: $MAIN_H_PATH" >&2
    exit 1
fi

# 读取 main.h 并查找 ENABLE_20260113_BUTTON_HARDWARE 定义
if grep -q "#define ENABLE_20260113_BUTTON_HARDWARE 1" "$MAIN_H_PATH"; then
    USE_NEW_HARDWARE=true
    echo "检测到硬件配置: 新硬件 (按下为低电平)"
elif grep -q "#define ENABLE_20260113_BUTTON_HARDWARE 0" "$MAIN_H_PATH"; then
    USE_NEW_HARDWARE=false
    echo "检测到硬件配置: 旧硬件 (按下为高电平)"
else
    echo "警告: 在 $MAIN_H_PATH 中未找到 ENABLE_20260113_BUTTON_HARDWARE 定义，默认使用旧硬件配置" >&2
    USE_NEW_HARDWARE=false
fi

# 检查 cycfg_system.c 是否存在
if [ ! -f "$CYCFG_SYSTEM_PATH" ]; then
    echo "错误: 找不到 cycfg_system.c 文件: $CYCFG_SYSTEM_PATH" >&2
    exit 1
fi

# 检查是否已经存在覆盖的唤醒源设置，如果有则先删除
if grep -q "Wakeup source override" "$CYCFG_SYSTEM_PATH"; then
    echo "  - 检测到已存在的唤醒源覆盖设置，正在清理..."
    # 删除已存在的覆盖设置（包括注释和唤醒源设置行）
    sed -i '/\/\* \*\*Wakeup source override for.*\*\*\//,/^[[:space:]]*Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_[^)]*);/{
        /^[[:space:]]*\/\* \*\*Wakeup source override for.*\*\*\/$/b del
        /^[[:space:]]*[A-Za-z_]/b del
        b end
        :del
        d
        :end
    }' "$CYCFG_SYSTEM_PATH"
    # 更简单的方式：删除包含"Wakeup source override"的行及其下一行
    sed -i '/Wakeup source override/d' "$CYCFG_SYSTEM_PATH"
    sed -i '/Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_.*);/d' "$CYCFG_SYSTEM_PATH"
fi

# 备份原始内容
BACKUP_PATH="${CYCFG_SYSTEM_PATH}.backup"
cp "$CYCFG_SYSTEM_PATH" "$BACKUP_PATH"

# 根据硬件配置在 Cy_SysPm_DeepSleepUpdate(); 前面插入唤醒源设置
if [ "$USE_NEW_HARDWARE" = true ]; then
    # 新硬件：在 Cy_SysPm_DeepSleepUpdate(); 前面插入低电平唤醒
    awk '
    BEGIN { inserted = 0 }
    /Cy_SysPm_DeepSleepUpdate\(\);/ {
        if (!inserted) {
            print "    /* **Wakeup source override for new hardware** */"
            print "    Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);"
            inserted = 1
        }
        print $0
        next
    }
    { print }
    ' "$CYCFG_SYSTEM_PATH" > "${CYCFG_SYSTEM_PATH}.tmp" && mv "${CYCFG_SYSTEM_PATH}.tmp" "$CYCFG_SYSTEM_PATH"
    echo "  - 插入新硬件配置：在Cy_SysPm_DeepSleepUpdate()前添加低电平唤醒"
else
    # 旧硬件：在 Cy_SysPm_DeepSleepUpdate(); 前面插入高电平唤醒
    awk '
    BEGIN { inserted = 0 }
    /Cy_SysPm_DeepSleepUpdate\(\);/ {
        if (!inserted) {
            print "    /* **Wakeup source override for old hardware** */"
            print "    Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_HIGH);"
            inserted = 1
        }
        print $0
        next
    }
    { print }
    ' "$CYCFG_SYSTEM_PATH" > "${CYCFG_SYSTEM_PATH}.tmp" && mv "${CYCFG_SYSTEM_PATH}.tmp" "$CYCFG_SYSTEM_PATH"
    echo "  - 插入旧硬件配置：在Cy_SysPm_DeepSleepUpdate()前添加高电平唤醒"
fi

echo "  - 已更新 $(basename $CYCFG_SYSTEM_PATH)"

echo ""
echo "预构建脚本执行完成!"
if [ "$USE_NEW_HARDWARE" = true ]; then
    echo "当前配置: 新硬件配置"
else
    echo "当前配置: 旧硬件配置"
fi
echo "接下来可以安全地进行编译。"