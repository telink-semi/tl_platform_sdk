/********************************************************************************************************
 * @file    app_tahdt_emi.c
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
#if (TEST_DEMO == TAHDT_EMI_DEMO)

// #include "calibration.h"
#include "PA/pa.h"
#include "hal/hal_emi.h"

#if(!defined(MCU_CORE_TL752X))
    extern void calibration_func(void);
#endif
#if !EMI_SUPPORT_SETTING

    /*
* @brief   this macro definition serve to close internal cap.
* */
    #define CLOSE_INTERNAL_CAP_EN 0 //0:Internal capacitance,1:External capacitance

    /*
* @brief   this macro definition serve to enable function of swire-through-usb.
* */
    #define SWIRE_THROUGH_USB_EN  0 //0:disable swire-through-usb,1:enable swire-through-usb.

#endif

#if defined(MCU_CORE_TL752X)
    #define SRAM_BASE_ADDR 0x40000000
#endif

#define TX_PACKET_MODE_ADDR (SRAM_BASE_ADDR + 0x05)
#define RUN_STATUE_ADDR     (SRAM_BASE_ADDR + 0x06)
#define TEST_COMMAND_ADDR   (SRAM_BASE_ADDR + 0x07)
#define POWER_ADDR          (SRAM_BASE_ADDR + 0x08)
#define CHANNEL_ADDR        (SRAM_BASE_ADDR + 0x09)
#define RF_MODE_ADDR        (SRAM_BASE_ADDR + 0x0a)
#define CD_MODE_HOPPING_CHN (SRAM_BASE_ADDR + 0x0b)
#define RSSI_ADDR           (SRAM_BASE_ADDR + 0x04)
#define RX_PACKET_NUM_ADDR  (SRAM_BASE_ADDR + 0x0c)

#define MAX_RF_CHANNEL      40

/*
 * @brief This macro definition is used to open the CE test code.
 *        After opening the macro definition, prbs9,0x55,0x0f will stop sending
 *        packages when the noise of the surrounding environment is greater than -70dbm.
 * */
#define CE_ANTI_NOISE_TEST          0
#define SRRC_ANTI_NOISE_TEST          1

#define MAX_NOISE_VALUE        -70
#define READ_RSSI_TIMES        100
#define RSSI_COPENSATION_VALUE 0
static signed char    rssi_noise = -110;
static unsigned short rssi_cnt   = 0;

/**
 * @brief   The emi test command and function
 */
typedef struct
{
    unsigned char cmd_id;                                /**< emi command id */
    void (*func)(unsigned char, unsigned char, signed char); /**< emi function */
} test_list_t;

/**
 * @brief   The emi test mode.
 */
typedef enum
{
    tahdt_fr1_mcs6_1m_p4_a1 = 8,
    tahdt_fr1_mcs6_2m_p4_a1 = 9,
    tahdt_fr1_mcs6_4m_p4_a1 = 10,
    tahdt_fr2_mcs6_1m_p4_a1 = 11,
    tahdt_fr2_mcs6_2m_p4_a1 = 12,
    tahdt_fr2_mcs6_4m_p4_a1 = 13,
    tahdt_fr2_mcs9_1m_p4_a1 = 14,
    tahdt_fr2_mcs9_2m_p4_a1 = 15,
    tahdt_fr2_mcs9_4m_p4_a1 = 16,
    tahdt_fr2_mcs8_1m_p4_a1 = 17,
    tahdt_fr2_mcs8_2m_p4_a1 = 18,
    tahdt_fr2_mcs8_4m_p4_a1 = 19,
    tahdt_fr3_mcs6_1m_p4_b1 = 20,
    tahdt_fr3_mcs6_2m_p4_b1 = 21,
    tahdt_fr3_mcs6_4m_p4_b1 = 22,
    tahdt_fr2_mcs6_2m_p16_a1 = 23,
    tahdt_fr2_mcs6_4m_p16_a1 = 24,
} emi_rf_mode_e;

/**
 * @brief   Init the emi frequency hopping channel
 */
