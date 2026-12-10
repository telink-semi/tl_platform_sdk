/********************************************************************************************************
 * @file    app.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2024
 *
 * @par     Copyright (c) 2024, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#if (DEMO_MODE == NORMAL_MODE)
#if defined(MCU_CORE_TL753X)
adc_chn_cfg_t adc_cfg_m =
{
    .pre_scale = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .input_p = GPIO_M_CHNP_SAMPLE_SIGNAL,
    .input_n = GPIO_M_CHNN_SAMPLE_SIGNAL,
};
adc_chn_cfg_t adc_cfg_l =
{
    .pre_scale = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .input_p = GPIO_L_CHNP_SAMPLE_SIGNAL,
    .input_n = GPIO_L_CHNN_SAMPLE_SIGNAL,
};
adc_chn_cfg_t adc_cfg_r =
{
    .pre_scale = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .input_p = GPIO_R_CHNP_SAMPLE_SIGNAL,
    .input_n = GPIO_R_CHNN_SAMPLE_SIGNAL,
};
#else
adc_gpio_cfg_t adc_gpio_cfg_m =
{
    .v_ref       = ADC_VREF_1P2V,
    .pre_scale   = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .pin         = GPIO_M_CHN_SAMPLE_PIN,
};
adc_gpio_cfg_t adc_gpio_cfg_l =
{
    .v_ref       = ADC_VREF_1P2V,
    .pre_scale   = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .pin         = GPIO_L_CHN_SAMPLE_PIN,
};
adc_gpio_cfg_t adc_gpio_cfg_r =
{
    .v_ref       = ADC_VREF_1P2V,
    .pre_scale   = ADC_PRESCALE_1F4,
    .sample_freq = ADC_SAMPLE_FREQ_96K,
    .pin         = GPIO_R_CHN_SAMPLE_PIN,
};
#endif
typedef enum
{
    ADC_VOLTAGE,
#if INTERNAL_TEST_FUNC_EN
    TEMP_VALUE,
#endif
} adc_result_type_e;

#if defined(MCU_CORE_TL753X)
static int chn_idx_tab[3] = {0,0,0};
volatile unsigned short code_average;
#endif
volatile unsigned short adc_m_chn_val;
volatile unsigned short adc_l_chn_val;
volatile unsigned short adc_r_chn_val;
volatile unsigned short adc_temp_val;
volatile unsigned int   adc_irq_cnt = 0;
volatile unsigned int   adc_irq_flag = 0;
#if defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL753X)
volatile unsigned int adc_data = 0;
#endif
unsigned short adc_sample_buffer[ADC_SAMPLE_GROUP_CNT * ADC_SAMPLE_CHN_CNT] __attribute__((aligned(4))) = {0};
unsigned short channel_buffers[3][ADC_SAMPLE_GROUP_CNT] __attribute__((aligned(4)))                     = {0};
unsigned short adc_sort_and_get_average_code(unsigned short *channel_sample_buffer);
unsigned short adc_get_result(adc_transfer_mode_e transfer_mode, adc_sample_chn_e chn, adc_result_type_e result_type);
#if defined(MCU_CORE_TL753X)
void adc_get_raw_code_nodma(adc_chn_cnt_e chn_cnt);
#endif
#if (ADC_MODE == ADC_DMA_MODE)
void adc_code_split_dma(unsigned short *sample_buffer, unsigned int sample_num, unsigned char chn_cnt, unsigned short buffers[chn_cnt][sample_num]);
#endif

void user_init(void)
{
    gpio_function_en(LED1);
    gpio_output_en(LED1);

#if (ADC_MODE == ADC_DMA_MODE)
    adc_set_dma_config(ADC_DMA_CHN);
    dma_set_irq_mask(ADC_DMA_CHN, TC_MASK);
    plic_interrupt_enable(IRQ_DMA);
    core_interrupt_enable();

    #if (ADC_SAMPLE_CHN_CNT == DMA_M_1_CHN_EN)
    adc_init(DMA_M_CHN);
    #elif (ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN)
    adc_init(DMA_M_L_CHN);
    #elif (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN)
    adc_init(DMA_M_L_R_CHN);
    #endif

    #if ((ADC_SAMPLE_CHN_CNT == DMA_M_1_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
#if defined(MCU_CORE_TL753X)
        #if (ADC_M_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_M_CHANNEL,&adc_cfg_m);
        #elif (ADC_M_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_M_CHANNEL,&adc_cfg_m);
        #endif
#else
        #if (ADC_M_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_gpio_sample_init(ADC_M_CHANNEL, adc_gpio_cfg_m);
        #elif (ADC_M_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_vbat_sample_init(ADC_M_CHANNEL);
        #elif (ADC_M_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE_VBAT && INTERNAL_TEST_FUNC_EN)
    adc_gpio_sample_vbat_init(ADC_M_CHANNEL, adc_gpio_cfg_m);
        #endif
#endif
    #endif

    #if ((ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
#if defined(MCU_CORE_TL753X)
        #if (ADC_L_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_L_CHANNEL,&adc_cfg_l);
        #elif (ADC_L_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_L_CHANNEL,&adc_cfg_l);
        #endif
#else
        #if(ADC_L_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_gpio_sample_init(ADC_L_CHANNEL, adc_gpio_cfg_l);
        #elif (ADC_L_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_vbat_sample_init(ADC_L_CHANNEL);
        #elif (ADC_L_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE_VBAT && INTERNAL_TEST_FUNC_EN)
    adc_gpio_sample_vbat_init(ADC_L_CHANNEL, adc_gpio_cfg_l);
        #endif
#endif
    #endif

    #if (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN)
#if defined(MCU_CORE_TL753X)
        #if (ADC_R_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_R_CHANNEL,&adc_cfg_r);
        #elif (ADC_R_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_R_CHANNEL,&adc_cfg_r);
        #endif
#else
        #if (ADC_R_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_gpio_sample_init(ADC_R_CHANNEL, adc_gpio_cfg_r);
        #elif (ADC_R_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_vbat_sample_init(ADC_R_CHANNEL);
        #elif (ADC_R_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE_VBAT && INTERNAL_TEST_FUNC_EN)
    adc_gpio_sample_vbat_init(ADC_R_CHANNEL, adc_gpio_cfg_r);
        #endif
#endif
    #endif


#elif (ADC_MODE == ADC_NDMA_MODE)
#if defined(MCU_CORE_TL753X)
    #if (ADC_SAMPLE_CHN_CNT == NDMA_M_1_CHN_EN)
    adc_init(NDMA_M_CHN);
    #elif (ADC_SAMPLE_CHN_CNT == NDMA_M_L_2_CHN_EN)
    adc_init(NDMA_M_L_CHN);
    #elif (ADC_SAMPLE_CHN_CNT == NDMA_M_L_R_3_CHN_EN)
    adc_init(NDMA_M_L_R_CHN);
    #endif

    #if (ADC_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_M_CHANNEL,&adc_cfg_m);
    #elif (ADC_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_M_CHANNEL,&adc_cfg_m);
    #elif (INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_MODE == ADC_TEMP_SENSOR_SAMPLE))
    adc_channel_sample_init(ADC_TEMP_MODE,ADC_M_CHANNEL,&adc_cfg_m);
    #endif

    #if INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_CHN_CNT == NDMA_M_L_2_CHN_EN || ADC_SAMPLE_CHN_CNT == NDMA_M_L_R_3_CHN_EN)
        #if (ADC_L_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_L_CHANNEL,&adc_cfg_l);
        #elif(ADC_L_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_L_CHANNEL,&adc_cfg_l);
        #endif
    #endif

    #if INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_CHN_CNT == NDMA_M_L_R_3_CHN_EN)
        #if (ADC_R_CHN_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_channel_sample_init(ADC_GPIO_MODE,ADC_R_CHANNEL,&adc_cfg_r);
        #elif(ADC_R_CHN_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_channel_sample_init(ADC_VBAT_MODE,ADC_R_CHANNEL,&adc_cfg_r);
        #endif
    #endif
#else
    adc_init(NDMA_M_CHN);
    #if (ADC_SAMPLE_MODE == ADC_GPIO_SAMPLE)
    adc_gpio_sample_init(ADC_M_CHANNEL, adc_gpio_cfg_m);
    #elif (ADC_SAMPLE_MODE == ADC_VBAT_SAMPLE)
    adc_vbat_sample_init(ADC_M_CHANNEL);
    #elif (ADC_SAMPLE_MODE == ADC_GPIO_SAMPLE_VBAT && INTERNAL_TEST_FUNC_EN)
    adc_gpio_sample_vbat_init(ADC_M_CHANNEL, adc_gpio_cfg_m);
    #elif (INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_MODE == ADC_TEMP_SENSOR_SAMPLE))
    adc_temp_init(ADC_M_CHANNEL);
    #endif
#endif
#endif
    adc_power_on();
    delay_ms(2);
#if defined(MCU_CORE_TL753X)
    adc_inner_cal_en();
    /*wait calib done*/
    while( adc_get_calib_status() == 0);
