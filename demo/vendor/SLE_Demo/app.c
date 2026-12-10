/*******************************************************************************************************
 * @file    app.c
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

/*******************************************************************************************************
 *                                     Demo configuration
 *
 * Build two boards with exactly the same PHY/sync-word/CRC/whitening settings:
 *   - one board with SLE_MODE = SLE_MODE_TX : sends one frame every SLE_TX_INTERVAL_US
 *   - one board with SLE_MODE = SLE_MODE_RX : receives frames and prints PER statistics
 *******************************************************************************************************/

/* Work mode */
#define SLE_MODE_TX                            1
#define SLE_MODE_RX                            2
#define SLE_MODE                               SLE_MODE_TX           /* work mode of this board */

/* DMA configuration:
 * Use a single FIFO whose size matches the frame buffer, so the DMA never
 * writes/reads outside rf_sle_frame_buf_t.buffer (512 bytes).
 * Multiple FIFOs would need fifo_num * fifo_size bytes of memory. */
#define SLE_DMA_FIFO_NUM                       0                     /* 0 -> 1 FIFO */
#define SLE_DMA_FIFO_SIZE                      RF_SLE_MAX_BUFFER_SIZE /* 512 bytes */

/* TX configuration */
#define SLE_TX_PAYLOAD_LEN                     37                    /* payload length (bytes) */
#define SLE_TX_PAYLOAD_PATTERN                 SLE_PATTERN_PRBS11    /* payload fill pattern */
#define SLE_TX_INTERVAL_US                     800                   /* TX interval (us) */
#define SLE_TX_POWER                           RF_POWER_P10p00dBm    /* TX power */
#define SLE_TX_LED_TOGGLE_PKTS                 1000                  /* LED heartbeat period (packets) */

/* RX configuration */
#define SLE_RX_PKT_NUM                         1500                  /* packets per statistics round */
/* statistics window: (N-1) intervals + half interval, covers exactly N packets */
#define SLE_RX_WINDOW_US                       ((SLE_RX_PKT_NUM - 1) * SLE_TX_INTERVAL_US + SLE_TX_INTERVAL_US / 2)
#define SLE_RX_FST_TIMEOUT_US                  0xFFFFFF              /* first packet sync timeout (us) */

/* PHY parameters, must match on TX and RX sides */
#define SLE_PHY_RF_CHN                         56                           /* rf_set_chn(56) = 2400+56 = 2456MHz */
#define SLE_PHY_TYPE                           RF_SLE_PHY_TYPE_4M           /* PHY rate */
#define SLE_PHY_FRAME_TYPE                     RF_SLE_FRAME_TYPE_2          /* frame type */
#define SLE_PHY_CTRL_TYPE                      RF_SLE_CTRL_TYPE_A1          /* control header type */
#define SLE_PHY_MSEQ_TYPE                      RF_SLE_SEQ_TYPE_M0           /* M sequence */
#define SLE_PHY_PILOT_TYPE                     RF_SLE_PILOT_TYPE_4_TO_1     /* pilot density */
#define SLE_PHY_TX_RX_INTERVAL                 150                          /* TX-RX interval (us) */
#define SLE_PHY_CRC_TYPE                       RF_SLE_CRC_TYPE_24BIT        /* CRC type */
#define SLE_PHY_MCS_TYPE                       RF_SLE_MCS_TYPE_QPSK_3D4     /* mcs type*/

/* Sync word / CRC / whitening, must match on TX and RX sides */
#define SLE_SYNC_WORD_L                        0x9d8eb6c5            /* sync word low 32 bits */
#define SLE_SYNC_WORD_H                        0x6a28c4bd            /* sync word high 32 bits */
#define SLE_CRC_SEED                           0x555555              /* CRC seed */
#define SLE_WHITEN_EN                          0                     /* whitening: 0-disable */
#define SLE_WHITEN_SEED                        SLE_PHY_RF_CHN        /* whitening seed (used when enabled) */

/* TX payload fill patterns */
#define SLE_PATTERN_PRBS11                     0
#define SLE_PATTERN_PRBS15                     1
#define SLE_PATTERN_0F                         2
#define SLE_PATTERN_55                         3
#define SLE_PATTERN_AA                         4
#define SLE_PATTERN_F0                         5
#define SLE_PATTERN_00                         6
#define SLE_PATTERN_FF                         7

