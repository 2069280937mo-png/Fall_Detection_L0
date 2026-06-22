################################################################################
# \file Makefile
# \version 1.0
#
# \brief
# Makefile for configuring the Cortex-M33 core project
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
APPNAME=proj_cm33_ns

# If set to "true" or "1", display full command-lines when building.
VERBOSE=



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
COMPONENTS+= FREERTOS RTOS_AWARE

# Like COMPONENTS, but disable optional code that was enabled by default.
DISABLE_COMPONENTS=

CORE=CM33
CORE_NAME=CM33_0

# By default the build system automatically looks in the Makefile's directory
# tree for source code and builds it. The SOURCES variable can be used to
# manually add source code to the build process from a location not searched
# by default, or otherwise not found by the build system.
SOURCES+=\
    ../modules/sram_manager/sram_manager_cm33ns.c \
    ../modules/sram_manager/sram_data_storage_cm33ns.c \
    ../modules/sram_manager/sensor_data_writer_cm33ns.c \
    ../common/healthwatch_version.c\
    ../modules/log_control/log_control.c\
    ../modules/log_control_cm33ns/log_control_cm33ns.c\
    ../modules/watchdog/watchdog.c\
    ../modules/watchdog/ipc_watchdog.c\
    ../modules/watchdog/watchdog_control_cm33ns.c\
    source/watchdog_app_cm33ns.c\
    ../modules/LSM6DS3TR_C/lsm6ds3tr_adapter.c \
    ../modules/LSM6DS3TR_C/lsm6ds3tr_step_counter.c \
    ../modules/LSM6DS3TR_C/lsm6ds3tr/examples/lsm6ds3tr_c_hia.c \
    ../modules/LSM6DS3TR_C/lsm6ds3tr/driver/lsm6ds3tr-c_reg.c \
    ../modules/i2c_finder_cm33ns/i2c_finder_cm33ns.c \
    source/lsm6ds3tr_app_cm33ns.c \
    source/i2c_controller_cm33ns.c \
    source/i2c_finder_app_cm33ns.c \
    ../modules/rram_shared/rram_shared_cm33.c \
    ../modules/ipc_shared/ipc_communication_cm33ns.c \
    ../modules/ipc_shared/core_data_exchange/core_data_exchange_cm33ns.c \
    ../modules/ipc_shared/ipc_watchdog_pipe_cm33ns.c \
    source/uart_clock_sync_cm33ns.c \
    source/clock_monitor_cm33ns.c \
    source/health_data_flash_cm33ns.c \
    ../modules/user_data_storage/user_data_storage.c \
    ../modules/flash_manager/flash_manager.c \
    ../modules/dwt_timestamp/dwt_timestamp_cm33ns.c \
    source/fall_algorithm_app_cm33ns.c \
    ../modules/fall-algorithm-features/src/fall_pipeline.c \
    ../modules/fall-algorithm-features/src/Gate.c \
    ../modules/fall-algorithm-features/src/Model.c \
    ../modules/fall-algorithm-features/src/Movement.c \
    ../modules/fall-algorithm-features/src/Snapshot.c \
	../modules/fall-algorithm-features/MasterFeature/Model/model.c \
# Like SOURCES, but for include directories. Value should be paths to
# directories (without a leading -I).
INCLUDES+= ../modules/PAH8316LS-IN \
    ../modules/PAH8316LS-IN/pah \
    ../modules/PAH8316LS-IN/pah_sensor \
    ../modules/PAH8316LS-IN/pah831x_factory_20251013 \
    ../modules/PAH8316LS-IN/PXI_ALG \
    ../modules/PAH8316LS-IN/PXI_ALG/HRD/v5653 \
    ../modules/PAH8316LS-IN/PXI_ALG/RAW_PPG \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131 \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3132 \
    ../modules/PAH8316LS-IN/PXI_ALG/SHRD/V307009 \
    ../modules/PAH8316LS-IN/PXI_ALG/SPO2/V587 \
    ../modules/PAH8316LS-IN/alg_lib/hrd \
    ../modules/PAH8316LS-IN/alg_test/hrd \
    ../modules/PAH8316LS-IN/alg_log_control \
    ../modules/clock \
    ../modules/ipc_shared\
    ../modules/ipc_shared/core_data_exchange\
    ../modules/watchdog\
    include\
    ../modules/LSM6DS3TR_C\
    ../modules/LSM6DS3TR_C/lsm6ds3tr/driver \
    ../modules/LSM6DS3TR_C/lsm6ds3tr/examples \
    ../modules/i2c_finder_cm33ns \
    ../modules/sram_manager \
    ../modules/rram_shared \
    ../modules/clock \
    ../modules/log_control \
    ../modules/log_control_cm33ns \
    ../modules/gpio_shared_irq \
    ../modules/user_data_storage \
    ../modules/flash_manager \
    ../modules/dwt_timestamp \
    ../modules/fall-algorithm-features/include \
    ../modules/fall-algorithm-features/MasterFeature/Model \
