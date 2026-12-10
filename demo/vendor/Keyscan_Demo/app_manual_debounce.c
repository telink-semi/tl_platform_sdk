/********************************************************************************************************
 * @file    app_manual_debounce.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2024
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

#if (KEYSCAN_MODE_TEST   ==     KEYSCAN_MANUAL_MODE)
#if (KEYSCAN_ROW_COL_MODE == KEYSCAN_ROW_COL_3X3)
#define ROW_CNT 3
#define COL_CNT 3

unsigned char g_ks_row[ROW_CNT] = {KS_PC0, KS_PC1, KS_PC2};
#if defined(MCU_CORE_TL523X)
unsigned char g_ks_col[COL_CNT] = {KS_PC3, KS_PC4, KS_PC5};
#else
unsigned char g_ks_col[COL_CNT] = {KS_PE0, KS_PE1, KS_PE2};
#endif
#elif (KEYSCAN_ROW_COL_MODE == KEYSCAN_ROW_COL_6X15)
#define ROW_CNT 6
#define COL_CNT 15

unsigned char g_ks_row[ROW_CNT] = {KS_PC0, KS_PC1, KS_PC2, KS_PC3, KS_PC4};
#if defined(MCU_CORE_TL523X)
unsigned char g_ks_col[COL_CNT] = {KS_PC5, KS_PC6, KS_PC7, KS_PD0, KS_PD1, KS_PD2, KS_PD3, KS_PB0, KS_PB1, KS_PB2, KS_PB3, KS_PB4, KS_PB5, KS_PB6, KS_PB7};
#else
unsigned char g_ks_col[COL_CNT] = {KS_PE0, KS_PE1, KS_PE2, KS_PD0, KS_PD1, KS_PD2, KS_PD3, KS_PB0, KS_PB1, KS_PB2, KS_PB3, KS_PB4, KS_PB5, KS_PB6, KS_PB7};
#endif
#elif (KEYSCAN_ROW_COL_MODE == KEYSCAN_ROW_COL_6X21)
#define ROW_CNT 6
#define COL_CNT 21

unsigned char g_ks_row[ROW_CNT] = {KS_PC0, KS_PC1, KS_PC2, KS_PC3, KS_PC4};
#if defined(MCU_CORE_TL523X)
unsigned char g_ks_col[COL_CNT] = {KS_PB7, KS_PA0, KS_PA1, KS_PC5, KS_PC6, KS_PC7, KS_PD0, KS_PD1, KS_PD2, KS_PD3, KS_PD4, KS_PD5, KS_PD6, KS_PD7, KS_PB0, KS_PB1, KS_PB2, KS_PB3, KS_PB4, KS_PB5, KS_PB6};
#else
unsigned char g_ks_col[COL_CNT] = {KS_PE0, KS_PE1, KS_PE2, KS_PC5, KS_PC6, KS_PC7, KS_PD0, KS_PD1, KS_PD2, KS_PD3, KS_PD4, KS_PD5, KS_PD6, KS_PD7, KS_PB0, KS_PB1, KS_PB2, KS_PB3, KS_PB4, KS_PB5, KS_PB6};
#endif
#elif (KEYSCAN_ROW_COL_MODE == KEYSCAN_ROW_COL_8X16)
#define ROW_CNT 8
#define COL_CNT 16

unsigned char g_ks_row[ROW_CNT] = {KS_PC0, KS_PC1, KS_PC2, KS_PC3, KS_PC4, KS_PC5, KS_PC6, KS_PC7};
unsigned char g_ks_col[COL_CNT] = {KS_PD0, KS_PD1, KS_PD2, KS_PD3, KS_PD4, KS_PD5, KS_PD6, KS_PD7, KS_PB0, KS_PB1, KS_PB2, KS_PB3, KS_PB4, KS_PB5, KS_PB6, KS_PB7};
#elif(KEYSCAN_ROW_COL_MODE == KEYSCAN_ROW_COL_6X20)
#define ROW_CNT 6
#define COL_CNT 20

unsigned char g_ks_row[ROW_CNT] = {KS_PC1, KS_PC0, KS_PB7, KS_PC7, KS_PC6, KS_PC5};
#if defined(MCU_CORE_TL523X)
unsigned char g_ks_col[COL_CNT] = {KS_PC2, KS_PC3, KS_PC4, KS_PB1, KS_PB3,KS_PD0, KS_PD1, KS_PD2, KS_PD5, KS_PD6, KS_PD7, KS_PB2, KS_PB0, KS_PB4,KS_PB5,KS_PB6,KS_PD3,KS_PA0,KS_PA1,KS_PA2};
#else
unsigned char g_ks_col[COL_CNT] = {KS_PC2, KS_PC3, KS_PC4, KS_PB1, KS_PB3,KS_PD0, KS_PD1, KS_PD2, KS_PF0, KS_PF4, KS_PF5, KS_PE2,KS_PE1, KS_PE0,KS_PF6,KS_PE3,KS_PE4,KS_PE5,KS_PE6,KS_PE7};
#endif
#endif

#if defined(MCU_CORE_TL523X)
#define DMA_SIZE 48
#else
#define DMA_SIZE (8 * 4)
#endif
unsigned int now_ks_scanning_buff[8] ={0};
unsigned int last_ks_scanning_buff[8] ={0};

#if defined(MCU_CORE_TL523X)
unsigned int dma_ks_scanning_buff[1+8] ={0}; //one int for dma length and 8 int for ks data
#else
unsigned int dma_ks_scanning_buff[8] ={0};
#endif
void user_init(void)
{
    keyscan_set_martix(g_ks_row, ROW_CNT, g_ks_col, COL_CNT, KS_INT_PIN_PULLUP);
    keyscan_init_clk_24m(KEYSCAN_8K, KS_24MXTAL, 1);
    keyscan_dma_enable();
#if defined(MCU_CORE_TL523X)
    /*Note 
     * In the current configuration, the KS transmits 8 words in one go when RXDONE is triggered.
     * The DMA size is configured in units of 16 bytes. The first 4 bytes of `dst_addr` are reserved to store the actual number of bytes transferred by DMA, so the DMA size must be set to 48 bytes.
     * Once the KS finishes sending the 8 words, it asserts a signal to terminate the current DMA transfer; therefore, there is no risk of memory overflow.
     */  
    keyscan_dma_config(DMA0, dma_ks_scanning_buff, DMA_SIZE);