/* RF IRQ mask used for RX statistics */
#define SLE_RX_IRQ_MASK                        (FLD_RF_SPL_RX_IRQ | FLD_RF_SPL_RX_SYNC_IRQ | \
                                                FLD_RF_SPL_RX_TIMEOUT_IRQ | FLD_RF_SPL_RX_FIRST_TIMEOUT_IRQ | \
                                                FLD_RF_SPL_FSM_TIMEOUT_IRQ)

/*******************************************************************************************************
 *                                     Global variables
 *******************************************************************************************************/
/* TX side */
volatile unsigned int g_tx_cnt  = 0;                                  /* packets sent */
volatile unsigned int g_tx_tick = 0;                                  /* time base of last TX start */
rf_sle_frame_buf_t    g_sle_tx_buf;

/* RX side */
volatile unsigned int g_rx_cnt      = 0;                              /* correct packets */
volatile unsigned int g_rx_err_cnt  = 0;                              /* error packets */
volatile unsigned int g_rx_sync_cnt = 0;                              /* sync-word detections */
volatile unsigned int g_rx_loss_cnt = 0;                              /* lost packets of a round */
volatile unsigned int g_rx_err_status = 0;                            /* last error status */
volatile unsigned int g_rx_stat_tick = 0;                             /* statistics window start */
volatile unsigned char g_rx_stat_started = 0;                         /* statistics window running */
rf_sle_frame_buf_t    g_sle_rx_buf;

/*******************************************************************************************************
 *                                     RF / PHY initialization
 *******************************************************************************************************/
static void per_test_init(void)
{
    rf_mode_init();
    rf_sle_mode_init();

    /* TX: one FIFO, sized to the frame buffer */
    rf_sle_set_tx_dma(SLE_DMA_FIFO_NUM, SLE_DMA_FIFO_SIZE);
    rf_sle_set_tx_buffer(g_sle_tx_buf.buffer);
    rf_set_power_level(SLE_TX_POWER);

    /* RX: one FIFO, sized to the frame buffer */
    rf_sle_bb_set_rx_maxlen(SLE_DMA_FIFO_SIZE);
    rf_sle_set_rx_buffer(g_sle_rx_buf.buffer);
    rf_sle_set_rx_dma(SLE_DMA_FIFO_NUM, SLE_DMA_FIFO_SIZE);
    rf_sle_ll_set_fst_timeout(SLE_RX_FST_TIMEOUT_US);

    rf_enable_bb_debug(RF_RADIO_MODE_SLE);

    rf_sle_set_irq_mask(SLE_RX_IRQ_MASK);
    plic_interrupt_enable(IRQ_ZB_RT);
    core_interrupt_enable();
}

static int per_phy_cfg(void)
{
    rf_sle_phy_cfg_t phy = {
        .rf_chn_type    = SLE_PHY_RF_CHN,
        .phy_type       = SLE_PHY_TYPE,
        .frame_type     = SLE_PHY_FRAME_TYPE,
        .ctrl_type      = SLE_PHY_CTRL_TYPE,
        .mseq_type      = SLE_PHY_MSEQ_TYPE,
        .pilot_type     = SLE_PHY_PILOT_TYPE,
        .tx_rx_interval = SLE_PHY_TX_RX_INTERVAL,
        .crc_type       = SLE_PHY_CRC_TYPE,
        .mcs_type       = SLE_PHY_MCS_TYPE,
    };

    rf_sle_sync_t sync = {
        .is_manual  = 1,
        .syncword_l = SLE_SYNC_WORD_L,
        .syncword_h = SLE_SYNC_WORD_H,
        .llid       = 0,
    };

    rf_sle_crc_t crc = {
        .crc_seed     = SLE_CRC_SEED,
        .seg_crc_seed = SLE_CRC_SEED,
    };

    rf_sle_whiten_t whiten = {
        .is_whiten   = SLE_WHITEN_EN,
        .whiten_seed = SLE_WHITEN_SEED,
    };

    return rf_sle_config_apply(&phy, &whiten, &sync, &crc);
}

/*******************************************************************************************************
 *                                     TX path
 *******************************************************************************************************/