#if ((ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN) && INTERNAL_TEST_FUNC_EN)
    /*reset the adc machine state*/
    adc_cal_multi_chn_init();
#endif
#endif
#if defined(MCU_CORE_TL721X)
    /* When gpio samples, the user needs to wait >200us after adc_power_on () for the ADC to stabilize.
     * When vbat samples, the user needs to wait >300us after adc_power_on () for the ADC to stabilize.
     * The demo's maximum waiting time is 300us.
     */
    delay_us(300); //After adc_power_on () waits for >300us, ADC samples are stable.
#elif defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL753X)
    delay_us(200); //After adc_power_on () waits for >200us, ADC samples are stable.
#elif defined(MCU_CORE_TL321X)
    delay_us(100); //After adc_power_on () waits for >100us, ADC samples are stable.
#endif
}

void main_loop(void)
{
#if (ADC_MODE == ADC_DMA_MODE)
    adc_irq_flag = 0;
    adc_start_sample_dma((unsigned short *)adc_sample_buffer, (ADC_SAMPLE_GROUP_CNT * ADC_SAMPLE_CHN_CNT) << 1);
#if defined(MCU_CORE_TL753X)
     while (adc_irq_flag == 0){;}
    /******get adc sample data and sort these data ********/
     for (int i = 0; i < (ADC_SAMPLE_GROUP_CNT * ADC_SAMPLE_CHN_CNT); i++) {
         if (adc_sample_buffer[i] & BIT(11)) {                      //12 bit resolution, BIT(11) is sign bit, 1 means negative voltage in differential_mode
             adc_sample_buffer[i] = 0;
         } else {
             adc_sample_buffer[i] = (adc_sample_buffer[i] & 0x7ff); //BIT(10..0) is valid adc code
         }
     }

     adc_code_split_dma((unsigned short *)adc_sample_buffer, ADC_SAMPLE_GROUP_CNT, ADC_SAMPLE_CHN_CNT, channel_buffers);
     #if ((ADC_SAMPLE_CHN_CNT == DMA_M_1_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
         adc_m_chn_val = adc_get_result(DMA, ADC_M_CHANNEL, ADC_VOLTAGE);
         printf("adc_m_chn_val %d\r\n", adc_m_chn_val);
     #endif
     #if ((ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
         adc_l_chn_val = adc_get_result(DMA, ADC_L_CHANNEL, ADC_VOLTAGE);
         printf("adc_l_chn_val %d\r\n", adc_l_chn_val);
     #endif
     #if (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN)
         adc_r_chn_val = adc_get_result(DMA, ADC_R_CHANNEL, ADC_VOLTAGE);
         printf("adc_r_chn_val %d\r\n", adc_r_chn_val);
     #endif
#endif
#elif (ADC_MODE == ADC_NDMA_MODE)

#if defined(MCU_CORE_TL753X)
#if (ADC_SAMPLE_CHN_CNT == NDMA_M_1_CHN_EN)
    adc_get_raw_code_nodma(NDMA_M_CHN);
#elif (ADC_SAMPLE_CHN_CNT == NDMA_M_L_2_CHN_EN)
    adc_get_raw_code_nodma(NDMA_M_L_CHN);
#elif (ADC_SAMPLE_CHN_CNT == NDMA_M_L_R_3_CHN_EN)
    adc_get_raw_code_nodma(NDMA_M_L_R_CHN);
#endif
    if (ADC_SAMPLE_CHN_CNT == NDMA_M_1_CHN_EN) {
        #if (INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_MODE == ADC_TEMP_SENSOR_SAMPLE))
        adc_temp_val = adc_get_result(NDMA, ADC_M_CHANNEL, TEMP_VALUE);
        #else
        adc_m_chn_val = adc_get_result(NDMA, ADC_M_CHANNEL, ADC_VOLTAGE);
        printf("adc_m_chn_val %d\r\n", adc_m_chn_val);
        #endif
    }
#if INTERNAL_TEST_FUNC_EN
    else if (ADC_SAMPLE_CHN_CNT == NDMA_M_L_2_CHN_EN) {
        adc_m_chn_val = adc_get_result(NDMA, ADC_M_CHANNEL, ADC_VOLTAGE);
        adc_l_chn_val = adc_get_result(NDMA, ADC_L_CHANNEL, ADC_VOLTAGE);
        printf("adc_m_chn_val %d\r\n", adc_m_chn_val);
        printf("adc_l_chn_val %d\r\n", adc_l_chn_val);
    } else if (ADC_SAMPLE_CHN_CNT == NDMA_M_L_R_3_CHN_EN) {
        adc_m_chn_val = adc_get_result(NDMA, ADC_M_CHANNEL, ADC_VOLTAGE);
        adc_l_chn_val = adc_get_result(NDMA, ADC_L_CHANNEL, ADC_VOLTAGE);
        adc_r_chn_val = adc_get_result(NDMA, ADC_R_CHANNEL, ADC_VOLTAGE);
        printf("adc_m_chn_val %d\r\n", adc_m_chn_val);
        printf("adc_l_chn_val %d\r\n", adc_l_chn_val);
        printf("adc_r_chn_val %d\r\n", adc_r_chn_val);
    }
#endif
#else
    #if (INTERNAL_TEST_FUNC_EN && (ADC_SAMPLE_MODE == ADC_TEMP_SENSOR_SAMPLE))

    adc_temp_val = adc_get_result(NDMA, ADC_M_CHANNEL, TEMP_VALUE);
    #else
    adc_m_chn_val = adc_get_result(NDMA, ADC_M_CHANNEL, ADC_VOLTAGE);
    printf("adc_m_chn_val %d\r\n", adc_m_chn_val);
    #endif
#endif
#endif
    delay_ms(500);
    gpio_toggle(LED1);
}
#if (ADC_MODE == ADC_DMA_MODE)
_attribute_ram_code_sec_ void dma_irq_handler(void)
{
#if defined(MCU_CORE_TL753X)
    if (dma_get_tc_irq_status(BIT(ADC_DMA_CHN))) {
        adc_irq_cnt++;
        adc_irq_flag = 1;
        /******clear adc sample finished status********/
        adc_clr_irq_status_dma();
    }
#else
    if (dma_get_tc_irq_status(BIT(ADC_DMA_CHN))) {
        adc_irq_cnt++;
        /******clear adc sample finished status********/
        adc_clr_irq_status_dma();
        /******get adc sample data and sort these data ********/
        for (int i = 0; i < (ADC_SAMPLE_GROUP_CNT * ADC_SAMPLE_CHN_CNT); i++) {
            if (adc_sample_buffer[i] & BIT(11)) {                      //12 bit resolution, BIT(11) is sign bit, 1 means negative voltage in differential_mode
                adc_sample_buffer[i] = 0;
            } else {
                adc_sample_buffer[i] = (adc_sample_buffer[i] & 0x7ff); //BIT(10..0) is valid adc code
            }
        }

        adc_code_split_dma((unsigned short *)adc_sample_buffer, ADC_SAMPLE_GROUP_CNT, ADC_SAMPLE_CHN_CNT, channel_buffers);

    #if ((ADC_SAMPLE_CHN_CNT == DMA_M_1_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
        adc_m_chn_val = adc_get_result(DMA, ADC_M_CHANNEL, ADC_VOLTAGE);
    #endif
    #if ((ADC_SAMPLE_CHN_CNT == DMA_M_L_2_CHN_EN) || (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN))
        adc_l_chn_val = adc_get_result(DMA, ADC_L_CHANNEL, ADC_VOLTAGE);
    #endif
    #if (ADC_SAMPLE_CHN_CNT == DMA_M_L_R_3_CHN_EN)
        adc_r_chn_val = adc_get_result(DMA, ADC_R_CHANNEL, ADC_VOLTAGE);
    #endif
    }
#endif
}
PLIC_ISR_REGISTER(dma_irq_handler, IRQ_DMA)
#endif

