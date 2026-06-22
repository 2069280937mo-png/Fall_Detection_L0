/**
 * Copyright (c) 2022 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/
#include "pah831x.h"

#include "pah_util.h"

#include "pah831x_comm.h"
#include "log_control.h"

//============================================================================
// Macro
//============================================================================

#include "FreeRTOS.h"
#include "task.h"
#define DELAY_MS(ms)    vTaskDelay(pdMS_TO_TICKS(ms))
    
#define UINT32_FROM_UINT8(data0, data1, data2, data3)   ((uint32_t)((data0 << 0) | (data1 << 8) | (data2 << 16) | (data3 << 24)))
#define UINT16_FROM_UINT8(data0, data1)                 ((uint16_t)((data0 << 0) | (data1 << 8)))

//============================================================================
// Definition
//============================================================================
#define RESET_DELAY_MS (1) // 0.5+
#define POWER_DOWN_DELAY_MS (3) // 2+
#define POWER_UP_DELAY_MS (15) // 11+
#define UPDATE_FLAG_DELAY_MS (1)

typedef enum
{
    PAH831X_PPG_CH__A,
    PAH831X_PPG_CH__B,
    PAH831X_PPG_CH__C,
    PAH831X_PPG_CH__D,
    PAH831X_PPG_CH__E,
    PAH831X_PPG_CH__F,
    PAH831X_PPG_CH__T,

    PAH831X_PPG_CH__NUM,
} pah831x_ppg_ch;

typedef enum
{
    PAH831X_REG__B0_0X03,
    PAH831X_REG__B0_0X04,
    PAH831X_REG__B0_0X12,
    PAH831X_REG__B0_0X13,
    PAH831X_REG__B0_0X14,
    PAH831X_REG__B0_0X15,
    PAH831X_REG__B0_0X16,
    PAH831X_REG__B0_0X1B,
    PAH831X_REG__B0_0X24,
    PAH831X_REG__B0_0X25,
    PAH831X_REG__B0_0X27,
    PAH831X_REG__B0_0X28,
    PAH831X_REG__B0_0X50,
    PAH831X_REG__B0_0X51,
    PAH831X_REG__B0_0X52,
    PAH831X_REG__B0_0X53,
    PAH831X_REG__B0_0X56,
    PAH831X_REG__B0_0X68,
    PAH831X_REG__B0_0X6D,
    PAH831X_REG__B0_0X6E,
    PAH831X_REG__B0_0X70,
    PAH831X_REG__B0_0X71,
    PAH831X_REG__B1_0X06,
    PAH831X_REG__B1_0X1A,
    PAH831X_REG__B1_0X26,
    PAH831X_REG__B4_0X00,
    PAH831X_REG__B4_0X01,
    PAH831X_REG__B4_0X03,
    PAH831X_REG__B4_0X04,
    PAH831X_REG__B4_0X06,
    PAH831X_REG__B4_0X07,
    PAH831X_REG__B4_0X09,
    PAH831X_REG__B4_0X0A,
    PAH831X_REG__B4_0X0C,
    PAH831X_REG__B4_0X0D,
    PAH831X_REG__B4_0X0F,
    PAH831X_REG__B4_0X10,
    PAH831X_REG__B4_0X12,
    PAH831X_REG__B4_0X16,
    PAH831X_REG__B4_0X17,
    PAH831X_REG__B4_0X19,
    PAH831X_REG__B4_0X1A,
    PAH831X_REG__B4_0X1C,
    PAH831X_REG__B4_0X1D,
    PAH831X_REG__B4_0X1F,
    PAH831X_REG__B4_0X20,
    PAH831X_REG__B4_0X22,
    PAH831X_REG__B4_0X23,
    PAH831X_REG__B4_0X25,
    PAH831X_REG__B4_0X26,
    PAH831X_REG__B4_0X28,

    PAH831X_REG__NUM,
} pah831x_reg;

typedef struct
{
    uint8_t values[PAH831X_REG__NUM];
    bool has_values[PAH831X_REG__NUM];
    bool values_has_changed[PAH831X_REG__NUM];
} pah831x_regs;

typedef struct
{
    uint8_t bank;
    uint8_t addr;
} pah831x_reg_info;

static const pah831x_reg_info REG_LOOKUP_TABLE[PAH831X_REG__NUM] =
{
    [PAH831X_REG__B0_0X03] = { .bank = 0, .addr = PAH831X_B0__REPORT_PERIOD_1__ADDR },
    [PAH831X_REG__B0_0X04] = { .bank = 0, .addr = PAH831X_B0__REPORT_PERIOD_2__ADDR },
    [PAH831X_REG__B0_0X12] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_A__ADDR },
    [PAH831X_REG__B0_0X13] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_B__ADDR },
    [PAH831X_REG__B0_0X14] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_C__ADDR },
    [PAH831X_REG__B0_0X15] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_D__ADDR },
    [PAH831X_REG__B0_0X16] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_T__ADDR },
    [PAH831X_REG__B0_0X1B] = { .bank = 0, .addr = PAH831X_B0__CH_ENH_1__ADDR },
    [PAH831X_REG__B0_0X24] = { .bank = 0, .addr = PAH831X_B0__REPORT_DIVIDER_T_1__ADDR },
    [PAH831X_REG__B0_0X25] = { .bank = 0, .addr = PAH831X_B0__REPORT_DIVIDER_T_2__ADDR },
    [PAH831X_REG__B0_0X27] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_ECG_1__ADDR },
    [PAH831X_REG__B0_0X28] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_ECG_2__ADDR },
    [PAH831X_REG__B0_0X50] = { .bank = 0, .addr = PAH831X_B0__PPG_A__ADDR },
    [PAH831X_REG__B0_0X51] = { .bank = 0, .addr = PAH831X_B0__PPG_B__ADDR },
    [PAH831X_REG__B0_0X52] = { .bank = 0, .addr = PAH831X_B0__PPG_C__ADDR },
    [PAH831X_REG__B0_0X53] = { .bank = 0, .addr = PAH831X_B0__PPG_D__ADDR },
    [PAH831X_REG__B0_0X56] = { .bank = 0, .addr = PAH831X_B0__DECIMATION_NUM__ADDR },
    [PAH831X_REG__B0_0X68] = { .bank = 0, .addr = PAH831X_B0__CH_ENH_2__ADDR },
    [PAH831X_REG__B0_0X6D] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_E__ADDR },
    [PAH831X_REG__B0_0X6E] = { .bank = 0, .addr = PAH831X_B0__FRAME_NUM_F__ADDR },
    [PAH831X_REG__B0_0X70] = { .bank = 0, .addr = PAH831X_B0__PPG_E__ADDR },
    [PAH831X_REG__B0_0X71] = { .bank = 0, .addr = PAH831X_B0__PPG_F__ADDR },
    [PAH831X_REG__B1_0X06] = { .bank = 1, .addr = PAH831X_B1__ECG_POLAR_FLIP_ENH__ADDR },
    [PAH831X_REG__B1_0X1A] = { .bank = 1, .addr = PAH831X_B1__PPG_IP_STL__ADDR },
    [PAH831X_REG__B1_0X26] = { .bank = 1, .addr = PAH831X_B1__ECG_FE_INA_GAIN__ADDR },
    [PAH831X_REG__B4_0X00] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_A_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X01] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_A_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X03] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_B_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X04] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_B_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X06] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_C_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X07] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_C_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X09] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_D_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X0A] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_D_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X0C] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_E_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X0D] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_E_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X0F] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_F_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X10] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_F_LEDDAC_1_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X12] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_T_LEDDAC_1__ADDR },
    [PAH831X_REG__B4_0X16] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_A_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X17] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_A_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X19] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_B_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X1A] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_B_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X1C] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_C_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X1D] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_C_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X1F] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_D_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X20] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_D_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X22] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_E_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X23] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_E_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X25] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_F_LEDDAC_2__ADDR },
    [PAH831X_REG__B4_0X26] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_F_LEDDAC_2_CH_SEL__ADDR },
    [PAH831X_REG__B4_0X28] = { .bank = 4, .addr = PAH831X_B4__PPG_CH_T_LEDDAC_2__ADDR },
};

static const pah831x_reg PPG_LED_REG_LOOKUP_TABLE[PAH831X_CH__PPG_NUM] = {
    PAH831X_REG__B4_0X01, // PAH831X_CH__PPG_A1
    PAH831X_REG__B4_0X17, // PAH831X_CH__PPG_A2
    PAH831X_REG__B4_0X04, // PAH831X_CH__PPG_B1
    PAH831X_REG__B4_0X1A, // PAH831X_CH__PPG_B2
    PAH831X_REG__B4_0X07, // PAH831X_CH__PPG_C1
    PAH831X_REG__B4_0X1D, // PAH831X_CH__PPG_C2
    PAH831X_REG__B4_0X0A, // PAH831X_CH__PPG_D1
    PAH831X_REG__B4_0X20, // PAH831X_CH__PPG_D2
    PAH831X_REG__B4_0X0D, // PAH831X_CH__PPG_E1
    PAH831X_REG__B4_0X23, // PAH831X_CH__PPG_E2
    PAH831X_REG__B4_0X10, // PAH831X_CH__PPG_F1
    PAH831X_REG__B4_0X26, // PAH831X_CH__PPG_F2
};

#define PPG_LEDDAC_REG__NUM (14)
static const pah831x_reg PPG_LEDDAC_REG_LOOKUP_TABLE[PPG_LEDDAC_REG__NUM] = {
    PAH831X_REG__B4_0X00,
    PAH831X_REG__B4_0X03,
    PAH831X_REG__B4_0X06,
    PAH831X_REG__B4_0X09,
    PAH831X_REG__B4_0X0C,
    PAH831X_REG__B4_0X0F,
    PAH831X_REG__B4_0X12,
    PAH831X_REG__B4_0X16,
    PAH831X_REG__B4_0X19,
    PAH831X_REG__B4_0X1C,
    PAH831X_REG__B4_0X1F,
    PAH831X_REG__B4_0X22,
    PAH831X_REG__B4_0X25,
    PAH831X_REG__B4_0X28,
};

//============================================================================
// Private function
//============================================================================
static void reset_state(pah831x *state);

static pah_ret read_product_id(pah_plat *plat, uint16_t *product_id);
static pah_ret read_ppg_leddac_regs(pah_plat *plat, uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM]);
static pah_ret read_int_flag(pah_plat *plat, pah831x_int_flag *int_flag);
static pah_ret read_touch_flag(pah_plat *plat, bool *touch_flag);
static pah_ret read_touch_value(pah_plat *plat, uint16_t *touch_value);
static pah_ret read_fifo_data_count(pah_plat *plat, uint16_t *fifo_data_count);
static pah_ret read_fifo(pah_plat *plat, uint8_t *buffer, size_t read_size);
static pah_ret read_fifo_ex(pah_plat *plat, uint8_t *buffer, size_t buffer_size, uint16_t data_count, size_t sample_size, pah831x_read_fifo_cb read_fifo_cb, void *user_data);

static pah_ret write_reg_arr(pah_plat *plat, const pah_reg_arr *reg_arr);
static pah_ret write_reg_array(pah_plat *plat, const uint8_t reg_array[][2], size_t length);
static pah_ret write_fifo_watermark(pah_plat *plat, uint16_t fifo_watermark);
static pah_ret write_ppg_led(pah_plat *plat, uint8_t ppg_led[PAH831X_CH__PPG_NUM]);

static pah_ret set_soft_reset(pah_plat *plat);
static pah_ret set_power_off(pah_plat *plat);
static pah_ret set_power_down(pah_plat *plat);
static pah_ret set_update_flag(pah_plat *plat);
static pah_ret enable_report_start_timer(pah_plat *plat);
static pah_ret enable_fifo_clk(pah_plat *plat);
static pah_ret disable_fifo_clk(pah_plat *plat);
static pah_ret enable_read_fifo(pah_plat *plat);
static pah_ret disable_read_fifo(pah_plat *plat);
static pah_ret clear_int_flag(pah_plat *plat);

static pah_ret comm_write(/*pah_plat *plat,*/ uint8_t addr, uint8_t data);
static pah_ret comm_read(/*pah_plat *plat,*/ uint8_t addr, uint8_t *data, size_t read_size);

static bool regs_contains_report_period(const pah831x_regs *regs);
static bool regs_contains_ch_enh(const pah831x_regs *regs);
static pah831x_verify_reg_arr_ret verify_regs_ppg_frame_period(const pah831x_regs *regs, float ppg_sample_rate, float ecg_sample_rate, uint16_t *frame_period, uint16_t *max_frame_period);

static uint16_t determine_sample_data_count(const pah831x_ppg *ppg, const pah831x_ecg *ecg, uint16_t *ppg_sample_data_count, uint16_t *ecg_sample_data_count);
static bool ppg_is_enabled(const pah831x_ppg *ppg);
static bool ecg_is_enabled(const pah831x_ecg *ecg);

