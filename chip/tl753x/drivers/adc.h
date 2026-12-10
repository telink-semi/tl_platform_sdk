/********************************************************************************************************
 * @file    adc.h
 *
 * @brief   This is the header file for tl753x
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
/** @page ADC
 *
 *  Introduction
 *  ===============
 *  TL753X supports hardware ADC function.
 *
 *  API Reference
 *  ===============
 *  Header File: adc.h
 */
#pragma once

#include "dma.h"
#include "compiler.h"
#include "gpio.h"
#include "reg_include/register.h"

#ifndef INTERNAL_TEST_FUNC_EN
    #define INTERNAL_TEST_FUNC_EN 0 //only for internal test
#endif

extern unsigned char g_adc_rx_fifo_index;

typedef enum
{
    ADC_VREF_1P2V = 0x01,
} adc_ref_vol_e;

typedef enum
{
    ADC_VBAT_DIV_OFF = 0,
    ADC_VBAT_DIV_1F4 = 0x01,
    ADC_VBAT_DIV_1F2 = 0x03,
} adc_vbat_div_e;

/**
 * @brief Define ADC negative input.
 * |           |              |
 * | :-------- | :----------- |
 * |   <15:12> |    <11:0>    |
 * |adc channel|    gpio pin  |
 * @note SAR utilizes the PD/PE port for input.
 */
typedef enum
{
    ADC_GPIO_PD1N = GPIO_PD1 | (0x1 << 12), ///< ADC_GPIO_PD1N
    ADC_GPIO_PD2N = GPIO_PD2 | (0x2 << 12), ///< ADC_GPIO_PD2N
    ADC_GPIO_PD3N = GPIO_PD3 | (0x3 << 12), ///< ADC_GPIO_PD3N
    ADC_GPIO_PD4N = GPIO_PD4 | (0x4 << 12), ///< ADC_GPIO_PD4N
    ADC_GPIO_PD5N = GPIO_PD5 | (0x5 << 12), ///< ADC_GPIO_PD5N
    ADC_GPIO_PD6N = GPIO_PD6 | (0x6 << 12), ///< ADC_GPIO_PD6N
    ADC_GPIO_PD7N = GPIO_PD7 | (0x7 << 12), ///< ADC_GPIO_PD7N
    ADC_GPIO_PE0N  = GPIO_PE0 | (0x8 << 12),///< ADC_GPIO_PE0N
#if INTERNAL_TEST_FUNC_EN
    ADC_TEMPSENSORN_N = 0x00 | (0xe << 12),
#endif
    ADC_GND_N      = 0x00     | (0xf << 12), 
} adc_input_nch_e;
/**
 * @brief Define ADC positive input.
 * |           |              |
 * | :-------- | :----------- |
 * |   <15:12> |    <11:0>    |
 * |adc channel|    gpio pin  |
 * @note SAR utilizes the PD/PE port for input.
 */
typedef enum
{
    ADC_GPIO_PD1P = GPIO_PD1 | (0x1 << 12),
    ADC_GPIO_PD2P = GPIO_PD2 | (0x2 << 12),
    ADC_GPIO_PD3P = GPIO_PD3 | (0x3 << 12),
    ADC_GPIO_PD4P = GPIO_PD4 | (0x4 << 12),
    ADC_GPIO_PD5P = GPIO_PD5 | (0x5 << 12),
    ADC_GPIO_PD6P = GPIO_PD6 | (0x6 << 12),
    ADC_GPIO_PD7P = GPIO_PD7 | (0x7 << 12),
    ADC_GPIO_PE0P  = GPIO_PE0 | (0x8 << 12),
#if INTERNAL_TEST_FUNC_EN
    ADC_TEMPSENSORN_P = 0x00 | (0xe << 12),
#endif
    ADC_VBAT_P     = 0x00     | (0xf << 12),
} adc_input_pch_e;

/**
 * @brief adc sample channel type.
 * @attention
 *  #1 In NDMA mode, only the M channel is available by default; multi-channel NDMA is available on TL753X when INTERNAL_TEST_FUNC_EN is enabled.
 *  #2 In DMA mode, a single channel must be the M channel.
 *  #3 In DMA mode, when using two channels, only the M and L channels can be selected.
 */
