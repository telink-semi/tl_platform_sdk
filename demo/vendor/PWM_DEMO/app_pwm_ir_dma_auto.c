/********************************************************************************************************
 * @file    app_pwm_ir_dma_auto.c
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
#if (defined(MCU_CORE_TL523X) || defined(MCU_CORE_TL522X)) && (SET_PWM_MODE == PWM_IR_FIFO_DMA_AUTO)

    #if defined(MCU_CORE_TL523X)
        #define PWM_PIN  GPIO_FC_PC5
        #define PWM_FUNC PWM0
        #define DMA_CHN  DMA1
    #elif defined(MCU_CORE_TL522X)
        #define PWM_ID   PWM0_ID
        #define PWM_PIN  GPIO_FC_PB3
        #define PWM_FUNC PWM0
        #define DMA_CHN  DMA1
    #endif

#if defined(MCU_CORE_TL523X)
volatile unsigned int data_len =0;
volatile unsigned int irq_data_len =0;
#endif
unsigned char dma_buf[64] = {0};


_attribute_ram_code_sec_ void pwm_irq_handler(void)
{
#if defined(MCU_CORE_TL523X)
    if(pwm_get_irq_status(FLD_PWM0_IR_DMA_FIFO_IRQ )){
        gpio_toggle(LED2);
        pwm_clr_irq_status(FLD_PWM0_IR_DMA_FIFO_IRQ );

        unsigned int irq_idx = 4;
        pwm_cycle_group_t groups[] = {
            {10, 1, 100 * CLOCK_PWM_CLOCK_1US, 80 * CLOCK_PWM_CLOCK_1US},
            {3, 1, 300 * CLOCK_PWM_CLOCK_1US, 150 * CLOCK_PWM_CLOCK_1US},
        };

        // Encode all cycle groups into DMA buffer
        for (unsigned int i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
        pwm_cal_auto_mode_data(dma_buf, &irq_idx, &groups[i]);
        }

        // Set data length in first 4 bytes (little-endian format)
        irq_data_len = irq_idx - 4;
        dma_buf[0] = irq_data_len & 0xFF;
        dma_buf[1] = (irq_data_len >> 8) & 0xFF;
        dma_buf[2] = (irq_data_len >> 16) & 0xFF;
        dma_buf[3] = (irq_data_len >> 24) & 0xFF;

        // Configure DMA channel with buffer address and size
        pwm_set_dma_address(dma_buf, DMA_CHN);

    } else {
        gpio_set_high_level(LED3);
    }
#elif defined(MCU_CORE_TL522X)
    if(pwm_get_irq_status(PWM_ID, FLD_PWM0_IR_DMA_FIFO_IRQ)){
        gpio_toggle(LED2);
        pwm_clr_irq_status(PWM_ID, FLD_PWM0_IR_DMA_FIFO_IRQ);

        // TL522X DMA has no 4-byte length header, the transfer size is set by pwm_set_dma_buf().
        unsigned int irq_idx = 0;
        pwm_cycle_group_t groups[] = {
            {10, 1, 100 * CLOCK_PWM_CLOCK_1US, 80 * CLOCK_PWM_CLOCK_1US},
            {3, 1, 300 * CLOCK_PWM_CLOCK_1US, 150 * CLOCK_PWM_CLOCK_1US},
        };

        pwm_auto_mode_buff_init(dma_buf, &irq_idx, groups, sizeof(groups) / sizeof(groups[0]));

        pwm_set_dma_buf(DMA_CHN, (unsigned int)dma_buf, irq_idx);
        pwm_ir_dma_mode_start(DMA_CHN);

    } else {
        gpio_set_high_level(LED3);
    }
#endif
}
PLIC_ISR_REGISTER(pwm_irq_handler, IRQ_PWM)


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

    pwm_set_pin(PWM_PIN, PWM_FUNC);
    pwm_set_clk((unsigned char)(sys_clk.pclk * 1000 * 1000 / PWM_PCLK_SPEED - 1));
    pwm_set_pwm0_mode(PWM_IR_DMA_FIFO_MODE);

#if defined(MCU_CORE_TL523X)
    unsigned int idx = 4;
    // Define cycle group array
    // Each group: {pulse count, carrier enable, period ticks, duty ticks}
    pwm_cycle_group_t groups[] = {
        {5, 1, 400 * CLOCK_PWM_CLOCK_1US, 200 * CLOCK_PWM_CLOCK_1US},   // 5 pulses, output, 200us period, 100us duty
        {4, 1, 200 * CLOCK_PWM_CLOCK_1US, 100 * CLOCK_PWM_CLOCK_1US},   // 5 pulses, output, 200us period, 100us duty
        {6, 1, 100 * CLOCK_PWM_CLOCK_1US, 45 * CLOCK_PWM_CLOCK_1US},    // 4 pulses, output, 150us period, 45us duty
        {3, 1, 80 * CLOCK_PWM_CLOCK_1US, 20 * CLOCK_PWM_CLOCK_1US},    // 6 pulses, output, 100us period, 80us duty
    };

    // Encode all cycle groups into DMA buffer
    pwm_auto_mode_buff_init(dma_buf, &idx, groups, sizeof(groups) / sizeof(groups[0]));

    // Set data length in first 4 bytes (little-endian format)
    data_len = idx - 4;
    dma_buf[0] = data_len & 0xFF;
    dma_buf[1] = (data_len >> 8) & 0xFF;
    dma_buf[2] = (data_len >> 16) & 0xFF;
    dma_buf[3] = (data_len >> 24) & 0xFF;

    // Enable PWM auto mode (new 2-word DMA mode)
    pwm_enable_auto_mode(1);

    // Enable dma channel first, then assert tx_rdy by pwm_set_dma_address,
    // otherwise the ready signal asserted before channel enable may be lost
    pwm_ir_dma_mode_start(DMA_CHN);
    pwm_set_dma_address(dma_buf, DMA_CHN);

    // Configure PWM interrupt for FIFO DMA
    pwm_set_irq_mask(FLD_PWM0_IR_DMA_FIFO_IRQ);
    pwm_clr_irq_status(FLD_PWM0_IR_DMA_FIFO_IRQ);
#elif defined(MCU_CORE_TL522X)
    unsigned int idx = 0;
    // Each group: {pulse count, carrier enable, period ticks, duty ticks}
    pwm_cycle_group_t groups[] = {
        {5, 1, 400 * CLOCK_PWM_CLOCK_1US, 200 * CLOCK_PWM_CLOCK_1US},   // 5 pulses, output, 400us period, 200us duty
        {4, 1, 200 * CLOCK_PWM_CLOCK_1US, 100 * CLOCK_PWM_CLOCK_1US},   // 4 pulses, output, 200us period, 100us duty
        {6, 1, 100 * CLOCK_PWM_CLOCK_1US, 45 * CLOCK_PWM_CLOCK_1US},    // 6 pulses, output, 100us period, 45us duty
        {3, 1, 80 * CLOCK_PWM_CLOCK_1US, 20 * CLOCK_PWM_CLOCK_1US},     // 3 pulses, output, 80us period, 20us duty
    };

    pwm_auto_mode_buff_init(dma_buf, &idx, groups, sizeof(groups) / sizeof(groups[0]));

    // Enable PWM auto mode (each DMA group carries its own tmax/tcmp)
    pwm_enable_auto_mode(1);

    // TL522X DMA has no 4-byte length header, the transfer size is set by pwm_set_dma_buf()
    pwm_set_dma_config(DMA_CHN);
    pwm_set_dma_buf(DMA_CHN, (unsigned int)dma_buf, idx);

    // Configure PWM interrupt for FIFO DMA
    pwm_set_irq_mask(PWM_ID, FLD_PWM0_IR_DMA_FIFO_IRQ);
    pwm_clr_irq_status(PWM_ID, FLD_PWM0_IR_DMA_FIFO_IRQ);
#endif

    // Enable global interrupts and specific interrupt lines
    core_interrupt_enable();
    plic_interrupt_enable(IRQ_PWM);

#if defined(MCU_CORE_TL522X)
    pwm_ir_dma_mode_start(DMA_CHN);
#endif
}

void main_loop(void)
{
    delay_ms(500);

    gpio_toggle(LED1);
}

#endif