/**
 * @brief This function serves to sort adc sample code and get average value.
 * @param[in]   channel_sample_buffer - This parameter is the first address of the received data buffer, which must be 4 bytes aligned, otherwise the program will enter an exception.
 *              and the actual buffer size defined by the user needs to be not smaller than the sample_num, otherwise there may be an out-of-bounds problem.
 * @return      adc_code_average    - the average value of adc sample code.
 */
unsigned short adc_sort_and_get_average_code(unsigned short *channel_sample_buffer)
{
    int            i, j;
    unsigned short adc_code_average = 0;
    unsigned short temp;
    unsigned int code_sum = 0;
    /**** insert Sort and get average value ******/
    for (i = 1; i < ADC_SAMPLE_GROUP_CNT; i++) {
        if (channel_sample_buffer[i] < channel_sample_buffer[i - 1]) {
            temp                     = channel_sample_buffer[i];
            channel_sample_buffer[i] = channel_sample_buffer[i - 1];
            for (j = i - 1; j >= 0 && channel_sample_buffer[j] > temp; j--) {
                channel_sample_buffer[j + 1] = channel_sample_buffer[j];
            }
            channel_sample_buffer[j + 1] = temp;
        }
    }
    //get average value from raw data(abandon 1/4 small and 1/4 big data)
    for (i = ADC_SAMPLE_GROUP_CNT >> 2; i < (ADC_SAMPLE_GROUP_CNT - (ADC_SAMPLE_GROUP_CNT >> 2)); i++) {
        code_sum += channel_sample_buffer[i];
    }
    adc_code_average = code_sum / (ADC_SAMPLE_GROUP_CNT >> 1);
    return adc_code_average;
}
#if defined(MCU_CORE_TL753X)
/**
 * @brief      This function serves to collect ADC_SAMPLE_GROUP_CNT raw codes for every enabled channel in NDMA mode.
 * @param[in]  chn_cnt - transfer mode and the number of enabled channels.
 * @return     none
 */