#else
    dma_set_llp_sof_mode(DMA0, 1);
    keyscan_dma_config_llp(DMA0, dma_ks_scanning_buff, DMA_SIZE);
#endif
    keyscan_enable();
    printf("\n Keyscan Test Start! Please press button. \n");
}

_attribute_ram_code_sec_noinline_ void main_loop(void)
{
    if (keyscan_get_rxdone_irq_status())
    {
        keyscan_clr_rxdone_irq_status();
        for(int i=0;i<8;i++)
        {
#if defined(MCU_CORE_TL523X)
            //the first 4 bytes is dma transfer length
            now_ks_scanning_buff[i]=dma_ks_scanning_buff[1+i];
#else
            now_ks_scanning_buff[i]=dma_ks_scanning_buff[i];
#endif
        }
    }
    else
    {
        return;
    }

    for(int i=0;i<ROW_CNT;i++)
    {
        if(last_ks_scanning_buff[i]!=now_ks_scanning_buff[i])
        {
            for(int k = 0; k < COL_CNT; k++)
            {
                unsigned int now_bit = now_ks_scanning_buff[i]&(1<<g_ks_col[k]);
                if((last_ks_scanning_buff[i]&(1<<g_ks_col[k]))!=now_bit)
                {
                    if(now_bit)
                    {
                        printf("row=%d ,col=%d, is press\r\n", i, k);
                    }
                    else
                    {
                        printf("row=%d ,col=%d is release \r\n", i, k);
                    }
                }
            }
            last_ks_scanning_buff[i]=now_ks_scanning_buff[i];
        }
    }
}

#endif
