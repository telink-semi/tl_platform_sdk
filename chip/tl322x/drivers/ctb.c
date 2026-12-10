/********************************************************************************************************
 * @file    ctb.c
 *
 * @brief   This is the source file for tl322x
 *
 * @author  Driver Group
 * @date    2026
 *
 * @par     Copyright (c) 2023, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/
#include "ctb.h"
#include <stdbool.h>
#include "reg_include/register.h"
#include "gpio.h"
#include "lpc.h"
#include "lib/include/stimer.h"

/** @brief  Mapping from CTB channel number to GPIO pin.
 *  @note   Channels 0-7 use GPIO_PC0-PC7, channels 8-15 use GPIO_PB0-PB7.
 */
static volatile const gpio_pin_e ctb_in_pins[CTB_CHN_NUM_MAX] = {
    GPIO_PC0,   // CTB_IN0  - Channel 0
    GPIO_PC1,   // CTB_IN1  - Channel 1
    GPIO_PC2,   // CTB_IN2  - Channel 2
    GPIO_PC3,   // CTB_IN3  - Channel 3
    GPIO_PC4,   // CTB_IN4  - Channel 4
    GPIO_PC5,   // CTB_IN5  - Channel 5
    GPIO_PC6,   // CTB_IN6  - Channel 6
    GPIO_PC7,   // CTB_IN7  - Channel 7
    GPIO_PB0,   // CTB_IN8  - Channel 8
    GPIO_PB1,   // CTB_IN9  - Channel 9
    GPIO_PB2,   // CTB_IN10 - Channel 10
    GPIO_PB3,   // CTB_IN11 - Channel 11
    GPIO_PB4,   // CTB_IN12 - Channel 12
    GPIO_PB5,   // CTB_IN13 - Channel 13
    GPIO_PB6,   // CTB_IN14 - Channel 14
    GPIO_PB7    // CTB_IN15 - Channel 15
};

/**
 * @brief       The threshold value for each channel.
 */
static volatile unsigned int ctb_threshold[CTB_CHN_NUM_MAX] = {
    100,    // Channel 0 threshold
    100,    // Channel 1 threshold
    100,    // Channel 2 threshold
    100,    // Channel 3 threshold
    100,    // Channel 4 threshold
    100,    // Channel 5 threshold
    100,    // Channel 6 threshold
    100,    // Channel 7 threshold
    100,    // Channel 8 threshold
    100,    // Channel 9 threshold
    100,    // Channel 10 threshold
    100,    // Channel 11 threshold
    100,    // Channel 12 threshold
    100,    // Channel 13 threshold
    100,    // Channel 14 threshold
    100     // Channel 15 threshold
};

static unsigned int g_ctb_error_timeout_us = 1000000; /**< Timeout value (in microseconds) for CTB calibration wait loops */

/**
 * @brief       This function serves to enable the specified CTB channels.
 * @param[in]   chn_mask - the channel bitmask to be enabled.
 * @return      none
 */
static inline void ctb_channel_en(unsigned int chn_mask)
{
    analog_write_reg16(areg_0x95, analog_read_reg16(areg_0x95) | chn_mask);//channel enable
}

/**
 * @brief       This function serves to directly set the CTB channel enable register (overwrite, not read-modify-write).
 * @param[in]   chn - the channel bitmask to write directly to register areg_0x95.
 * @return      none
 * @note        Unlike ctb_channel_en(), this replaces the entire register value instead of OR-ing.
 *              Used during calibration to ensure only the target channel is enabled.
 */
static inline void ctb_single_channel_en(ctb_channel_e chn)
{
    analog_write_reg16(areg_0x95, chn);
}

/**
 * @brief       This function serves to get the calibration finished status (inverted for wait condition use).
 * @param[in]   none
 * @return      calibration done status.
 * @retval      false  - calibration finished.
 * @retval      true   - calibration not finished.
 * @note        Reads bit[0] of register areg_0x1f7 (1: calibration finished). The return value is
 *              inverted so that it can be used directly as the condition of wait_condition_fails_or_timeout().
 */
