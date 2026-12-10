/********************************************************************************************************
 * @file    lpd.c
 *
 * @brief   This is the source file for tl753x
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
#include "lpd.h"

/**
 * @brief       This function serves to protect the flash during the chip power-down process.
 * @return      none.
 * @note       -# In order to improve the robustness of the chip during high-speed operation, the low power detection (LPD) is used to
 *              protect the flash during power-down of the chip .
 *             -# This feature is enabled by default, and the chip power supply voltage is limited to 2.4V to 4.5V.
 */
void lpd_power_down_protect_ana_config(lpd_chsel_supply_detect_e chsel, lpd_threshold_vol_e trig_point)
{
    reg_rst1 |=  FLD_RST1_ALGM;
    reg_clk_en1 |= FLD_CLK1_ALGM_EN;
    lpd_set_chsel_supply_detect(chsel);

    /*power the current bias for vref, 0: power on 1: power down*/
    analog_write_reg8(areg_aon_0x10, analog_read_reg8(areg_aon_0x10) & (~FLD_PD_I10U_SUPPLY_DETECT));

    lpd_set_refscale(trig_point >> 8);
    if (trig_point & 0x10) {
        lpd_set_vref(LPD_VREF_FROM_UVLO);
    } else {
        lpd_set_vref(LPD_VREF_FROM_BG);
    }
    /* The low 4 bits of trig_point are the trigger code: afe3v_reg16<3>, afe3v_reg0b<6:4>. */
    analog_write_reg8(areg_aon_0x16, (analog_read_reg8(areg_aon_0x16) & (~FLD_REFSEL3)) | (trig_point & 0x08));
    analog_write_reg8(areg_aon_0x0b, (analog_read_reg8(areg_aon_0x0b) & (~FLD_REFSEL_SUPPLY_DETECT)) | ((trig_point & 0x07) << 4));
    lpd_ana_enable();
}

/**
 * @brief       This function serves to protect the flash during the chip power-down process for deep retention wake up.
 * @return      none.
 * @note       -# In order to improve the robustness of the chip during high-speed operation, the low power detection (LPD) is used to
 *              protect the flash during power-down of the chip .
 *             -# This feature is enabled by default, and the chip power supply voltage is limited to 2.4V to 4.5V.
 */
void lpd_power_down_protect_ana_config_for_deep_ret(void)
{
    reg_rst1 |=  FLD_RST1_ALGM;
    reg_clk_en1 |= FLD_CLK1_ALGM_EN;

    //Deep retention mode does not lose analog register 0x13, so there is NO need to call lpd_set_vbat_threshold() to save time.
    lpd_ana_enable();
}
