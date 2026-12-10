/********************************************************************************************************
 * @file    app.c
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

#include "common.h"
#include "driver.h"

#include "hal/soc_testpin.h"

#if (RC_32K_TEST_RF_EN)
void rf_init(void);
void rf_tx(void);
#endif

#if (RC_32K_TEST_SUSPEND_EN)
void d25f_sleep_init(void);
void d25f_sleep(void);
#endif

// log init
uart_handle_t uart_huart;

void usr_puts(char *ptr, int len)
{
    drv_uart_transmit(&uart_huart, (uint8_t *)ptr, len, DRV_MAX_DELAY);
}

void log_init(void)
{
    gpio_init_t gpio_init;

    __DRV_CPR_UART1_CLK_ENABLE();

    gpio_init.port = GPIO_PORT_A;
    gpio_init.pin = GPIO_PIN_0 | GPIO_PIN_1;
    gpio_init.mode = MODE_AF;
    gpio_init.pull = GPIO_PULLUP;
    gpio_init.alternate = GPIO_ALTERNATE_FUNC_2;
    drv_gpio_init(&gpio_init);

    uart_huart.instance = UART1;
    uart_huart.init.baudrate = 500000;
    uart_huart.init.hwflowctl = UART_HWCONTROL_NONE;
    uart_huart.init.parity = UART_PARITY_NONE;
    uart_huart.init.stopbits = UART_STOPBITS_1;
    uart_huart.init.wordlength = UART_WORDLENGTH_8B;
    drv_uart_init(&uart_huart);
}

void user_init(void)
{
    log_init(); // pa0 and pa1 are used by uart 1

    soc_printf("RC clock test Demo!\n");
    soc_printf("g_pm_status_info.mcu_status: %d\r\n", g_pm_status_info.mcu_status);

#if (RC_32K_TEST)
    soc_printf("default trim=0x%x\n", READ_BIT(PMU->RC_OSC, PMU_OSC_CLK_32K_TRIM_MSK) >> PMU_OSC_CLK_32K_TRIM_POS);

    soc_testpin_clk_config(CPR_DBG_CLK_SRC_RC32K, 0);

    clock_cal_32k_rc();

    soc_printf("new trim=0x%x\n", READ_BIT(PMU->RC_OSC, PMU_OSC_CLK_32K_TRIM_MSK) >> PMU_OSC_CLK_32K_TRIM_POS);
#endif

#if (RC_48M_TEST)
    soc_printf("default trim=0x%x\n", READ_BIT(PMU->RC_OSC, PMU_OSC_CLK_48M_TRIM_MSK) >> PMU_OSC_CLK_48M_TRIM_POS);

    soc_testpin_clk_config(CPR_DBG_CLK_SRC_MCLK0_G, 0);

    clock_cal_48m_rc();

    soc_printf("new trim=0x%x\n", READ_BIT(PMU->RC_OSC, PMU_OSC_CLK_48M_TRIM_MSK) >> PMU_OSC_CLK_48M_TRIM_POS);
#endif


#if (RC_32K_TEST_RF_EN)
    rf_init();
#endif

#if (RC_32K_TEST_SUSPEND_EN)
    d25f_sleep_init();
#endif

}

void main_loop(void)
{
#if (RC_32K_TEST_SUSPEND_EN)
    soc_printf("-");
    d25f_sleep();
    soc_printf(".");
#endif

#if (RC_32K_TEST_RF_EN)
    rf_tx();
#endif
}