static void extract_regs(const pah_reg_arr *reg_arr, pah831x_regs *regs);
static void set_regs_merge_ch_enh(pah831x_regs *regs, const pah_reg_arr *reg_arr);
static void set_ppg_leddac_reg_cal(pah831x_regs *regs, uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM]);
static void set_regs_turn_off_ppg_led(pah831x_regs *regs);
static void set_regs_enable_ecg_write_fifo(pah831x_regs *regs);
static void set_regs_enable_ecg_polar_switch(pah831x_regs *regs);
static void set_regs_ppg_decimation_num(pah831x_regs *regs, uint8_t decimation_num);
static void set_regs_ch_t_report_divider(pah831x_regs *regs, uint16_t value);
static pah_ret write_changed_regs(pah_plat *plat, const pah831x_regs *regs);
static uint16_t extract_ecg_frame_num(const pah831x_regs *regs);
static uint8_t extract_ecg_gain(const pah831x_regs *regs);
static void extract_ppg_ch_enh(const pah831x_regs *regs, bool ppg_ch_enh[PAH831X_PPG_CH__NUM]);
static uint8_t extract_ppg_ch_num(const pah831x_regs *regs);
static void extract_ppg_ch_write_fifo(const pah831x_regs *regs, bool ppg_ch_write_fifo[PAH831X_CH__PPG_NUM]);
static void extract_ppg_led(const pah831x_regs *regs, uint8_t ppg_led[PAH831X_CH__PPG_NUM]);
static bool extract_ecg_ch_enabled(const pah831x_regs *regs);
float extract_ppg_sample_rate(const pah831x_regs *regs);
float extract_ecg_sample_rate(const pah831x_regs *regs);
static uint32_t extract_report_period(const pah831x_regs *regs);
static uint8_t extract_decimation_num(const  pah831x_regs *regs);
static pah831x_ch extract_ch(const uint8_t *fifo, uint16_t data_index);
static uint8_t extract_ch_tag(const uint8_t *fifo, uint16_t data_index);

static void select_watermarks(float ppg_sample_rate, uint8_t ppg_ch_num, float ecg_sample_rate, uint32_t batch_period, uint16_t *ppg_watermark, uint16_t *ecg_watermark, uint16_t *fifo_watermark);

static float calculate_sample_rate(uint32_t report_period, uint8_t decimation_num);
static uint16_t calculate_ecg_watermark_factor(float ppg_sample_rate, float ecg_sample_rate);
static uint8_t calculate_decimation_num(float sample_rate, uint32_t report_period);
static bool calculate_ppg_frame_period(const pah831x_regs *regs, uint16_t *ppg_frame_period);
static uint16_t calculate_ppg_ch_frame_period(uint8_t frame_num, uint8_t ppg_ip_stl);
static float sample_rate_to_sample_period(float sample_rate);
static bool ecg_is_divisible_by_ppg(float ppg_sample_rate, float ecg_sample_rate);

static int32_t cvt24bit(uint32_t val);

//============================================================================
// Public function
//============================================================================
uint16_t pah831x_default_i2c_slave_addr(void)
{
    return PAH831X_DEFAULT_I2C_SLAVE_ADDR;
}

#include "pah831x_comm.h"  // 添加头文件以使用pah_set_plat_ptr

void pah831x_init(pah831x *state, const pah_plat *plat, const pah831x_init_reg_setting *init_reg_setting)
{
    PPG_INIT_DEBUG("[PAH831X-DEBUG] Beginning pah831x_init\r\n");

    memset(state, 0, sizeof(*state));
    PPG_INIT_DEBUG("[PAH831X-DEBUG] State structure cleared\r\n");

    state->plat = *plat;
    PPG_INIT_DEBUG("[PAH831X-DEBUG] Platform interface assigned\r\n");

    // 设置全局平台接口指针，供pah831x_comm.c使用
    PPG_INIT_DEBUG("[PAH831X-DEBUG] About to call pah_set_plat_ptr\r\n");
    pah_plat* plat_ptr = (pah_plat*)plat;
    pah_set_plat_ptr(plat_ptr);
    
    // 验证指针是否真正设置成功
    pah_plat* check_ptr = pah831x_get_plat_ptr();
    if (check_ptr != NULL) {
        PPG_INIT_DEBUG("[PAH831X-DEBUG] Platform pointer stored in g_pah_plat=0x%p\r\n", check_ptr);
        PPG_INIT_DEBUG("[PAH831X-DEBUG] Platform interface address: comm.write=0x%p, comm.read=0x%p\r\n",
               check_ptr->comm.write, check_ptr->comm.read);
        PPG_INIT_DEBUG("[PAH831X-DEBUG] Platform pointer set successfully\r\n");
    } else {
        PPG_INIT_DEBUG("[PAH831X-DEBUG] Error: Platform pointer was not set correctly\r\n");
    }

    state->setting.init_reg_setting = *init_reg_setting;
    PPG_INIT_DEBUG("[PAH831X-DEBUG] Initialization register settings assigned\r\n");

    state->setting.batch_period_ms = PAH831X_DEFAULT_BATCH_PERIOD_MS;
    PPG_INIT_DEBUG("[PAH831X-DEBUG] Batch period set, pah831x_init completed\r\n");
}

void pah831x_deinit(pah831x *state)
{
    pah_plat *plat = &state->plat;

    write_reg_arr(plat, &state->setting.init_reg_setting.deinit);

    pah831x_power_off(state);
}



void pah831x_set_ppg_led_on(pah831x *state, pah831x_ppg_led_on ppg_led_on)
{
    state->setting.ppg_led_on = ppg_led_on;
}

void pah831x_set_batch_period(pah831x *state, uint32_t batch_period_ms)
{
    state->setting.batch_period_ms = batch_period_ms;
}

void pah831x_set_ecg_polar_switch(pah831x *state, bool enable_ecg_polar_switch)
{
    state->setting.enable_ecg_polar_switch = enable_ecg_polar_switch;
}

pah_ret pah831x_soft_reset(pah831x *state)
{
    pah_ret ret;
    pah_plat *plat = &state->plat;

    ret = set_soft_reset(plat);
    PAH_CHECK_RET(ret);
    reset_state(state);

    return PAH_RET_SUCCESS;
}

pah_ret pah831x_power_off(pah831x *state)
{
    pah_ret ret;
    pah_plat *plat = &state->plat;

    ret = set_power_off(plat);
    PAH_CHECK_RET(ret);
    reset_state(state);

    return PAH_RET_SUCCESS;
}

/**
 * @brief 启动PAH831X传感器
 *
 * 该函数负责启动PAH831X传感器，配置PPG和ECG参数，写入寄存器设置并开始数据采集
 *
 * @param state 指向PAH831X状态结构体的指针
 * @param reg_arr 指向自定义寄存器配置数组的指针，如果为NULL则使用默认配置
 * @return pah_ret 返回操作结果状态
 */
pah_ret pah831x_start(pah831x *state, const pah_reg_arr *reg_arr)
{
    PPG_START_DEBUG("[PAH831X-START-DEBUG] Beginning pah831x_start\r\n");
    pah_ret ret;
    // 获取平台接口指针，用于底层通信
    pah_plat *plat = &state->plat;
    // 定义寄存器结构体，用于存储要写入传感器的寄存器值
    pah831x_regs regs;
    // 定义PPG配置结构体，存储PPG传感器的相关参数
    pah831x_ppg ppg;
    // 定义ECG配置结构体，存储ECG传感器的相关参数
    pah831x_ecg ecg;
    // FIFO水印值，用于控制数据中断触发的阈值
    uint16_t fifo_watermark = 0;
    // 存储PPG LED DAC寄存器值的数组，用于LED电流校准
    uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM];

    PPG_START_DEBUG("[PAH831X-START-DEBUG] Initializing variables\r\n");
    // 清零所有配置结构体，确保初始状态一致
    memset(&regs, 0, sizeof(regs));
    memset(&ppg, 0, sizeof(ppg));
    memset(&ecg, 0, sizeof(ecg));

    PPG_START_DEBUG("[PAH831X-START-DEBUG] Extracting initial registers\r\n");
    // 从状态结构体中提取初始化寄存器设置
    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    // 如果提供了自定义寄存器设置，则提取并应用到regs结构体中
    if (reg_arr)
    {
        PPG_START_DEBUG("[PAH831X-START-DEBUG] Extracting custom registers\r\n");
        extract_regs(reg_arr, &regs);
    }

    // 从寄存器配置中提取PPG相关参数
    ppg.sample_rate = extract_ppg_sample_rate(&regs);  // 提取PPG采样率
    ppg.ch_num = extract_ppg_ch_num(&regs);            // 提取PPG通道数
    PPG_START_DEBUG("[PAH831X-START-DEBUG] PPG: sample_rate=%d, ch_num=%d\r\n", ppg.sample_rate, ppg.ch_num);

    // 从寄存器配置中提取ECG相关参数
    ecg.sample_rate = extract_ecg_sample_rate(&regs);    // 提取ECG采样率
    ecg.enabled = extract_ecg_ch_enabled(&regs);         // 提取ECG是否启用
    ecg.frame_num = extract_ecg_frame_num(&regs);        // 提取ECG帧数
    ecg.gain = extract_ecg_gain(&regs);                  // 提取ECG增益值
    PPG_START_DEBUG("[PAH831X-START-DEBUG] ECG: enabled=%d, sample_rate=%d\r\n", ecg.enabled, ecg.sample_rate);

    // 处理延迟LED开启模式：如果配置为延迟开启且PPG已启用，则先关闭LED并记录状态
    if (state->setting.ppg_led_on == PAH831X_PPG_LED_ON_DEFERRED && ppg_is_enabled(&ppg))
    {
        PPG_START_DEBUG("[PAH831X-START-DEBUG] Handling deferred LED settings\r\n");
        extract_ppg_led(&regs, state->ppg_led);       // 提取PPG LED设置
        set_regs_turn_off_ppg_led(&regs);             // 设置寄存器关闭PPG LED
        state->is_ppg_led_on = false;                 // 记录LED当前状态为关闭
    }

    // 如果启用ECG极性切换功能且ECG已启用，则设置相应的寄存器
    if (state->setting.enable_ecg_polar_switch && ecg_is_enabled(&ecg))
    {
        LOG_DEBUG("PAH831X-START-DEBUG: Enabling ECG polar switch\r\n");
        set_regs_enable_ecg_polar_switch(&regs);      // 启用ECG极性切换功能
    }

    // 对传感器执行软复位，确保传感器处于已知的初始状态
    LOG_DEBUG("PAH831X-START-DEBUG: Setting soft reset\r\n");
    ret = set_soft_reset(plat);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Soft reset failed, ret=%d\r\n", ret);
        return ret;
    }
    reset_state(state);                               // 重置内部状态变量

    // 读取PPG LED DAC寄存器值，用于后续的LED电流校准
    LOG_DEBUG("PAH831X-START-DEBUG: Reading PPG LEDDAC registers\r\n");
    ret = read_ppg_leddac_regs(plat, ppg_leddac_regs);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Reading LEDDAC regs failed, ret=%d\r\n", ret);
        return ret;
    }
    // 根据读取到的LED DAC值设置校准寄存器
    set_ppg_leddac_reg_cal(&regs, ppg_leddac_regs);

    // 写入初始化寄存器设置，配置传感器的基本参数
    LOG_DEBUG("PAH831X-START-DEBUG: Writing initial register settings\r\n");
    ret = write_reg_arr(plat, &state->setting.init_reg_setting.init);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Writing init regs failed, ret=%d\r\n", ret);
        return ret;
    }

    // 写入初始化校准寄存器设置，完成传感器的校准
    ret = write_reg_arr(plat, &state->setting.init_reg_setting.init_cal_1);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Writing init cal 1 regs failed, ret=%d\r\n", ret);
        return ret;
    }

    // 如果提供了自定义寄存器配置，则写入这些设置
    if (reg_arr)
    {
        LOG_DEBUG("PAH831X-START-DEBUG: Writing custom register settings\r\n");
        ret = write_reg_arr(plat, reg_arr);
        if (ret != PAH_RET_SUCCESS) {
            LOG_ERROR("PAH831X-START-DEBUG: Writing custom regs failed, ret=%d\r\n", ret);
            return ret;
        }
    }

    // 如果PPG或ECG功能已启用，则配置FIFO水印以设置数据中断阈值
    if (ppg_is_enabled(&ppg) || ecg_is_enabled(&ecg))
    {
        LOG_DEBUG("PAH831X-START-DEBUG: Configuring FIFO watermark\r\n");
        // 根据采样率、通道数和批处理周期选择合适的FIFO水印值
        select_watermarks(ppg.sample_rate, ppg.ch_num, ecg.sample_rate, state->setting.batch_period_ms, &ppg.watermark, &ecg.watermark, &fifo_watermark);
        ret = write_fifo_watermark(plat, fifo_watermark);  // 写入FIFO水印寄存器
        if (ret != PAH_RET_SUCCESS) {
            LOG_ERROR("PAH831X-START-DEBUG: Writing FIFO watermark failed, ret=%d\r\n", ret);
            return ret;
        }
    }

    // 写入所有修改后的寄存器值到传感器
    LOG_DEBUG("PAH831X-START-DEBUG: Writing changed registers\r\n");
    ret = write_changed_regs(plat, &regs);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Writing changed regs failed, ret=%d\r\n", ret);
        return ret;
    }

    // 设置更新标志，通知传感器应用新的配置
    LOG_DEBUG("PAH831X-START-DEBUG: Setting update flag\r\n");
    ret = set_update_flag(plat);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Setting update flag failed, ret=%d\r\n", ret);
        return ret;
    }
    DELAY_MS(UPDATE_FLAG_DELAY_MS);                   // 等待配置生效

    // 启用报告开始定时器，启动数据采集过程
    LOG_DEBUG("PAH831X-START-DEBUG: Enabling report start timer\r\n");
    ret = enable_report_start_timer(plat);
    if (ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X-START-DEBUG: Enabling report timer failed, ret=%d\r\n", ret);
        return ret;
    }

    // 计算并设置样本数据计数，更新状态结构体中的各项参数
    state->sample_data_count = determine_sample_data_count(&ppg, &ecg, &ppg.sample_data_count, &ecg.sample_data_count);
    state->ppg = ppg;                                 // 更新PPG配置信息
    state->ecg = ecg;                                 // 更新ECG配置信息
    state->fifo_watermark = fifo_watermark;           // 更新FIFO水印值
    state->is_started = true;                         // 设置传感器启动标志

    LOG_INFO("PAH831X-START-DEBUG: pah831x_start completed successfully\r\n");
    return PAH_RET_SUCCESS;
}

