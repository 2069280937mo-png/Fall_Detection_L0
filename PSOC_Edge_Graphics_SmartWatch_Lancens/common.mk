################################################################################
# \file common.mk
# \version 1.0
#
# \brief
# Settings shared across all projects.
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

MTB_TYPE=PROJECT

# Target board/hardware (BSP).
# To change the target, it is recommended to use the Library manager
# ('make library-manager' from command line), which will also update 
# Eclipse IDE launch configurations.
TARGET=APP_KIT_PSE84_EVAL_EPC2

# Name of toolchain to use. Options include:
#
# GCC_ARM 	-- GCC is available as part of ModusToolbox Setup program
# ARM     	-- ARM Compiler (must be installed separately)
# IAR     	-- IAR Compiler (must be installed separately)
# LLVM_ARM	-- LLVM Embedded Toolchain (must be installed separately)
#
# See also: CY_COMPILER_PATH below
TOOLCHAIN=GCC_ARM

# Default build configuration. Options include:
#
# Debug -- build with minimal optimizations, focus on debugging.
# Release -- build with full optimizations
# Custom -- build with custom configuration, set the optimization flag in CFLAGS
# 
# If CONFIG is manually edited, ensure to update or regenerate 
# launch configurations for your IDE.
CONFIG?=Debug
COMPONENTS+=GFXSS

###############################################################################################

#Python path 环境变量手动设置方式
#CY_PYTHON_PATH=D:/software/Python39/python.exe
#CY_PYTHON_PATH=/cygdrive/c/Python313/python.exe  # For Cygwin environment
#Python path 环境变量自动设置方式（仅当未设置时）
# 定义路径转换函数
define convert_windows_to_cygwin
$(if $(findstring :,$(1)),$(shell cygpath -u "$(1)" 2>/dev/null || echo "$(1)"),$(1))
endef
#CY_PYTHON_PATH=D:/PyPrj/teaching/.venv/Scripts/python.exe
ifndef CY_PYTHON_PATH
  ifdef PYTHON
      CY_PYTHON_PATH := $(PYTHON)
      $(info PYTHON exist!)
      # 检测是否在 Cygwin 环境下运行并转换路径
      ifneq ($(findstring CYGWIN,$(shell uname -s 2>/dev/null)),)
          # 在 Cygwin 环境下，使用函数转换 Windows 风格路径
          CY_PYTHON_PATH := $(call convert_windows_to_cygwin,$(CY_PYTHON_PATH))
          $(info Using Python (Cygwin converted): $(CY_PYTHON_PATH))
      else
          $(info Using Python: $(CY_PYTHON_PATH))
      endif
  else
      # 检测是否在 Cygwin 环境下运行
      ifneq ($(findstring CYGWIN,$(shell uname -s 2>/dev/null)),)
          # ========== 合并python3/python结果后统一过滤 ==========
          # 1. 用括号合并python3/python的所有查找结果（;替代||，避免优先级问题）
          # 2. 过滤掉包含Microsoft/WindowsApps的路径（grep -v 反向匹配）
          # 3. 取第一个有效路径（head -n1）
          PYTHON_FOUND := $(shell (which -a python3 2>/dev/null; which -a python 2>/dev/null) | grep -v -E "Microsoft|WindowsApps" | head -n1)
          ifneq ($(PYTHON_FOUND),)
              CY_PYTHON_PATH := $(call convert_windows_to_cygwin,$(PYTHON_FOUND))
              $(info Using Python (detected in Cygwin, filtered): $(CY_PYTHON_PATH))
          else
              # ========== 优化：Windows路径检测也过滤无效关键词 ==========
              # 尝试从 Windows 系统获取 Python 路径并转换（过滤无效路径）
              WIN_PYTHON := $(shell cmd.exe /c "where python" 2>nul | grep -v -E "Microsoft|WindowsApps" | head -n1 | tr -d '\r' | sed 's|\\|/|g' 2>/dev/null | xargs)
              ifneq ($(WIN_PYTHON),)
                  CY_PYTHON_PATH := $(call convert_windows_to_cygwin,$(WIN_PYTHON))
                  $(info Using Python (converted from Windows, filtered): $(CY_PYTHON_PATH))
              else
                  # 未找到， fallback 到你指定的有效路径
                  CY_PYTHON_PATH := /cygdrive/c/Python313/python.exe
                  $(info Note: Python auto-detection failed!!!)
                  $(info build fails, please set CY_PYTHON_PATH manually if needed!!!)
                  $(info Using fallback Python path: $(CY_PYTHON_PATH))
              endif
          endif
      else
          # 非 Cygwin 环境，使用原始逻辑（Linux/Mac 不过滤）
          ifeq ($(OS),Windows_NT)
              # Windows: 使用PowerShell安全地获取Python路径（增加过滤逻辑）
              PYTHON_FOUND := $(shell powershell -Command "(Get-Command python.exe -ErrorAction SilentlyContinue).Source | Where-Object {$$_ -notmatch 'Microsoft|WindowsApps'}")
              ifneq ($(PYTHON_FOUND),)
                  CY_PYTHON_PATH := $(PYTHON_FOUND)
                  $(info Using Python (Windows filtered): $(CY_PYTHON_PATH))
              else
                  # 未找到，随便填一个值（会在使用时失败并给出明确错误）
                  CY_PYTHON_PATH := python.exe
                  $(info Note: Python auto-detection failed!!!)
                  $(info build fails, please set CY_PYTHON_PATH!!!)
                  $(info Using Python: $(CY_PYTHON_PATH))
              endif
          else
              # Linux/Mac: 使用which（保留原逻辑）
              CY_PYTHON_PATH := $(shell which python3 2>/dev/null || which python 2>/dev/null || echo "python3")
              $(info Python auto-detected on Unix-like system)
              $(info Python path: $(CY_PYTHON_PATH))
          endif
      endif
  endif