const unsigned char rf_chn_hipping[MAX_RF_CHANNEL] = {
    48, 4, 66, 62, 44, 12, 38, 16,
    26, 20, 22, 68, 18, 28, 42, 32,
    34, 36, 14, 40, 30, 54, 46, 2,
    50, 52, 80, 56, 78, 74, 8, 64,
    6, 24, 70, 72, 60, 76, 58, 10,
};

/**
 * @brief   Init the emi reference parameter
 */
unsigned char g_power_level = 7; // 0
unsigned char g_chn         = 40; // 2
unsigned char g_cmd_now     = 3; // 1
unsigned char g_run         = 1; // 1
unsigned char g_hop         = 0; // 0
unsigned char g_tx_cnt      = 0; // 0
emi_rf_mode_e g_mode = tahdt_fr2_mcs6_4m_p4_a1;


void emi_init(void);
//void emicarrieronly(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
//void emi_con_prbs9(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emirx(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emitxprbs9(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emitx55(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emitx0f(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
//void emi_con_tx55(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
//void emi_con_tx0f(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emitxaa(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
void emitxf0(unsigned char rf_tahdt_mode, unsigned char pwr, signed char rf_chn);
/**
 * @brief   Init the structure of the emi test command and function
 */
test_list_t ate_list[] = {
//    {0x01, emicarrieronly        },
//    {0x02, emi_con_prbs9         },
    {0x03, emirx                 },
    {0x04, emitxprbs9            },
    {0x05, emitx55               },
    {0x06, emitx0f               },
//    {0x07, emi_con_tx55          },
//    {0x08, emi_con_tx0f          },
    {0x0d, emitxaa               },
    {0x0f, emitxf0               },
};

#if EMI_SUPPORT_SETTING
/**
* @brief global variable to save EMI initial setting
*/
volatile emi_setting_t g_emi_setting;

#endif

/**
 * @brief      This function is used to get the RSSI value in the ambient noise
 * @return     RSSI values in ambient noise
 */
signed char get_noise_value(void)
{
    signed char   rtn;
    unsigned short ss = (reg_tahdt_bb_fsm_indicator & 0x0700)>>8;
    if (((reg_tahdt_ll_cmd & BIT(0)) == 0) && ((ss == 0) || (ss == 1))) {
        if (rssi_cnt >= READ_RSSI_TIMES) {
            rssi_noise = -110;
            rssi_cnt   = 0;
        }
        signed char rssi_temp;
        for (int i = 0; i < 50; i++) {
            delay_us(5);
            rssi_temp = rf_get_real_time_rssi();
            if (rssi_temp > rssi_noise) {
                rssi_noise = rssi_temp;
            }
        }

        rssi_cnt++;
    } else if (reg_tahdt_ll_cmd & BIT(0)) {
        reg_tahdt_ll_irq_status=FLD_TAHDT_LL_RX_IRQ;
    }

    rtn = rssi_noise;
    return rtn + RSSI_COPENSATION_VALUE;
}


