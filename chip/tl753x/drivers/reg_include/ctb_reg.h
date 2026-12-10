/********************************************************************************************************
 * @file    ctb_reg.h
 *
 * @brief   This is the header file for tl753x
 *
 * @author  Driver Group
 * @date    2026
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#ifndef CTB_REG_H
#define CTB_REG_H
#include "soc.h"

#define areg_0x6C 0x6C

#define areg_0x73 0x73

#define areg_0x80 0x80

#define areg_0xa8 0xa8

typedef enum
{
    CTB_IRQ       = BIT(0),
    CTB_ERROR_IRQ = BIT(1),
} ctb_irq_e;

#define areg_0xc8 0xc8

#define areg_0xcf 0xcf

#define areg_0xd1 0xd1

#define areg_0xd3 0xd3

#define areg_0xd5 0xd5

#define areg_0xd7 0xd7

#define areg_0xd9 0xd9

#define areg_0xdb 0xdb

#define areg_0xdd 0xdd

#define areg_0xde 0xde

#define areg_0xdf 0xdf

#define areg_0xe0 0xe0

typedef enum
{
    CTB_CLK_EN   = BIT(0),
    CTB_RST_SYNC = BIT(1),
} ctb_ctrl_e;

#define areg_0xe1 0xe1

#define areg_0xe3 0xe3

#define areg_0xe5 0xe5

typedef enum
{
    FLD_CTB_CALBR_EN                  = BIT(0),         /**< Enable the calibration state machine */
    FLD_CTB_CALBR_FINISHED_FLAG_RST   = BIT(1),         /**< Reset the calibration finished flag */
    FLD_CTB_CALBR_TYPE                = BIT(2),         /**< 0: output value equals the updated threshold value, 1: output value equals the updated switch_cap_val */
    FLD_CTB_CALBR_RST                 = BIT(3),         /**< Synchronous reset for the calibration block */
    FLD_CTB_CALBR_ITERATION_NUM       = BIT_RNG(4, 5),  /**< Number of iterations: 00-4, 01-8, 10-16 */
} ctb_calbr_e;

#define areg_0xe6 0xe6

#define areg_0xe8 0xe8

#define areg_0xe9 0xe9

#define areg_0xeb 0xeb

#define areg_0xed 0xed

#define areg_0x1a0 0x1a0

#define areg_0x1bc 0x1bc

#define areg_0x1d8 0x1d8

#define areg_0x1f4 0x1f4

#define areg_0x1f5 0x1f5

#define areg_0x1fd 0x1fd

#endif