pah_ret pah831x_start_2(pah831x *state, const pah_reg_arr *ppg_reg_arr, const pah_reg_arr *ecg_reg_arr)
{
    LOG_DEBUG("PAH831X-START2-DEBUG: Beginning pah831x_start_2\r\n");
    pah_ret ret;
    pah_plat *plat = &state->plat;
    pah831x_regs regs;
    pah831x_ppg ppg;
    pah831x_ecg ecg;
    uint16_t fifo_watermark = 0;
    uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM];

    LOG_DEBUG("PAH831X-START2-DEBUG: Initializing variables\r\n");
    memset(&regs, 0, sizeof(regs));
    memset(&ppg, 0, sizeof(ppg));
    memset(&ecg, 0, sizeof(ecg));

    LOG_DEBUG("PAH831X-START2-DEBUG: Extracting initial registers\r\n");
    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    if (ppg_reg_arr->reg_arr_len)
    {
        LOG_DEBUG("PAH831X-START2-DEBUG: Extracting PPG registers\r\n");
        extract_regs(ppg_reg_arr, &regs);
        ppg.sample_rate = extract_ppg_sample_rate(&regs);
        ppg.ch_num = extract_ppg_ch_num(&regs);
    }
    if (ecg_reg_arr->reg_arr_len)
    {
        extract_regs(ecg_reg_arr, &regs);
        ecg.sample_rate = extract_ecg_sample_rate(&regs);
        ecg.enabled = extract_ecg_ch_enabled(&regs);
        ecg.frame_num = extract_ecg_frame_num(&regs);
        ecg.gain = extract_ecg_gain(&regs);
        ppg.ch_num = extract_ppg_ch_num(&regs);
        ppg.sample_rate = extract_ppg_sample_rate(&regs);
    }

    if (ppg_reg_arr->reg_arr_len)
    {
        set_regs_merge_ch_enh(&regs, ppg_reg_arr);

        state->is_ppg_led_on = true;
        if (state->setting.ppg_led_on == PAH831X_PPG_LED_ON_DEFERRED)
        {
            extract_ppg_led(&regs, state->ppg_led);
            set_regs_turn_off_ppg_led(&regs);
            state->is_ppg_led_on = false;
        }
    }
    if (ecg_reg_arr->reg_arr_len)
    {
        set_regs_merge_ch_enh(&regs, ecg_reg_arr);

        set_regs_enable_ecg_write_fifo(&regs);
        if (state->setting.enable_ecg_polar_switch)
            set_regs_enable_ecg_polar_switch(&regs);

        if (ppg_reg_arr->reg_arr_len)
        //if (ppg_reg_arr)
        {
            uint32_t report_period = extract_report_period(&regs);
            uint8_t ppg_decimation_num = calculate_decimation_num(ppg.sample_rate, report_period);
            set_regs_ppg_decimation_num(&regs, ppg_decimation_num);

            set_regs_ch_t_report_divider(&regs, 1);
        }
    }

    ret = set_soft_reset(plat);
    PAH_CHECK_RET(ret);
    reset_state(state);

    ret = read_ppg_leddac_regs(plat, ppg_leddac_regs);
    PAH_CHECK_RET(ret);
    set_ppg_leddac_reg_cal(&regs, ppg_leddac_regs);

    ret = write_reg_arr(plat, &state->setting.init_reg_setting.init);
    PAH_CHECK_RET(ret);
    ret = write_reg_arr(plat, &state->setting.init_reg_setting.init_cal_1);
    PAH_CHECK_RET(ret);
    if (ppg_reg_arr->reg_arr_len)
    {
        ret = write_reg_arr(plat, ppg_reg_arr);
        PAH_CHECK_RET(ret);
    }
    if (ecg_reg_arr->reg_arr_len)
    {
        ret = write_reg_arr(plat, ecg_reg_arr);
        PAH_CHECK_RET(ret);
    }
    
    if (ppg_reg_arr->reg_arr_len || ecg_reg_arr->reg_arr_len)
    {
        select_watermarks(ppg.sample_rate, ppg.ch_num, ecg.sample_rate, state->setting.batch_period_ms, &ppg.watermark, &ecg.watermark, &fifo_watermark);
        ret = write_fifo_watermark(plat, fifo_watermark);
        PAH_CHECK_RET(ret);
    }

    ret = write_changed_regs(plat, &regs);
    PAH_CHECK_RET(ret);

     if(state->ir_r_led_switch_enable)
     {
            LOG_DEBUG("PAH831X: IR/R LED switch status = %d\r\n",state->ir_r_led_switch_status);
            if(state->ir_r_led_switch_status)
            {
                pah831x_ir_r_led_control(state->ir_r_led_switch_enable);
            }
    }
//    DEBUG_PRINT("state->afe_gain_flag =%d \n",state->afe_gain_flag);
//    switch (state->afe_gain_flag)
//    {
//        case pah_AFE_GAIN_CHA_75K :
//            pah831x_update_ch_a_75k();
//            break;
//        case pah_AFE_GAIN_CHA_150K :
//            pah831x_update_ch_a_150k();
//            break;
//        case pah_AFE_GAIN_CHA_1000K :
//            pah831x_update_ch_a_1000k();
//            break;
//        case pah_AFE_GAIN_CHA_350K_LOW :
//            pah831x_update_ch_a_350k_low();
//            break;

//        default:
//            DEBUG_PRINT("No Support Setting \n");
//            break;            
//    }
    
    
    
    ret = set_update_flag(plat);
    PAH_CHECK_RET(ret);
    DELAY_MS(UPDATE_FLAG_DELAY_MS);
    ret = enable_report_start_timer(plat);
    PAH_CHECK_RET(ret);

    state->sample_data_count = determine_sample_data_count(&ppg, &ecg, &ppg.sample_data_count, &ecg.sample_data_count);
    state->ppg = ppg;
    state->ecg = ecg;
    state->fifo_watermark = fifo_watermark;
    state->is_started = true;

    return PAH_RET_SUCCESS;
}

pah_ret pah831x_verify_product_id(pah831x *state, uint16_t *product_id)
{
    return pah831x_hal_verify_product_id(&state->plat, product_id);
}

pah_ret pah831x_hal_verify_product_id(pah_plat *plat, uint16_t *product_id)
{
    pah_ret ret;
    uint16_t data = 0;

    ret = read_product_id(plat, &data);
    PAH_CHECK_RET(ret);

    if (product_id){
        *product_id = data;
        LOG_INFO("PAH831X-DEBUG: Successfully read product ID: 0x%04X\r\n", data);
    }
    else{
        LOG_ERROR("PAH831X-DEBUG: read product ID fail!\r\n");
        return PAH_RET_FAILED;
    }

    if (data != 0x8311)
        return PAH_RET_VERIFY_FAILED;

    return PAH_RET_SUCCESS;
}

pah_ret pah831x_hal_soft_reset(pah_plat *plat)
{
    return set_soft_reset(plat);
}

pah_ret pah831x_hal_power_down(pah_plat *plat)
{
    return set_power_down(plat);
}

pah_ret pah831x_reset_batch_period(pah831x *state, uint32_t batch_period_ms)
{
    pah_ret ret;
    pah_plat *plat = &state->plat;
    pah831x_ppg ppg = state->ppg;
    pah831x_ecg ecg = state->ecg;
    uint16_t fifo_watermark = 0;

    if (!state->is_started)
        return PAH_RET_INVALID_OPERATION;

    select_watermarks(ppg.sample_rate, ppg.ch_num, ecg.sample_rate, batch_period_ms, &ppg.watermark, &ecg.watermark, &fifo_watermark);
    if (state->fifo_watermark != fifo_watermark)
    {
        ret = write_fifo_watermark(plat, fifo_watermark);
        PAH_CHECK_RET(ret);
        ret = set_update_flag(plat);
        PAH_CHECK_RET(ret);
    }

    state->sample_data_count = determine_sample_data_count(&ppg, &ecg, &ppg.sample_data_count, &ecg.sample_data_count);
    state->ppg = ppg;
    state->ecg = ecg;
    state->fifo_watermark = fifo_watermark;
    state->setting.batch_period_ms = batch_period_ms;

    return PAH_RET_SUCCESS;
}

uint32_t pah831x_get_batch_period(pah831x *state)
{
    const pah831x_ppg *ppg = &state->ppg;
    const pah831x_ecg *ecg = &state->ecg;

    if (!state->is_started)
        return 0;

    if (ecg->sample_rate > 0.0f)
        return (uint32_t)(ecg->watermark * sample_rate_to_sample_period(ecg->sample_rate));
    else if (ppg->sample_rate > 0.0f)
        return (uint32_t)(ppg->watermark * sample_rate_to_sample_period(ppg->sample_rate));

    return 0;
}

uint32_t pah831x_get_max_batch_period(pah831x *state)
{
    const pah831x_ppg *ppg = &state->ppg;
    const pah831x_ecg *ecg = &state->ecg;
    uint16_t sample_data_count = 0;
    uint16_t max_watermark = 0;
    float sample_period = 0.0f;

    if (!state->is_started)
        return 0;

    if (ppg_is_enabled(ppg))
    {
        sample_data_count += PAH831X_MAX_PPG_CH_NUM;
    }

    if (ecg_is_enabled(ecg))
    {
        if (ppg_is_enabled(ppg))
            sample_data_count += calculate_ecg_watermark_factor(ppg->sample_rate, ecg->sample_rate);
        else
            sample_data_count += 1;
    }

    if (sample_data_count == 0)
        return 0;

    max_watermark = PAH831X_MAX_DATA_COUNT / sample_data_count;

    if (ppg_is_enabled(ppg))
        sample_period = sample_rate_to_sample_period(ppg->sample_rate);
    else if (ecg_is_enabled(ecg))
        sample_period = sample_rate_to_sample_period(ecg->sample_rate);

    return (uint32_t)(max_watermark * sample_period);
}

uint16_t pah831x_get_fifo_watermark(pah831x *state)
{
    return state->fifo_watermark;
}

size_t pah831x_get_sample_size(pah831x *state)
{
    return state->sample_data_count * PAH831X_DATA_SIZE;
}

bool pah831x_get_ppg_is_enabled(pah831x *state)
{
    return ppg_is_enabled(&state->ppg);
}

float pah831x_get_ppg_sample_rate(pah831x *state)
{
    return state->ppg.sample_rate;
}

uint16_t pah831x_get_ppg_watermark(pah831x *state)
{
    return state->ppg.watermark;
}

uint16_t pah831x_get_max_ppg_watermark(void)
{
    return PAH831X_PPG_MAX_WATERMARK;
}

uint8_t pah831x_get_ppg_ch_num(pah831x *state)
{
    return state->ppg.ch_num;
}

bool pah831x_get_ecg_is_enabled(pah831x *state)
{
    return ecg_is_enabled(&state->ecg);
}

float pah831x_get_ecg_sample_rate(pah831x *state)
{
    return state->ecg.sample_rate;
}

uint16_t pah831x_get_ecg_watermark(pah831x *state)
{
    return state->ecg.watermark;
}

uint16_t pah831x_get_ecg_frame_num(pah831x *state)
{
    return state->ecg.frame_num;
}

uint8_t pah831x_get_ecg_gain(pah831x *state)
{
    return state->ecg.gain;
}

uint16_t pah831x_get_max_ecg_watermark(void)
{
    return PAH831X_ECG_MAX_WATERMARK;
}

pah_ret pah831x_read_int_flag(pah831x *state, pah831x_int_flag *int_flag)
{
    pah_ret ret;
    
    ret = read_int_flag(&state->plat, &state->int_flag);
    PAH_CHECK_RET(ret);

    state->has_int_flag = true;

    *int_flag = state->int_flag;

    return PAH_RET_SUCCESS;
}

uint16_t pah831x_read_fifo_data_count(pah831x *state)
{
    pah_ret ret;
    uint16_t fifo_data_count = 0;

    ret = read_fifo_data_count(&state->plat, &fifo_data_count);
    if (PAH_FAILED(ret))
        return 0;

    if(state->sample_data_count)
        return (fifo_data_count / state->sample_data_count) * state->sample_data_count;
    else
        return 0;
}