void adc_get_raw_code_nodma(adc_chn_cnt_e chn_cnt)
{
    short adc_code = 0;
    memset((char*)chn_idx_tab, 0 , sizeof(chn_idx_tab));
    adc_start_sample_nodma();
    while (chn_idx_tab[(chn_cnt & 0xf) -1] < ADC_SAMPLE_GROUP_CNT)
    {
        int sample_cnt = adc_get_rxfifo_cnt();
        if (sample_cnt > 0)
        {
            int raw_code = adc_get_raw_code();
            /* One 32-bit read contains two fifo entries, each formatted as {2'b00, ch_num, 12'b adc_code},
             * where ch_num 1/2/3 indicates M/L/R. This format is only valid in non-oversampling mode;
             * in oversampling mode all 16 bits are ADC data.
             */
            char ch = (raw_code & 0x3000) >> 12;
            adc_code = raw_code & 0xfff;
            if (ch >= 1) {
                if ( chn_idx_tab[ch-1] < ADC_SAMPLE_GROUP_CNT) {
                    channel_buffers[ch-1][chn_idx_tab[ch-1]]= adc_code;
                    if (channel_buffers[ch-1][chn_idx_tab[ch-1]] & BIT(11)) { //12 bit resolution, BIT(11) is sign bit, 1 means negative voltage in differential_mode
                        channel_buffers[ch-1][chn_idx_tab[ch-1]] = 0;
                    }
                    chn_idx_tab[ch-1]++;
                }
            }
            ch = raw_code >> 28 & 0x3;
            if (ch >= 1 && ch <= 3) {
                if ( chn_idx_tab[ch-1] < ADC_SAMPLE_GROUP_CNT) {
                    channel_buffers[ch-1][chn_idx_tab[ch-1]]= (raw_code >> 16) & 0xfff ;
                    if (channel_buffers[ch-1][chn_idx_tab[ch-1]] & BIT(11)) { //12 bit resolution, BIT(11) is sign bit, 1 means negative voltage in differential_mode
                        channel_buffers[ch-1][chn_idx_tab[ch-1]] = 0;
                    }
                    chn_idx_tab[ch-1]++;
                }
            }

        }
    }
}

