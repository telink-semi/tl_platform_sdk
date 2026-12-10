/********************************************************************************************************
 * @file    main.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2019
 *
 * @par     Copyright (c) 2019, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#include "common.h"


extern void user_init(void);
extern void main_loop(void);

/**
 * @brief       This is main function
 * @param[in]   none
 * @return      none
 */
int main(void)
{

#if(defined (MCU_CORE_TL753X_N22))
    rf_n22_dig_init();
    rf_clr_irq_mask(FLD_RF_IRQ_ALL);
#else
    PLATFORM_INIT;
    /*PLL_192M_D25F_DSP_192M_HCLK_96M_PCLK_48M_MSPI_48M_N22_96M*/
    clock_init(CLK_BASEBAND_PLL_192M, CLK_DIV1, CCLK_DIV2_TO_HCLK_DIV4_TO_PCLK, PLL_DIV4_TO_MSPI_CLK, CLK_DIV2);
#if(defined(MCU_CORE_TL753X))
    sys_n22_init(0x20080000);
    rf_n22_dig_init();
    rf_clr_irq_mask(FLD_RF_IRQ_ALL);
#endif
#endif
    rf_update_internal_cap(0x1f);//TODO:need to be checked.
    user_init();
    while (1) {
        main_loop();
    }
    return 0;
}