void pah831x_deduce_sample_num(pah831x *state, uint16_t data_count, uint16_t *sample_num, uint16_t *ppg_sample_num, uint16_t *ecg_sample_num)
{
    const pah831x_ppg *ppg = &state->ppg;
    const pah831x_ecg *ecg = &state->ecg;
    uint16_t sample_count = data_count / state->sample_data_count;

    if (sample_num)
        *sample_num = sample_count;
    if (ppg_sample_num && ppg_is_enabled(ppg))
        *ppg_sample_num = sample_count * (ppg->sample_data_count / ppg->ch_num);
    if (ecg_sample_num && ecg_is_enabled(ecg))
        *ecg_sample_num = sample_count * (ecg->sample_data_count / 1);
}

pah_ret pah831x_read_fifo(pah831x *state, uint8_t *buffer, size_t buffer_size, uint16_t data_count, pah831x_read_fifo_cb read_fifo_cb, void *user_data)
{
    size_t sample_size = pah831x_get_sample_size(state);
    return read_fifo_ex(&state->plat, buffer, buffer_size, data_count, sample_size, read_fifo_cb, user_data);
}

pah_ret pah831x_read_touch_flag(pah831x *state, bool *touch_flag)
{
    return read_touch_flag(&state->plat, touch_flag);
}

pah_ret pah831x_read_touch_value(pah831x *state, uint16_t *touch_value)
{
    return read_touch_value(&state->plat, touch_value);
}

pah_ret pah831x_polling_fifo_begin(pah831x *state)
{
    pah_ret ret;
    pah_plat *plat = &state->plat;

    ret = enable_fifo_clk(plat);
    PAH_CHECK_RET(ret);

    state->fifo_clock_enabled = true;

    return PAH_RET_SUCCESS;
}

pah_ret pah831x_manual_read_fifo_begin(pah831x *state)
{
    return enable_read_fifo(&state->plat);
}

pah_ret pah831x_manual_read_fifo(pah831x *state, uint8_t *buffer, size_t read_size)
{
    return read_fifo(&state->plat, buffer, read_size);
}

pah_ret pah831x_manual_read_fifo_end(pah831x *state)
{
    return disable_read_fifo(&state->plat);
}

pah_ret pah831x_task(pah831x *state)
{
    //printf("[PAH831X-DEBUG] Entering pah831x_task\r\n");
    
    pah_ret ret;
    pah_plat *plat = &state->plat;
    bool need_update_flag = false;

    if (!state->is_ppg_led_on)
    {
        //printf("[PAH831X-DEBUG] Checking LED status, checking interrupt flag\r\n");
        if (!state->has_int_flag)
        {
            //printf("[PAH831X-DEBUG] Reading interrupt flag\r\n");
            ret = read_int_flag(plat, &state->int_flag);
            //printf("[PAH831X-DEBUG] Interrupt flag read result: %d\r\n", ret);
            
            // 如果平台I2C通信失败，可能是传感器不存在，不应直接返回错误
            if (PAH_RET_PLAT_FAILED == ret) {
                LOG_DEBUG("PAH831X-DEBUG: Platform communication failed (likely no sensor), continuing without error\r\n");
                return PAH_RET_SUCCESS;
            }
            
            PAH_CHECK_RET(ret);
        }

        if (state->int_flag.touch_flag > 0)
        {
            //printf("[PAH831X-DEBUG] Touch detected, writing PPG LED\r\n");
            ret = write_ppg_led(plat, state->ppg_led);
            if (PAH_RET_PLAT_FAILED == ret) {
                LOG_DEBUG("PAH831X-DEBUG: PPG LED write failed (likely no sensor), continuing without error\r\n");
                return PAH_RET_SUCCESS;
            }
            PAH_CHECK_RET(ret);
            need_update_flag = true;
            state->is_ppg_led_on = true;
            //printf("[PAH831X-DEBUG] PPG LED turned on\r\n");
        }
        else
        {
            LOG_DEBUG("PAH831X-DEBUG: No touch detected\r\n");
        }
    }
    // else
    // {
    //     printf("[PAH831X-DEBUG] PPG LED already on\r\n");
    // }

    if (state->fifo_clock_enabled)
    {
        //printf("[PAH831X-DEBUG] Disabling FIFO clock\r\n");
        ret = disable_fifo_clk(plat);
        if (PAH_RET_PLAT_FAILED == ret) {
            LOG_DEBUG("PAH831X-DEBUG: Disable FIFO clock failed (likely no sensor), continuing without error\r\n");
            return PAH_RET_SUCCESS;
        }
        PAH_CHECK_RET(ret);

        state->fifo_clock_enabled = false;
        //printf("[PAH831X-DEBUG] FIFO clock disabled\r\n");
    }
    else
    {
        LOG_DEBUG("PAH831X-DEBUG: FIFO clock already disabled\r\n");
    }

    if (need_update_flag)
    {
        LOG_DEBUG("PAH831X-DEBUG: Setting update flag\r\n");
        ret = set_update_flag(plat);
        if (PAH_RET_PLAT_FAILED == ret) {
            LOG_DEBUG("PAH831X-DEBUG: Set update flag failed (likely no sensor), continuing without error\r\n");
            return PAH_RET_SUCCESS;
        }
        PAH_CHECK_RET(ret);
    }

    //printf("[PAH831X-DEBUG] Clearing interrupt flag\r\n");
    ret = clear_int_flag(plat);
    if (PAH_RET_PLAT_FAILED == ret) {
        LOG_DEBUG("PAH831X-DEBUG: Clear interrupt flag failed (likely no sensor), continuing without error\r\n");
        return PAH_RET_SUCCESS;
    }
    PAH_CHECK_RET(ret);
    state->has_int_flag = false;
    //printf("[PAH831X-DEBUG] Interrupt flag cleared\r\n");

    //printf("[PAH831X-DEBUG] Exiting pah831x_task successfully\r\n");
    return PAH_RET_SUCCESS;
}

void pah831x_extract_sample_num(const uint8_t *fifo, uint16_t data_count, uint16_t *ppg_sample_num, uint16_t *ecg_sample_num)
{
    uint16_t ppg_sample_count = 0;
    uint16_t ecg_sample_count = 0;
    int last_ch = (int)PAH831X_CH__NUM;
    uint16_t data_index = 0;

    for (data_index = 0; data_index < data_count; ++data_index)
    {
        int ch = (int)extract_ch(fifo, data_index);

        if (ch == PAH831X_CH__ECG)
        {
            ++ecg_sample_count;
            last_ch = ch;
        }
        else if (ch <= last_ch)
        {
            ++ppg_sample_count;
            last_ch = ch;
        }
    }

    if (ppg_sample_num)
        *ppg_sample_num = ppg_sample_count;
    if (ecg_sample_num)
        *ecg_sample_num = ecg_sample_count;
}

void pah831x_extract_ppg_sample(const uint8_t *fifo, uint16_t data_count, uint16_t sample_index, pah831x_ppg_sample *ppg_sample)
{
    int last_ch = (int)PAH831X_CH__NUM;
    int16_t ppg_sample_index = -1;
    uint16_t data_index = 0;

    memset(ppg_sample, 0, sizeof(*ppg_sample));

    for (data_index = 0; data_index < data_count; ++data_index)
    {
        pah831x_ch ch = extract_ch(fifo, data_index);

        if ((int)ch <= last_ch && ch != PAH831X_CH__ECG)
        {
            ++ppg_sample_index;
            last_ch = (int)ch;
        }

        if (ppg_sample_index == sample_index)
        {
            uint16_t fifo_index = PAH831X_DATA_SIZE * data_index;
            uint8_t dac = fifo[fifo_index + 0];
            uint32_t data = 0;

            memcpy((uint8_t*)&data, &fifo[fifo_index + 2], 3);

            if (ch < PAH831X_CH__PPG_NUM)
            {
                ppg_sample->has_data[ch] = true;
                ppg_sample->data[ch] = data;
                ppg_sample->dac[ch] = dac;
            }
        }
        else if (ppg_sample_index > sample_index)
        {
            break;
        }
    }
}

void pah831x_extract_ecg_sample(const uint8_t *fifo, uint16_t data_count, uint16_t sample_index, pah831x_ecg_sample *ecg_sample)
{
    int16_t ecg_sample_index = -1;
    uint16_t data_index = 0;

    memset(ecg_sample, 0, sizeof(*ecg_sample));

    for (data_index = 0; data_index < data_count; ++data_index)
    {
        pah831x_ch ch = extract_ch(fifo, data_index);

        if (ch == PAH831X_CH__ECG)
            ++ecg_sample_index;
        
        if (ecg_sample_index == sample_index)
        {
            uint16_t fifo_index = PAH831X_DATA_SIZE * data_index;
            uint8_t ecg_tag = fifo[fifo_index + 0];
            uint32_t rawdata = 0;

            memcpy((uint8_t*)&rawdata, &fifo[fifo_index + 2], 3);

            ecg_sample->tag = ecg_tag;
            ecg_sample->data = cvt24bit(rawdata);

            break;
        }
    }
}

float pah831x_extract_ppg_sample_rate(const pah_reg_arr *reg_arr)
{
    pah831x_regs regs;

    extract_regs(reg_arr, &regs);

    return extract_ppg_sample_rate(&regs);
}

float pah831x_extract_ecg_sample_rate(const pah_reg_arr *reg_arr)
{
    pah831x_regs regs;

    extract_regs(reg_arr, &regs);

    return extract_ecg_sample_rate(&regs);
}

float pah831x_ecg_to_adc(pah831x *state, int32_t data)
{
    float frame_num = (float)state->ecg.frame_num;

    float adc = (float)(data - (63488.0f * frame_num)) * 2.4f / (126976.0f * frame_num);
    return adc * 1000.0f;
}

pah831x_verify_reg_arr_ret pah831x_verify_reg_arr_start(pah831x *state, const pah_reg_arr *reg_arr)
{
    pah831x_verify_reg_arr_ret ret;
    pah831x_regs regs;
    float ppg_sample_rate = 0.0f;
    uint8_t ppg_ch_num = 0;
    float ecg_sample_rate = 0.0f;
    bool ecg_enabled = false;

    memset(&regs, 0, sizeof(regs));

    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    extract_regs(reg_arr, &regs);

    ppg_ch_num = extract_ppg_ch_num(&regs);
    ppg_sample_rate = ppg_ch_num > 0 ? extract_ppg_sample_rate(&regs) : 0.0f;

    ecg_enabled = extract_ecg_ch_enabled(&regs);
    ecg_sample_rate = ecg_enabled ? extract_ecg_sample_rate(&regs) : 0.0f;

    ret = verify_regs_ppg_frame_period(&regs, ppg_sample_rate, ecg_sample_rate, NULL, NULL);
    if (ret != PAH831X_VERIFY_REG_ARR_RET__SUCCESS)
        return ret;

    if (ppg_sample_rate > 0.0f && ecg_sample_rate > 0.0f && !ecg_is_divisible_by_ppg(ppg_sample_rate, ecg_sample_rate))
        return PAH831X_VERIFY_REG_ARR_RET__ECG_PPG_NOT_DIVISIBLE;

    return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;
}

pah831x_verify_reg_arr_ret pah831x_verify_reg_arr_start_2(pah831x *state, const pah_reg_arr *ppg_reg_arr, const pah_reg_arr *ecg_reg_arr)
{
    pah831x_verify_reg_arr_ret ret;
    pah831x_regs regs;
    float ppg_sample_rate = 0.0f;
    float ecg_sample_rate = 0.0f;

    memset(&regs, 0, sizeof(regs));

    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    if (ppg_reg_arr)
        extract_regs(ppg_reg_arr, &regs);
    if (ecg_reg_arr)
        extract_regs(ecg_reg_arr, &regs);
    if (ppg_reg_arr)
        set_regs_merge_ch_enh(&regs, ppg_reg_arr);
    if (ecg_reg_arr)
        set_regs_merge_ch_enh(&regs, ecg_reg_arr);

    if (!regs.has_values[PAH831X_REG__B0_0X71])
        return PAH831X_VERIFY_REG_ARR_RET__MISS_PPG1_F_ENH;

    if (ppg_reg_arr)
    {
        pah831x_regs ppg_regs;

        memset(&ppg_regs, 0, sizeof(ppg_regs));
        extract_regs(ppg_reg_arr, &ppg_regs);

        if (!regs_contains_report_period(&ppg_regs))
            return PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_REPORT_PERIOD;
        if (!regs_contains_ch_enh(&ppg_regs))
            return PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_CH_ENH;

        ppg_sample_rate = extract_ppg_sample_rate(&ppg_regs);
        if (ppg_sample_rate <= 0.0f)
            return PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_SAMPLE_RATE;

        if (0 == extract_ppg_ch_num(&regs))
            return PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_CH_NUM;
    }

    if (ecg_reg_arr)
    {
        pah831x_regs ecg_regs;

        memset(&ecg_regs, 0, sizeof(ecg_regs));
        extract_regs(ecg_reg_arr, &ecg_regs);

        if (!regs_contains_report_period(&ecg_regs))
            return PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_REPORT_PERIOD;
        if (!regs_contains_ch_enh(&ecg_regs))
            return PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_CH_ENH;
        if (ecg_regs.has_values[PAH831X_REG__B0_0X71])
            return PAH831X_VERIFY_REG_ARR_RET__ECG_REDUNDANT_REG;

        ecg_sample_rate = extract_ecg_sample_rate(&ecg_regs);
        if (ecg_sample_rate <= 0.0f)
            return PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_SAMPLE_RATE;
        if (!extract_ecg_ch_enabled(&regs))
            return PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_CH_NUM;
    }

    ret = verify_regs_ppg_frame_period(&regs, ppg_sample_rate, ecg_sample_rate, NULL, NULL);
    if (ret != PAH831X_VERIFY_REG_ARR_RET__SUCCESS)
        return ret;

    if (ppg_sample_rate > 0.0f && ecg_sample_rate > 0.0f && !ecg_is_divisible_by_ppg(ppg_sample_rate, ecg_sample_rate))
        return PAH831X_VERIFY_REG_ARR_RET__ECG_PPG_NOT_DIVISIBLE;

    return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;
}

