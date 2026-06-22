################################################################################
# \file Makefile
# \version 1.0
#
# \brief
# Makefile for configuring the Cortex-M55 core project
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

include ../common.mk

################################################################################
# Basic Configuration
################################################################################


# Name of application (used to derive name of final linked file).
#
# If APPNAME is edited, ensure to update or regenerate launch
# configurations for your IDE.
APPNAME=proj_cm55

# If set to "true" or "1", display full command-lines when building.
VERBOSE=

# Set BT feature baudrate to 3M (same as Hello Sensor)
DEFINES+=CYBSP_BT_PLATFORM_CFG_BAUD_FEATURE=3000000

# Optionally enable app and Bluetooth protocol traces and route to BTSpy
ENABLE_SPY_TRACES = 0
ifeq ($(ENABLE_SPY_TRACES),1)
DEFINES+=ENABLE_BT_SPY_LOG DEBUG_UART_BAUDRATE=3000000
else
DEFINES+=ENABLE_AIROC_HCI_TRANSPORT_PRINTF=0
endif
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
#  NOTE: MTB_CTP_FT6146 is disabled on 20250925
#
COMPONENTS+=FREERTOS RTOS_AWARE APP_LOGGER LWIP MBEDTLS WCM SECURE_SOCKETS WCM WICED_BLE 

ifeq ($(CONFIG_DISPLAY), ROUND)
COMPONENTS += SMARTWATCH_ROUND_GUI
DEFINES += MTB_DISPLAY_CO5300 MTB_CTP_CST820
# Ignore unused 4.3-inch display and touch driver files from compilation
CY_IGNORE += $(SEARCH_display-dsi-waveshare-4-3-lcd)
CY_IGNORE += $(SEARCH_touch-ctp-ft5406)

else ifeq ($(CONFIG_DISPLAY), RECTANGLE_4_3_INCH)
COMPONENTS += SMARTWATCH_RECTANGLE_GUI
DEFINES += W4P3INCH_DISP MTB_CTP_CST820
# Ignore unused 1.43-inch display driver files from compilation
CY_IGNORE += $(SEARCH_display-amoled-co5300)
CY_IGNORE += $(SEARCH_touch-ctp-ft6146-m00)
endif

# Like COMPONENTS, but disable optional code that was enabled by default.
DISABLE_COMPONENTS=

SEARCH+=../components

CORE=CM55
CORE_NAME=CM55_0

