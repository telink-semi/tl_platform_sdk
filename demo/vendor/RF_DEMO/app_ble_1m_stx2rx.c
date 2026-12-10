/********************************************************************************************************
 * @file    app_ble_1m_stx2rx.c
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
#if RF_MODE == RF_BLE_STX2RX


unsigned char rx_packet[128 * 4] __attribute__((aligned(4)));
unsigned char ble_tx_packet[48] __attribute__((aligned(4))) = {3, 0, 0, 0, 0, 10, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xc, 0xf};

    #define ASYM_PHY_ENABLE 0  //chip support:TL521X/TL652X/TL652XT
    #define TX_FIRST        1
    #define RX_FIRST        2
    #define RF_STRX_MODE    RX_FIRST

    #define STX_WAITTIME_US 4000


    #if defined(MCU_CORE_B91)
        #define PTA_NONE         0
        #define PTA_2WIRE        1
        #define PTA_3WIRE        2
        #define PTA_MODE         PTA_3WIRE
        #define WLAN_ACTIVE_PIN  GPIO_PE0

        #define BLE_PRIORITY_PIN PTA_BLE_PRIORITY_PE3
        #define BLE_ACTIVE_PIN   PTA_BLE_ACTIVE_PE3
        #define BLE_STATUS_PIN   PTA_BLE_STATUS_PE4
        #define WLAN_DENY_PIN    PTA_WLAN_DENY_PE5
    #elif defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL321X)
        #define PTA_NONE         0
        #define PTA_2WIRE        1
        #define PTA_3WIRE        2
        #define PTA_MODE         PTA_3WIRE
    #if defined(MCU_CORE_TL321X)
        #define WLAN_ACTIVE_PIN  GPIO_FC_PE0

        #define BLE_PRIORITY_PIN GPIO_FC_PE1
        #define BLE_ACTIVE_PIN   GPIO_FC_PE1
        #define BLE_STATUS_PIN   GPIO_FC_PE2
        #define WLAN_DENY_PIN    GPIO_FC_PE3
    #else
        #define WLAN_ACTIVE_PIN  GPIO_FC_PB0

        #define BLE_PRIORITY_PIN GPIO_FC_PB1
        #define BLE_ACTIVE_PIN   GPIO_FC_PB1
        #define BLE_STATUS_PIN   GPIO_FC_PB2
        #define WLAN_DENY_PIN    GPIO_FC_PB3
    #endif
    #endif

    #define TX_PKT_PAYLOAD 15

    #define RX_FIFO_NUM    4
    #define RX_FIFO_DEP    128


    #define RF_FREQ        35
    #define ACCESS_CODE    0xd6be898e //0x29417671
volatile unsigned int rx_cnt        = 0;
volatile unsigned int tx_cnt        = 0;
volatile unsigned int timeout_cnt   = 0;
volatile unsigned int tx_state      = 0;
volatile unsigned int rx_state      = 0;
volatile unsigned int timeout_state = 0;

_attribute_ram_code_sec_noinline_ void rf_irq_handler(void)
{
    #if defined(MCU_CORE_TL7518)
    if (rf_get_irq_status(FLD_RF_IRQ_MDM_TX_END)) {
        tx_state = 1;
        gpio_toggle(LED1);
        rf_clr_irq_status(FLD_RF_IRQ_MDM_TX_END);
        delay_us(5); //Currently, the TL7518 chip also requires a seq delay of at least 5us after the end of the TX and RX EN states.
    }
    #elif defined(MCU_CORE_TL751X)
    if (rf_get_irq_status(FLD_RF_IRQ_TX_EN_DONE)) {
        tx_state = 1;
        gpio_toggle(LED1);
        rf_clr_irq_status(FLD_RF_IRQ_TX_EN_DONE);
    }
    #else
    if (rf_get_irq_status(FLD_RF_IRQ_TX)) {
        rf_set_vant1p05_power_trim_vol_down();
        tx_state = 1;
        gpio_toggle(LED1);
        rf_clr_irq_status(FLD_RF_IRQ_TX);
    }
    #endif
    if (rf_get_irq_status(FLD_RF_IRQ_RX)) {
        rx_state = 1;
        gpio_toggle(LED2);
        rf_clr_irq_status(FLD_RF_IRQ_RX);
    #if defined(MCU_CORE_TL7518)
        delay_us(5); //Currently, the TL7518 chip also requires a seq delay of at least 5us after the end of the TX and RX EN states.
    #endif
        rf_set_vant1p05_power_trim_vol_up();
    }

    if (rf_get_irq_status(FLD_RF_IRQ_RX_TIMEOUT)) {
        timeout_state = 1;
        gpio_toggle(LED4);
        rf_clr_irq_status(FLD_RF_IRQ_RX_TIMEOUT);
    }
    if (rf_get_irq_status(FLD_RF_IRQ_FIRST_TIMEOUT)) {
        timeout_state = 1;
        gpio_toggle(LED4);
        rf_clr_irq_status(FLD_RF_IRQ_FIRST_TIMEOUT);
    }

    rf_clr_irq_status(FLD_RF_IRQ_ALL);
}
    #if defined(MCU_CORE_TL751X_N22) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
CLIC_ISR_REGISTER(rf_irq_handler, IRQ_ZB_RT)
    #else
PLIC_ISR_REGISTER(rf_irq_handler, IRQ_ZB_RT);
    #endif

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
    rf_set_power_level(RF_POWER);
    rf_access_code_comm(ACCESS_CODE);
    rf_set_ble_chn(RF_FREQ);
    unsigned char rf_data_len  = TX_PKT_PAYLOAD + 2;
    ble_tx_packet[4]           = 0;
    ble_tx_packet[5]           = TX_PKT_PAYLOAD;
    unsigned int rf_tx_dma_len = rf_tx_packet_dma_len(rf_data_len);
    ble_tx_packet[3]           = (rf_tx_dma_len >> 24) & 0xff;
    ble_tx_packet[2]           = (rf_tx_dma_len >> 16) & 0xff;
    ble_tx_packet[1]           = (rf_tx_dma_len >> 8) & 0xff;
    ble_tx_packet[0]           = rf_tx_dma_len & 0xff;
    rf_set_rx_dma(rx_packet, RX_FIFO_NUM - 1, RX_FIFO_DEP);
    rf_set_tx_dma(2, 128);
    #if defined(MCU_CORE_B91) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X)|| defined(MCU_CORE_TL321X)
        #if (PTA_MODE == PTA_2WIRE)
    rf_2wire_pta_init(BLE_PRIORITY_PIN, WLAN_ACTIVE_PIN, PTA_BLE_PRIORITY_TRX);
        #elif (PTA_MODE == PTA_3WIRE)
    rf_3wire_pta_init(BLE_ACTIVE_PIN, BLE_STATUS_PIN, WLAN_DENY_PIN, PTA_BLE_STATUS_TX);
        #endif
    #endif
    #if (RF_STRX_MODE == TX_FIRST)
    core_interrupt_enable();
        #if defined(MCU_CORE_TL751X_N22) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
    clic_init();
    clic_interrupt_enable(IRQ_ZB_RT);
        #else
    plic_interrupt_enable(IRQ_ZB_RT);
        #endif

        #if (defined(MCU_CORE_TL7518))
    rf_set_irq_mask(FLD_RF_IRQ_MDM_TX_END | FLD_RF_IRQ_RX | FLD_RF_IRQ_RX_TIMEOUT);
        #elif (defined(MCU_CORE_TL751X))
    rf_set_irq_mask(FLD_RF_IRQ_TX_EN_DONE | FLD_RF_IRQ_RX | FLD_RF_IRQ_RX_TIMEOUT);
    /*
    * This configuration is used for tl751x.
    * After the current version of tx en ends, an additional 11us seq is required.
    * Subsequent versions will continue to compress this time.
    */
    rf_set_rx_wait_time(11);
        #else
    rf_set_irq_mask(FLD_RF_IRQ_TX | FLD_RF_IRQ_RX | FLD_RF_IRQ_RX_TIMEOUT);
        #endif

    #if (ASYM_PHY_ENABLE)
    rf_phy_switch_asymmetric(ASYM_1M_TO_2M,1);
    #endif

    #elif (RF_STRX_MODE == RX_FIRST)
    core_interrupt_enable();
        #if defined(MCU_CORE_TL751X_N22) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
    clic_init();
    clic_interrupt_enable(IRQ_ZB_RT);
        #else
    plic_interrupt_enable(IRQ_ZB_RT);
        #endif
        #if (defined(MCU_CORE_TL7518))
    rf_set_irq_mask(FLD_RF_IRQ_MDM_TX_END | FLD_RF_IRQ_RX | FLD_RF_IRQ_FIRST_TIMEOUT);
        #elif (defined(MCU_CORE_TL751X))
    rf_set_irq_mask(FLD_RF_IRQ_TX_EN_DONE | FLD_RF_IRQ_RX | FLD_RF_IRQ_FIRST_TIMEOUT);
        #else
    rf_set_irq_mask(FLD_RF_IRQ_TX | FLD_RF_IRQ_RX | FLD_RF_IRQ_FIRST_TIMEOUT);
        #endif

    #if (ASYM_PHY_ENABLE)
    rf_set_ble_2M_mode();
    rf_set_crc_config(RF_CRC_CONFIG_DEFAULT_PTR(0));
    rf_phy_switch_asymmetric(ASYM_2M_TO_1M,1);
    #endif

    #endif
}