pah831x_verify_reg_arr_ret pah831x_verify_ppg_reg_arr(pah831x *state, const pah_reg_arr *ppg_reg_arr)
{
    pah831x_regs regs;
    float sample_rate = 0.0f;

    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    extract_regs(ppg_reg_arr, &regs);

    if (!regs_contains_report_period(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_REPORT_PERIOD;
    if (!regs_contains_ch_enh(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_CH_ENH;

    sample_rate = extract_ppg_sample_rate(&regs);
    if (sample_rate <= 0.0f)
        return PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_SAMPLE_RATE;

    if (0 == extract_ppg_ch_num(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_CH_NUM;

    return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;
}

pah831x_verify_reg_arr_ret pah831x_verify_ecg_reg_arr(pah831x *state, const pah_reg_arr *ecg_reg_arr)
{
    pah831x_regs regs;
    float sample_rate = 0.0f;

    extract_regs(&state->setting.init_reg_setting.init, &regs);
    extract_regs(&state->setting.init_reg_setting.init_cal_1, &regs);
    extract_regs(ecg_reg_arr, &regs);

    if (!regs_contains_report_period(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_REPORT_PERIOD;
    if (!regs_contains_ch_enh(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_CH_ENH;

    sample_rate = extract_ecg_sample_rate(&regs);
    if (sample_rate <= 0.0f)
        return PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_SAMPLE_RATE;

    if (!extract_ecg_ch_enabled(&regs))
        return PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_CH_NUM;

    return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;
}


pah_ret pah831x_extract_PPG_ADC(uint16_t* adc_buf)
{

    uint8_t buffer_index = 0 ;
    comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__2);
        
    comm_read( PAH831X_B2__PPG1_A_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
   
    comm_read( PAH831X_B2__PPG1_B_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
   
    comm_read( PAH831X_B2__PPG1_C_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
   
    comm_read( PAH831X_B2__PPG1_D_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
  
    comm_read( PAH831X_B2__PPG1_E_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
   
    comm_read( PAH831X_B2__PPG1_F_ADCDATA_ON__ADDR, (uint8_t*)&adc_buf[buffer_index], 8); 
    buffer_index = buffer_index+4;
    comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    
    return PAH_RET_SUCCESS;
    
}

pah_ret pah831x_update_ch_a_1000k(void)
{    
    comm_write( 0x7F , 0x01 ); //Bank1
    comm_write( 0x36 , 0x01 ); //B_PPG1_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x3A , 0x01 ); //B_PPG2_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x37 , 0x0C ); //B_PPG1_ChA_TIA_RF_ADJ[3:0], 1000k
    comm_write( 0x3B , 0x0C ); //B_PPG2_ChA_TIA_RF_ADJ[3:0]. 1000k
    comm_write( 0x38 , 0x02 ); //B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x3C , 0x02 ); //B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x69 , 0x02 ); //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x70 , 0x02 ); //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x7F , 0x00 ); //Bank1   
    comm_write( 0x7e , 0x80 );  //    
    return PAH_RET_SUCCESS;
}

pah_ret pah831x_update_ch_a_150k(void)
{    
    comm_write( 0x7F , 0x01 ); //Bank1
    comm_write( 0x36 , 0x0C ); //B_PPG1_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x3A , 0x0C ); //B_PPG2_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x37 , 0x07 ); //B_PPG1_ChA_TIA_RF_ADJ[3:0], 150k
    comm_write( 0x3B , 0x07 ); //B_PPG2_ChA_TIA_RF_ADJ[3:0]. 150k
    comm_write( 0x38 , 0x0F ); //B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x3C , 0x0F ); //B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x69 , 0x0F ); //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x70 , 0x0F ); //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x7F , 0x00 ); //Bank1   
    comm_write( 0x7e , 0x80 );  //    
    return PAH_RET_SUCCESS;
}
pah_ret pah831x_update_ch_a_75k(void)
{    
    comm_write( 0x7F , 0x01 ); //Bank1
    comm_write( 0x36 , 0x1A ); //B_PPG1_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x3A , 0x1A ); //B_PPG2_ChA_TIA_CF_ADJ[6:0]
    comm_write( 0x37 , 0x05 ); //B_PPG1_ChA_TIA_RF_ADJ[3:0], 150k
    comm_write( 0x3B , 0x05 ); //B_PPG2_ChA_TIA_RF_ADJ[3:0]. 150k
    comm_write( 0x38 , 0x1D ); //B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x3C , 0x1D ); //B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    comm_write( 0x69 , 0x1D ); //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x70 , 0x1D ); //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    comm_write( 0x7F , 0x00 ); //Bank1   
    comm_write( 0x7e , 0x80 );  //    
    return PAH_RET_SUCCESS;
}
pah_ret pah831x_update_ch_a_350k_low(void)
{    
    uint8_t data = 0 ;
    uint8_t data_temp = 0 ;
    comm_write( 0x7F , 0x04 ); //Bank4
    comm_read( 0x00, &data ,1  );
    data_temp = data&0x0F+0x80;
    comm_write( 0x00 , data_temp ); 
    comm_read( 0x16, &data ,1  );
    data_temp = data&0x0F+0x80 ;
    comm_write( 0x16 , data_temp ); 
    comm_write( 0x7F , 0x00 ); //Bank1   
    comm_write( 0x7e , 0x80 );  //    
    return PAH_RET_SUCCESS;
}


pah_ret pah831x_update_hrd_ch_gain(uint16_t adc_data)
{    
    
    if(adc_data>28000)
    {
        //gain 350k
        comm_write( 0x7F , 0x01 ); //Bank1
        comm_write( 0x36 , 0x05 ); //B_PPG1_ChA_TIA_CF_ADJ[6:0]
        comm_write( 0x3A , 0x05 ); //B_PPG2_ChA_TIA_CF_ADJ[6:0]
        comm_write( 0x37 , 0x09 ); //B_PPG1_ChA_TIA_RF_ADJ[3:0], 350k
        comm_write( 0x3B , 0x09 ); //B_PPG2_ChA_TIA_RF_ADJ[3:0]. 350k
        comm_write( 0x38 , 0x05 ); //B_PPG1_ChA_ON_AMBC_ADJ[7:0]
        comm_write( 0x3C , 0x05 ); //B_PPG2_ChA_ON_AMBC_ADJ[7:0]
        comm_write( 0x69 , 0x05 ); //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
        comm_write( 0x70 , 0x05 ); //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
        comm_write( 0x7F , 0x00 ); //Bank1   
        comm_write( 0x7e , 0x80 );  // 
    }else
    {
        //gain 1000k
        comm_write( 0x7F , 0x01 ); //Bank1
        comm_write( 0x36 , 0x01 ); //B_PPG1_ChA_TIA_CF_ADJ[6:0]
        comm_write( 0x3A , 0x01 ); //B_PPG2_ChA_TIA_CF_ADJ[6:0]
        comm_write( 0x37 , 0x0C ); //B_PPG1_ChA_TIA_RF_ADJ[3:0], 1000k
        comm_write( 0x3B , 0x0C ); //B_PPG2_ChA_TIA_RF_ADJ[3:0]. 1000k
        comm_write( 0x38 , 0x02 ); //B_PPG1_ChA_ON_AMBC_ADJ[7:0]
        comm_write( 0x3C , 0x02 ); //B_PPG2_ChA_ON_AMBC_ADJ[7:0]
        comm_write( 0x69 , 0x02 ); //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
        comm_write( 0x70 , 0x02 ); //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
        comm_write( 0x7F , 0x00 ); //Bank1   
        comm_write( 0x7e , 0x80 );  // 
    }
    return PAH_RET_SUCCESS;
}


pah_ret pah831x_ir_r_led_control(uint8_t enable)
{

    if(enable)
    {
        comm_write( 0x7F , 0x04 ); //Bank4
//        comm_write( 0x04 , 0x10 ); //B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R2(LED4)
//        comm_write( 0x07 , 0x02 ); //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], R1(LED1)
//        comm_write( 0x0A , 0x08 ); //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], IR2(LED3)
//        comm_write( 0x0D , 0x01 ); //B_PPG_ChE_LEDDAC1_CH_SEL[5:0], IR1(LED0)
//        comm_write( 0x1A , 0x10 ); //B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R2(LED4)
//        comm_write( 0x1D , 0x02 ); //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], R1(LED1)
//        comm_write( 0x20 , 0x08 ); //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], IR2(LED3)
//        comm_write( 0x23 , 0x01 ); //B_PPG_ChE_LEDDAC2_CH_SEL[5:0], IR1(LED0)

        comm_write( 0x04 , 0x02 ); //B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R2(LED4)
        comm_write( 0x07 , 0x10 ); //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], R1(LED1)
        comm_write( 0x0A , 0x01 ); //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], IR2(LED3)
        comm_write( 0x0D , 0x08 ); //B_PPG_ChE_LEDDAC1_CH_SEL[5:0], IR1(LED0)
        comm_write( 0x1A , 0x02 ); //B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R2(LED4)
        comm_write( 0x1D , 0x10 ); //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], R1(LED1)
        comm_write( 0x20 , 0x01 ); //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], IR2(LED3)
        comm_write( 0x23 , 0x08 ); //B_PPG_ChE_LEDDAC2_CH_SEL[5:0], IR1(LED0)

    }else
    {
        comm_write( 0x7F , 0x04 ); //Bank4
        comm_write( 0x04 , 0x00 ); //B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R2(LED4)
        comm_write( 0x07 , 0x00 ); //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], R1(LED1)
        comm_write( 0x0A , 0x00 ); //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], IR2(LED3)
        comm_write( 0x0D , 0x00 ); //B_PPG_ChE_LEDDAC1_CH_SEL[5:0], IR1(LED0)
        comm_write( 0x1A , 0x00 ); //B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R2(LED4)
        comm_write( 0x1D , 0x00 ); //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], R1(LED1)
        comm_write( 0x20 , 0x00 ); //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], IR2(LED3)
        comm_write( 0x23 , 0x00 ); //B_PPG_ChE_LEDDAC2_CH_SEL[5:0], IR1(LED0)
    }
    comm_write( 0x7F , 0x00 ); //Bank1
    comm_write( 0x7e , 0x80 );  //
#if 0
    // 读取并打印LED配置值
    uint8_t led_config_b1, led_config_c1, led_config_d1, led_config_e1;
    uint8_t led_config_b2, led_config_c2, led_config_d2, led_config_e2;

    // 切换到Bank4读取LED配置
    comm_write(0x7F, 0x04);  // 切换到Bank4

    // 读取各个LED通道配置 (每个寄存器都是单字节读取)
    comm_read(0x04, &led_config_b1, 1);  // 读取B通道的第一个LED DAC配置
    comm_read(0x07, &led_config_c1, 1);  // 读取C通道的第一个LED DAC配置
    comm_read(0x0A, &led_config_d1, 1);  // 读取D通道的第一个LED DAC配置
    comm_read(0x0D, &led_config_e1, 1);  // 读取E通道的第一个LED DAC配置
    comm_read(0x1A, &led_config_b2, 1);  // 读取B通道的第二个LED DAC配置
    comm_read(0x1D, &led_config_c2, 1);  // 读取C通道的第二个LED DAC配置
    comm_read(0x20, &led_config_d2, 1);  // 读取D通道的第二个LED DAC配置
    comm_read(0x23, &led_config_e2, 1);  // 读取E通道的第二个LED DAC配置

    // 切换回Bank0
    comm_write(0x7F, 0x00);

    // 打印LED配置信息
    LOG_DEBUG("PAH831X-LED: LED Configuration after control:\r\n");
    LOG_DEBUG("PAH831X-LED:   ChB LEDDAC1 (0x04): 0x%02X - R2 (LED4) = %s\r\n",
           led_config_b1, led_config_b1 == 0x00 ? "OFF" : led_config_b1 == 0x02 ? "LED4" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChC LEDDAC1 (0x07): 0x%02X - R1 (LED1) = %s\r\n",
           led_config_c1, led_config_c1 == 0x00 ? "OFF" : led_config_c1 == 0x10 ? "LED1" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChD LEDDAC1 (0x0A): 0x%02X - IR2(LED3) = %s\r\n",
           led_config_d1, led_config_d1 == 0x00 ? "OFF" : led_config_d1 == 0x01 ? "LED3" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChE LEDDAC1 (0x0D): 0x%02X - IR1(LED0) = %s\r\n",
           led_config_e1, led_config_e1 == 0x00 ? "OFF" : led_config_e1 == 0x08 ? "LED0" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChB LEDDAC2 (0x1A): 0x%02X - R2 (LED4) = %s\r\n",
           led_config_b2, led_config_b2 == 0x00 ? "OFF" : led_config_b2 == 0x02 ? "LED4" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChC LEDDAC2 (0x1D): 0x%02X - R1 (LED1) = %s\r\n",
           led_config_c2, led_config_c2 == 0x00 ? "OFF" : led_config_c2 == 0x10 ? "LED1" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChD LEDDAC2 (0x20): 0x%02X - IR2(LED3) = %s\r\n",
           led_config_d2, led_config_d2 == 0x00 ? "OFF" : led_config_d2 == 0x01 ? "LED3" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   ChE LEDDAC2 (0x23): 0x%02X - IR1(LED0) = %s\r\n",
           led_config_e2, led_config_e2 == 0x00 ? "OFF" : led_config_e2 == 0x08 ? "LED0" : "UNDEFINED");
    LOG_DEBUG("PAH831X-LED:   Enable parameter: %s\r\n", enable ? "ON" : "OFF");
#endif
    return PAH_RET_SUCCESS;
}

//============================================================================
// Private function
//============================================================================
static void reset_state(pah831x *state)
{
    memset(&state->ppg, 0, sizeof(state->ppg));
    memset(&state->ecg, 0, sizeof(state->ecg));

    state->fifo_watermark = 0;
    state->sample_data_count = 0;
    state->is_started = false;
    state->fifo_clock_enabled = false;
}

static pah_ret read_product_id(pah_plat *plat, uint16_t *product_id)
{
    pah_ret ret;
    uint16_t data = 0;

    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__PART_ID__ADDR, (uint8_t*)&data, PAH831X_B0__PART_ID__SIZE);
    PAH_CHECK_RET(ret);

    if (product_id)
        *product_id = data;

    return PAH_RET_SUCCESS;
}

static pah_ret read_ppg_leddac_regs(pah_plat *plat, uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM])
{
    pah_ret ret;
    int i = 0;
    memset(ppg_leddac_regs, 0, sizeof(ppg_leddac_regs[0]) * PPG_LEDDAC_REG__NUM);

    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__4);
    PAH_CHECK_RET(ret);

    for (i = 0; i < PPG_LEDDAC_REG__NUM; ++i)
    {
        pah831x_reg reg_index = PPG_LEDDAC_REG_LOOKUP_TABLE[i];
        uint8_t addr = REG_LOOKUP_TABLE[reg_index].addr;
        uint8_t data = 0;

        ret = comm_read( addr, &data, 1);
        PAH_CHECK_RET(ret);

        ppg_leddac_regs[i] = data;
    }

    return PAH_RET_SUCCESS;
}

static pah_ret read_int_flag(pah_plat *plat, pah831x_int_flag *int_flag)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] read_int_flag called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__INT_FLAG_LOD__ADDR, (uint8_t*)&int_flag->value, PAH831X_B0__INT_FLAGS_SIZE);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret read_touch_flag(pah_plat *plat, bool *touch_flag)
{
    pah_ret ret;
    pah831x_int_flag int_flag;
    //printf("[PAH831X-DEBUG] read_touch_flag called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__INT_FLAG__ADDR, &int_flag.data[1], PAH831X_B0__INT_FLAG__SIZE);
    PAH_CHECK_RET(ret);

    if (touch_flag)
        *touch_flag = (bool)int_flag.touch_flag;
    //printf("[PAH831X-DEBUG] int_flag.data[1]=%d\r\n",int_flag.data[1]);
    return PAH_RET_SUCCESS;
}

static pah_ret read_touch_value(pah_plat *plat, uint16_t *touch_value)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] read_touch_value called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__TOUCH_VALUE__ADDR, (uint8_t*)touch_value, PAH831X_B0__TOUCH_VALUE__SIZE);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret read_fifo_data_count(pah_plat *plat, uint16_t *fifo_data_count)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] read_fifo_data_count called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__FIFO_DATA_COUNT_UNLOCK__ADDR, (uint8_t*)fifo_data_count, PAH831X_B0__FIFO_DATA_COUNT_UNLOCK__SIZE);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret read_fifo(pah_plat *plat, uint8_t *buffer, size_t read_size)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] read_fifo called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__READ_FIFO__ADDR, buffer, read_size);
    PAH_CHECK_RET(ret);
    
    return PAH_RET_SUCCESS;
}

static pah_ret read_fifo_ex(pah_plat *plat, uint8_t *buffer, size_t buffer_size, uint16_t data_count, size_t sample_size, pah831x_read_fifo_cb read_fifo_cb, void *user_data)
{
    pah_ret ret;
    size_t curr_read_size = 0;
    size_t total_read_size = PAH831X_DATA_SIZE * data_count;
    //printf("[PAH831X-DEBUG] read_fifo_ex called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B0__READ_FIFO_ENH__ADDR, PAH831X_B0__READ_FIFO_ENH__ENABLE);
    PAH_CHECK_RET(ret);

    while (curr_read_size < total_read_size)
    {
        size_t remain_size = total_read_size - curr_read_size;
        size_t read_size = remain_size;
        if (read_size > buffer_size)
            read_size = buffer_size;
        read_size = (read_size / sample_size) * sample_size;

        if (read_size == 0)
            break;

        ret = comm_read( PAH831X_B0__READ_FIFO__ADDR, buffer, read_size);
        PAH_CHECK_RET(ret);

        curr_read_size += read_size;

        if (read_fifo_cb)
        {
            uint16_t data_count = (uint16_t)(read_size / PAH831X_DATA_SIZE);

            float read_size_ratio = 1.0f;
            if (read_size < total_read_size)
                read_size_ratio = (float)read_size / total_read_size;

            read_fifo_cb(user_data, buffer, data_count, read_size_ratio);
        }
    }

    ret = comm_write( PAH831X_B0__READ_FIFO_ENH__ADDR, PAH831X_B0__READ_FIFO_ENH__DISABLE);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret write_reg_arr(pah_plat *plat, const pah_reg_arr *reg_arr)
{
    return write_reg_array(plat, reg_arr->reg_arr, reg_arr->reg_arr_len);
}

static pah_ret write_reg_array(pah_plat *plat, const uint8_t reg_array[][2], size_t length)
{
    pah_ret ret;
    size_t i = 0;
//uint8_t  data=0;
    if (length == 0)
        return PAH_RET_SUCCESS;
    for (i = 0; i < length; ++i)
    {
        ret = comm_write( reg_array[i][0], reg_array[i][1]);
        if (PAH_FAILED(ret))
            return ret;
        
		//comm_read(reg_array[i][0],&data,1);
		//printf("reg_array[i][0]=0x%x,data=0x%x\r\n",reg_array[i][0],data);
    }

    return PAH_RET_SUCCESS;
}

static pah_ret write_fifo_watermark(pah_plat *plat, uint16_t fifo_watermark)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0 },
        { PAH831X_B0__FIFO_SIZE_L__ADDR, PAH_UINT16_LOW(fifo_watermark) },
        { PAH831X_B0__FIFO_SIZE_H__ADDR, (PAH_UINT16_HIGH(fifo_watermark) & PAH831X_B0__FIFO_SIZE_H__MSK) },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret write_ppg_led(pah_plat *plat, uint8_t ppg_led[PAH831X_CH__PPG_NUM])
{
    int i = 0;
    pah_ret ret;
    //printf("[PAH831X-DEBUG] write_ppg_led called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__4);
    PAH_CHECK_RET(ret);

    for (i = 0; i < PAH831X_CH__PPG_NUM; ++i)
    {
        pah831x_reg reg_index = PPG_LED_REG_LOOKUP_TABLE[i];
        pah831x_reg_info reg_info = REG_LOOKUP_TABLE[reg_index];

        ret = comm_write( reg_info.addr, ppg_led[i]);
        PAH_CHECK_RET(ret);
    }

    return PAH_RET_SUCCESS;
}

static pah_ret set_soft_reset(pah_plat *plat)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] set_soft_reset called\r\n");
    ret = set_power_off(plat);
    PAH_CHECK_RET(ret);
    LOG_DEBUG("PAH831X-POWER: After set power off\r\n");
    ret = comm_write( PAH831X_B3__POWERDN__ADDR, PAH831X_B3__POWERDN__POWER_UP);
    PAH_CHECK_RET(ret);
    //DELAY_MS(POWER_UP_DELAY_MS);
    Cy_SysLib_Delay(POWER_UP_DELAY_MS);
    if (plat->comm.type == PAH_PLAT_COMM_I3C)
    {
        uint8_t data = 0;
        data = PAH_SET_BITSLICE(data, PAH831X_B3__I2C__18V_ENL__POS, PAH831X_B3__I2C__18V_ENL__MSK, 1);
        data = PAH_SET_BITSLICE(data, PAH831X_B3__I2C__DRV__POS, PAH831X_B3__I2C__DRV__MSK, 1);
        ret = comm_write( PAH831X_B3__I2C__ADDR, data);
        PAH_CHECK_RET(ret);
    }

    return PAH_RET_SUCCESS;
}