static inline bool ctb_get_calib_done(void)
{
    return !(analog_read_reg8(areg_0x1f7) & BIT(0));
}

/**
 * @brief       This function serves to clear all CTB channel interrupts.
 * @param[in]   none
 * @return      none
 * @note        Writes 0xffff to register areg_0x9a (16-bit) to set all channel IRQ clear bits,
 *              then writes 0x0000 to de-assert the clear pulse.
 */
static inline void ctb_clr_all_irq(void)
{
    analog_write_reg16(areg_0x9a, 0xffff);
    analog_write_reg16(areg_0x9a, 0x0);
}

/**
 * @brief       This function serves to configure the CTB clock and reset control register.
 * @param[in]   clk_cfg - value to write to register areg_0x94.
 *                        bit[0]: CTB_CLK_EN (CTB clock enable),
 *                        bit[1]: CTB_RST_SYNC (synchronous reset for CTB registers).
 * @return      none
 */
static inline void ctb_clk_rst_cfg(unsigned char clk_cfg)
{
    analog_write_reg8(areg_0x94, clk_cfg);
}

/**
 * @brief       This function serves to enable the calib clock for CTB.
 * @param[in]   none
 * @return      none
 * @note        Writes 0x02 to register areg_0x1ee to set bit[1].
 */
static inline void ctb_calib_clk_en(void)
{
    analog_write_reg8(areg_0x1ee, 0x02);
}

/**
 * @brief       This function serves to disable the calib clock for CTB.
 * @param[in]   none
 * @return      none
 * @note        Clears bit[1] in register areg_0x1ee.
 */
static inline void ctb_calib_clk_dis(void)
{
    analog_write_reg8(areg_0x1ee, analog_read_reg8(areg_0x1ee) & (~BIT(1)));
}

/**
 * @brief       This function serves to enable the min/max tracking for CTB calibration.
 * @param[in]   none
 * @return      none
 * @note        Sets bit[0] in register areg_0x1ee. Used during threshold calibration.
 */
static inline void ctb_min_max_en(void)
{
    analog_write_reg8(areg_0x1ee, analog_read_reg8(areg_0x1ee) | BIT(0));
}

/**
 * @brief       This function serves to set the CTB calibration control register.
 * @param[in]   calib - value to write to register areg_0x99.
 *                      bit[0]: FLD_CTB_CALBR_EN,
 *                      bit[1]: FLD_CTB_CALBR_FINISHED_FLAG_RST,
 *                      bit[2]: FLD_CTB_CALBR_TYPE,
 *                      bit[3]: FLD_CTB_CALBR_RST,
 *                      bits[4:5]: FLD_CTB_CALBR_ITERATION_NUM.
 * @return      none
 */
static inline void ctb_set_calib_ctrl(unsigned char calib)
{
    analog_write_reg8(areg_0x99, calib);
}

/**
 * @brief       This function serves to set the CTB scan time target.
 * @param[in]   none
 * @return      none
 * @note        Writes 0x0f to register areg_0x9d (scan time for channels 0-7).
 */
static inline void ctb_set_scan_time(void)
{
    analog_write_reg16(areg_0x9d, 0x0f);
}

/**
 * @brief       This function serves to set the Slew Rate Limiter (SRL) filter step size.
 * @param[in]   step - step size value (register areg_0x93, bits[4:0]).
 * @return      none
 */
static inline void ctb_set_srl_step_size(unsigned char step)
{
    analog_write_reg8(areg_0x93, step);
}

/**
 * @brief       This function serves to set the number of cycles per sample.
 * @param[in]   none
 * @return      none
 * @note        Writes 0x1f to register areg_0x97 (cycles per sample for channels 0-7).
 */
static inline void ctb_set_cycles_per_sample(void)
{
    analog_write_reg16(areg_0x97, 0x1f);
}