#if (SLE_MODE == SLE_MODE_TX)
static void per_tx_pkt_load(void)
{
    unsigned char pdu[SLE_TX_PAYLOAD_LEN];

    switch (SLE_TX_PAYLOAD_PATTERN) {
    case SLE_PATTERN_PRBS15: rf_phy_test_prbs15(pdu, SLE_TX_PAYLOAD_LEN); break;
    case SLE_PATTERN_0F:     memset(pdu, 0x0F, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_55:     memset(pdu, 0x55, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_AA:     memset(pdu, 0xAA, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_F0:     memset(pdu, 0xF0, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_00:     memset(pdu, 0x00, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_FF:     memset(pdu, 0xFF, SLE_TX_PAYLOAD_LEN);       break;
    case SLE_PATTERN_PRBS11:
    default:                 rf_phy_test_prbs11(pdu, SLE_TX_PAYLOAD_LEN); break;
    }

    rf_sle_packet_st pkt = {
        .a1 = {
            .mcs         = SLE_PHY_MCS_TYPE,
            .adv_type    = 3,
            .packet_type = 0,
            .len         = SLE_TX_PAYLOAD_LEN,
        },
        .pdu_len = SLE_TX_PAYLOAD_LEN,
        .pdu     = pdu,
    };

    if (rf_sle_packet_pack(&g_sle_tx_buf, &pkt, SLE_PHY_FRAME_TYPE, SLE_PHY_CTRL_TYPE) != 0) {
        printf("SLE TX packet pack failed\r\n");
    }
}

static void per_tx_proc(void)
{
    /* First frame */
    rf_sle_clr_irq_status(FLD_RF_SPL_IRQ_STATUS_ALL);
    rf_sle_set_tx_buffer(g_sle_tx_buf.buffer);
    rf_sle_bb_set_pdu_size(g_sle_tx_buf.pdu_len);
    g_tx_tick = stimer_get_tick();
    rf_sle_start_fsm(RF_SLE_LL_CMD_STX, g_tx_tick);
    g_tx_cnt = 1;

    while (1)
    {
        if (!clock_time_exceed(g_tx_tick, SLE_TX_INTERVAL_US))
        {
            continue;
        }

        /* The previous frame must be completely on air before re-arming STX,
         * otherwise a long frame may be truncated. */
        while (!(rf_sle_get_irq_status() & FLD_RF_SPL_TX_IRQ));
        rf_sle_clr_irq_status(FLD_RF_SPL_IRQ_STATUS_ALL);

        rf_sle_set_tx_buffer(g_sle_tx_buf.buffer);
        rf_sle_bb_set_pdu_size(g_sle_tx_buf.pdu_len);

        /* Fixed-step time base: avoids accumulating per-packet software overhead,
         * which keeps the TX interval stable. */
        g_tx_tick += SLE_TX_INTERVAL_US * SYSTEM_TIMER_TICK_1US;
        rf_sle_start_fsm(RF_SLE_LL_CMD_STX, stimer_get_tick());
        g_tx_cnt++;

        if ((g_tx_cnt % SLE_TX_LED_TOGGLE_PKTS) == 0)
        {
            gpio_toggle(LED1);
        }
    }
}
#else
/*******************************************************************************************************
 *                                     RX path
 *******************************************************************************************************/
static void per_stat_show(void)
{
    unsigned int rx_total;
    unsigned int per_x100;

    /* Snapshot counters atomically: printing takes a long time compared with
     * the packet interval, so all values must come from the same instant. */
    unsigned int irq_en = core_interrupt_disable();
    unsigned int rx_cnt      = g_rx_cnt;
    unsigned int rx_err_cnt  = g_rx_err_cnt;
    unsigned int rx_sync_cnt = g_rx_sync_cnt;
    unsigned int err_status  = g_rx_err_status;
    g_rx_cnt = 0;
    g_rx_err_cnt = 0;
    g_rx_sync_cnt = 0;
    g_rx_stat_started = 0;
    core_restore_interrupt(irq_en);

    rx_total = rx_cnt + rx_err_cnt;

    if (rx_total <= SLE_RX_PKT_NUM)
    {
        g_rx_loss_cnt = SLE_RX_PKT_NUM - rx_total;
        per_x100 = (SLE_RX_PKT_NUM - rx_cnt) * 100 / SLE_RX_PKT_NUM;

        printf("\r\n--------------- PER Statistics ---------------\r\n");
        printf("Total   Packets: %d\r\n", SLE_RX_PKT_NUM);
        printf("Correct Packets: %d\r\n", rx_cnt);
        printf("Error   Packets: %d\r\n", rx_err_cnt);
        printf("Lost    Packets: %d\r\n", g_rx_loss_cnt);
        printf("Sync    Packets: %d\r\n", rx_sync_cnt);
        printf("Last Err Status: 0x%02X\r\n", err_status);
        printf("PER * 100      : %d\r\n", per_x100);
    }
    else
    {
        printf("\r\nRX Error!\r\nMore than %d packets were received\r\n", SLE_RX_PKT_NUM);
    }

    gpio_toggle(LED1);
}

static void per_rx_proc(void)
{
    rf_sle_start_fsm(RF_SLE_LL_CMD_SRX, stimer_get_tick());

    while (1)
    {
        if (g_rx_stat_started && clock_time_exceed(g_rx_stat_tick, SLE_RX_WINDOW_US))
        {
            per_stat_show();
        }
    }
}
#endif

/*******************************************************************************************************
 *                                     Application entry
 *******************************************************************************************************/
void user_init(void)
{
    gpio_function_en(LED1);
    gpio_output_en(LED1);
    gpio_input_dis(LED1);

    per_test_init();

    if (per_phy_cfg() != 0)
    {
        printf("SLE PHY config failed\r\n");
    }

#if (SLE_MODE == SLE_MODE_TX)
    per_tx_pkt_load();
#endif
}

void main_loop(void)
{
#if (SLE_MODE == SLE_MODE_TX)
    per_tx_proc();
#else
    per_rx_proc();
#endif
}

/*******************************************************************************************************
 *                                     RF interrupt handler
 *******************************************************************************************************/
_attribute_ram_code_sec_ void rf_sle_irq_handler(void)
{
#if (SLE_MODE == SLE_MODE_RX)
    unsigned int irq_sts = rf_sle_get_irq_status();

    if (irq_sts & FLD_RF_SPL_RX_IRQ)
    {
        rf_sle_clr_irq_status(FLD_RF_SPL_RX_IRQ);

        unsigned int err_status = rf_sle_spl_error_status();
        if (err_status)
        {
            /* Error frame: stop the FSM, reset the baseband and DMA,
             * then re-arm the RX path. */
            g_rx_err_status = err_status;
            g_rx_err_cnt++;
            rf_sle_set_cmd(RF_SLE_LL_CMD_STOP);
            rf_sle_bb_soft_reset_all();
            rf_sle_dma_reset();

            /* RF DMA must be reconfigured after a DMA reset. */
            rf_sle_set_rx_dma(SLE_DMA_FIFO_NUM, SLE_DMA_FIFO_SIZE);
            rf_sle_set_rx_buffer(g_sle_rx_buf.buffer);
            rf_sle_bb_set_rx_maxlen(SLE_DMA_FIFO_SIZE);
        }
        else
        {
            g_rx_cnt++;
        }
    }

    if (irq_sts & FLD_RF_SPL_RX_SYNC_IRQ)
    {
        rf_sle_clr_irq_status(FLD_RF_SPL_RX_SYNC_IRQ);
        g_rx_sync_cnt++;
    }

    if (irq_sts & (FLD_RF_SPL_RX_TIMEOUT_IRQ | FLD_RF_SPL_RX_FIRST_TIMEOUT_IRQ | FLD_RF_SPL_FSM_TIMEOUT_IRQ))
    {
        rf_sle_clr_irq_status(FLD_RF_SPL_RX_TIMEOUT_IRQ | FLD_RF_SPL_RX_FIRST_TIMEOUT_IRQ | FLD_RF_SPL_FSM_TIMEOUT_IRQ);
    }

    rf_sle_clr_irq_status(FLD_RF_SPL_IRQ_STATUS_ALL);

    /* Start the statistics window on the first received packet, so the window
     * contains exactly SLE_RX_PKT_NUM packet intervals. */
    if (!g_rx_stat_started)
    {
        g_rx_stat_tick = stimer_get_tick();
        g_rx_stat_started = 1;
    }

    rf_sle_start_fsm(RF_SLE_LL_CMD_SRX, stimer_get_tick());
#else
    rf_sle_clr_irq_status(SLE_RX_IRQ_MASK);
#endif
}

PLIC_ISR_REGISTER(rf_sle_irq_handler, IRQ_ZB_RT)