///**
// * @brief       This function serves to EMI CarryOnly
// * @param[in]   rf_mode - mode of RF.
// * @param[in]   pwr     - power level of RF.
// * @param[in]   rf_chn  - channel of RF.
// * @return      none
// */
//
//void emicarrieronly(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
//{
//    pa_operation(PA_SETTING_STATE_TX);
//    (void)(rf_mode);
//    rf_power_level_e power = rf_power_Level_list[pwr];
//    g_hop                  = (read_sram8(CD_MODE_HOPPING_CHN) & BIT(0));
//    rf_emi_tx_single_tone(power, rf_chn);
//    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode))
//    {
//    }
//    rf_emi_stop();
//    rf_set_tx_rx_off();
//    dma_reset();
//    rf_emi_reset_baseband();
//}
///**
// * @brief       This function serves to EMI ConPrbs9
// * @param[in]   rf_mode - mode of RF.
// * @param[in]   pwr     - power level of RF.
// * @param[in]   rf_chn  - channel of RF.
// * @return      none
// */
//void emi_con_prbs9(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
//{
//    pa_operation(PA_SETTING_STATE_TX);
//#if(!defined(MCU_CORE_TL752X))
//    unsigned int t0 = reg_system_tick, chnidx = 1;
//#else
//    unsigned int t0 = drv_systimer_get_tick(), chnidx = 1;
//#endif
//    rf_power_level_e power = rf_power_Level_list[pwr];
//    g_hop                  = (read_sram8(CD_MODE_HOPPING_CHN) & BIT(0));
//    rf_emi_tx_continue_update_data(rf_mode, power, rf_chn, 0);
//    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
//        rf_continue_mode_run();
//        if (g_hop) {
//            while (!clock_time_exceed(t0, 10000)) { // run 10ms
//                rf_continue_mode_run();
//            }
//
//            while (!clock_time_exceed(t0, 20000))
//                ; // stop 20ms
//#if(!defined(MCU_CORE_TL752X))
//            t0 = reg_system_tick;
//#else
//            t0 = drv_systimer_get_tick();
//#endif
//            rf_emi_tx_continue_update_data(rf_mode, power, rf_chn_hipping[chnidx - 1], 0);
//            (chnidx >= MAX_RF_CHANNEL) ? (chnidx = 1) : (chnidx++);
//        }
//    }
//    rf_emi_stop();
//
//    rf_set_tx_rx_off();
//    #if defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL321X)||defined(MCU_CORE_TL751X)||defined(MCU_CORE_TL322X)
//    rf_dma_reset();
//    rf_clr_dig_logic_state();
//    #else
//    dma_reset();
//    rf_emi_reset_baseband();
//    #endif
//}

/**
 * @brief       This function serves to EMI Rx
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emirx(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_RX);
    (void)(pwr);
    write_sram8(RSSI_ADDR, 0);
    write_sram32(RX_PACKET_NUM_ADDR, 0);
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
        rf_tahdt_emi_rx_loop_v0();
        if (rf_emi_get_rxpkt_cnt() != read_sram32(RX_PACKET_NUM_ADDR)) {
            write_sram8(RSSI_ADDR, rf_emi_get_rssi_avg());
            write_sram32(RX_PACKET_NUM_ADDR, rf_emi_get_rxpkt_cnt());
        }
    }

    rf_tahdt_emi_stop();
}

/**
 * @brief       This function serves to EMI Init
 * @return      none
 */

void emi_init(void)
{
    // read_calibration_flash();

    #if EMI_SUPPORT_SETTING
    if (g_emi_setting.general_setting.cap) {
        rf_turn_off_internal_cap();
    }
    #else

        #if CLOSE_INTERNAL_CAP_EN
    rf_turn_off_internal_cap();
        #endif

    #endif

    write_sram8(RUN_STATUE_ADDR, g_run);        // run
    write_sram8(TEST_COMMAND_ADDR, g_cmd_now);  // cmd
    write_sram8(POWER_ADDR, g_power_level);     // power
    write_sram8(CHANNEL_ADDR, g_chn);           // chn
    write_sram8(RF_MODE_ADDR, g_mode);          // mode
    write_sram8(CD_MODE_HOPPING_CHN, g_hop);    // hop
    write_sram8(RSSI_ADDR, 0);                  // rssi
    write_sram32(RX_PACKET_NUM_ADDR, 0);        // rx_packet_num

}