/**
 * @brief      This function serves to calculate the average adc code and convert it to voltage or temperature.
 * @param[in]  transfer_mode - enum variable of adc code transfer mode, not used on TL753X.
 * @param[in]  chn - enum variable of ADC sample channel.
 * @param[in]  result_type - enum variable of result value.
 * @return     adc_result - adc voltage value(mV) or temperature value.
 */
unsigned short adc_get_result(adc_transfer_mode_e transfer_mode, adc_sample_chn_e chn,adc_result_type_e result_type)
{
    (void)transfer_mode;
    short adc_result;
    code_average = adc_sort_and_get_average_code(channel_buffers[chn]);
    if (result_type == ADC_VOLTAGE) {
        return adc_result = adc_calculate_voltage(chn, code_average);
    }
#if INTERNAL_TEST_FUNC_EN
    else if ((result_type == TEMP_VALUE)) {
        return adc_result = adc_calculate_temperature(code_average);
    }
#endif
    else {
        return 0;
    }
}
#else
/**
 * @brief      This function serves to convert to voltage value and temperature value.
 * @param[in]  transfer_mode -enum variable of adc code transfer mode.
 * @param[in]  chn - enum variable of ADC sample channel.
 * @param[in]  result_type - enum variable of result value
 * @return     adc_result   - adc voltage value or temperature value.
 */
