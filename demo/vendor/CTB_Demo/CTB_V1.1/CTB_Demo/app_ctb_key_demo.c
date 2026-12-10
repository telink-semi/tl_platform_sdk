/********************************************************************************************************
 * @file    app_ctb_key_demo.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2026
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#if defined(MCU_CORE_TL322X)
    #if (DEMO_MODE == CTB_KEY_DEMO)
#include "lib/include/pm/pm.h"

#define CTB_TEST_LED1 GPIO_PG4
#define CTB_TEST_LED2 GPIO_PG5
#define CTB_TEST_LED3 GPIO_PG6
#define CTB_TEST_LED4 GPIO_PG7

volatile unsigned char ctb_flag = 0;
volatile unsigned int ctb_irq_cnt = 0;
volatile unsigned short touch_chn = 0;
volatile unsigned char press_key = 0;
volatile unsigned char ctb_status = 0;

static void led_toggle(unsigned char led)
{
    static unsigned int start_time = 0;

    if (stimer_get_tick() - start_time < 500 * SYSTEM_TIMER_TICK_1MS) {
        return;
    }

    start_time += 500 * SYSTEM_TIMER_TICK_1MS;
    switch (led) {
        case 2:
            gpio_toggle(CTB_TEST_LED3);
            break;
        case 3:
            gpio_toggle(CTB_TEST_LED4);
            break;
        case 1:
        default:
            gpio_toggle(CTB_TEST_LED2);
            break;
    }

    if(ctb_flag == 1)
    {
        gpio_set_low_level(CTB_TEST_LED1);
        ctb_flag = 0;
    }
}

/**
 * @brief User initialization, configures LED and CTB module and enables interrupts
 */
void user_init(void)
{
    /* Configure LED pins as GPIO function */
    gpio_function_en(CTB_TEST_LED1);
    gpio_function_en(CTB_TEST_LED2);
    gpio_function_en(CTB_TEST_LED3);
    gpio_function_en(CTB_TEST_LED4);
    gpio_output_en(CTB_TEST_LED1);
    gpio_output_en(CTB_TEST_LED2);
    gpio_output_en(CTB_TEST_LED3);
    gpio_output_en(CTB_TEST_LED4);
    gpio_input_dis(CTB_TEST_LED1);
    gpio_input_dis(CTB_TEST_LED2);
    gpio_input_dis(CTB_TEST_LED3);
    gpio_input_dis(CTB_TEST_LED4);
    gpio_set_low_level(CTB_TEST_LED1);
    gpio_set_low_level(CTB_TEST_LED2);
    gpio_set_low_level(CTB_TEST_LED3);
    gpio_set_low_level(CTB_TEST_LED4);

    /* Key matrix init: rows (KEY1/KEY2) as output, columns (KEY3/KEY4) as input with pulldown */
    gpio_function_en(KEY1);
    gpio_output_en(KEY1);
    gpio_input_dis(KEY1);
    gpio_set_low_level(KEY1);

    gpio_function_en(KEY2);
    gpio_output_en(KEY2);
    gpio_input_dis(KEY2);
    gpio_set_low_level(KEY2);

    gpio_function_en(KEY3);
    gpio_output_dis(KEY3);
    gpio_input_en(KEY3);
    gpio_set_up_down_res(KEY3, GPIO_PIN_PULLDOWN_100K);

    gpio_function_en(KEY4);
    gpio_output_dis(KEY4);
    gpio_input_en(KEY4);
    gpio_set_up_down_res(KEY4, GPIO_PIN_PULLDOWN_100K);

    ctb_irq_enable();
    pm_set_ctb_irq_mask();

    plic_interrupt_enable(IRQ_PM_LVL);
    core_interrupt_enable();
}

