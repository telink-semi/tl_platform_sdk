/********************************************************************************************************
 * @file    lpd.h
 *
 * @brief   This is the header file for tl753x
 *
 * @author  Driver Group
 * @date    2025
 *
 * @par     Copyright (c) 2025, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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

/*For internal testing purposes only. No user modifications required.*/
#define INNER_TEST_CHN_EN 0 
/*
afe3v_reg20<1>,afe3v_reg16<3>,afe3v_reg0b<6:4>  | afe3v_reg0b<2:1>lpd_refscale_e << 8
*/
typedef enum
{
    //prescale=3 (×1)
    LPD_TRIG_POINT_0P8000 = 8 | 3 << 8,
    LPD_TRIG_POINT_0P8250 = 9 | 3 << 8,
    LPD_TRIG_POINT_0P8500 = 10 | 3 << 8,
    LPD_TRIG_POINT_0P8750 = 11 | 3 << 8,
    LPD_TRIG_POINT_0P9000 = 12 | 3 << 8,
    LPD_TRIG_POINT_0P9250 = 13 | 3 << 8,
    LPD_TRIG_POINT_0P9500 = 14 | 3 << 8,
    LPD_TRIG_POINT_0P9750 = 15 | 3 << 8,

    LPD_TRIG_POINT_1P067 = 8 | 2 << 8,
    LPD_TRIG_POINT_1P100 = 9 | 2 << 8,
    LPD_TRIG_POINT_1P133 = 10 | 2 << 8,
    LPD_TRIG_POINT_1P167 = 11 | 2 << 8,
    LPD_TRIG_POINT_1P200 = 12 | 2 << 8,
    LPD_TRIG_POINT_1P233 = 13 | 2 << 8,
    LPD_TRIG_POINT_1P267 = 14 | 2 << 8,
    LPD_TRIG_POINT_1P300 = 15 | 2 << 8,

   //prescale=1 (×2)
   LPD_TRIG_POINT_1P6000 = 8 | 1 << 8,
   LPD_TRIG_POINT_1P6500 = 9 | 1 << 8,
   LPD_TRIG_POINT_1P7000 = 10 | 1 << 8,
   LPD_TRIG_POINT_1P7500 = 11 | 1 << 8,
   LPD_TRIG_POINT_1P8500 = 13 | 1 << 8,
   LPD_TRIG_POINT_1P9500 = 15 | 1 << 8,
   
   LPD_TRIG_POINT_1P7667 = 16 | 1 << 8,
   LPD_TRIG_POINT_1P8000 = 17 | 1 << 8,
   LPD_TRIG_POINT_1P8333 = 18 | 1 << 8,
   LPD_TRIG_POINT_1P8667 = 19 | 1 << 8,
   LPD_TRIG_POINT_1P9000 = 20 | 1 << 8,
   LPD_TRIG_POINT_1P9333 = 21 | 1 << 8,
   LPD_TRIG_POINT_1P9667 = 22 | 1 << 8,
   LPD_TRIG_POINT_2P0000 = 23 | 1 << 8,
   LPD_TRIG_POINT_2P0333 = 24 | 1 << 8,
   LPD_TRIG_POINT_2P0667 = 25 | 1 << 8,
   LPD_TRIG_POINT_2P1000 = 26 | 1 << 8,
   LPD_TRIG_POINT_2P1333 = 27 | 1 << 8,
   LPD_TRIG_POINT_2P1667 = 28 | 1 << 8,
   LPD_TRIG_POINT_2P2000 = 29 | 1 << 8,
   LPD_TRIG_POINT_2P2333 = 30 | 1 << 8,
   LPD_TRIG_POINT_2P2667 = 31 | 1 << 8,
} lpd_threshold_vol_e;

typedef enum
{
    LPD_REFSCALE_1F4 = 0,
    LPD_REFSCALE_1F2 = 1,
    LPD_REFSCALE_3F4 = 2,
    LPD_REFSCALE_1F1 = 3,
} lpd_refscale_e;

