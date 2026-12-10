/********************************************************************************************************
 * @file    s7816_app_config_1v1.h
 *
 * @brief   This is the header file for Telink MCU
 *
 * @author  Driver Group
 * @date    2018
 *
 * @par     Copyright (c) 2018, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#pragma once
#include "driver.h"
#include "common.h"
/* Enable C linkage for C++ Compilers: */
#if defined(__cplusplus)
extern "C" {
#endif

#if (MCU_CORE_TL523X)
#define S7816_TRX_PIN            GPIO_FC_PD0
#define S7816_VCC_PIN            GPIO_PD1
#define S7816_RST_PIN            GPIO_PD2
#define S7816_CLK_PIN            GPIO_FC_PD3
#endif

#define UART0_MODULE            0 /* UART0 */
#define UART1_MODULE            1 /* UART1 */

/* uart select */
#define UART_MODULE_SEL         UART0_MODULE

#define F   372      //clock frequency regulator ,372 is the initialized  value.
#define D    1       //bitrate regulator,1 is the initialized value.


#define S7816_RX_BUFF_LEN   48

/* Disable C linkage for C++ Compilers: */
#if defined(__cplusplus)
}
#endif