# By default the build system automatically looks in the Makefile's directory
# tree for source code and builds it. The SOURCES variable can be used to
# manually add source code to the build process from a location not searched
# by default, or otherwise not found by the build system.
SOURCES+=\
../modules/button/button.c\
../modules/power/power.c\
../modules/tps628438/tps628438.c\
../modules/bq27426/bq27426.c\
../modules/bq27426/bq27426_at_commands.c\
../modules/bq27426/bq27426_dataflash_dump.c\
../modules/bq27426/bq27426_df_at_cmds.c\
../modules/bq25175/bq25175.c\
../modules/at_framework/at_core.c\
../modules/at_framework/at_platform.c\
../modules/at_framework/at_uart_task.c\
../modules/at_framework/at_input_control.c\
../modules/system/log_at_commands.c\
../modules/system/system_at_commands.c\
../modules/system/health_data_at_commands.c\
../modules/LSM6DS3TR_C/lsm6ds3tr_adapter.c\
../modules/LSM6DS3TR_C/lsm6ds3tr/driver/lsm6ds3tr-c_reg.c\
../modules/LSM6DS3TR_C/lsm6ds3tr/examples/lsm6ds3tr_c_hia.c\
../modules/log_control/log_control.c\
../modules/mmc5603nj/mmc5603nj.c\
../modules/bq25188/bq25188.c\
../modules/bq25188/bq25188_config.c\
../modules/bq25188/bq25188_at_commands.c\
../common/healthwatch_version.c\
../modules/user_data_storage/user_data_storage.c\
../modules/flash_manager/flash_manager.c\
source/health_data_writer_cm55.c\
source/step_history_reader_cm55.c\
../modules/sram_manager/sram_manager_cm55.c\
../modules/sram_manager/sram_data_storage_cm55.c\
../modules/sram_manager/sensor_data_reader_cm55.c\
../modules/ipc_shared/ipc_communication_cm55.c\
../modules/ipc_shared/core_data_exchange/core_data_exchange_cm55.c\
../modules/ipc_shared/ipc_watchdog_pipe_cm55.c\
../modules/watchdog/watchdog_control_cm55.c\
../modules/i2c_finder/i2c_finder.c\
../modules/clock/clock_cm55.c\
../modules/rram_shared/rram_shared_cm55.c\
../modules/audio/mic/ADC_handler.c \
../modules/audio/speaker/DAC_handler.c \
../modules/audio/wave.c \
../modules/wifi/wifi.c \
../modules/wifi/wifi_hardware.c \
../modules/wifi/common/cJSON.c \
../modules/wifi/common/hia_aes.c \
../modules/wifi/common/hia_base64.c \
../modules/wifi/common/hia_string.c \
../modules/wifi/common/hia_time.c \
../modules/wifi/common/hia_crc32.c \
../modules/wifi/network/scan_task.c \
../modules/wifi/network/wifi_task.c \
../modules/wifi/network/wifi_Provision.c \
../modules/wifi/mqtt/mqtt_task.c \
../modules/wifi/manager/wifi_manager.c \
../modules/wifi/manager/mqtt_manager.c \
../modules/wifi/mqtt/publisher_task.c \
../modules/wifi/mqtt/subscriber_task.c \
../modules/wifi/mqtt/mqtt_client_config.c \
../modules/wifi/mqtt/mqtt_app.c \
../modules/wifi/mqtt/mqtt_router.c \
../modules/wifi/service/wifi_service.c \
../modules/wifi/nv/hia_nv.c \
../modules/wifi/ota/ota_task.c \
../modules/wifi/ota/cy_ota_flash.c \
../modules/wifi/ota/hia_ota.c \
../modules/wifi/ota/hia_ota_report.c \
../modules/wifi/register/hia_register.c \
../modules/wifi/register/hia_activate.c \
../modules/wifi/psm/wifi_low_power.c \
../modules/wifi/aws/aws.c \
../modules/wifi/aws/aws_jobs.c \
../modules/motor_vibrator/motor_vibrator.c \
../modules/log_control/log_control.c\
../modules/bt/app_bt/app_bt_bonding.c\
../modules/bt/app_bt/app_bt_event_handler.c\
../modules/bt/app_bt/app_bt_gatt_handler.c\
../modules/bt/app_bt/app_bt_utils.c\
../modules/bt/app_bt/app_bt_hw_stubs.c\
GeneratedSource/cycfg_bt_settings.c\
GeneratedSource/cycfg_gap.c\
GeneratedSource/cycfg_gatt_db.c \
../modules/bt/bt.c  \
../modules/bt/service/device_info/device_info.c \
../modules/bt/service/health/health.c \
../modules/bt/service/wifi_prov/wifi_prov.c \
../modules/bt/bt_interface/bt_ui.c \
../modules/wifi/wifi_interface/wifi_ui.c \
../modules/wifi/wifi_interface/wifi_factory_reset.c \
../modules/wifi/common/demo.c \
../modules/wifi/mqtt/mqtt_report.c \
../modules/dwt_timestamp/dwt_timestamp_cm55.c
# Like SOURCES, but for include directories. Value should be paths to
# directories (without a leading -I).
INCLUDES+=\
../modules/button\
../modules/clock\
../modules/user_data_storage\
../modules/sram_manager\
../modules/ipc_shared\
../modules/ipc_shared/core_data_exchange\
../modules/watchdog\
$(SEARCH_core-lib)/include\
$(SEARCH_serial-memory)/include\
../bsps/TARGET_APP_KIT_PSE84_EVAL_EPC2/config/GeneratedSource\
../modules/power\
../modules/tps628438\
../modules/bq27426\
../modules/bq25175\
../modules/at_framework\
../modules/system\
../modules/LSM6DS3TR_C\
../modules/LSM6DS3TR_C/lsm6ds3tr/driver\
../modules/log_control\
../modules/mmc5603nj\
../modules/bq25188\
../common\
../modules/wifi/wifi_interface\
../modules/flash_manager\
../modules/dwt_timestamp\
../modules/i2c_finder\
../proj_cm55/include\
../modules/rram_shared\
../modules/audio \
../modules/audio/mic \
../modules/audio/speaker \
../modules/wifi \
../modules/wifi/common \
../modules/wifi/network \
../modules/wifi/mqtt \
../modules/wifi/manager \
../modules/wifi/service \
../modules/wifi/nv \
../modules/wifi/ota \
../modules/wifi/ota/configs \
../modules/wifi/register \
../modules/wifi/psm \
../modules/wifi/aws \
../modules/log_control \
../modules/motor_vibrator \
../modules/bt/app_bt\
GeneratedSource\
../bsps/TARGET_APP_KIT_PSE84_EVAL_EPC2/bluetooth \
../modules/bt \
../modules/bt/bt_interface \
../modules/bt/service/device_info \
../modules/bt/service/health \
../modules/bt/service/wifi_prov\
# Custom configuration of mbedtls library.
MBEDTLSFLAGS = MBEDTLS_USER_CONFIG_FILE='"configs/mbedtls_user_config.h"'
DEFINES+=$(MBEDTLSFLAGS) CYBSP_WIFI_CAPABLE  CY_RTOS_AWARE HAVE_SNPRINTF
DEFINES+=HTTP_DO_NOT_USE_CUSTOM_CONFIG
DEFINES+= ENABLE_SECURE_SOCKETS_LOGS ENABLE_MQTT_LOGS
DEFINES+=ENABLE_OTA_LOGS ENABLE_OTA_BOOTLOADER_ABSTRACTION_LOGS
DEFINES+=MQTT_TASK_DISABLE_AUTO_CONNECT=0
DEFINES+=MQTT_TASK_SKIP_WHEN_REGISTERED=1
DEFINES+=HIA_REGISTER_DISABLE_SWITCH_TO_REGISTERED_SERVER=1
# Default configuration of mbedtls library.
DEFINES+=MBEDTLS_CONFIG_FILE='"mbedtls/mbedtls_config.h"'
# PSA configuration of mbedtls library.
DEFINES+=MBEDTLS_PSA_CRYPTO_CONFIG_FILE='"configs/ifx_psa_crypto_config.h"'
ifeq ($(TOOLCHAIN),LLVM_ARM)
DEFINES+=CY_MQTT_EVENT_THREAD_STACK_SIZE=10*1024
endif
# Add additional defines to the build process (without a leading -D).
# Enable frames-per-second (fps) measurement by adding "USE_PERFORMANCE_MONITOR" 
# in the DEFINES.
DEFINES+=CY_RETARGET_IO_CONVERT_LF_TO_CRLF _BAREMETAL=0 MTB_HAL_DISABLE_WEAK_FUNC_IMPL APP_LOG_PRINT_EN
DEFINES+=LWIP_NETIF_HOSTNAME=1
# DEFINES+=USE_PERFORMANCE_MONITOR
# Ignore unused LVGL middleware files from compilation
CY_IGNORE += $(SEARCH_lvgl)/src/others/vg_lite_tvg $(SEARCH_lvgl)/src/libs/thorvg $(SEARCH_lvgl)/tests 
CY_IGNORE += $(SEARCH_lvgl)/draw/nxp $(SEARCH_lvgl)/draw/renesas $(SEARCH_lvgl)/examples 
#$(SEARCH_lvgl)/src/draw/vg_lite/lv_draw_vg_lite.c $(SEARCH_lvgl)/src/draw/vg_lite/lv_vg_lite_utils.c $(SEARCH_lvgl)/src/draw/vg_lite/lv_draw_vg_lite_img.c
CY_IGNORE += $(SEARCH_lvgl)/src/draw/sw/blend/helium $(SEARCH_lvgl)/src/core/lv_refr.c
CY_IGNORE += $(SEARCH_lvgl)/src/draw/sw/blend/neon