typedef enum
{
    ADC_M_CHANNEL,
    ADC_L_CHANNEL,
    ADC_R_CHANNEL,
} adc_sample_chn_e;

/**
 * @brief adc channel cnt type.
*|             |             |
*| :--------   | :-----------|
*|   <7:4>     |    <3:0>    |
*|transfer_mode| channel_cnt |
**/
typedef enum
{
    NDMA_M_CHN    = 1 | (0 << 4),
    DMA_M_CHN     = 1 | (1 << 4),
#if INTERNAL_TEST_FUNC_EN
    DMA_M_L_CHN   = 2 | (1 << 4),
    DMA_M_L_R_CHN = 3 | (1 << 4),
    NDMA_M_L_CHN   = 2 | (0 << 4),
    NDMA_M_L_R_CHN = 3 | (0 << 4),
#endif
} adc_chn_cnt_e;

/**
 * @brief enumeration of adc resolutions.
 * @note  #1 The adc performs best when set to ADC_RES12 by default, and it is not recommended to change this configuration.
 *        #2 The sign and valid bits corresponding to adc code for setting different resolutions are as follows:
 *           If ADC_RES8 is set, the sign bit of adc code is bit11 and bit0-6 are valid bits.
 *           If ADC_RES10 is set, the sign bit of adc code is bit11 and bit0-8 are valid bits.
 *           If ADC_RES12 is set, the sign bit of adc code is bit11 and bit0-10 are valid bits (default)
 *        #3 Regardless of the set resolution, the final output code value is always 16bit.
 */
typedef enum
{
    ADC_RES8  = 0,
    ADC_RES10 = 0x01,
    ADC_RES12 = 0x02,
} adc_res_e;

typedef enum
{
    ADC_SAMPLE_CYC_3,
    ADC_SAMPLE_CYC_6,
    ADC_SAMPLE_CYC_9,
    ADC_SAMPLE_CYC_12,
    ADC_SAMPLE_CYC_15,
    ADC_SAMPLE_CYC_18,
    ADC_SAMPLE_CYC_21,
    ADC_SAMPLE_CYC_24,
    ADC_SAMPLE_CYC_27,
    ADC_SAMPLE_CYC_30,
    ADC_SAMPLE_CYC_33,
    ADC_SAMPLE_CYC_36,
    ADC_SAMPLE_CYC_39,
    ADC_SAMPLE_CYC_42,
    ADC_SAMPLE_CYC_45,
    ADC_SAMPLE_CYC_48,
} adc_sample_cycle_e;

/**
 * @brief adc sample frequency type.
 * |         |           |             |             |
 * | :-------|  :--------| :--------   | :-----------|
 * | <26:24> |  <23:8>   |   <7:4>     |    <3:0>    |
 * |  flag   |  capture  | sample_cycle|     set     |
 *
 */
typedef enum
{
    ADC_SAMPLE_FREQ_23K  = (0 << 24) | (1023 << 8) | (ADC_SAMPLE_CYC_48 << 4) | 15,
    ADC_SAMPLE_FREQ_48K  = (1 << 24) | (490 << 8) | (ADC_SAMPLE_CYC_48 << 4) | 10,
    ADC_SAMPLE_FREQ_96K  = (2 << 24) | (240 << 8) | (ADC_SAMPLE_CYC_27 << 4) | 10,
    ADC_SAMPLE_FREQ_192K = (3 << 24) | (115 << 8) | (ADC_SAMPLE_CYC_6 << 4) | 10,
#if INTERNAL_TEST_FUNC_EN
    /**
     * When using 1M/2M sampling rate, the PLL clock must be 192MHz.
     * VBAT sampling does not support 1M/2M sampling rates.
     *
     * When VBAT is less than 3.4V, ana0x06<3> writes 0, activating the internal LDO bypass function.
     * When VBAT is greater than 3.4V, ana0x06<3> writes 1.
     * This can be set through the vbat_type_e parameter in the platform_init function defined in the PLATFORM_INIT.
     */
    ADC_SAMPLE_FREQ_2M  =  (5<<24)   |(18<<8)      | (0<<4)                    | 1,
    ADC_SAMPLE_FREQ_1M  =  (4<<24)   |(31<<8)      | (0<<4)                    | 1,
#endif
} adc_sample_freq_e;