/**
 * @brief       This function serves to EMI TxPrbs
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emitxprbs9(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_TX);
    unsigned int     tx_num = 0;
    if(pwr==64){
        pwr = BIT(7)|63;
    }
#if CE_ANTI_NOISE_TEST
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
#else
    rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 0);
#endif
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
#if CE_ANTI_NOISE_TEST

    #if SRRC_ANTI_NOISE_TEST
        if (get_noise_value() < MAX_NOISE_VALUE)
        {
            delay_ms(1500);

            while(1){
                rf_tahdt_emi_stop();
                rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 0);
                rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 0);
                rf_tahdt_set_txrx_off();
                rf_tahdt_emi_stop();
                tx_num++;
                rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);

                if (get_noise_value() >= MAX_NOISE_VALUE){
                    goto END_IF;
                }
                if (!((read_sram8(RUN_STATUE_ADDR)) == g_run &&
                    (read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now &&
                    (read_sram8(POWER_ADDR)) == g_power_level &&
                    (read_sram8(CHANNEL_ADDR)) == g_chn &&
                    (read_sram8(RF_MODE_ADDR)) == g_mode)) {
                    goto END_IF;
                }
            }
        }
        END_IF:
        rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    #else
        if (get_noise_value() < MAX_NOISE_VALUE) {
            rf_tahdt_emi_stop();
            rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 0);
            rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 0);
            rf_tahdt_set_txrx_off();
            rf_tahdt_emi_stop();
            tx_num++;
            rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
        }
    #endif

#else

        rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 0);
        if (g_tx_cnt) {
            tx_num++;
            if (tx_num >= 1000) {
                break;
            }
        }
#endif
    }
    rf_tahdt_emi_stop();
}

/**
 * @brief       This function serves to EMI TxPrbs
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emitx55(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_TX);
    unsigned int     tx_num = 0;
if(pwr==64){
        pwr = BIT(7)|63;
    }
#if CE_ANTI_NOISE_TEST
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
#else
    rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 2);
#endif
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
#if CE_ANTI_NOISE_TEST

    #if SRRC_ANTI_NOISE_TEST
        if (get_noise_value() < MAX_NOISE_VALUE)
        {
            delay_ms(1500);

            while(1){
                rf_tahdt_emi_stop();
                rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 2);
                rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 2);
                rf_tahdt_set_txrx_off();
                rf_tahdt_emi_stop();
                tx_num++;
                rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);

                if (get_noise_value() >= MAX_NOISE_VALUE){
                    goto END_IF;
                }
                if (!((read_sram8(RUN_STATUE_ADDR)) == g_run &&
                        (read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now &&
                        (read_sram8(POWER_ADDR)) == g_power_level &&
                        (read_sram8(CHANNEL_ADDR)) == g_chn &&
                        (read_sram8(RF_MODE_ADDR)) == g_mode)) {
                    goto END_IF;
                }
            }
        }
        END_IF:
        rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    #else
        if (get_noise_value() < MAX_NOISE_VALUE) {
            rf_tahdt_emi_stop();
            rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 2);
            rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 2);
            rf_tahdt_set_txrx_off();
            rf_tahdt_emi_stop();
            tx_num++;
            rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
        }
    #endif
#else
        rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 2);
        if (g_tx_cnt) {
            tx_num++;
            if (tx_num >= 1000) {
                break;
            }
        }
#endif
    }
    rf_tahdt_emi_stop();
}

/**
 * @brief       This function serves to EMI TxPrbs
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emitxaa(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_TX);
    unsigned int     tx_num = 0;
    if(pwr==64){
        pwr = BIT(7)|63;
    }
#if CE_ANTI_NOISE_TEST
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
#else
    rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 3);
#endif
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
#if CE_ANTI_NOISE_TEST

    #if SRRC_ANTI_NOISE_TEST
        if (get_noise_value() < MAX_NOISE_VALUE)
        {
            delay_ms(1500);

            while(1){
                rf_tahdt_emi_stop();
                rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 3);
                rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 3);
                rf_tahdt_set_txrx_off();
                rf_tahdt_emi_stop();
                tx_num++;
                rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);

                if (get_noise_value() >= MAX_NOISE_VALUE){
                    goto END_IF;
                }
                if (!((read_sram8(RUN_STATUE_ADDR)) == g_run &&
                        (read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now &&
                        (read_sram8(POWER_ADDR)) == g_power_level &&
                        (read_sram8(CHANNEL_ADDR)) == g_chn &&
                        (read_sram8(RF_MODE_ADDR)) == g_mode)) {
                    goto END_IF;
                }
            }
        }
        END_IF:
        rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    #else
        if (get_noise_value() < MAX_NOISE_VALUE) {
            rf_tahdt_emi_stop();
            rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 3);
            rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 3);
            rf_tahdt_set_txrx_off();
            rf_tahdt_emi_stop();
            tx_num++;
            rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
        }
    #endif

#else
        rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 3);
        if (g_tx_cnt) {
            tx_num++;
            if (tx_num >= 1000) {
                break;
            }
        }
#endif
    }
    rf_tahdt_emi_stop();
}
/**
 * @brief       This function serves to EMI TxPrbs
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emitx0f(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_TX);
    unsigned int     tx_num = 0;
    if(pwr==64){
        pwr = BIT(7)|63;
    }
#if CE_ANTI_NOISE_TEST
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
#else
    rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 1);
#endif
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
#if CE_ANTI_NOISE_TEST

    #if SRRC_ANTI_NOISE_TEST
        if (get_noise_value() < MAX_NOISE_VALUE)
        {
            delay_ms(1500);

            while(1){
                rf_tahdt_emi_stop();
                rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 1);
                rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 1);
                rf_tahdt_set_txrx_off();
                rf_tahdt_emi_stop();
                tx_num++;
                rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);

                if (get_noise_value() >= MAX_NOISE_VALUE){
                    goto END_IF;
                }
                if (!((read_sram8(RUN_STATUE_ADDR)) == g_run &&
                      (read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now &&
                      (read_sram8(POWER_ADDR)) == g_power_level &&
                      (read_sram8(CHANNEL_ADDR)) == g_chn &&
                      (read_sram8(RF_MODE_ADDR)) == g_mode)) {
                    goto END_IF;
                }
            }
        }
        END_IF:
        rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    #else
        if (get_noise_value() < MAX_NOISE_VALUE) {
            rf_tahdt_emi_stop();
            rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 1);
            rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 1);
            rf_tahdt_set_txrx_off();
            rf_tahdt_emi_stop();
            tx_num++;
            rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
        }
    #endif
#else
        rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 1);
        if (g_tx_cnt) {
            tx_num++;
            if (tx_num >= 1000) {
                break;
            }
        }
#endif
    }
    rf_tahdt_emi_stop();
}

/**
 * @brief       This function serves to EMI TxPrbs
 * @param[in]   rf_mode - mode of RF.
 * @param[in]   pwr     - power level of RF.
 * @param[in]   rf_chn  - channel of RF.
 * @return      none
 */