static pah_ret set_power_off(pah_plat *plat)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] set_power_off called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__3);
    PAH_CHECK_RET(ret);

    ret = comm_write( PAH831X_B3__PWRSV_SEL__ADDR, PAH831X_B3__PWRSV_SEL__ENABLE_OSC_4M);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B3__EXT_CLK__ADDR, PAH831X_B3__EXT_CLK__ENABLE_32K_CLK_SEL);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B3__EXT_CLK__ADDR, PAH831X_B3__EXT_CLK__DISABLE_32K_CLK_SEL);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B3__PWRSV_SEL__ADDR, PAH831X_B3__PWRSV_SEL__DISABLE_OSC_4M);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B3__RESET__ADDR, PAH831X_B3__RESET__LP);
    PAH_CHECK_RET(ret);
    //DELAY_MS(RESET_DELAY_MS);
    Cy_SysLib_Delay(RESET_DELAY_MS);
    ret = comm_write( PAH831X_B3__RESET__ADDR, PAH831X_B3__RESET__WD);
    PAH_CHECK_RET(ret);
    //DELAY_MS(RESET_DELAY_MS);
    Cy_SysLib_Delay(RESET_DELAY_MS);
    ret = comm_write( PAH831X_B3__POWERDN__ADDR, PAH831X_B3__POWERDN__POWER_DOWN);
    PAH_CHECK_RET(ret);

    //DELAY_MS(POWER_DOWN_DELAY_MS);
    Cy_SysLib_Delay(POWER_DOWN_DELAY_MS);
    return PAH_RET_SUCCESS;
}

static pah_ret set_power_down(pah_plat *plat)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] set_power_down called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__3);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B3__POWERDN__ADDR, PAH831X_B3__POWERDN__POWER_DOWN);
    PAH_CHECK_RET(ret);
    DELAY_MS(POWER_DOWN_DELAY_MS);

    return PAH_RET_SUCCESS;
}

static pah_ret set_update_flag(pah_plat *plat)
{
    pah_ret ret;
    //printf("[PAH831X-DEBUG] set_update_flag called\r\n");
    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B0__UPDATE_FLAG__ADDR, PAH831X_B0__UPDATE_FLAG__VALUE);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret enable_report_start_timer(pah_plat *plat)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0 },
        { PAH831X_B0__REPORT_ENH__ADDR, PAH831X_B0__REPORT_ENH__VALUE },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret enable_fifo_clk(pah_plat *plat)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__3 },
        { PAH831X_B3__PWRSV_SEL__ADDR, PAH831X_B3__PWRSV_SEL__ENABLE_OSC_4M },
        { PAH831X_B3__CLK__ADDR, PAH831X_B3__CLK__ENABLE_CLK },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret disable_fifo_clk(pah_plat *plat)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__3 },
        { PAH831X_B3__PWRSV_SEL__ADDR, PAH831X_B3__PWRSV_SEL__DISABLE_OSC_4M },
        { PAH831X_B3__CLK__ADDR, PAH831X_B3__CLK__DISABLE_CLK },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret enable_read_fifo(pah_plat *plat)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0 },
        { PAH831X_B0__READ_FIFO_ENH__ADDR, PAH831X_B0__READ_FIFO_ENH__ENABLE },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret disable_read_fifo(pah_plat *plat)
{
    const uint8_t reg_array[][2] = {
        { PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0 },
        { PAH831X_B0__READ_FIFO_ENH__ADDR, PAH831X_B0__READ_FIFO_ENH__DISABLE },
    };

    return write_reg_array(plat, reg_array, PAH_ARRAY_SIZE(reg_array));
}