unsigned short adc_get_result(adc_transfer_mode_e transfer_mode, adc_sample_chn_e chn, adc_result_type_e result_type)
{
    unsigned short code_average;
    unsigned short adc_result;
    unsigned int   cnt = 0;

    if (transfer_mode == NDMA) {
        adc_start_sample_nodma();

        while (cnt < ADC_SAMPLE_GROUP_CNT) {
            int sample_cnt = adc_get_rxfifo_cnt();
            if (sample_cnt > 0) {

#if defined(MCU_CORE_TL751X)
                adc_data =  adc_get_raw_code();
                channel_buffers[chn][cnt]= adc_data & 0xffff;
                channel_buffers[chn][cnt+1]= (adc_data & 0xffff0000) >> 16;
#else
                channel_buffers[chn][cnt] = adc_get_raw_code();
#endif

                if (channel_buffers[chn][cnt] & BIT(11)) { //12 bit resolution, BIT(11) is sign bit, 1 means negative voltage in differential_mode
                    channel_buffers[chn][cnt] = 0;
                } else {
                    channel_buffers[chn][cnt] &= 0x7FF;    //BIT(10..0) is valid adc code
                }
#if defined(MCU_CORE_TL751X)
                cnt +=2;
#else
                cnt++;
#endif
            }
        }
    }

    code_average = adc_sort_and_get_average_code(channel_buffers[chn]);

    if (result_type == ADC_VOLTAGE) {
        return adc_result = adc_calculate_voltage(chn, code_average);
    }
#if INTERNAL_TEST_FUNC_EN
    else if ((result_type == TEMP_VALUE)) {
        return adc_result = adc_calculate_temperature(code_average);
    }
#endif
    else {
        return 0;
    }
}
#endif

#if (ADC_MODE == ADC_DMA_MODE)
/**
 * @brief       This function serves to split the data from all channels in the sample buffer into different channels.
 * @param[in]   sample_buffer - This parameter is the first address of the received data buffer, which must be 4 bytes aligned, otherwise the program will enter an exception.
 *                              and the actual buffer size defined by the user needs to be not smaller than the sample_num, otherwise there may be an out-of-bounds problem.
 * @param[in]   sample_num    - This parameter is used to set the size of the received dma and must be set to a multiple of 4. The maximum value that can be set is 0xFFFFFC
 * @param[in]   chn_cnt -number of channels used.
 * @param[in]   buffers -This parameter is the first address of ADC sample channel buffers, which must be 4 bytes aligned, otherwise the program will enter an exception.
 * @return      none
 */
void adc_code_split_dma(unsigned short *sample_buffer, unsigned int sample_num, unsigned char chn_cnt, unsigned short buffers[chn_cnt][sample_num])
{
    unsigned int i, j;
    for (i = 0; i < chn_cnt; i++) {
        for (j = 0; j < sample_num; j++) {
            buffers[i][j] = sample_buffer[j * chn_cnt + i];
        }
    }
}
#endif
#endif