void main_loop(void)
{
    #if (RF_STRX_MODE == TX_FIRST)
    //  reg_rf_rx_timeout = SRX_WAITTIME_US;
    rf_set_rx_timeout(0xffff);
    while (1) {
        #if defined(MCU_CORE_B91) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X)|| defined(MCU_CORE_TL321X)
            #if (PTA_MODE == PTA_2WIRE)
        while (gpio_get_level((gpio_pin_e)WLAN_ACTIVE_PIN))
            ;
            #endif
        #endif
        tx_state      = 0;
        rx_state      = 0;
        timeout_state = 0;
        delay_ms(100);
        rf_set_vant1p05_power_trim_vol_up();
        rf_start_stx2rx(ble_tx_packet, rf_stimer_get_tick() + 16 * RF_SYSTEM_TIMER_TICK_1US);
        while (1) {
            if (tx_state == 1) //tx
            {
                tx_state = 0;
                tx_cnt++;
            } else if (rx_state == 1) //rx
            {
                if (rf_ble_packet_crc_ok(rx_packet)) {
                    rx_cnt++;
                }
                break;

            } else if (timeout_state == 1) //time out
            {
                timeout_cnt++;
                break;
            }
        #if defined(MCU_CORE_B91) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL321X)
            #if (PTA_MODE == PTA_3WIRE)
            else if (rf_get_irq_status(FLD_RF_IRQ_WIFI_DENY)) {
                rf_clr_irq_status(FLD_RF_IRQ_WIFI_DENY);
                break;
            }
            #endif
        #endif
        }
    }


    #elif (RF_STRX_MODE == RX_FIRST)

    while (1) {
        #if defined(MCU_CORE_B91) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL321X)
            #if (PTA_MODE == PTA_2WIRE)
        while (gpio_get_level((gpio_pin_e)WLAN_ACTIVE_PIN))
            ;
            #endif
        #endif
        tx_state      = 0;
        rx_state      = 0;
        timeout_state = 0;
        rf_start_srx2tx(ble_tx_packet, rf_stimer_get_tick() + 16 * RF_SYSTEM_TIMER_TICK_1US);
        while (1) {
            if (tx_state == 1) //tx
            {
                tx_state = 0;
                tx_cnt++;
                break;
            } else if (rx_state == 1) //rx (check crc & length)
            {
                rx_state = 0;
                if (rf_ble_packet_crc_ok(rx_packet)) {
                    rx_cnt++;
                }
            } else if (timeout_state == 1) //time out
            {
                timeout_state = 0;
                timeout_cnt++;
                break;
            }
        #if defined(MCU_CORE_B91) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL321X)
            #if (PTA_MODE == PTA_3WIRE)
            else if (rf_get_irq_status(FLD_RF_IRQ_WIFI_DENY)) {
                rf_clr_irq_status(FLD_RF_IRQ_WIFI_DENY);
                break;
            }
            #endif
        #endif
        }
    }
    #endif
}

#endif
