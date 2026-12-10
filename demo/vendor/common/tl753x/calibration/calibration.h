/********************************************************************************************************
 * @file    calibration.h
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
#ifndef VENDOR_COMMON_CALIBRATION_H_
#define VENDOR_COMMON_CALIBRATION_H_

#ifndef FLASH_ADC_CALI_VALUE_ADDR_OFFSET
    #define FLASH_ADC_CALI_VALUE_ADDR_OFFSET    (0xc4)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_64K
    #define FLASH_ADC_CALI_VALUE_ADDR_64K       (0xe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_128K
    #define FLASH_ADC_CALI_VALUE_ADDR_128K      (0x1e000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_512K
    #define FLASH_ADC_CALI_VALUE_ADDR_512K      (0x7e000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_1M
    #define FLASH_ADC_CALI_VALUE_ADDR_1M        (0xfe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_2M
    #define FLASH_ADC_CALI_VALUE_ADDR_2M        (0x1fe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_4M
    #define FLASH_ADC_CALI_VALUE_ADDR_4M        (0x3fe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_8M
    #define FLASH_ADC_CALI_VALUE_ADDR_8M        (0x7fe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

#ifndef FLASH_ADC_CALI_VALUE_ADDR_16M
    #define FLASH_ADC_CALI_VALUE_ADDR_16M       (0xffe000 + FLASH_ADC_CALI_VALUE_ADDR_OFFSET)
#endif

/**
 * @brief        This function is used to calibrate the user's parameters.
 *                 This function is to read the calibration value stored in flash or in otp,
 *                 and use the calibration value to configure the chip to improve chip performance.
 *                 (reduce adc measurement error)
 * @return        none.
 */
void calibration_func(void);

/**
 * @brief      This function serves to calibrate the ADC vref from flash or OTP.
 *             The gpio and vbat calibration values are checked independently with the priority:
 *             flash > OTP FT > OTP CP.
 * @param[in]  addr - the address of the calibration value in flash. 0 means no valid flash value,
 *                    and all groups are read from OTP.
 * @return     none.
 */
void user_calib_adc_vref(unsigned int addr);



#endif /* VENDOR_COMMON_CALIBRATION_H_ */
