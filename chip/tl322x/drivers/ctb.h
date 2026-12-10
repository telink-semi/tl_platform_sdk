/********************************************************************************************************
 * @file    ctb.h
 *
 * @brief   This is the header file for tl322x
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
#pragma once

#include "lib/include/analog.h"
#include "reg_include/register.h"

#define CTB_CHANNEL_MASK (0xFFFF)

/**
 * @brief   Definition of CTB channel bits (bitmask).
 * @note    Combine these bit values to build the channel mask used by
 *          ctb_init() and ctb_sensitivity_manual_config().
 */
typedef enum
{
    CTB_CHANNEL_0 = BIT(0),
    CTB_CHANNEL_1 = BIT(1),
    CTB_CHANNEL_2 = BIT(2),
    CTB_CHANNEL_3 = BIT(3),
    CTB_CHANNEL_4 = BIT(4),
    CTB_CHANNEL_5 = BIT(5),
    CTB_CHANNEL_6 = BIT(6),
    CTB_CHANNEL_7 = BIT(7),
    CTB_CHANNEL_8 = BIT(8),
    CTB_CHANNEL_9 = BIT(9),
    CTB_CHANNEL_10 = BIT(10),
    CTB_CHANNEL_11 = BIT(11),
    CTB_CHANNEL_12 = BIT(12),
    CTB_CHANNEL_13 = BIT(13),
    CTB_CHANNEL_14 = BIT(14),
    CTB_CHANNEL_15 = BIT(15),
} ctb_channel_e;

/**
 * @brief   Definition of CTB channel numbers (ordinal, 0-15).
 * @note    CTB_CHN_NUM_MAX marks the total number of channels (16).
 */
typedef enum
{
    CTB_CHN_NUM_0 =  0,
    CTB_CHN_NUM_1 =  1,
    CTB_CHN_NUM_2 =  2,
    CTB_CHN_NUM_3 =  3,
    CTB_CHN_NUM_4 =  4,
    CTB_CHN_NUM_5 =  5,
    CTB_CHN_NUM_6 =  6,
    CTB_CHN_NUM_7 =  7,
    CTB_CHN_NUM_8 =  8,
    CTB_CHN_NUM_9 =  9,
    CTB_CHN_NUM_10 =  10,
    CTB_CHN_NUM_11 =  11,
    CTB_CHN_NUM_12 =  12,
    CTB_CHN_NUM_13 =  13,
    CTB_CHN_NUM_14 =  14,
    CTB_CHN_NUM_15 =  15,
    CTB_CHN_NUM_MAX,
} ctb_chn_num_e;

/**
 * @brief   Definition of CTB calibration type selection.
 * @note    Indicates which value the calibration engine outputs: the updated
 *          threshold value or the updated switch_cap value.
 */
typedef enum
{
    FLD_CTB_CALBR_THRESHOLD    = 0,    /**< Output updated threshold value  */
    FLD_CTB_CALBR_CAP          = 1,    /**< Output updated switch_cap_val   */
} ctb_calbr_type_e;

/**
 * @brief       This function serves to enable the CTB interrupts for the channels set in chn_mask.
 * @param[in]   chn_mask - the channel bitmask to enable interrupt for (0-15).
 * @return      none
 * @note        This writes the whole register (all desired channels must be supplied in a single call).
 */
static inline void ctb_chn_irq_en(unsigned int chn_mask)
{
    analog_write_reg16(areg_0x8f, chn_mask);
}

/**
 * @brief       This function serves to enable CTB as a wakeup source.
 * @param[in]   none
 * @return      none
 * @note        Enables the CTB wakeup bit (bit[5]) in register areg_0x4b.
 */
static inline void ctb_irq_enable(void)
{
    analog_write_reg8(areg_0x4b, analog_read_reg8(areg_0x4b) | BIT(5));
}

/**
 * @brief       This function serves to set the CTB interrupt mask.
 * @param[in]   none
 * @return      none
 * @note        Sets bit[5] in register areg_0x73 to enable CTB interrupt in the top-level interrupt controller.
 */
static inline void pm_set_ctb_irq_mask(void)
{
    analog_write_reg8(areg_0x73, analog_read_reg8(areg_0x73) | BIT(5));
}

/**
 * @brief       This function serves to get the CTB interrupt status.
 * @param[in]   none
 * @return      the interrupt status register value (register areg_0x64).
 * @note        Bit[4]: CTB_ERROR_IRQ, Bit[5]: CTB_IRQ.
 */
static inline unsigned char ctb_get_irq_status(void)
{
    return analog_read_reg8(areg_0x64);
}

/**
 * @brief       This function serves to get the CTB interrupt status per channel.
 * @param[in]   none
 * @return      the channel interrupt status register value (register areg_0xab, 16-bit).
 * @note        Each bit corresponds to one channel's interrupt status.
 */
static inline unsigned short ctb_get_chn_irq_status(void)
{
    return analog_read_reg16(areg_0xab);
}

/**
 * @brief       This function serves to clear the CTB interrupt for specified channels.
 * @param[in]   chn - the channel bitmask to be cleared (register areg_0x9a).
 * @return      none
 */
static inline void ctb_clr_irq(ctb_channel_e chn)
{
    analog_write_reg16(areg_0x9a, chn);
    analog_write_reg16(areg_0x9a, analog_read_reg16(areg_0x9a) & (~chn));
}

/**
 * @brief       This function serves to enable CTB.
 * @return      none
 * @note        Resets the CTB block and enables the CTB clock.
 */
void ctb_enable(void);

/**
 * @brief       This function serves to disable CTB.
 * @return      none
 * @note        Disables the CTB clock.
 */
void ctb_disable(void);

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
void ctb_sensitivity_manual_config(unsigned int chn_mask, unsigned int sensitivity);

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
void ctb_init(unsigned int chn_mask);