# Select softfp or hardfp floating point. Default is softfp.
VFP_SELECT+=

# Additional / custom C compiler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
CFLAGS+=
# Additional / custom C++ compiler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
CXXFLAGS+=

# Additional / custom assembler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
ASFLAGS+=

# Additional / custom linker flags.
LDFLAGS+= -Wl,--defsym=APP_MSP_STACK_SIZE=0x800

# Additional / custom libraries to link in to the application.
# Using actual filenames that were converted from .lib to .a
#LDLIBS+=../modules/PAH8316LS-IN/libpaw8001_ofn_v307009_11_m33_hard_gcc.a \
#        ../modules/PAH8316LS-IN/PXI_ALG/HRD/v5653/libpah8series_motion5653_4_m33_gcc_hard_o3.a \
#        ../modules/PAH8316LS-IN/PXI_ALG/SPO2/V587/libpxialg_spo2_v_587_18_m33_hard_o3_gcc.a \
#        ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/libpixart_rri_v3131_1_m33_hard_o3_gcc.a \

LDLIBS+=

# Path to the linker script to use (if empty, use the default linker script).
LINKER_SCRIPT=

# Custom pre-build commands to run.
PREBUILD=

# Custom post-build commands to run.
POSTBUILD=


################################################################################
# Paths
################################################################################