void emitxf0(unsigned char rf_mode, unsigned char pwr, signed char rf_chn)
{
    pa_operation(PA_SETTING_STATE_TX);
    unsigned int     tx_num = 0;
    if(pwr==64){
        pwr = BIT(7)|63;
    }
#if CE_ANTI_NOISE_TEST
    rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
#else
    rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 4);
#endif
    while (((read_sram8(RUN_STATUE_ADDR)) == g_run) && ((read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now) && ((read_sram8(POWER_ADDR)) == g_power_level) && ((read_sram8(CHANNEL_ADDR)) == g_chn) && ((read_sram8(RF_MODE_ADDR)) == g_mode)) {
#if CE_ANTI_NOISE_TEST

    #if SRRC_ANTI_NOISE_TEST
        if (get_noise_value() < MAX_NOISE_VALUE)
        {
            delay_ms(1500);

            while(1){
                rf_tahdt_emi_stop();
                rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 4);
                rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 4);
                rf_tahdt_set_txrx_off();
                rf_tahdt_emi_stop();
                tx_num++;
                rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);

                if (get_noise_value() >= MAX_NOISE_VALUE){
                    goto END_IF;
                }
                if (!((read_sram8(RUN_STATUE_ADDR)) == g_run &&
                    (read_sram8(TEST_COMMAND_ADDR)) == g_cmd_now &&
                    (read_sram8(POWER_ADDR)) == g_power_level &&
                    (read_sram8(CHANNEL_ADDR)) == g_chn &&
                    (read_sram8(RF_MODE_ADDR)) == g_mode)) {
                    goto END_IF;
                }
            }
        }
        END_IF:
        rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
    #else
        if (get_noise_value() < MAX_NOISE_VALUE) {
            rf_tahdt_emi_stop();
            rf_tahdt_emi_tx_burst_setup_v0(rf_mode, pwr, rf_chn, 4);
            rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 4);
            rf_tahdt_set_txrx_off();
            rf_tahdt_emi_stop();
            tx_num++;
            rf_tahdt_emi_rx_setup_v0(rf_mode, rf_chn);
        }
    #endif