typedef enum
{
    ADC_PRESCALE_1 = 0x00,
    ADC_PRESCALE_1F2 = 0x01,//Only for internal testing
    ADC_PRESCALE_1F4 = 0x02,
    ADC_PRESCALE_1F8 = 0x03,//Only for internal testing
} adc_pre_scale_e;

typedef struct
{
    adc_pre_scale_e   pre_scale;
    adc_sample_freq_e sample_freq;
    adc_input_pch_e   input_p;
    adc_input_nch_e   input_n;
} adc_chn_cfg_t;
typedef enum
{
    ADC_GPIO_MODE = 0,
    ADC_VBAT_MODE = 1,
#if INTERNAL_TEST_FUNC_EN
    ADC_TEMP_MODE = 2,
#endif
} adc_mode_e;

typedef enum
{
    DMA,
    NDMA,
} adc_transfer_mode_e;

typedef enum{
    FLD_CLOCK_RC, //24m
    FLD_CLOCK_XTL, //24m
    FLD_CLOCK_PLL, //192m
}adc_dig_clk_src_e;

/**
* @brief      This function select adc source clock.
* @param      adc_clk - dig adc clock source.
* @param      div - dig adc clk division coefficient.
* @return     none
*/
static inline void adc_select_clk(adc_dig_clk_src_e adc_clk,char div)
{
    reg_adcdig_mode= (((reg_adcdig_mode & ~FLD_ADC_DIG_DIV_IN_SEL) | ((adc_clk & 0x03) << 4))  & ~FLD_ADC_DIG_CLK_MOD) | (div & 0x0F);
}
/**********************************************************************************************************************
 *                                         DMA and NDMA common interface                                              *
 **********************************************************************************************************************/
/**
 * @brief    This function is used to power on sar_adc.
 * @return   none.
 * @note     -# The ADC is stable after waiting >200us from adc_power_on().
 *           -# adc_power_off() turns off all analog circuits of the ADC, so wait >200us again after re-calling adc_power_on().
 */
void adc_power_on(void);
/**
 * @brief      This function is used to power off sar_adc.
 * @return     none
 */
void adc_power_off(void);

/**
 * @brief This function serves to set the positive/negative input of the channel in differential mode.
 * @param[in]  chn - enum variable of ADC sample channel.
 * @param[in]  p_ain - enum variable of ADC analog positive input pin.
 * @param[in]  n_ain - enum variable of ADC analog negative input pin.
 * @return none
 */
static inline void adc_set_diff_input(adc_sample_chn_e chn, adc_input_pch_e p_ain, adc_input_nch_e n_ain)
{
    analog_write_reg8(areg_adc_res_m, analog_read_reg8(areg_adc_res_m) | FLD_ADC_EN_DIFF_CHN_M);
    reg_adc_r_mux(chn) = ((p_ain >> 12) | ((n_ain >> 12) << 4));
}

/**
 * @brief Configure the GPIO pin used as an ADC input.
 * @param[in]  pin - ADC input gpio pin.
 * @return none
 */
void adc_pin_config(gpio_pin_e pin);

/**
 * @brief      This function serves to select Vbat voltage division factor.
 * @param[in]  chn - enum variable of ADC sample channel
 * @param[in]  vbat_div - enum variable of Vbat division factor.
 * @return     none
 */
void adc_set_vbat_divider(adc_sample_chn_e chn, adc_vbat_div_e vbat_div);

/**
 * @brief This function is used to initialize the ADC.
 * @param[in]  channel_cnt - transfer_mode and the number of channels used.
 * @return none
 * @attention Many features are configured in adc_init function. But some features
 *      such as adc digital clk, adc analog clk, resolution, we think better to set as default value,
 *      and user don't need to change them in most use cases.
 */
void adc_init(adc_chn_cnt_e channel_cnt);
/**
 * @brief This function is used to initialize the ADC for sampling.
 * @param[in]  mode - ADC_GPIO_MODE/ADC_VBAT_MODE/ADC_TEMP_MODE.
 * @param[in]  chn -the channel to be configured.
 * @param[in]  cfg -structure pointer for configuring ADC channel.
 * @return none
 */
