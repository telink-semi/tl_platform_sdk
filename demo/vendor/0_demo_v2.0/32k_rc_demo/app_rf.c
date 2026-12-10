/********************************************************************************************************
 * @file    app_rf.c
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
#include "driver.h"

#if (RC_32K_TEST_RF_EN)

#pragma GCC push_options
#pragma GCC optimize ("O0")

#define RXADDR          0x50090000  // channel 1
#define TXADDR          0x50091000  // channel 0


// unsigned char rx_packet[128 * 4] __attribute__((aligned(4)));
// unsigned char ble_tx_packet[48] __attribute__((aligned(4))) = {3, 0, 0, 0, 0, 10, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xc, 0xf};
unsigned char *ble_tx_packet  = (unsigned char *)TXADDR;
unsigned char *rx_packet      = (unsigned char *)RXADDR;

//unsigned char  ble_tx_packet[48] __attribute__ ((aligned (4))) ={3,0,0,0,0,0x21, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02, 0x01, 0x05, 0x0D, 0x09, 0x38, 0x35, 0x39, 0x34, 0x46, 0x34, 0x36, 0x34, 0x30, 0x43, 0x42, 0x42, 0x09, 0xFF, 0x11, 0x02, 0x11, 0x02, 0xB2, 0x14, 0x21, 0x38};


    #define TX             1
    #define RX             2
    #define RF_TRX_MODE    TX

    #define AUTO           1
    #define MANUAL         2
    #define RF_AUTO_MODE   AUTO

    #define RF_RX_IRQ_EN   0

    #define TX_PKT_PAYLOAD 15

    #define RX_FIFO_NUM    4
    #define RX_FIFO_DEP    128


    #define RF_FREQ        38
    #define ACCESS_CODE    0xf8118ac9//0x29417671 //0xd6be898e// 0x898e898e//

volatile unsigned int rx_cnt = 0;
volatile unsigned int rx_sync_cnt = 0;
//volatile unsigned int tx_cnt = 0;


    #define LED0  0
    #define LED1  1
    #define LED2  2
    #define LED3  3
    #define LED4  4

void rf_init(void)
{
    rf_subsys_init(RF_BLE_MODE, RF_MODEM_48M);

    rf_set_ble_1M_mode();

//    rf_set_ble_bb_debugport();
    rf_set_power_level(RF_POWER_LEVEL_30);

    rf_set_ble_chn(RF_FREQ);

    rf_access_code_comm(ACCESS_CODE);

    rf_set_tx_dma(2, 128);
}

void rf_tx(void)
{
    unsigned int tx_cnt = 0;

    unsigned char rf_data_len  = TX_PKT_PAYLOAD + 2;
    ble_tx_packet[4]           = 0;
    ble_tx_packet[5]           = TX_PKT_PAYLOAD;
    unsigned int rf_tx_dma_len = rf_tx_packet_dma_len(rf_data_len);
    ble_tx_packet[3]           = (rf_tx_dma_len >> 24) & 0xff;
    ble_tx_packet[2]           = (rf_tx_dma_len >> 16) & 0xff;
    ble_tx_packet[1]           = (rf_tx_dma_len >> 8) & 0xff;
    ble_tx_packet[0]           = rf_tx_dma_len & 0xff;
    rf_start_stx(ble_tx_packet, stimer_get_tick());
    while (tx_cnt < 5) {
        while (!(rf_get_irq_status(FLD_RF_IRQ_TX)));
        rf_clr_irq_status(FLD_RF_IRQ_TX);
        delay_us(100);
        rf_start_stx(ble_tx_packet, stimer_get_tick());
        tx_cnt++;
        // delay_ms(100);
    }

}

#pragma GCC pop_options

#endif