/**
 * @brief       This function serves to set the debounce and SRL filter parameters.
 * @param[in]   filter   - number of samples per reading for SRL filter (register areg_0x91, bits[7:4]).
 * @param[in]   debounce - number of successive touched readings before firing IRQ (register areg_0x91, bits[3:0]).
 * @return      none
 */
static inline void ctb_set_debounce_srl_filter(unsigned char filter, unsigned char debounce)
{
    analog_write_reg8(areg_0x91, (unsigned char)(filter << 4 | debounce));
}

/**
 * @brief       This function serves to configure the filter settings.
 * @param[in]   mode - SRL scan history selection (0: use new sample, 1: use previous reading) (register areg_0x92, bit[7]).
 * @param[in]   sign - filter sign selection (0: add, 1: minus) (register areg_0x92, bit[6]).
 * @param[in]   coff - Butterworth filter coefficient masks (register areg_0x92, bits[5:0]).
 * @return      none
 */
static inline void ctb_set_filter_cfg(unsigned char mode, unsigned char sign, unsigned char coff)
{
    analog_write_reg8(areg_0x92, (unsigned char)(mode << 7 | sign << 6 | coff));
}

/**
 * @brief       This function serves to enable the CTB error interrupt.
 * @param[in]   none
 * @return      none
 * @note        Writes 0x03 to register areg_0x9c (enables error IRQ bits[1:0]).
 */
static inline void ctb_error_irq_en(void)
{
    analog_write_reg8(areg_0x9c, 0x03);
}

/**
 * @brief       This function serves to set the filter gain selection (output divider).
 * @param[in]   gain - gain value (register areg_0x9f, bits[2:0]).
 *                     000: /1, 001: /2, 010: /4, 011: /8,
 *                     100: /16, 101: /32, 110: /64, 111: /128.
 * @return      none
 */
static inline void ctb_set_filter_gain_sel(unsigned char gain)
{
    analog_write_reg8(areg_0x9f, gain);
}

/**
 * @brief       This function serves to enable the CTB scan.
 * @param[in]   none
 * @return      none
 * @note        Sets scan_en bit (bit[2]) in register areg_0xb0.
 */
static inline void ctb_scan_en(void)
{
    analog_write_reg8(areg_0xb0, analog_read_reg8(areg_0xb0) | BIT(2));
}

/**
 * @brief       This function serves to calibrate the channel switch capacitor.
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Reads the calibrated value from register areg_0x1ef (reference value),
 *              subtracts 30 as offset, and writes to the channel's switch_cap_val register:
 *                - Channel 0: register areg_0x87
 *                - Channel 1: register areg_0x89
 *                - Channels 2-15: register areg_0x1d2 + (chn-2)*2
 */
static void ctb_calib_chn_switch_cap(ctb_chn_num_e chn)
{
    if (chn == CTB_CHN_NUM_0)
    {
        analog_write_reg16(areg_0x87, (analog_read_reg16(areg_0x1ef) - 30));
    } else if (chn == CTB_CHN_NUM_1)
    {
        analog_write_reg16(areg_0x89, (analog_read_reg16(areg_0x1ef) - 30));
    } else
    {
        analog_write_reg16(areg_0x1d2 + (chn - 2) * 2, (analog_read_reg16(areg_0x1ef) - 30));
    }
}

/**
 * @brief       This function serves to calibrate the channel threshold.
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Reads the calibrated value from register areg_0x1ef (reference value),
 *              adds ctb_threshold as margin, and writes to the channel's threshold register:
 *                - Channel 0: register areg_0x83
 *                - Channel 1: register areg_0x85
 *                - Channels 2-15: register areg_0x1b6 + (chn-2)*2
 */