static pah_ret clear_int_flag(pah_plat *plat)
{
    pah_ret ret;
    pah831x_int_flag int_flag;
    int_flag.value = 0;

    ret = comm_write( PAH831X_SWITCH_BANK__ADDR, PAH831X_SWITCH_BANK__0);
    PAH_CHECK_RET(ret);
    ret = comm_read( PAH831X_B0__INT_FLAG_LOD__ADDR, (uint8_t*)&int_flag.value, PAH831X_B0__INT_FLAGS_SIZE);
    PAH_CHECK_RET(ret);

    ret = comm_write( PAH831X_B0__INT_FLAG_LOD__ADDR, PAH831X_B0__INT_FLAG_LOD__CLEAR);
    PAH_CHECK_RET(ret);
    ret = comm_write( PAH831X_B0__INT_FLAG__ADDR, int_flag.data[1]);
    PAH_CHECK_RET(ret);

    return PAH_RET_SUCCESS;
}

static pah_ret comm_write(uint8_t addr, uint8_t data)
{
    return pah_comm_i2c_write( addr, &data, 1);
}

static pah_ret comm_read(uint8_t addr, uint8_t *data, size_t read_size)
{
    return pah_comm_i2c_read( addr, data, read_size);
}

static bool regs_contains_report_period(const pah831x_regs *regs)
{
    return regs->has_values[PAH831X_REG__B0_0X03]
        && regs->has_values[PAH831X_REG__B0_0X04];
}

static bool regs_contains_ch_enh(const pah831x_regs *regs)
{
    return regs->has_values[PAH831X_REG__B0_0X1B]
        && regs->has_values[PAH831X_REG__B0_0X68];
}

static pah831x_verify_reg_arr_ret verify_regs_ppg_frame_period(const pah831x_regs *regs, float ppg_sample_rate, float ecg_sample_rate, uint16_t *frame_period, uint16_t *max_frame_period)
{
    if (ppg_sample_rate <= 0.0f)
        return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;

    uint16_t ppg_frame_period = 0;
    uint16_t max_ppg_frame_period = 0;
    float sample_rate = 0.0f;

    if (!calculate_ppg_frame_period(regs, &ppg_frame_period))
        return PAH831X_VERIFY_REG_ARR_RET__PPG_FRAME_PERIOD_CAL_FAIL;

    sample_rate = ppg_sample_rate;
    if (sample_rate < ecg_sample_rate)
        sample_rate = ecg_sample_rate;
    max_ppg_frame_period = (uint16_t)((0.9f / sample_rate) * 1000000.0f);

    if (frame_period)
        *frame_period = ppg_frame_period;
    if (max_frame_period)
        *max_frame_period = max_ppg_frame_period;

    if (ppg_frame_period >= max_ppg_frame_period)
        return PAH831X_VERIFY_REG_ARR_RET__PPG_FRAME_PERIOD_EXCEED;

    return PAH831X_VERIFY_REG_ARR_RET__SUCCESS;
}

static uint16_t determine_sample_data_count(const pah831x_ppg *ppg, const pah831x_ecg *ecg, uint16_t *ppg_sample_data_count, uint16_t *ecg_sample_data_count)
{
    uint16_t ppg_data_count = 0;
    uint16_t ecg_data_count = 0;

    if (ppg_is_enabled(ppg))
    {
        ppg_data_count = ppg->ch_num;
    }

    if (ecg_is_enabled(ecg))
    {
        if (ppg_is_enabled(ppg))
            ecg_data_count = calculate_ecg_watermark_factor(ppg->sample_rate, ecg->sample_rate);
        else
            ecg_data_count = 1;
    }

    if (ppg_sample_data_count)
        *ppg_sample_data_count = ppg_data_count;
    if (ecg_sample_data_count)
        *ecg_sample_data_count = ecg_data_count;
    return ppg_data_count + ecg_data_count;
}

static bool ppg_is_enabled(const pah831x_ppg *ppg)
{
    return ppg->sample_rate > 0.0f && ppg->ch_num > 0;
}

static bool ecg_is_enabled(const pah831x_ecg *ecg)
{
    return ecg->sample_rate > 0.0f && ecg->enabled;
}

static void extract_regs(const pah_reg_arr *reg_arr, pah831x_regs *regs)
{
    uint32_t i = 0;
    uint8_t bank = 0;

    for (i = 0; i < reg_arr->reg_arr_len; ++i)
    {
        uint8_t addr = reg_arr->reg_arr[i][0];
        uint8_t value = reg_arr->reg_arr[i][1];

        if (addr == PAH831X_SWITCH_BANK__ADDR)
        {
            bank = value;
        }
        else
        {
            int j = 0;

            for (j = 0; j <= PAH831X_REG__NUM; ++j)
            {
                const pah831x_reg_info *reg_info = &REG_LOOKUP_TABLE[j];
                if (reg_info->bank == bank && reg_info->addr == addr)
                {
                    regs->has_values[j] = true;
                    regs->values[j] = value;
                    break;
                }
            }
        }
    }
}

static void set_regs_merge_ch_enh(pah831x_regs *regs, const pah_reg_arr *reg_arr)
{
    size_t i = 0;
    pah831x_reg reg_indices[] = {
        PAH831X_REG__B0_0X1B,
        PAH831X_REG__B0_0X68,
    };
    pah831x_regs another_regs;

    memset(&another_regs, 0, sizeof(another_regs));

    extract_regs(reg_arr, &another_regs);

    for (i = 0; i < PAH_ARRAY_SIZE(reg_indices); ++i)
    {
        pah831x_reg reg_index = reg_indices[i];

        if (another_regs.has_values[reg_index])
        {
            regs->has_values[reg_index] = true;
            regs->values[reg_index] |= another_regs.values[reg_index];
            regs->values_has_changed[reg_index] = true;
        }
    }
}

static void set_ppg_leddac_reg_cal(pah831x_regs *regs, uint8_t ppg_leddac_regs[PPG_LEDDAC_REG__NUM])
{
    int i = 0;

    for (i = 0; i < PPG_LEDDAC_REG__NUM; ++i)
    {
        pah831x_reg reg_index = PPG_LEDDAC_REG_LOOKUP_TABLE[i];
        uint8_t cal_value = PAH_GET_BITSLICE(ppg_leddac_regs[i], PAH831X_B4__PPG_CH_X_LEDDAC_Y__REG_CAL__POS, PAH831X_B4__PPG_CH_X_LEDDAC_Y__REG_CAL__MSK);

        regs->has_values[reg_index] = true;
        regs->values[reg_index] = PAH_SET_BITSLICE(regs->values[reg_index], PAH831X_B4__PPG_CH_X_LEDDAC_Y__REG_CAL__POS, PAH831X_B4__PPG_CH_X_LEDDAC_Y__REG_CAL__MSK, cal_value);
        regs->values_has_changed[reg_index] = true;
    }
}

static void set_regs_turn_off_ppg_led(pah831x_regs *regs)
{
    int i = 0;

    for (i = 0; i < PAH831X_CH__PPG_NUM; ++i)
    {
        pah831x_reg reg_index = PPG_LED_REG_LOOKUP_TABLE[i];

        regs->has_values[reg_index] = true;
        regs->values[reg_index] = 0;
        regs->values_has_changed[reg_index] = true;
    }
}

static void set_regs_enable_ecg_write_fifo(pah831x_regs *regs)
{
    pah831x_reg index = PAH831X_REG__B0_0X71;
    uint8_t value = regs->values[index];

    regs->has_values[index] = true;
    regs->values[index] = PAH_SET_BITSLICE(value, PAH831X_B0__ECG_FIFO_WRITE_MASK__POS, PAH831X_B0__ECG_FIFO_WRITE_MASK__MSK, 0);
    regs->values_has_changed[index] = true;
}

static void set_regs_enable_ecg_polar_switch(pah831x_regs *regs)
{
    pah831x_reg index = PAH831X_REG__B1_0X06;
    uint8_t value = regs->values[index];

    regs->has_values[index] = true;
    regs->values[index] = PAH_SET_BITSLICE(value, PAH831X_B1__ECG_POLAR_FLIP_ENH__POS, PAH831X_B1__ECG_POLAR_FLIP_ENH__MSK, PAH831X_B1__ECG_POLAR_FLIP_ENH__ENABLE);
    regs->values_has_changed[index] = true;
}

static void set_regs_ppg_decimation_num(pah831x_regs *regs, uint8_t ppg_decimation_num)
{
    pah831x_reg index = PAH831X_REG__B0_0X56;

    regs->has_values[index] = true;
    regs->values[index] = ppg_decimation_num;
    regs->values_has_changed[index] = true;
}

static void set_regs_ch_t_report_divider(pah831x_regs *regs, uint16_t value)
{
    uint8_t low = PAH_UINT16_LOW(value);
    uint8_t high = PAH_UINT16_HIGH(value);
    pah831x_reg low_index = PAH831X_REG__B0_0X24;
    pah831x_reg high_index = PAH831X_REG__B0_0X25;

    regs->has_values[low_index] = true;
    regs->values[low_index] = low;
    regs->values_has_changed[low_index] = true;
    regs->has_values[high_index] = true;
    regs->values[high_index] = high;
    regs->values_has_changed[high_index] = true;
}

static pah_ret write_changed_regs(pah_plat *plat, const pah831x_regs *regs)
{
    pah_ret ret;
    int i = 0;
    int last_bank = -1;

    for (i = 0; i <= PAH831X_REG__NUM; ++i)
    {
        if (regs->has_values[i] && regs->values_has_changed[i])
        {
            uint8_t bank = REG_LOOKUP_TABLE[i].bank;
            uint8_t addr = REG_LOOKUP_TABLE[i].addr;
            uint8_t value = regs->values[i];

            if (last_bank != bank)
            {
                last_bank = bank;

                ret = comm_write( PAH831X_SWITCH_BANK__ADDR, bank);
                PAH_CHECK_RET(ret);
            }
            
            ret = comm_write( addr, value);
            PAH_CHECK_RET(ret);
        }
    }

    return PAH_RET_SUCCESS;
}

static uint16_t extract_ecg_frame_num(const pah831x_regs *regs)
{
    uint8_t data0 = PAH831X_B0__FRAME_NUM_ECG_1__DEFAULT;
    uint8_t data1 = PAH831X_B0__FRAME_NUM_ECG_2__DEFAULT;

    if (regs->has_values[PAH831X_REG__B0_0X27])
        data0 = regs->values[PAH831X_REG__B0_0X27];
    if (regs->has_values[PAH831X_REG__B0_0X28])
        data1 = regs->values[PAH831X_REG__B0_0X28];

    return UINT16_FROM_UINT8(data0, data1);
}

static uint8_t extract_ecg_gain(const pah831x_regs *regs)
{
    uint8_t gain = PAH831X_B1__ECG_FE_INA_GAIN__SELECT_3;

    if (regs->has_values[PAH831X_REG__B1_0X26])
    {
        static uint8_t ECG_GAIN_TABLE[] = {
            PAH831X_B1__ECG_FE_INA_GAIN__SELECT_0,
            PAH831X_B1__ECG_FE_INA_GAIN__SELECT_1,
            PAH831X_B1__ECG_FE_INA_GAIN__SELECT_2,
            PAH831X_B1__ECG_FE_INA_GAIN__SELECT_3,
        };

        uint8_t value = PAH_GET_BITSLICE(regs->values[PAH831X_REG__B1_0X26], PAH831X_B1__ECG_FE_INA_GAIN__POS, PAH831X_B1__ECG_FE_INA_GAIN__MSK);
        gain = ECG_GAIN_TABLE[value];
    }

    return gain;
}

static void extract_ppg_ch_enh(const pah831x_regs *regs, bool ppg_ch_enh[PAH831X_PPG_CH__NUM])
{
    if (regs->has_values[PAH831X_REG__B0_0X1B])
    {
        ppg_ch_enh[PAH831X_PPG_CH__A] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_A__POS);
        ppg_ch_enh[PAH831X_PPG_CH__B] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_B__POS);
        ppg_ch_enh[PAH831X_PPG_CH__C] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_C__POS);
        ppg_ch_enh[PAH831X_PPG_CH__D] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_D__POS);
        ppg_ch_enh[PAH831X_PPG_CH__B] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_T__POS);
        }

    if (regs->has_values[PAH831X_REG__B0_0X68])
    {
        ppg_ch_enh[PAH831X_PPG_CH__E] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_E__POS);
        ppg_ch_enh[PAH831X_PPG_CH__F] = PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_F__POS);
    }
}

static uint8_t extract_ppg_ch_num(const pah831x_regs *regs)
{
    uint8_t ch_num = 0;
    int i = 0;
    bool ppg_ch_write_fifo[PAH831X_CH__PPG_NUM];

    extract_ppg_ch_write_fifo(regs, ppg_ch_write_fifo);

    for (i = 0; i < PAH831X_CH__PPG_NUM; ++i)
    {
        if (ppg_ch_write_fifo[i])
            ++ch_num;
    }

    return ch_num;
}

