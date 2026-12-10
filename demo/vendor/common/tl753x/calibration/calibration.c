/********************************************************************************************************
 * @file    calibration.c
 *
 * @brief   This is the source file for tl753x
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
#include "calibration.h"
#include "driver.h"
#include "types.h"
#include "flash/flash_common.h"
#include "lib/include/otp.h"

/*
 * Flash layout of each calibration group:
 * 2 bytes gain(little endian) + 1 byte offset.
 */
#ifndef FLASH_ADC_CALIB_GPIO_POS
#define FLASH_ADC_CALIB_GPIO_POS 0
#endif

#ifndef FLASH_ADC_CALIB_VBAT_POS
#define FLASH_ADC_CALIB_VBAT_POS 3
#endif

#define ADC_CALIB_VREF_MIN     1100
#define ADC_CALIB_VREF_MAX     1320
#define ADC_CALIB_OFFSET_MIN   (-50)
#define ADC_CALIB_OFFSET_MAX   50

/**
 * @brief      Check whether the calibration value is legal.
 * @param[in]  gain   - vref value in mV.
 * @param[in]  offset - vref offset in mV.
 * @return     1: legal, 0: illegal.
 */
static unsigned char adc_calib_value_is_valid(unsigned short gain, signed char offset)
{
    if ((gain < ADC_CALIB_VREF_MIN) || (gain > ADC_CALIB_VREF_MAX)) {
        return 0;
    }
    if ((offset < ADC_CALIB_OFFSET_MIN) || (offset > ADC_CALIB_OFFSET_MAX)) {
        return 0;
    }
    return 1;
}

/**
 * @brief      Read one calibration group from flash.
 * @param[in]  addr   - the address of the calibration area in flash.
 * @param[in]  pos    - the position of the group in the calibration area.
 * @param[out] gain   - vref value in mV.
 * @param[out] offset - vref offset in mV.
 * @return     none
 */
static void adc_calib_read_flash(unsigned int addr, unsigned int pos, unsigned short *gain, signed char *offset)
{
    unsigned char buf[3] = {0xff, 0xff, 0xff};

    flash_read_page(addr + pos, sizeof(buf), buf);
    *offset = (signed char)buf[0];
    *gain   = (unsigned short)(buf[1] | (buf[2] << 8));
}

/**
 * @brief      Calibrate the gpio vref with the priority: flash > OTP FT > OTP CP.
 * @param[in]  addr - the address of the calibration area in flash, 0 means no valid flash value.
 * @return     none
 */
static void adc_calib_gpio(unsigned int addr)
{
    unsigned short gain;
    signed char offset;

    /* 1. flash */
    if (addr != 0) {
        adc_calib_read_flash(addr, FLASH_ADC_CALIB_GPIO_POS, &gain, &offset);
        if (adc_calib_value_is_valid(gain, offset)) {
            adc_set_gpio_calib_vref((signed short)gain, offset);
            return;
        }
    }

    /* 2. OTP FT */
    otp_get_gpio_calib_ft(&gain, &offset);
    if (adc_calib_value_is_valid(gain, offset)) {
        adc_set_gpio_calib_vref((signed short)gain, offset);
        return;
    }

    /* 3. OTP CP */
    otp_get_gpio_calib_cp(&gain, &offset);
    if (adc_calib_value_is_valid(gain, offset)) {
        adc_set_gpio_calib_vref((signed short)gain, offset);
    }
}

/**
 * @brief      Calibrate the vbat vref with the priority: flash > OTP FT > OTP CP.
 * @param[in]  addr - the address of the calibration area in flash, 0 means no valid flash value.
 * @return     none
 */
static void adc_calib_vbat(unsigned int addr)
{
    unsigned short gain;
    signed char offset;

    /* 1. flash */
    if (addr != 0) {
        adc_calib_read_flash(addr, FLASH_ADC_CALIB_VBAT_POS, &gain, &offset);
        if (adc_calib_value_is_valid(gain, offset)) {
            adc_set_vbat_calib_vref((signed short)gain, offset);
            return;
        }
    }

    /* 2. OTP FT */
    otp_get_vbat_calib_ft(&gain, &offset);
    if (adc_calib_value_is_valid(gain, offset)) {
        adc_set_vbat_calib_vref((signed short)gain, offset);
        return;
    }

    /* 3. OTP CP */
    otp_get_vbat_calib_cp(&gain, &offset);
    if (adc_calib_value_is_valid(gain, offset)) {
        adc_set_vbat_calib_vref((signed short)gain, offset);
    }
}

/**
 * @brief      This function serves to calibrate the ADC vref from flash or OTP.
 *             The gpio and vbat groups are calibrated independently with the priority:
 *             flash > OTP FT > OTP CP.
 * @param[in]  addr - the address of the calibration value in flash. 0 means no valid flash value,
 *                    and all groups are read from OTP.
 * @return     none.
 */
void user_calib_adc_vref(unsigned int addr)
{
    adc_calib_gpio(addr); /* gpio */
    adc_calib_vbat(addr); /* vbat */
}


/**
 * @brief        This function is used to calibrate the user's parameters.
 *                 This function is to read the calibration value stored in flash or in otp,
 *                 and use the calibration value to configure the chip to improve chip performance.
 *                 (reduce adc measurement error)
 * @return        none.
 */
void calibration_func(void)
{
    unsigned int  flash_mid       = 0;
    unsigned char flash_uid[16]   = {0};
    unsigned int  adc_value_addr  = 0;
    int           flash_mid_sure  = 0;

    /******check for flash mid********/
    flash_mid_sure = flash_read_mid_uid_with_check_with_device_num(SLAVE0, &flash_mid, flash_uid);
    if (1 == flash_mid_sure)
    {
        switch ((flash_mid >> 16) & 0xff)
        {
            case FLASH_SIZE_64K:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_64K;
                break;
            case FLASH_SIZE_128K:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_128K;
                break;
            case FLASH_SIZE_512K:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_512K;
                break;
            case FLASH_SIZE_1M:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_1M;
                break;
            case FLASH_SIZE_2M:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_2M;
                break;
            case FLASH_SIZE_4M:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_4M;
                break;
            case FLASH_SIZE_8M:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_8M;
                break;
            case FLASH_SIZE_16M:
                adc_value_addr = FLASH_ADC_CALI_VALUE_ADDR_16M;
                break;
            default:
                adc_value_addr = 0;
                break;
        }
    }

    user_calib_adc_vref(adc_value_addr);
}
