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
// #include "drv_clock.h"
// #include "calibration.h"
#if (TEST_DEMO == BQB_DEMO)
    #include "BQB/bqb.h"
#endif


#if TEST_DEMO == EMI_DEMO && EMI_SUPPORT_SETTING
extern void          emi_setting_init(void);
extern emi_setting_t g_emi_setting;
#endif

extern void user_init(void);
extern void main_loop(void);
#if ((TEST_DEMO == BQB_DEMO) && (SUPPORT_CONFIGURATION))
extern void rd_usr_definition(unsigned char _s);
#endif

#if ((TEST_DEMO == EMI_DEMO) && (!EMI_SUPPORT_SETTING))
    #define POWER_MODE_LDO      0
    #define POWER_MODE_DCDC     1
    #define POWER_MODE_DCDC_LDO 2

    /**
 * @brief        This is macro used to set the initialize power mode.
 */
    #define POWER_MODE_SELECT POWER_MODE_LDO
#endif

#if defined(MCU_CORE_B91)
    //#define PLATFORM_INIT_DCDC         platform_init(DCDC_1P4_DCDC_1P8, VBAT_MAX_VALUE_GREATER_THAN_3V6,1)  //Because DCDC mode has been deleted, it is temporarily unavailable here.
    #define PLATFORM_INIT_LDO      platform_init(LDO_1P4_LDO_1P8, VBAT_MAX_VALUE_GREATER_THAN_3V6, INTERNAL_CAP_XTAL24M, 0)
    #define PLATFORM_INIT_DCDC_LDO platform_init(DCDC_1P4_LDO_1P8, VBAT_MAX_VALUE_GREATER_THAN_3V6, INTERNAL_CAP_XTAL24M, 0)
#endif

/**
 * @brief       This is main function
 * @param[in]   none
 * @return      none
 */
int main(void)
{
#if !defined(MCU_CORE_TL752X_N22)
    PLATFORM_INIT;
    CLOCK_INIT;
    sys_n22_init(0x50000000);//The N22 related clock initialization must be completed  before initializing the RF module.
#endif

    user_init();

    while (1) {
        main_loop();
    }
    return 0;
}
