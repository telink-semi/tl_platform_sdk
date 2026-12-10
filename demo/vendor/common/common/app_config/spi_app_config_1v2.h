/********************************************************************************************************
 * @file    spi_app_config_1v2.h
 *
 * @brief   This is the header file for Telink RISC-V MCU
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
#pragma once
#if defined(__cplusplus)
extern "C"
{
#endif


    /* Enable C linkage for C++ Compilers: */

#if defined(MCU_CORE_TL752X)
#define SPI_MASTER_DMA_MODE        1        //spi master and slave demo without DMA
#define SPI_MASTER_INTERRUPT_MODE  2        //spi master and slave demo with DMA
#define SPI_MASTER_POLL_MODE       3        //spi master and slave demo without DMA

#define SPI_SLAVE_DMA_MODE         4        //spi master and slave demo without DMA
#define SPI_SLAVE_INTERRUPT_MODE   5        //spi master and slave demo with DMA
#define SPI_SLAVE_POLL_MODE        6        //spi master and slave demo without DMA

#define SPI_MODE    SPI_SLAVE_DMA_MODE

#elif defined(MCU_CORE_TL523X)

//To make sure the communication between master and slave device is normal,the slave device should power on first.
#define SPI_MASTER_DEVICE       1
#define SPI_SLAVE_DEVICE        2
#define SPI_DEVICE              SPI_SLAVE_DEVICE

#define SHARE_MODE          0
/**
 * @brief Define system clock
 */
#define CLOCK_SYS_CLOCK_HZ 24000000

#endif
#include "driver.h"

/* Disable C linkage for C++ Compilers: */
#if defined(__cplusplus)
}
#endif