typedef enum
{
#if INNER_TEST_CHN_EN
    LPD_CHN_SEL_GND = 0,
    LPD_CHN_SEL_AVDD_0P8 = 1,
    LPD_CHN_SEL_DVDD2 = 2,
    LPD_CHN_SEL_DVDD1 = 3,
    LPD_CHN_SEL_AVDD2 = 4,
    LPD_CHN_SEL_AVDD1 = 5,
    LPD_CHN_SEL_VDDIO_1P8 = 6,
#endif
    LPD_CHN_SEL_VDDIO_3P3 = 7,
} lpd_chsel_supply_detect_e;
typedef enum
{
    LPD_VREF_FROM_BG   = 0,
    LPD_VREF_FROM_UVLO = 1,
} lpd_vref_from_e;
static _always_inline void lpd_set_refscale(lpd_refscale_e refscale)
{
    analog_write_reg8(areg_aon_0x0b, (analog_read_reg8(areg_aon_0x0b) & (~FLD_REFSCALE)) | (refscale << 1));
}
static _always_inline void lpd_set_chsel_supply_detect(lpd_chsel_supply_detect_e chsel)
{
    analog_write_reg8(areg_aon_0x0a, (analog_read_reg8(areg_aon_0x0a) & (~FLD_CHSEL_SUPPLY_DETECT)) | (chsel << 4));
}

static _always_inline void lpd_set_vref(lpd_vref_from_e vref)
{
    analog_write_reg8(areg_aon_0x20, (analog_read_reg8(areg_aon_0x20) & (~FLD_REL_MODEL_SEL_SUPPLY_DETECT)) | (vref << 1));
}
/**
 * @brief       This function is used to select the MSPI or MSPI and MCU that is reset hold(not release) when LPD is triggered.
 * @param[in]   mcu_reset_hold_en -Whether to enable MCU reset hold
 * @return      none.
 * @note        lpd_trigger_reset_config_and_enable() must be called at least 100 us after lpd_ana_enable().
 *              Otherwise, the LPD may be erroneously triggered during power-up or wake-up from sleep, causing the chip to crash.
 */
static _always_inline void lpd_trigger_reset_config_and_enable(unsigned char mcu_reset_hold_en)
{
    if (mcu_reset_hold_en) {
        reg_lpd_ctrl |= (FLD_LPD_FLASH_SEL | FLD_LPD_FLASH_RST_MCU);//mspi and mcu reset hold, not release
    } else {
        reg_lpd_ctrl |= FLD_LPD_FLASH_SEL;//mspi reset hold, not release
    }
    reg_lpd_int_status |= FLD_LPD_FLASH_STATUS;//clear lpd irq status to prevent accidental triggering
    reg_lpd_ctrl |= FLD_LPD_FLASH_EN;//lpd digital enable
}

static _always_inline void lpd_ana_enable(void)
{
    analog_write_reg8(areg_aon_0x13, (analog_read_reg8(areg_aon_0x13) & (~FLD_PD_SUPPLY_DETECT)));//lpd analog configuration must be set before lpd digital configuration, otherwise lpd may be triggered abnormally.
}

static _always_inline void lpd_disable(void)
{
    reg_lpd_ctrl &= ~(FLD_LPD_FLASH_SEL | FLD_LPD_FLASH_EN | FLD_LPD_FLASH_RST_MCU);//lpd digital disable
    analog_write_reg8(areg_aon_0x13, analog_read_reg8(areg_aon_0x13) | FLD_PD_SUPPLY_DETECT);//power down the lpd analog block
}

/**
 * @brief       This function serves to protect the flash during the chip power-down process.
 * @return      none.
 * @note       -# In order to improve the robustness of the chip during high-speed operation, the low power detection (LPD) is used to
 *              protect the flash during power-down of the chip .
 *             -# This feature is enabled by default, and the chip power supply voltage is limited to 2.4V to 4.5V.
 */
void lpd_power_down_protect_ana_config(lpd_chsel_supply_detect_e chsel, lpd_threshold_vol_e trig_point);

/**
 * @brief       This function serves to protect the flash during the chip power-down process for deep retention wake up.
 * @return      none.
 * @note       -# In order to improve the robustness of the chip during high-speed operation, the low power detection (LPD) is used to
 *              protect the flash during power-down of the chip .
 *             -# This feature is enabled by default, and the chip power supply voltage is limited to 2.4V to 4.5V.
 */
void lpd_power_down_protect_ana_config_for_deep_ret(void);