# Add additional defines to the build process (without a leading -D).
DEFINES+= CY_RETARGET_IO_CONVERT_LF_TO_CRLF CY_RTOS_AWARE HAVE_SNPRINTF


# Select softfp or hardfp floating point. Default is softfp.
# Modified for fall detection algorithm: enable hardware FPU
VFP_SELECT=hardfp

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
# directory level above the current app directory.
# This is used with CY_GETLIBS_SHARED_NAME variable, which specifies the 
# directory name.
CY_GETLIBS_SHARED_PATH=../..

# Directory name of the shared repo location.
#
CY_GETLIBS_SHARED_NAME=mtb_shared

################################################################################
# PPG Sensor Support (已启用)
################################################################################
# PPG 传感器已启用，使用新的 CM33NS 兼容库 (softfp)

# PPG 源文件
SOURCES+= \
    source/ppg_app_cm33ns.c \
    ../modules/PAH8316LS-IN/pah831x_drv.c \
    ../modules/PAH8316LS-IN/ppg_i2c_adapter.c \
    ../modules/PAH8316LS-IN/ppg.c \
    ../modules/PAH8316LS-IN/pah_sensor/pah831x.c \
    ../modules/PAH8316LS-IN/pah_sensor/pah831x_main.c \
    ../modules/PAH8316LS-IN/pah_sensor/pah831x_comm.c \
    ../modules/PAH8316LS-IN/pah831x_interrupt.c \
    ../modules/PAH8316LS-IN/pah831x_factory_20251013/pah831x_factory_test_v4.c \
    ../modules/PAH8316LS-IN/PXI_ALG/HRD/v5653/pah_hrd_alg.c \
    ../modules/PAH8316LS-IN/PXI_ALG/RAW_PPG/pah_ppg_raw.c \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/pah_hrv_alg.c \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/pah_RR_alg_V30x.c \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/pah_RRI_alg.c \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/pah_stress_alg.c \
    ../modules/PAH8316LS-IN/PXI_ALG/SHRD/V307009/pah_shrd_alg.c \
    ../modules/PAH8316LS-IN/PXI_ALG/SPO2/V587/pah_spo2_alg.c \
    ../modules/gpio_shared_irq/gpio_shared_irq.c \
    ../modules/PAH8316LS-IN/alg_test/hrd/ppg_alg_test_hrd.c \
    ../modules/PAH8316LS-IN/alg_log_control/alg_log_control.c \
    ../modules/clock/clock_cm33ns.c

# PPG 算法库 (CM33NS hardfp 版本)
# 注意: 版本号与原先 softfp 不完全一致，需编译验证兼容性
LDLIBS+= \
    ../modules/PAH8316LS-IN/alg_lib/hrd/V307009_11/libpaw8001_ofn_v307009_11_m33_hard_gcc.a \
    ../modules/PAH8316LS-IN/PXI_ALG/HRD/v5653/libpah8series_motion5653_4_m33_gcc_hard_o3.a \
    ../modules/PAH8316LS-IN/PXI_ALG/SPO2/V587/libpxialg_spo2_v_587_18_m33_hard_o3_gcc.a \
    ../modules/PAH8316LS-IN/PXI_ALG/RR_HRV_STRESS_RRI/V3131/libpixart_rri_v3131_1_m33_hard_o3_gcc.a


include $(CY_TOOLS_DIR)/make/start.mk