static void extract_ppg_ch_write_fifo(const pah831x_regs *regs, bool ppg_ch_write_fifo[PAH831X_CH__PPG_NUM])
{
    ppg_ch_write_fifo[PAH831X_CH__PPG_A1] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X50] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_A__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X50], PAH831X_B0__PPG_A__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X50], PAH831X_B0__PPG_A__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_A2] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X50] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_A__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X50], PAH831X_B0__PPG_A__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X50], PAH831X_B0__PPG_A__FIFO_WRITE_MASK__POS);

    ppg_ch_write_fifo[PAH831X_CH__PPG_B1] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X51] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_B__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X51], PAH831X_B0__PPG_B__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X51], PAH831X_B0__PPG_B__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_B2] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X51] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_B__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X51], PAH831X_B0__PPG_B__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X51], PAH831X_B0__PPG_B__FIFO_WRITE_MASK__POS);

    ppg_ch_write_fifo[PAH831X_CH__PPG_C1] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X52] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_C__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X52], PAH831X_B0__PPG_C__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X52], PAH831X_B0__PPG_C__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_C2] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X52] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_C__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X52], PAH831X_B0__PPG_C__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X52], PAH831X_B0__PPG_C__FIFO_WRITE_MASK__POS);

    ppg_ch_write_fifo[PAH831X_CH__PPG_D1] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X53] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_D__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X53], PAH831X_B0__PPG_D__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X53], PAH831X_B0__PPG_D__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_D2] =
        regs->has_values[PAH831X_REG__B0_0X1B] &&
        regs->has_values[PAH831X_REG__B0_0X53] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__CH_D__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X53], PAH831X_B0__PPG_D__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X53], PAH831X_B0__PPG_D__FIFO_WRITE_MASK__POS);

    ppg_ch_write_fifo[PAH831X_CH__PPG_E1] =
        regs->has_values[PAH831X_REG__B0_0X68] &&
        regs->has_values[PAH831X_REG__B0_0X70] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_E__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X70], PAH831X_B0__PPG_E__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X70], PAH831X_B0__PPG_E__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_E2] =
        regs->has_values[PAH831X_REG__B0_0X68] &&
        regs->has_values[PAH831X_REG__B0_0X70] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_E__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X70], PAH831X_B0__PPG_E__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X70], PAH831X_B0__PPG_E__FIFO_WRITE_MASK__POS);

    ppg_ch_write_fifo[PAH831X_CH__PPG_F1] =
        regs->has_values[PAH831X_REG__B0_0X68] &&
        regs->has_values[PAH831X_REG__B0_0X71] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_F__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X71], PAH831X_B0__PPG_F__PPG1_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X71], PAH831X_B0__PPG_F__FIFO_WRITE_MASK__POS);
    ppg_ch_write_fifo[PAH831X_CH__PPG_F2] =
        regs->has_values[PAH831X_REG__B0_0X68] &&
        regs->has_values[PAH831X_REG__B0_0X71] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X68], PAH831X_B0__CH_ENH_2__CH_F__POS) &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X71], PAH831X_B0__PPG_F__PPG2_ENH__POS) &&
        !PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X71], PAH831X_B0__PPG_F__FIFO_WRITE_MASK__POS);
}

static void extract_ppg_led(const pah831x_regs *regs, uint8_t ppg_led[PAH831X_CH__PPG_NUM])
{
    int i = 0;

    for (i = 0; i < PAH831X_CH__PPG_NUM; ++i)
    {
        pah831x_reg reg_index = PPG_LED_REG_LOOKUP_TABLE[i];

        if (regs->has_values[reg_index])
            ppg_led[i] = regs->values[reg_index];
        else
            ppg_led[i] = 0;
    }
}

static bool extract_ecg_ch_enabled(const pah831x_regs *regs)
{
    return regs->has_values[PAH831X_REG__B0_0X1B] &&
        PAH_CHECK_BIT(regs->values[PAH831X_REG__B0_0X1B], PAH831X_B0__CH_ENH_1__ECG__POS);
}

float extract_ppg_sample_rate(const pah831x_regs *regs)
{
    uint32_t report_period = extract_report_period(regs);
    uint8_t decimation_num = extract_decimation_num(regs);

    return calculate_sample_rate(report_period, decimation_num);
}

float extract_ecg_sample_rate(const pah831x_regs *regs)
{
    uint32_t report_period = extract_report_period(regs);
    uint8_t decimation_num = 1;

    return calculate_sample_rate(report_period, decimation_num);
}

static uint32_t extract_report_period(const pah831x_regs *regs)
{
    return UINT32_FROM_UINT8(regs->values[PAH831X_REG__B0_0X03], regs->values[PAH831X_REG__B0_0X04], 0, 0);
}

static uint8_t extract_decimation_num(const pah831x_regs *regs)
{
    uint8_t decimation_num = PAH_GET_BITSLICE(regs->values[PAH831X_REG__B0_0X56], PAH831X_B0__DECIMATION_NUM__POS, PAH831X_B0__DECIMATION_NUM__MSK);
    return (decimation_num > 0) ? decimation_num : 1;
}

static pah831x_ch extract_ch(const uint8_t *fifo, uint16_t data_index)
{
    pah831x_ch ch;
    uint16_t fifo_index = PAH831X_DATA_SIZE * data_index;
    uint8_t rx_tag = PAH_CHECK_BIT(fifo[fifo_index + 1], 4);
    uint8_t ch_tag = extract_ch_tag(fifo, data_index);

    switch (ch_tag)
    {
        case 0:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_A1 : PAH831X_CH__PPG_A2;
            break;
        case 1:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_B1 : PAH831X_CH__PPG_B2;
            break;
        case 2:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_C1 : PAH831X_CH__PPG_C2;
            break;
        case 3:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_D1 : PAH831X_CH__PPG_D2;
            break;
        case 4:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_E1 : PAH831X_CH__PPG_E2;
            break;
        case 5:
            ch = (rx_tag == 0) ? PAH831X_CH__PPG_F1 : PAH831X_CH__PPG_F2;
            break;
        case 6:
        default:
            ch = PAH831X_CH__ECG;
            break;
    }

    return ch;
}

static uint8_t extract_ch_tag(const uint8_t *fifo, uint16_t data_index)
{
    uint16_t fifo_index = PAH831X_DATA_SIZE * data_index;
    return PAH_GET_BITSLICE(fifo[fifo_index + 1], 0, 0x07);
}

static void select_watermarks(float ppg_sample_rate, uint8_t ppg_ch_num, float ecg_sample_rate, uint32_t batch_period, uint16_t *ppg_watermark, uint16_t *ecg_watermark, uint16_t *fifo_watermark)
{
    uint16_t select_ppg_watermark = 0;
    uint16_t select_ecg_watermark = 0;
    uint16_t select_fifo_watermark = 0;
    float select_batch_period = (float)UINT32_MAX;
    float ppg_batch_period = 0;
    float ecg_batch_period = 0;
    bool divisible = ecg_is_divisible_by_ppg(ppg_sample_rate, ecg_sample_rate);
    float ppg_sample_period = sample_rate_to_sample_period(ppg_sample_rate);
    float ecg_sample_period = sample_rate_to_sample_period(ecg_sample_rate);

    if (ppg_sample_rate > 0.0f && divisible)
    {
        select_ppg_watermark = (uint16_t)(batch_period / ppg_sample_period);
//        if (select_ppg_watermark > PAH831X_PPG_MAX_WATERMARK)
//            select_ppg_watermark = PAH831X_PPG_MAX_WATERMARK;

        ppg_batch_period = ppg_sample_period * select_ppg_watermark;
        if (select_batch_period > ppg_batch_period)
            select_batch_period = ppg_batch_period;
    }
    if (ecg_sample_rate > 0.0f)
    {
        select_ecg_watermark = (uint16_t)(batch_period / ecg_sample_period);
        if (select_ecg_watermark > PAH831X_ECG_MAX_WATERMARK)
            select_ecg_watermark = PAH831X_ECG_MAX_WATERMARK;

        ecg_batch_period = ecg_sample_period * select_ecg_watermark;
        if (select_batch_period > ecg_batch_period)
            select_batch_period = ecg_batch_period;
    }
    if (ppg_sample_rate > 0.0f && divisible && ecg_sample_rate > 0.0f)
    {
        uint16_t sample_data_count = 0;
        uint16_t max_watermark = 0;
        float sample_period = 0.0f;
        uint32_t max_batch_period = 0;

        sample_data_count += ppg_ch_num;
        sample_data_count += calculate_ecg_watermark_factor(ppg_sample_rate, ecg_sample_rate);

        max_watermark = PAH831X_MAX_DATA_COUNT / sample_data_count;

        sample_period = sample_rate_to_sample_period(ppg_sample_rate);
        max_batch_period = (uint32_t)(max_watermark * sample_period);
        if (select_batch_period > max_batch_period)
            select_batch_period = (float)max_batch_period;
    }

    if (ppg_sample_rate > 0.0f && divisible)
    {
        select_ppg_watermark = (uint16_t)(select_batch_period / ppg_sample_period);
        if (select_ppg_watermark < 1)
            select_ppg_watermark = 1;
    }
    if (ecg_sample_rate > 0.0f)
    {
        select_ecg_watermark = (uint16_t)(select_batch_period / ecg_sample_period);
        if (select_ecg_watermark < 1)
            select_ecg_watermark = 1;
        if (ppg_sample_rate > 0.0f && divisible)
        {
            uint16_t ecg_watermark_factor = calculate_ecg_watermark_factor(ppg_sample_rate, ecg_sample_rate);
            select_ecg_watermark = (select_ecg_watermark / ecg_watermark_factor) * ecg_watermark_factor;
            if (select_ecg_watermark < 1 * ecg_watermark_factor)
                select_ecg_watermark = 1 * ecg_watermark_factor;
        }
    }
    LOG_PRINT("select_ppg_watermark = %d,select_ecg_watermark =%d \n", select_ppg_watermark,select_ecg_watermark);
    select_fifo_watermark = select_ppg_watermark * ppg_ch_num + select_ecg_watermark;

    *ppg_watermark = select_ppg_watermark;
    *ecg_watermark = select_ecg_watermark;
    *fifo_watermark = select_fifo_watermark;
    
    if(select_fifo_watermark>PAH831X_MAX_DATA_COUNT)
        *fifo_watermark = 0 ;
}

static float calculate_sample_rate(uint32_t report_period, uint8_t decimation_num)
{
    //return 32000.0f / (report_period * decimation_num);
    return LPO_CLK_FREQ / (report_period * decimation_num);
}

static uint16_t calculate_ecg_watermark_factor(float ppg_sample_rate, float ecg_sample_rate)
{
    return (uint16_t)(ecg_sample_rate / ppg_sample_rate);
}

static uint8_t calculate_decimation_num(float sample_rate, uint32_t report_period)
{
   // return (uint8_t)(32000.0f / (sample_rate * report_period));
    return (uint8_t)(LPO_CLK_FREQ / (sample_rate * report_period));
}

static bool calculate_ppg_frame_period(const pah831x_regs *regs, uint16_t *ppg_frame_period)
{
    uint16_t frame_period = 0;
    uint8_t ppg_ip_stl = regs->values[PAH831X_REG__B1_0X1A];
    bool ppg_ch_enh[PAH831X_PPG_CH__NUM];

    if (!regs->has_values[PAH831X_REG__B1_0X1A])
        return false;

    memset(ppg_ch_enh, 0, sizeof(ppg_ch_enh));
    extract_ppg_ch_enh(regs, ppg_ch_enh);

    if (ppg_ch_enh[PAH831X_PPG_CH__A] && regs->has_values[PAH831X_REG__B0_0X12])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X12], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__B] && regs->has_values[PAH831X_REG__B0_0X13])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X13], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__C] && regs->has_values[PAH831X_REG__B0_0X14])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X14], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__D] && regs->has_values[PAH831X_REG__B0_0X15])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X15], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__E] && regs->has_values[PAH831X_REG__B0_0X6D])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X6D], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__F] && regs->has_values[PAH831X_REG__B0_0X6E])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X6E], ppg_ip_stl);
    if (ppg_ch_enh[PAH831X_PPG_CH__T] && regs->has_values[PAH831X_REG__B0_0X16])
        frame_period += calculate_ppg_ch_frame_period(regs->values[PAH831X_REG__B0_0X16], ppg_ip_stl);

    *ppg_frame_period = (uint16_t)(frame_period * 0.25f);
    return true;
}

static uint16_t calculate_ppg_ch_frame_period(uint8_t frame_num, uint8_t ppg_ip_stl)
{
    return ((frame_num + 1) * 64 + ppg_ip_stl) * 3;
}

static float sample_rate_to_sample_period(float sample_rate)
{
    if(sample_rate!=0)
        return 1000.0f / sample_rate; 
    else
        return 0 ;
}

static bool ecg_is_divisible_by_ppg(float ppg_sample_rate, float ecg_sample_rate)
{
    uint32_t ppg_rate = (uint32_t)ppg_sample_rate;
    uint32_t ecg_rate = (uint32_t)ecg_sample_rate;

    if (ppg_rate == 0)
        return true;

    return (ecg_rate % ppg_rate) == 0;
}

static int32_t cvt24bit(uint32_t val)
{
    val &= 0xffffff;  // limit to 24 bits -- may not be necessary
    if (val >= ((uint32_t)1 << 23))
        return (int32_t)val - ((uint32_t)1 << 24);
    else
        return val;
}

// 现在直接调用pah831x_comm.c中定义的函数，不需要在这里再次定义
// 因为此函数已在pah831x_comm.c中定义，这里只需确保声明正确