static void ctb_calib_chn_threshold(ctb_chn_num_e chn)
{
    if (chn == CTB_CHN_NUM_0)
    {
        analog_write_reg16(areg_0x83, (analog_read_reg16(areg_0x1ef) + ctb_threshold[chn]));
    } else if (chn == CTB_CHN_NUM_1)
    {
        analog_write_reg16(areg_0x85, (analog_read_reg16(areg_0x1ef) + ctb_threshold[chn]));
    } else
    {
        analog_write_reg16(areg_0x1b6 + (chn - 2) * 2, (analog_read_reg16(areg_0x1ef) + ctb_threshold[chn]));
    }
}

/**
 * @brief       This function serves to set the large step and fine step capacitor values.
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Writes 0x1216 to the channel's step capacitor config register:
 *                - Channel 0: register areg_0x8b (large step & fine step combined)
 *                - Channel 1: register areg_0x8d
 *                - Channels 2-15: register areg_0x19a + (chn-2)*2
 *              The value 0x1216 encodes both large_step and fine_step capacitor settings.
 */
static void ctb_set_lstep_fstep_cap(ctb_chn_num_e chn)
{
    if (chn == CTB_CHN_NUM_0)
    {
        analog_write_reg16(areg_0x8b, 0x1216);
    } else if (chn == CTB_CHN_NUM_1)
    {
        analog_write_reg16(areg_0x8d, 0x1216);
    } else
    {
        analog_write_reg16(areg_0x19a + (chn - 2) * 2, 0x1216);
    }
}

/**
 * @brief       This function serves to set the default switch capacitor value (pre-calibration).
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Writes 0x1fff (maximum value) to the channel's switch_cap_val register:
 *                - Channel 0: register areg_0x87
 *                - Channel 1: register areg_0x89
 *                - Channels 2-15: register areg_0x1d2 + (chn-2)*2
 */
static void ctb_set_default_switch_cap(ctb_chn_num_e chn)
{
    if (chn == CTB_CHN_NUM_0)
    {
        analog_write_reg16(areg_0x87, 0x1fff);
    } else if (chn == CTB_CHN_NUM_1)
    {
        analog_write_reg16(areg_0x89, 0x1fff);
    } else
    {
        analog_write_reg16(areg_0x1d2 + (chn - 2) * 2, 0x1fff);
    }
}

/**
 * @brief       This function serves to perform the first stage calibration (switch capacitor calibration).
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Configures the channel and calibration engine, enables scan,
 *              sets default threshold and switch capacitor values, clears IRQ
 *              mask during calibration, and starts calibration with
 *              FLD_CTB_CALBR_CAP type. The result is read back in ctb_calib().
 */
static void ctb_cap_calib(ctb_chn_num_e chn)
{
    ctb_clk_rst_cfg(0x00);
    ctb_single_channel_en(BIT(chn));
    // ctb_chn_irq_en(BIT(chn));
    ctb_set_calib_ctrl(0x2f);
    ctb_set_calib_ctrl(0x2d);
    ctb_set_srl_step_size(0x25);
    ctb_calib_clk_en();
    ctb_clk_rst_cfg(0x01);
    ctb_calib_clk_en();
    ctb_set_scan_time();
    ctb_single_channel_en(BIT(chn));
    // ctb_chn_irq_en(BIT(chn));
    ctb_set_cycles_per_sample();
    ctb_set_debounce_srl_filter(0x2, 0x2);
    ctb_set_srl_step_size(0x25);
    ctb_set_filter_cfg(0x0, 0x0, 0x0);
    ctb_set_filter_gain_sel(0x00);
    ctb_error_irq_en();
    ctb_calib_chn_threshold(chn);
    ctb_set_lstep_fstep_cap(chn);
    ctb_set_default_switch_cap(chn);
    // pm_set_ctb_irq_mask();
    ctb_scan_en();
    ctb_clk_rst_cfg(0x03);
    /* Wait for RST to take effect */
    delay_us(65);
    ctb_clk_rst_cfg(0x01);
    ctb_set_calib_ctrl(0x25);
    ctb_clr_all_irq();
}

/**
 * @brief       This function serves to perform the second stage calibration (threshold calibration).
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Similar to ctb_cap_calib(), but enables min/max tracking and
 *              sets default threshold value. Uses FLD_CTB_CALBR_THRESHOLD type.
 *              The result is read back in ctb_calib().
 */