#else
        rf_tahdt_emi_tx_burst_loop_v0(rf_mode, 4);
        if (g_tx_cnt) {
            tx_num++;
            if (tx_num >= 1000) {
                break;
            }
        }
#endif
    }
    rf_tahdt_emi_stop();
}
/**
 * @brief     This function serves to EMI ServiceLoop
 * @return    none
 */
void emi_serviceloop(void)
{
    unsigned char i = 0;

    while (1) {
        g_run = read_sram8(RUN_STATUE_ADDR); // get the run state!
        if (g_run != 0) {
            g_power_level = read_sram8(POWER_ADDR);
            g_chn         = read_sram8(CHANNEL_ADDR);
            g_mode        = read_sram8(RF_MODE_ADDR);
            g_cmd_now     = read_sram8(TEST_COMMAND_ADDR); // get the command!
            g_tx_cnt      = (read_sram8(TX_PACKET_MODE_ADDR) & 0x7f);
            g_hop         = (read_sram8(CD_MODE_HOPPING_CHN) & BIT(0));
            pa_operation(PA_SETTING_STATE_INIT);

            for (i = 0; i < sizeof(ate_list) / sizeof(test_list_t); i++) {
                if (g_cmd_now == ate_list[i].cmd_id) {
                    switch (g_mode) {
                    case tahdt_fr1_mcs6_1m_p4_a1:
                        ate_list[i].func(tahdt_fr1_mcs6_1m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr1_mcs6_2m_p4_a1:
                        ate_list[i].func(tahdt_fr1_mcs6_2m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr1_mcs6_4m_p4_a1:
                        ate_list[i].func(tahdt_fr1_mcs6_4m_p4_a1, g_power_level, g_chn);
                        break;

                    case tahdt_fr2_mcs6_1m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs6_1m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs6_2m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs6_2m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs6_4m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs6_4m_p4_a1, g_power_level, g_chn);
                        break;

                    case tahdt_fr2_mcs9_1m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs9_1m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs9_2m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs9_2m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs9_4m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs9_4m_p4_a1, g_power_level, g_chn);
                        break;

                    case tahdt_fr2_mcs8_1m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs8_1m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs8_2m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs8_2m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs8_4m_p4_a1:
                        ate_list[i].func(tahdt_fr2_mcs8_4m_p4_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr3_mcs6_4m_p4_b1:
                        ate_list[i].func(tahdt_fr3_mcs6_4m_p4_b1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs6_2m_p16_a1:
                        ate_list[i].func(tahdt_fr2_mcs6_2m_p16_a1, g_power_level, g_chn);
                        break;
                    case tahdt_fr2_mcs6_4m_p16_a1:
                        ate_list[i].func(tahdt_fr2_mcs6_4m_p16_a1, g_power_level, g_chn);
                        break;
                    default:
                        break;
                    }
                }
            }
            g_run = 0;
            write_sram8(RUN_STATUE_ADDR, g_run);
        }
    }
}


/**
 * @brief       This function serves to User Init
 * @return      none
 */

void user_init(void)
{
    flash_init(CPU_DMAC_CH5);
    rf_subsys_init(RF_TAHDT_MODE,RF_MODEM_48M);
    #if EMI_SUPPORT_SETTING
    pa_setting_init(g_emi_setting.pa_setting_pos, g_emi_setting.general_setting.pa_bypass_en);
    if (g_emi_setting.general_setting.swire_through_usb_en) {
        #if defined(MCU_CORE_TL751X)
            usbhw_init();
        #endif
            usb_set_pin(1);
    }
    #else

        #if SWIRE_THROUGH_USB_EN
            #if defined(MCU_CORE_TL751X)
                    usbhw_init();
            #endif
                    usb_set_pin(1);
        #endif

    #endif

    emi_init();
    calibration_func();
}

/**
 * @brief       This function serves to main
 * @return      none
 */
void main_loop(void)
{
    emi_serviceloop();
}


#endif
