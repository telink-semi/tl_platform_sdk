/********************************************************************************************************
 * @file    app.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2023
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

unsigned char write_buff[16]            = {0x11, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
unsigned char read_buff[16]             = {0};
unsigned char read_init_margin_buff[16] = {0};
unsigned char read_pgm_margin_buff[16]  = {0};

void user_init(void)
{
    gpio_function_en(LED1);
    gpio_output_en(LED1);
    gpio_input_dis(LED1);
    gpio_function_en(LED2);
    gpio_output_en(LED2);
    gpio_input_dis(LED2);
    gpio_function_en(LED3);
    gpio_output_en(LED3);
    gpio_input_dis(LED3);
    gpio_function_en(LED4);
    gpio_output_en(LED4);
    gpio_input_dis(LED4);

    /* set otp active */
    otp_set_active_mode();
    /* write otp data */
    otp_write(32, 4, (unsigned int *)write_buff);
    /* read otp data and check */
    otp_read(32, 4, (unsigned int *)read_buff);
    /* initial margin read data and check */
    otp_initial_margin_read(32, 4, (unsigned int *)read_init_margin_buff);
    /* pgm margin read data and check */
    otp_pgm_margin_read(32, 4, (unsigned int *)read_pgm_margin_buff);

    /* check otp read data */
    for (unsigned int i = 0; i < sizeof(read_buff); i++) {
        if (write_buff[i] != read_buff[i]) {
            gpio_toggle(LED2);
            break;
        }
    }

    /* check otp initial margin read data */
    for (unsigned int i = 0; i < sizeof(read_init_margin_buff); i++) {
        if (write_buff[i] != read_init_margin_buff[i]) {
            gpio_toggle(LED3);
            break;
        }
    }

    /* check otp pgm margin read data */
    for (unsigned int i = 0; i < sizeof(read_pgm_margin_buff); i++) {
        if (write_buff[i] != read_pgm_margin_buff[i]) {
            gpio_toggle(LED4);
            break;
        }
    }

    /* shutdown otp */
    otp_set_deep_standby_mode();
}

void main_loop(void)
{
    gpio_toggle(LED1);
    delay_ms(50);
}