void adc_channel_sample_init(adc_mode_e mode,adc_sample_chn_e chn , adc_chn_cfg_t *cfg);
#if INTERNAL_TEST_FUNC_EN
/**
 * @brief This function is used to initialize the ADC for Temperature Sensor sampling.
 * @param[in]  chn -structure for configuring ADC channel.
 * @return none
 */
void adc_temp_init(adc_sample_chn_e chn);
/**
 * @brief This function serves to calculate temperature from temperature sensor adc sample code.
 * @param[in]   adc_code            - the temperature sensor adc sample code.
 * @return      adc_temp_value      - the temperature value.
 * @attention   Temperature and adc_code are linearly related. We test four chips between -40~130 (Celsius) and got an average relationship:
 *          Temp =  564 - ((adc_code * 819)>>11),when Vref = 1.2V, pre_scale = 1.
 */
unsigned short adc_calculate_temperature(unsigned short adc_code);
#endif
/**
 * @brief This function serves to calculate voltage from adc sample code.
 * @param[in]   chn - enum variable of ADC sample channel.
 * @param[in]   adc_code    - the adc sample code(should be positive value.)
 * @return      adc_vol_mv  - the adc voltage value in mV(adc voltage value >= 0).
 */
unsigned short adc_calculate_voltage(adc_sample_chn_e chn, unsigned short adc_code);

/**
 * @brief       This function sets the threshold that triggers the DMA IRQ or SAR ADC RX IRQ.
 * @param[in]   trig_num -trigger threshold.
 * @return      none
 * @note        -# The DMA IRQ or SAR ADC RX IRQ is triggered when fifo_cnt> trig_cnt.
 *              -# unit: word, range:0-7(the actual fifo depth is 8 words, but the register is only 3 bits, so it is limited to 0~7).
 *              -# The data of rx fifo is stored according to HALF word.
 *              -# In DMA mode, DMA is configured to transmit by word, so the trigger cnt must be set to an odd number, otherwise there will be incorrect data to the buffer.
 *              -# In DMA mode, it has been configured by default to 1 (greater than 1 half word, i.e., 1 word triggers a DMA request to the DMA once ).
 *              -# In NDMA mode, the threshold can be configured according to the usage situation.
 *              -# The threshold is recalculated after the dma has finished moving.
 */
static inline void adc_set_rx_fifo_trig_cnt(unsigned char trig_num)
{
    reg_adc_rxfifo_trig_num = ((reg_adc_rxfifo_trig_num & (~FLD_RXFIFO_TRIG_NUM)) | (trig_num & FLD_RXFIFO_TRIG_NUM));
}
/**********************************************************************************************************************
 *                                                DMA only interface                                                  *
 **********************************************************************************************************************/
/**
 * @brief      This function serves to configure adc_dma_chn channel.
 * @param[in]  chn - the DMA channel
 * @return     none
 */
void adc_set_dma_config(dma_chn_e chn);
/**
 * @brief     The adc starts sampling in DMA mode.
 * @param[in] adc_data_buf  - Pointer to data buffer, it must be 4-bytes aligned address
 *                            and the actual buffer size defined by the user needs to be not smaller than the data_byte_len,
 *                            otherwise there may be an out-of-bounds problem.
 * @param[in] data_byte_len - Amount of data to be sampled in bytes, the maximum value can be up to 0xFFFFFC.
 * @note      The depth of SAR_ADC_FIFO is 8 words, and its characteristic is store first, fetch first.
 *            When all three channels are working at the same time, the order of storing adc channel data into SAR_ADC_FIFO is M: L: R,
 *            so the arrangement after dma handling is also M: L: R.
 * @return    none
 */
void adc_start_sample_dma(unsigned short *adc_data_buf, unsigned int data_byte_len);
/**
 * @brief     This function serves to get adc DMA irq status.
 * @return    0: the sample is in progress.
 *            !0: the sample is finished.
 * @note      The code is placed in the ram code section, in order to shorten the time.
 */
_attribute_ram_code_sec_noinline_ unsigned char adc_get_irq_status_dma(void);
/**
 * @brief     This function serves to clear adc DMA irq status.
 * @return    none
 * @note      The code is placed in the ram code section, in order to shorten the time.
 */
