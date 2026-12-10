/********************************************************************************************************
 * @file    app_mb_canfd_mode.c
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

#if(CAN_TEST   ==    MB_CAN_FD_MODE)

#define CAN_MODULE_SEL CAN0

can_fd_baud_rate_t  rate_cfg={
    .canfd_timing_mode = CANFD_EDCBT,
    .nominal_bit_rate = 1000000,
    .nominal_sampling_rate = 0.8,
    .nominal_sampling_rate_min=0.78,
    .nominal_sampling_rate_max=0.82,
    .data_bit_rate = 4000000,
    .data_sampling_rate = 0.8,
    .data_sampling_rate_min = 0.78,
    .data_sampling_rate_max = 0.82,
};

can_timing_config_t timing_cfg={
        .nsjw =1,
        .dsjw=1,
};

can_mb_cfg_t mb_cfg;

can_fd_rx_mb_config_t rxmb_cfg[4]={
    {CAN_ID_EXT(0x00),CAN_FRAME_FORMAT_EXTEND},
    {CAN_ID_EXT(0x01),CAN_FRAME_FORMAT_EXTEND},
    {CAN_ID_EXT(0x02),CAN_FRAME_FORMAT_EXTEND},
    {CAN_ID_EXT(0x03),CAN_FRAME_FORMAT_EXTEND},
};
unsigned int rxmb_individual_mask[4]={
    CAN_RX_MB_EXT_MASK(0xff, 0, 0),
    CAN_RX_MB_EXT_MASK(0xff, 0, 0),
    CAN_RX_MB_EXT_MASK(0xff, 0, 0),
    CAN_RX_MB_EXT_MASK(0xff, 0, 0),
};

can_fd_frame_t tx_frame;

can_fd_frame_t rx_frame[4];

#define RXMB_START_INDEX         0
#define MB_RX_NUM                4
#define TXMB_START_INDEX         4

void user_init(void)
{
    //io
    gpio_function_en(LED1);
    gpio_output_en(LED1); //enable output
    gpio_input_dis(LED1); //disable input

    /* PCLK needs to be a multiple of the communication baud rate */
#if defined(MCU_CORE_TL322X)
    PLL_192M_D25F_96M_HCLK_N22_48M_PCLK_48M_MSPI_48M;
#elif defined(MCU_CORE_TL521X)
    PLL_144M_CCLK_48M_HCLK_48M_PCLK_48M_MSPI_48M;
#endif

    can_set_pin(CAN_MODULE_SEL, CAN0_GPIO_TX_PIN, CAN0_GPIO_RX_PIN);

/**************************************************************CAN_MODULE_SEL********************************************************/
    can_module_en(CAN_MODULE_SEL);
    can_enter_freeze_mode(CAN_MODULE_SEL);
    //init
    canfd_cal_timing_config(CAN_MODULE_SEL,&rate_cfg,sys_clk.pclk * 1000000,&timing_cfg);
    mb_cfg.mb_max         =  16;
    mb_cfg.mb_data_size   =  CAN_64BYTE_PERMB;
    canfd_init(CAN_MODULE_SEL,&timing_cfg,&mb_cfg, 1,1,0);

    //rxmb id filter/active
    for(unsigned char i=0;i< sizeof(rxmb_cfg)/sizeof(can_fd_rx_mb_config_t);i++){
        canfd_set_rx_mailbox_cfg(CAN_MODULE_SEL,i+RXMB_START_INDEX,&rxmb_cfg[i],1);
        can_set_rx_individual_mask(CAN_MODULE_SEL,i+RXMB_START_INDEX,&rxmb_individual_mask[i]);
    }
    //txmb
    canfd_set_tx_mailbox_cfg(CAN_MODULE_SEL,TXMB_START_INDEX,1);

    //irq
    for(unsigned char i=0; i<sizeof(rxmb_cfg)/sizeof(can_fd_rx_mb_config_t);i++){
        can_set_mb_irq_mask(CAN_MODULE_SEL,i+RXMB_START_INDEX);
    }
    can_set_mb_irq_mask(CAN_MODULE_SEL,TXMB_START_INDEX);
    can_set_err_irq_mask(CAN_MODULE_SEL,CAN_ERR_MASK);
#if defined(MCU_CORE_TL325X)
    clic_init();
    clic_interrupt_enable(IRQ_CAN0);
#else
    plic_interrupt_enable(IRQ_CAN0);
#endif
    core_interrupt_enable();
    can_exit_freeze_mode(CAN_MODULE_SEL);
}

volatile unsigned char tx_done=1;
volatile unsigned char rx_done=0;
void main_loop (void)
{
    if(rx_done ==MB_RX_NUM){
        rx_done =0;

        for(unsigned char i=0;i<sizeof(rxmb_cfg)/sizeof(can_fd_rx_mb_config_t);i++){
              while(!tx_done){};
              canfd_write_tx_mb(CAN_MODULE_SEL,TXMB_START_INDEX,&rx_frame[i]);
              tx_done=0;
        }
        gpio_toggle(LED1);
    }
}

_attribute_ram_code_sec_ void can0_irq_handler(void){
    for(unsigned char i=RXMB_START_INDEX;i<RXMB_START_INDEX+MB_RX_NUM;i++){
        if(can_get_mb_irq_status(CAN_MODULE_SEL,i)){
            canfd_read_rx_mb(CAN_MODULE_SEL,i,&rx_frame[i]);
            can_clr_mb_irq_status(CAN_MODULE_SEL,i);
            rx_done++;
            break;
        }
    }
    if(can_get_mb_irq_status(CAN_MODULE_SEL,TXMB_START_INDEX)){
        tx_done=1;
        can_clr_mb_irq_status(CAN_MODULE_SEL,TXMB_START_INDEX);
    }
}

#if defined(MCU_CORE_TL325X)
CLIC_ISR_REGISTER(can0_irq_handler, IRQ_CAN0)
#else
PLIC_ISR_REGISTER(can0_irq_handler, IRQ_CAN0)
#endif
#endif










