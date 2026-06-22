################################################################################
# \file common_app.mk
# \version 1.0
#
# \brief
# Settings shared across the entire application.
#
################################################################################
# \copyright
# Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company)
# SPDX-License-Identifier: Apache-2.0
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
################################################################################

################################################################################
# Paths
################################################################################

# ======================== 跨平台配置区（自动检测，也可手动覆盖） ========================
#
# 默认自动检测操作系统，无需手动配置。
#
# 如需手动指定（交叉编译、WSL、特殊路径等场景），取消注释下方变量：
#
#   CY_TARGET_OS = Windows
#   CY_WIN_USERNAME = hp
#
#   CY_TARGET_OS = Linux
#
# ==============================================================================

# ---- 自动检测操作系统 ----
ifndef CY_TARGET_OS
    ifeq ($(OS),Windows_NT)
        CY_TARGET_OS := Windows
    else
        UNAME_S := $(shell uname -s 2>/dev/null)
        ifeq ($(UNAME_S),Linux)
            CY_TARGET_OS := Linux
        else
            $(warning 无法自动检测操作系统, 请手动设置 CY_TARGET_OS 为 Windows 或 Linux)
            CY_TARGET_OS := Unknown
        endif
    endif
endif

# ---- 自动检测 Windows 用户名（仅 Windows 平台生效）----
ifndef CY_WIN_USERNAME
    ifeq ($(CY_TARGET_OS),Windows)
        CY_WIN_USERNAME := $(USERNAME)
    endif
endif

# ---- 根据操作系统选择工具路径 ----
ifeq ($(CY_TARGET_OS),Windows)
    CY_CUSTOM_TOOLS_PATH = C:/Users/$(CY_WIN_USERNAME)/ModusToolbox/tools_3.7
else ifeq ($(CY_TARGET_OS),Linux)
    CY_CUSTOM_TOOLS_PATH = /opt/Tools/ModusToolbox/tools_3.7
else
    CY_CUSTOM_TOOLS_PATH =
endif

# 如需硬编码自定义路径（优先级最高），取消注释下面这行：
# CY_CUSTOM_TOOLS_PATH = /your/custom/path/to/ModusToolbox/tools_3.7
# ==============================================================================

# 保留原有自动查找逻辑（适配默认安装路径）
CY_WIN_HOME=$(subst \,/,$(USERPROFILE))
CY_TOOLS_PATHS_DEFAULT = $(wildcard \
    $(CY_WIN_HOME)/ModusToolbox/tools_* \
    $(HOME)/ModusToolbox/tools_*)

# 路径优先级：自定义路径 > 默认查找路径
CY_TOOLS_PATHS = $(CY_CUSTOM_TOOLS_PATH) $(CY_TOOLS_PATHS_DEFAULT)

# 过滤空路径，只保留存在的路径
CY_TOOLS_PATHS_FILTERED = $(filter-out %//, $(strip $(wildcard $(CY_TOOLS_PATHS))))

# 取最新的 tools 文件夹
CY_TOOLS_DIR=$(lastword $(sort $(CY_TOOLS_PATHS_FILTERED)))

# Absolute path to the compiler's "bin" directory. The variable name depends on
# the toolchain used for the build. Refer to the ModusToolbox user guide to get
# the correct variable name for the toolchain used in your build.
#
# The default path depends on the selected TOOLCHAIN and is set in the
# Make recipe.
# CY_COMPILER_GCC_ARM_DIR?=

# 增强型错误检查（提示更友好）
ifeq ($(CY_TOOLS_DIR),)
$(error \
==============================================\n\
ERROR: 未找到 ModusToolbox 工具路径！\n\
当前配置: CY_TARGET_OS=$(CY_TARGET_OS)\n\
\n\
解决方法（任选其一）：\n\
1. 确认 ModusToolbox 已安装；\n\
2. 若自动检测有误，在 common_app.mk 中手动设置 CY_TARGET_OS（Windows / Linux）；\n\
3. 若是 Windows，修改 CY_WIN_USERNAME 为你的用户名；\n\
4. 或直接硬编码 CY_CUSTOM_TOOLS_PATH 为你的实际路径。\n\
==============================================\n\
)
endif