endif

# 最终验证（确保变量不为空）
ifeq ($(strip $(CY_PYTHON_PATH)),)
    $(error CY_PYTHON_PATH is empty! Please configure Python path.)
endif
###############################################################################################
#Image Type can be BOOT or UPDATE. Default to BOOT.
# To overwrite default values, set IMG_TYPE?=UPDATE here or pass IMG_TYPE=UPDATE in commandline
IMG_TYPE?=BOOT
#IMG_TYPE?=UPDATE
# This code examples demonstartes update by 'overwrite' only.
UPDATE_TYPE?=overwrite

#Sets the names of the application for OTA  
APP_1_NAME=proj_cm33_s
APP_2_NAME=proj_cm33_ns
APP_3_NAME=proj_cm55
    
#Image version for Boot usecase
ifeq ($(IMG_TYPE),BOOT)
# JSON file genearted by bootloader personality 
COMBINE_SIGN_JSON?=./bsps/TARGET_$(TARGET)/config/GeneratedSource/boot_with_bldr.json
#Sets the version of the application for OTA    
APP_VERSION_MAJOR?=1
APP_VERSION_MINOR?=0
APP_VERSION_BUILD?=0
#Image version for update usecase
else ifeq ($(IMG_TYPE),UPDATE)

ifeq ($(UPDATE_TYPE),overwrite)
## Following 
COMBINE_SIGN_JSON?=./configs/update_with_epb_overwrite.json
else
$(error Invalid UPDATE_TYPE. This code example demonstartes only 'overwrite' update)
endif

#Sets the version of the application for OTA    
APP_VERSION_MAJOR?=1
APP_VERSION_MINOR?=1
APP_VERSION_BUILD?=0

else
$(error Invalid IMG_TYPE. Please set it to either BOOT or UPDATE)
endif

# Building ifx-mcuboot with ARM compiler requries some
# specific symbols. However, linking when ifx-mcuboot is 
# added as a library to an existing project,
# those symbols are not required. Excluding those symbols, 
#which are not needed for this application build
ifeq ($(TOOLCHAIN),ARM)
  DEFINES+=MCUBOOT_SKIP_CLEANUP_RAM=1
endif

# Ex:
#   CONFIG_DISPLAY = ROUND
#   or
#   CONFIG_DISPLAY = RECTANGLE_4_3_INCH
CONFIG_DISPLAY = ROUND

################################################################################
# Advanced Configuration
################################################################################

# Enable optional code that is ordinarily disabled by default.
#
# Available components depend on the specific targeted hardware and firmware
# in use. In general, if you have
#
#    COMPONENTS=foo bar
#
# ... then code in directories named COMPONENT_foo and COMPONENT_bar will be
# added to the build
#
#COMPONENTS+=GFXSS

# NOTE: Check the JSON file for the command parameters
#COMBINE_SIGN_JSON?=configs/boot_with_extended_boot.json
#COMBINE_SIGN_JSON?=./bsps/TARGET_$(TARGET)/config/GeneratedSource/boot_with_bldr.json
include ../common_app.mk