_attribute_ram_code_sec_noinline_ void adc_clr_irq_status_dma(void);


/**********************************************************************************************************************
 *                                                NDMA only interface                                                 *
 **********************************************************************************************************************/
/**
 * @brief This function serves to directly get an adc sample code from fifo.
 * @return  adc_code    - the adc sample code.
 * @note   -# If you want to get the sampling results twice in succession,
 *            must ensure that the sampling interval is more than 2 times the sampling period.
 *         -# In non-oversampling mode, one 32-bit read contains two fifo entries, each formatted as
 *            {2'b00, ch_num, 12'b adc_code}, where ch_num 1/2/3 indicates the M/L/R channel.
 *            In oversampling mode, all 16 bits of each half word are ADC data.
 */
unsigned int adc_get_raw_code(void);

/**
 * @brief     Get the irq status of ADC.
 * @retval    non-zero      -  the interrupt occurred.
 * @retval    zero  -  the interrupt did not occur.
 */
static inline unsigned char adc_get_irq_status(void)
{
    return reg_soft_control & FLD_SAR_IRQ_RX_STATUS;
}

/**
 * @brief     Clear the irq status of ADC.
 * @return    none
 * @note      The irq status of ADC will not be cleared automatically after reading out the data from the rxfifo, you need to clear manually.
 */
static inline void adc_clr_irq_status(void)
{
    reg_soft_control |= FLD_SAR_IRQ_RX_STATUS;
}

/**
 * @brief   This function is used to start ADC sampling in NDMA mode.
 * @return  none
 * @note    It clears the rx fifo, enables the M/L/R channel data transfer to the rxfifo and starts the state machine.
 */
void adc_start_sample_nodma(void);

/**
 * @brief   This function is used to stop ADC sampling in NDMA mode and clear the rx fifo.
 * @return  none
 */
void adc_stop_sample_nodma(void);

/**
 * @brief     Get the rxfifo cnt,when data enters rxfifo, the rxfifo cnt increases; when reading data from rx_fifo, rxfifo cnt decays.
 * @return    the number of half words in the rxfifo.
 * @note      After waking up from suspend mode, rxfifo will not be cleared.
 */
static inline unsigned char adc_get_rxfifo_cnt(void)
{
    return ((reg_adc_rxfifo_trig_num & FLD_BUF_CNT) >> 4);
}

/**
 * @brief     Set the 'g_adc_rx_fifo_index' to 0,'g_adc_rx_fifo_index' is used to synchronize the rxfifo hardware pointer in NDMA mode.
 * @return    none.
 */
static inline void adc_clr_rx_index(void)
{
    g_adc_rx_fifo_index = 0;
}

/**
 * @brief     Clear the ADC rx fifo.
 * @return    none
 */
static inline void adc_clr_rx_fifo_cnt(void)
{
    reg_soft_control |= FLD_RX_FIFO_CLR;
    adc_clr_rx_index();
}
/**
* @brief      This function used to enable sar adc inner calib.
* @return     none
*/
void adc_inner_cal_en(void);

/**
 * @brief     This function used to get sar adc inner calib status.
 * @return    1: calib done 0: not done.
*/
static inline unsigned char adc_get_calib_status(void)
{
    return analog_read_reg8(areg_adc_calib_state) & FLD_CALIB_DONE ;
}

/**
 * @brief     This function sets the state machine to a defined initial state after calibration, otherwise multi‑channel usage will be impacted
 * @return    none
*/
void adc_cal_multi_chn_init(void);
/**
 * @brief This function is used to calib ADC 1.2V vref for Vbat.
 * @param[in] vref - Vbat channel sampling calibration value.
 * @param[in] offset - Vbat channel sampling two-point calibration value offset.
 * @return none
 */
void adc_set_vbat_calib_vref(signed short vref, signed char offset);

/**
 * @brief This function is used to calib ADC 1.2V vref for GPIO.
 * @param[in] vref - GPIO sampling calibration value.
 * @param[in] offset - GPIO sampling two-point calibration value offset.
 * @return none
 */
void adc_set_gpio_calib_vref(signed short vref, signed char offset);