static void ctb_threshold_calib(ctb_chn_num_e chn)
{
    ctb_clk_rst_cfg(0x00);
    ctb_single_channel_en(BIT(chn));
    // ctb_chn_irq_en(BIT(chn));
    ctb_set_calib_ctrl(0x2f);
    ctb_set_calib_ctrl(0x29);
    ctb_set_srl_step_size(0x25);
    ctb_calib_clk_en();
    ctb_min_max_en();
    ctb_clk_rst_cfg(0x01);
    ctb_set_scan_time();
    ctb_single_channel_en(BIT(chn));
    // ctb_chn_irq_en(BIT(chn));
    ctb_set_cycles_per_sample();
    ctb_set_debounce_srl_filter(0x2, 0x2);
    ctb_set_srl_step_size(0x25);
    ctb_set_filter_cfg(0x0, 0x0, 0x0);
    ctb_set_filter_gain_sel(0x00);
    ctb_error_irq_en();
    ctb_set_lstep_fstep_cap(chn);
    ctb_scan_en();
    ctb_clk_rst_cfg(0x03);
    /* Wait for RST to take effect */
    delay_us(65);
    ctb_clk_rst_cfg(0x01);
    ctb_set_calib_ctrl(0x21);
    ctb_clr_all_irq();
}

/**
 * @brief       This function serves to configure the CTB touch scan parameters.
 * @param[in]   chn_mask - the channel bitmask to be configured.
 * @return      none
 */
static void ctb_param_config(unsigned int chn_mask)
{
    // ctb_calib_clk_dis();
    ctb_set_calib_ctrl(0x00);
    ctb_set_scan_time();
    ctb_channel_en(chn_mask);
    ctb_set_cycles_per_sample();
    ctb_set_debounce_srl_filter(0x2, 0x2);
    ctb_set_srl_step_size(0x05);
    ctb_set_filter_gain_sel(0x03);
    ctb_set_filter_cfg(0x0, 0x0, 0x03);
    for (unsigned char i = 0; i < 16; i++) {
        if (chn_mask & BIT(i)) {
            ctb_set_lstep_fstep_cap(i);
        }
    }
    ctb_scan_en();
}

/**
 * @brief     This function serves to record the api status.
 * @param[in] ctb_error_timeout_code - ctb_api_error_code_e.
 * @return    none.
 * @note      This function can be rewritten according to the application scenario,The parameters of the interface are useless(only one reason for an error,do not need to use enumeration to distinguish it),
 *            if record the details of the reason, can implement it by yourself,trng_hw_reset must be called.
 */
__attribute__((weak)) void ctb_timeout_handler(unsigned int ctb_error_timeout_code)
{
    (void)ctb_error_timeout_code;
}

/**
 * @brief       This function serves to calibrate CTB for a single channel.
 * @param[in]   chn - channel number.
 * @return      none
 * @note        Two-stage calibration:
 *              1. ctb_cap_calib(): switch capacitor calibration, waits for done,
 *                 then reads back the result via ctb_calib_chn_switch_cap().
 *              2. ctb_threshold_calib(): threshold calibration, waits for done,
 *                 then reads back the result via ctb_calib_chn_threshold().
 */
static void ctb_calib(ctb_chn_num_e chn)
{
    ctb_cap_calib(chn);
    wait_condition_fails_or_timeout(ctb_get_calib_done, g_ctb_error_timeout_us, ctb_timeout_handler, (unsigned int)0);
    ctb_calib_chn_switch_cap(chn);
    ctb_threshold_calib(chn);
    wait_condition_fails_or_timeout(ctb_get_calib_done, g_ctb_error_timeout_us, ctb_timeout_handler, (unsigned int)0);
    ctb_calib_chn_threshold(chn);
}

