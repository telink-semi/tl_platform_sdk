/********************************************************************************************************
 * @file    mcal_app_config.h
 *
 * @brief   This is the header file for Telink RISC-V MCU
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
#pragma once
/* Enable C linkage for C++ Compilers: */
#if defined(__cplusplus)
extern "C" {
#endif



#define MCAL_TEST_MODULE_CAN       (1)
#define MCAL_TEST_MODULE_FLS       (2)
#define MCAL_TEST_MODULE           MCAL_TEST_MODULE_CAN

#if (MCAL_TEST_MODULE == MCAL_TEST_MODULE_CAN)
#define CAN0_STD_PIN                 GPIO_PH6
#define CAN0_GPIO_TX_PIN             GPIO_FC_PH4
#define CAN0_GPIO_RX_PIN             GPIO_FC_PH5

#define CAN1_STD_PIN                 GPIO_PH7
#define CAN1_GPIO_TX_PIN             GPIO_FC_PH2
#define CAN1_GPIO_RX_PIN             GPIO_FC_PH3
#elif (MCAL_TEST_MODULE == MCAL_TEST_MODULE_FLS)
#else
#endif

#include "driver.h"
/* Disable C linkage for C++ Compilers: */
#if defined(__cplusplus)
}
#endif