# Relative path to the project directory (default is the Makefile's directory).
#
# This controls where automatic source code discovery looks for code.
CY_APP_PATH=

# Relative path to the shared repo location.
#
# All .mtb files have the format, <URI>#<COMMIT>#<LOCATION>. If the <LOCATION> 
# field begins with $$ASSET_REPO$$, then the repo is deposited in the path 
# specified by the CY_GETLIBS_SHARED_PATH variable. The default location is one 
# directory level above the current app directory. This is used with 
# CY_GETLIBS_SHARED_NAME variable, which specifies the directory name.
CY_GETLIBS_SHARED_PATH=../..

# Directory name of the shared repo location.
#
CY_GETLIBS_SHARED_NAME=mtb_shared
################################################################################
# OTA Support
################################################################################
OTA_SUPPORT=1
CY_BOOTLOADER?=IFX_MCUBOOT
COMPONENTS+=$(CY_BOOTLOADER)
OTA_HTTP_SUPPORT=1
DEFINES+= OTA_SUPPORT=1 \
          APP_VERSION_MAJOR=$(APP_VERSION_MAJOR) \
          APP_VERSION_MINOR=$(APP_VERSION_MINOR) \
          APP_VERSION_BUILD=$(APP_VERSION_BUILD) \
          APP_1_NAME=$(APP_1_NAME) \
          APP_2_NAME=$(APP_2_NAME) \
          APP_3_NAME=$(APP_3_NAME)

ifneq ($(MAKECMDGOALS),get_app_info)
    OTA_UPDATE_MK := $(wildcard $(CY_GETLIBS_SHARED_PATH)/$(CY_GETLIBS_SHARED_NAME)/ota-update/*/makefiles/ota_update.mk)
    include $(OTA_UPDATE_MK)
endif

OTA_PLATFORM?=PSE84
XIP_MODE?=XIP

ifneq ($(MAKECMDGOALS),get_app_info)
    ifneq ($(MAKECMDGOALS),eclipse)
        OTA_BOOTLOADER_ABSTRACTION_DIRS := $(wildcard $(CY_GETLIBS_SHARED_PATH)/$(CY_GETLIBS_SHARED_NAME)/ota-bootloader-abstraction/*/makefiles/mcuboot/ifx_mcuboot_support.mk)
        include $(OTA_BOOTLOADER_ABSTRACTION_DIRS)
    endif
endif

# Map IFX MCUBOOT image count to generic macro used by some sources
DEFINES+=MCUBOOT_IMAGE_NUMBER=$(CY_IFX_MCUBOOT_IMAGE_NUMBER)
include $(CY_TOOLS_DIR)/make/start.mk