/**
 * @brief       This function serves to configure the GPIO pin for CTB function.
 * @param[in]   pin - the GPIO pin to be configured as CTB input.
 * @return      none
 * @note        Sets the pin's analog function register based on the pin's bit
 *              position, clears digital input, and sets output enable.
 */
static void ctb_set_pin(gpio_pin_e pin)
{
    unsigned char bit = pin & 0xff;
    unsigned int addr = areg_0x17 + (pin >> 8) * 2;
    unsigned short data = analog_read_reg16(addr) & ~(0x03 << (bit == 0x80 ? 14 : bit == 0x40 ? 12 : bit == 0x20 ? 10 : bit == 0x10 ? 8 : bit == 0x08 ? 6 : bit == 0x04 ? 4 : bit == 0x02 ? 2 : 0));
    BM_SET(reg_gpio_func(pin), bit);
    BM_CLR(reg_gpio_ie(pin), bit);
    BM_SET(reg_gpio_oen(pin), bit);
    analog_write_reg16(addr, data);
}

/**
 * @brief       This function serves to manually configure the sensitivity threshold for specified CTB channels.
 * @param[in]   chn_mask - bitmask of channels to configure (e.g., BIT(0) | BIT(1) for channels 0 and 1).
 * @param[in]   sensitivity - the sensitivity threshold value to set for each channel in chn_mask.
 * @return      none
 * @note        If this API is not called, the default values will be used.
 *              Smaller sensitivity value → higher sensitivity, but also more susceptible to false triggers.
 *              Sensitivity config must come before ctb_init.
 *              This API supports multiple calls for separate channel sensitivity setup.
 */
void ctb_sensitivity_manual_config(unsigned int chn_mask, unsigned int sensitivity)
{
    unsigned int mask = (CTB_CHANNEL_MASK & chn_mask);
    // Set threshold for all channels
    while (mask) {
        unsigned char i = (unsigned char)BIT_LOW_BIT(mask);
        ctb_threshold[i] = sensitivity;
        mask &= mask - 1;   // Clear the lowest set bit
    }
}

/**
 * @brief       This function serves to enable CTB.
 * @return      none
 * @note        Resets the CTB block and enables the CTB clock.
 */
void ctb_enable(void)
{
    ctb_clk_rst_cfg(0x02);
    /* Wait for RST to take effect */
    delay_us(65);
    ctb_clk_rst_cfg(0x00);
    ctb_clk_rst_cfg(0x01);
}

/**
 * @brief       This function serves to disable CTB.
 * @return      none
 * @note        Disables the CTB clock.
 */
void ctb_disable(void)
{
    ctb_clk_rst_cfg(0x00);
}

/**
 * @brief       This function serves to initialize the CTB module with specified channels.
 * @param[in]   chn_mask - bitmask of channels to initialize (e.g., BIT(0) | BIT(1) for channels 0 and 1).
 * @return      none
 * @note        Performs the full initialization sequence:
 *              1. Enable NVM IO.
 *              2. For each channel in chn_mask: configure GPIO pin.
 *              3. For each channel in chn_mask: perform calibration.
 *              4. Configure CTB touch scan parameters.
 */
void ctb_init(unsigned int chn_mask)
{
    // Enable NVM register access
    reg_nvm_ctrl0 |= FLD_REG_EN_IO_NVM;

    unsigned int mask = (CTB_CHANNEL_MASK & chn_mask);
    // Configure input pins for all channels
    while (mask) {
        unsigned char i = (unsigned char)BIT_LOW_BIT(mask);
        ctb_set_pin(ctb_in_pins[i]);
        mask &= mask - 1;   // Clear the lowest set bit
    }

    mask = (CTB_CHANNEL_MASK & chn_mask);
    // Calibrate all channels
    while (mask) {
        unsigned char i = (unsigned char)BIT_LOW_BIT(mask);
        ctb_calib(i);
        mask &= mask - 1;
    }
    mask = (CTB_CHANNEL_MASK & chn_mask);
    ctb_param_config(mask);
}