void main_loop(void)
{
    gpio_set_low_level(KEY1);
    gpio_set_low_level(KEY2);
    delay_ms(2);

    /* Phase 1: drive KEY1 high, KEY2 low, check SW1 (KEY1*KEY3) and SW2 (KEY1*KEY4). */
    gpio_set_high_level(KEY1);
    delay_ms(2);    

    /* Press SW1*/
    if (gpio_get_level(KEY3)) {
        delay_ms(50);
        if (gpio_get_level(KEY3)) {
            press_key = 1;
        }
    }

    /* Press SW2*/
    if (gpio_get_level(KEY4)) {
        delay_ms(50);
        if (gpio_get_level(KEY4)) {
            press_key = 2;
        }
    }

    /* Phase 2: drive KEY2 high, KEY1 low, check SW3 (KEY2*KEY3) and SW4 (KEY2*KEY4). */
    gpio_set_high_level(KEY2);
    gpio_set_low_level(KEY1);

    /* Press SW3*/
    if (gpio_get_level(KEY3)) {
        delay_ms(50);
        if (gpio_get_level(KEY3)) {
            press_key = 3;
        }
    }

    /* Press SW4*/
    if (gpio_get_level(KEY4)) {
        delay_ms(50);
        if (gpio_get_level(KEY4)) {
            press_key = 4;
        }
    }

    /* Restore idle level for next scan. */
    gpio_set_low_level(KEY1);
    gpio_set_low_level(KEY2);
    delay_ms(20);

    switch (press_key) {
        //disable all
        case 1:
            ctb_disable();
            ctb_status = 1;
            gpio_set_low_level(CTB_TEST_LED1);
            gpio_set_low_level(CTB_TEST_LED2);
            gpio_set_low_level(CTB_TEST_LED3);
            gpio_set_low_level(CTB_TEST_LED4);
            press_key = 0;
            break;
        //enable all
        case 2:
            ctb_disable();
            ctb_sensitivity_manual_config(CTB_CHANNEL_ALL, 100);
            ctb_init(CTB_CHANNEL_ALL);
            ctb_enable();
            ctb_chn_irq_en(CTB_CHANNEL_ALL);
            ctb_status = 2;
            gpio_set_low_level(CTB_TEST_LED1);
            gpio_set_low_level(CTB_TEST_LED2);
            gpio_set_low_level(CTB_TEST_LED3);
            gpio_set_low_level(CTB_TEST_LED4);
            press_key = 0;
            break;
        //enable half, different sensitivities
        case 3:
            ctb_disable();
            ctb_sensitivity_manual_config(CTB_CHANNEL_0 | CTB_CHANNEL_1 | CTB_CHANNEL_4 | CTB_CHANNEL_5, 30);
            ctb_sensitivity_manual_config(CTB_CHANNEL_2 | CTB_CHANNEL_2 | CTB_CHANNEL_6 | CTB_CHANNEL_7, 300);
            ctb_init(CTB_CHANNEL_0 | CTB_CHANNEL_1 | CTB_CHANNEL_2 | CTB_CHANNEL_3 | CTB_CHANNEL_4 | CTB_CHANNEL_5 | CTB_CHANNEL_6 | CTB_CHANNEL_7);
            ctb_enable();
            ctb_chn_irq_en(CTB_CHANNEL_0 | CTB_CHANNEL_1 | CTB_CHANNEL_2 | CTB_CHANNEL_3 | CTB_CHANNEL_4 | CTB_CHANNEL_5 | CTB_CHANNEL_6 | CTB_CHANNEL_7);
            ctb_status = 3;
            gpio_set_low_level(CTB_TEST_LED1);
            gpio_set_low_level(CTB_TEST_LED2);
            gpio_set_low_level(CTB_TEST_LED3);
            gpio_set_low_level(CTB_TEST_LED4);
            press_key = 0;
            break;
        case 4:
            break;
        default:
            break;
    }

    led_toggle(ctb_status);
}

/**
 * @brief       This function serves to handle the interrupt of CTB.
 * @param[in]   none
 * @return      none
 */
_attribute_ram_code_sec_ void pm_level_irq_handler(void)
{
    if (ctb_get_irq_status() & CTB_IRQ) {
        touch_chn = ctb_get_chn_irq_status();
        ctb_clr_irq(touch_chn);
        for (unsigned char i = 0; i < 16; i++) {
            if (touch_chn & BIT(i)) {
                printf("CHN %d TOUCH!\r\n", i);
            }
        }
        gpio_set_high_level(CTB_TEST_LED1);
        ctb_flag =1;
        ctb_irq_cnt++;
    }
}
PLIC_ISR_REGISTER(pm_level_irq_handler, IRQ_PM_LVL)
    #endif
#endif