/********************************************************************************************************
 * @file    app_pm.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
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
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "driver.h"

#define PM_PAD_WAKEUP                       0
#define PM_RTC_WAKEUP                       1
#define PM_IPCM_WAKEUP                      0


void ipcm_callback(ipcm_cpu_id_t cpux, uint32_t msg_addr);
ipcm_handle_t hipcm =
{
    .instance = IPCM,
#if (PM_IPCM_WAKEUP)
    .cb       = ipcm_callback,
#endif
};


volatile uint32_t d25_enter_sleep;
volatile uint32_t g_wakeup_src;
volatile pm_sleep_mode_e g_sleep_mode = SUSPEND_MODE;

extern volatile unsigned int g_version;

#if (PM_RTC_WAKEUP)
/***********************************RTC config**********************************/
void RTC_IRQHandler(void)
{
    READ_REG(RTC->EOI);
    // soc_printf("D25F rtc\r\n");
}

ISR_REGISTER(RTC_IRQHandler, RTC_IRQn)
#endif

void d25f_sleep_init(void)
{
    boot_cpu1(0x100000, 512 * 1024);

    delay_ms(100);

    core_interrupt_enable();

    DEBUG_DOT();

    /* wait n22 init ready */
    while(READ_BIT(PMU->GP_REG0, 0x1) == 0);

    CLEAR_BIT(PMU->GP_REG0, 0x1);

    DEBUG_DOT();
}

void d25f_sleep(void)
{
    DEBUG_DOT();

#if (PM_RTC_WAKEUP)
    /* RTC was configured in N22 */
    g_wakeup_src |= PM_CPU0_WKUP_SRC_RTC;
    drv_hw_int_enable(RTC_IRQn);

    DEBUG_DOT();
#endif

    DEBUG_DOT();

    /* wait N22 sleep config ready */
    while(READ_BIT(PMU->GP_REG0, 0x2) == 0);

    CLEAR_BIT(PMU->GP_REG0, 0x2);

//     soc_printf("ipcm send to N22\r\n");

    /* notify N22 start sleep */
    drv_ipcm_send_msg(&hipcm, IPCM_CPU_1, 0);

    // soc_printf("D25F sleep, mode %d\r\n", g_sleep_mode);

    DEBUG_DOT();

    pm_sleep_wakeup(g_sleep_mode, g_wakeup_src, 0, 0);

    DEBUG_DOT();
}

