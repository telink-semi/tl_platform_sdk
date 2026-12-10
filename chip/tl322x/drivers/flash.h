/********************************************************************************************************
 * @file    flash.h
 *
 * @brief   This is the header file for tl322x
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
/** @page FLASH
 *
 *  Introduction
 *  ===============
 *  supports basic flash functions
 *
 *  API Reference
 *  ===============
 *  Header File: flash.h
 *
 *  Attention
 *  ==============
 *  -# the description of parameters addr contained on the interface:
 *      - It is not necessary to add the base address 0x20000000, which ranges from 0 to the size of the flash storage space.
 *  -# by default, the flash functions that call sub-functions (all declared in flash_base.h) cannot be interrupted by interrupts,
 *     if the function needs to be interrupted by a high priority interrupt during execution refer to flash_plic_preempt_config().
 *     In that case the interrupt handler and every function it calls must be located in RAM.
 *  -# The erase/write endurance of both the flash data area and the status registers is 100,000 cycles, and read operations do not affect the endurance.
 *     For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 * 
 */
#pragma once

#include "lib/include/mspi.h"
#include "compiler.h"

#define PAGE_SIZE     256
#define PAGE_SIZE_OTP 256

#define FLASH_ADDR_BASE     0x20000000
#define FLASH_ADDR_MASK     0xf0000000

#ifndef STACK_SIZE_FOR_FLASH_DATA
    #define STACK_SIZE_FOR_FLASH_DATA       256
#endif


/**
 * Erase suspend/resume feature switch.
 * 0 = compile the suspend/resume API out (default)
 * 1 = enable the suspend/resume API
 *
 * IMPORTANT, read this before setting it to 1:
 * -# It is disabled by default on purpose. Enable it only for a project that has to bound the erase
 *    latency, that is, an interrupt has to read flash while a sector/block erase is in progress. It is
 *    not a general requirement, and enabling it means the project has evaluated the items below.
 * -# It is confirmed only on the flash models listed in flash_erase_suspend() (GD25LQ16E and
 *    GD25LQ80E at the time of writing). A project that enables this feature MUST re-evaluate it,
 *    including the SUS1 bit, the 20us/100us timing and the erase timings, whenever the flash model
 *    is changed, and MUST contact the FAE before using another model.
 * -# Confirmed on GD25LQ16E: when the resume->suspend interval is < 100us, SUS1 is still set but the
 *    resumed erase does not actually erase, so the caller MUST keep resume->next-suspend >= 100us.
 * -# Define it for the whole project (compiler preprocessor options). The erase suspend/resume code in
 *    the prebuilt library is always present, this switch only compiles the public wrappers in flash.c
 *    and the declarations/examples in flash.h, so a project can enable it without rebuilding the
 *    library. This split is intentional: the library is prebuilt, guarding the implementation with
 *    this switch would force every project that enables the feature to rebuild the library. With the
 *    switch at 0 the API is not declared, so it cannot be called by mistake, and the unused code is
 *    dropped by the linker.
 */
#ifndef FLASH_ERASE_SUSPEND_ENABLE
#define FLASH_ERASE_SUSPEND_ENABLE    0
#endif

/**
 * @brief     Flash status register-2 bit 7, read by FLASH_READ_STATUS_CMD_HIGHBYTE.
 *            1: the erase/program operation is suspended; 0: it is not suspended.
 */
#define FLASH_STATUS_SUS1 0x80

/**
 * @brief     flash command definition.
 * |   --        |   --        |     --        |    --    |    --    |
 * | <31:24>     |    <18>     | <15:12>       |  <11:8>  |   <7:0>  |
 * |   command   |  token_en   | transfer mode |   dummy  |   format |
 */
typedef enum
{
    //The command called by the flash_mspi_read_ram() function.
    /*
 * FLASH_DREAD_CMD/FLASH_X4READ_CMD/FLASH_X8READ_CMD,bit[22] Set to 1:
 * the configuration of flash xip in the S file refers to the read cmd here, bit[22] is invalid in the interface configuration;
 * In xip configuration, bit[22] is timeout enable (the function of this bit: when xip reaches a certain time without taking instructions,
 * cs will not be pulled down, saving power consumption).(added by shuaixing.zhai 20240428)
 * attention: The maximum frequency of some flash single line reads may be smaller than the mspi frequency configured by the chip, it is not recommended to use the function of single line reads,
 * if you have to use it, please refer to the flash datasheet to ensure that the maximum frequency of flash single line reads is larger than the mspi frequency configured by the chip.(added by xiaobin.huang 20240717)
 */
    FLASH_DREAD_CMD                   = 0x3b4097a9,
    FLASH_X4READ_CMD                  = 0xeb4493ba,
    FLASH_READ_SECURITY_REGISTERS_CMD = 0x480097a8,
    FLASH_READ_UID_CMD_GD_PUYA_ZB_TH  = 0x4b0097a8,
    FLASH_GET_JEDEC_ID                = 0x9f002080,
    FLASH_READ_STATUS_CMD_LOWBYTE     = 0x05002080,
    FLASH_READ_STATUS_CMD_HIGHBYTE    = 0x35002080,
    FLASH_READ_CONFIGURE_CMD          = 0x15002080,
    //The command called by the flash_mspi_write_ram() function.
    FLASH_WRITE_CMD                    = 0x020010a8,
    FLASH_QUAD_PAGE_PROGRAM_CMD        = 0x320010aa,
    FLASH_SECT_ERASE_CMD               = 0x200070a8,
    FLASH_32K_BLOCK_ERASE_CMD          = 0x520070a8,
    FLASH_64K_BLOCK_ERASE_CMD          = 0xd80070a8,
    FLASH_WRITE_SECURITY_REGISTERS_CMD = 0x420010a8,
    FLASH_ERASE_SECURITY_REGISTERS_CMD = 0x440070a8,
    FLASH_WRITE_STATUS_CMD_LOWBYTE     = 0x01001080,
    FLASH_WRITE_STATUS_CMD_HIGHBYTE    = 0x31001080, // Flash Type = P25Q16SU/P25Q32SU for write status register-1;
    FLASH_WRITE_CONFIGURE_CMD_1        = 0x31001080, // Flash Type = P25Q80U  for write configure register;
    FLASH_WRITE_CONFIGURE_CMD_2        = 0x11001080, // Flash Type = P25Q16SU/P25Q32SU  for write configure register;
    // other command called by flash_send_cmd() function
    FLASH_WRITE_DISABLE_CMD = 0x04007080,
    FLASH_WRITE_ENABLE_CMD  = 0x06007080,
    FLASH_WRITE_DEEP_CMD    = 0xb9007080,
    FLASH_WRITE_RELEASE_CMD = 0xab007080,

    FLASH_ERASE_SUSPEND_CMD = 0x75007080,
    FLASH_ERASE_RESUME_CMD  = 0x7a007080,
} flash_command_e;

/**
 * @brief     flash status type definition
 */
typedef enum
{
    FLASH_TYPE_8BIT_STATUS          = 0,
    FLASH_TYPE_16BIT_STATUS_ONE_CMD = 1,
    FLASH_TYPE_16BIT_STATUS_TWO_CMD = 2,
} flash_status_typedef_e;

/**
 * @brief     flash vendor and technology definition
 */
typedef enum
{
    FLASH_ETOX_ZB    = 0x0100325E, // 325E     bit[24]:ETOX: Byte Program Time != Page Programming Time
    FLASH_ETOX_GD    = 0x010060C8, // 60C8/4051
    FLASH_SONOS_PUYA = 0x02006085, // 6085     bit[25]:SONOS:Byte Program Time == Page Programming Time
    FLASH_SONOS_TH   = 0x020060EB, // 60EB
    FLASH_SST_TH     = 0x040060CD, // 60CD     bit[26]:SST:  Byte Program Time != Page Programming Time
} flash_vendor_e;

/**
 * @brief   flash capacity definition
 *          Call flash_read_mid function to get the size of flash capacity.
 *          Example is as follows:
 *          unsigned int mid = flash_read_mid();
 *          The value of (mid&0x00ff0000)>>16 reflects flash capacity.
 * @note    If there is a new flash with different capacity, you need to add the corresponding calibration interface to user_read_flash_value_calib().
 */
typedef enum
{
    FLASH_SIZE_64K  = 0x10,
    FLASH_SIZE_128K = 0x11,
    FLASH_SIZE_256K = 0x12,
    FLASH_SIZE_512K = 0x13,
    FLASH_SIZE_1M   = 0x14,
    FLASH_SIZE_2M   = 0x15,
    FLASH_SIZE_4M   = 0x16,
    FLASH_SIZE_8M   = 0x17,
    FLASH_SIZE_16M  = 0x18,
} flash_capacity_e;

/**
 * @brief     flash mid definition
 */
typedef enum
{
    MID146085 = 0x146085, //P25Q80SU
    MID1460C8 = 0x1460c8, //GD25LQ80E
    MID156085 = 0x156085, //P25Q16SU
    MID1560C8 = 0x1560c8, //GD25LQ16E
    MID166085 = 0x166085, //P25Q32SU
} flash_mid_e;

/**
 * @brief     Recovery policy for a program/erase timeout.
 */
typedef enum
{
    FLASH_TIMEOUT_RECOVER_WAIT  = 0, /* keep polling until the device is idle, no time limit        */
    FLASH_TIMEOUT_RECOVER_RESET = 1, /* go to drv_timeout_handler() immediately                     */
} flash_timeout_action_e;

typedef struct
{
    unsigned int flash_xip_rd_dual     : 1; /**< xip mspi dual io mode */
    unsigned int flash_xip_rd_quad     : 1; /**< xip mspi quad io mode */
    unsigned int flash_xip_rd_addr_len : 2; /**< xip read addr len;  2'b00 1byte  2'b01 2byte  2'b10 3byte  2'b11 4byte*/
    unsigned int flash_xip_rd_addr_fmt : 1;
    unsigned int flash_xip_rd_addr_en  : 1;
    unsigned int flash_xip_rd_cmd_fmt  : 1;
    unsigned int flash_xip_rd_cmd_en   : 1;

    unsigned int flash_xip_rd_dummy_cnt : 4; /**< dummy cycle = flash_xip_rd_dummy_cnt + 1 */
    unsigned int flash_xip_rd_transmode : 4;

    unsigned int flash_xip_cmd1_en          : 1;
    unsigned int flash_xip_token_val_sel    : 1;
    unsigned int flash_xip_token_en         : 1;
    unsigned int flash_xip_rd_dummy_cnt_add : 1;
    unsigned int flash_reserve              : 1;
    unsigned int flash_xip_page_mode_en     : 1;
    unsigned int flash_xip_timeout_mode_en  : 1;
    unsigned int flash_xip_tcem_mode_en     : 1;
    unsigned int flash_xip_read_cmd         : 8; /**< xip read command */

} flash_rd_xip_config_t;

typedef struct
{
    unsigned int flash_xip_wr_dual     : 1; /**< xip mspi dual io mode */
    unsigned int flash_xip_wr_quad     : 1; /**< xip mspi quad io mode */
    unsigned int flash_xip_wr_addr_len : 2; /**< xip read addr len;  2'b00 1byte  2'b01 2byte  2'b10 3byte  2'b11 4byte*/
    unsigned int flash_xip_wr_addr_fmt : 1;
    unsigned int flash_xip_wr_addr_en  : 1;
    unsigned int flash_xip_wr_cmd_fmt  : 1;
    unsigned int flash_xip_wr_cmd_en   : 1;

    unsigned int flash_xip_wr_dummy_cnt : 4; /**< dummy cycle = flash_xip_rd_dummy_cnt + 1 */
    unsigned int flash_xip_wr_transmode : 4;

    unsigned int flash_xip_cmd1_en   : 8;
    unsigned int flash_xip_write_cmd : 8; /**< xip read command */

} flash_wr_xip_config_t;

/**
 * @brief     Snapshot of the last program/erase timeout, kept in the retention section so that it
 *            survives a reset and can be read at boot to find out why the last run reset.
 */
typedef struct
{
    unsigned int  cmd;        /* the command that timed out                                  */
    unsigned long addr;       /* the address that command was issued to                      */
    unsigned char mspi_error; /* bit0: XIP and a manual command collided (FLD_MSPI_XIP_REG_ARB_ERR);
                                 bit1: an XIP/register error address was recorded                   */
    unsigned char recovered;  /* 1: the device finished normally after the timeout           */
} flash_timeout_info_t;

typedef void (*flash_handler_t)(unsigned long, unsigned long, unsigned char *);
typedef unsigned char (*flash_read_check_handler_t)(unsigned long, unsigned long, unsigned char *);
extern _attribute_data_retention_sec_ flash_handler_t            flash_read_page;
extern _attribute_data_retention_sec_ flash_handler_t            flash_write_page;
extern _attribute_data_retention_sec_ flash_handler_t            flash_write_page_encrypt;
extern _attribute_data_retention_sec_ flash_read_check_handler_t flash_read_page_decrypt_check;
typedef void (*flash_erase_handler_t)(unsigned long);
extern _attribute_data_retention_sec_ flash_erase_handler_t      flash_erase_by_sector;
extern _attribute_data_retention_sec_ volatile flash_timeout_info_t g_flash_timeout_info;

/*******************************************************************************************************************
 *                                              Primary interface
 ******************************************************************************************************************/

/**
 * @brief       This function serve to change the read function and write function.
 * @param[in]   read    - the read function.
 * @param[in]   write   - the write function.
 * @none
 */
static _always_inline void flash_change_rw_func(flash_handler_t read, flash_handler_t write)
{
    flash_read_page  = read;
    flash_write_page = write;
}

/**
 * @brief       This function serves to erase a sector.
 * @param[in]   addr    - slave base address + the access address of flash(must be 0 or a multiple of 0x1000).The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @return      flash_erase_sector():    none.
 *              flash_erase_sector_ex(): DRV_API_SUCCESS / DRV_API_TIMEOUT.
 * @note        Attention: The block erase takes a long time, please pay attention to feeding the dog in advance.
 *              The maximum block erase time is listed at the beginning of this document and is available for viewing.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 *
 *              Attention: The erase/write endurance of the flash data area is 100,000 cycles, and read operations do not affect the endurance.
 *              For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 */
_attribute_text_sec_ void flash_erase_sector(unsigned long addr);

_attribute_text_sec_ drv_api_status_e flash_erase_sector_ex(unsigned long addr);

/**
 * @brief       This function reads the content from a page to the buf with dual read mode.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to read out from the page.
 * @param[out]  buf     - the start address of the buffer(ram address).
 * @return      none.
 * @note        cmd:1x, addr:1x, data:2x, dummy:8
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ void flash_dread(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function reads the content from a page to the buf with 4*IO read mode.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to read out from the page.
 * @param[out]  buf     - the start address of the buffer(ram address).
 * @return      none.
 * @note        cmd:1x, addr:4x, data:4x, dummy:6
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ void flash_4read(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function serves to decrypt the read data from the flash at the specified address and compare it with the plain text in dual read mode.
 * @param[in]   addr        - slave base address + the access address of flash.The base address of device0 is 0.
 *                          If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   plain_len   - the length(in byte, must be above 0) of content needs to read out from the page.
 * @param[out]  plain_buf   - the start address of the plain buffer(ram address).
 * @return      0: check pass; 1: check fail.
 * @note        cmd:1x, addr:1x, data:2x, dummy:8
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ unsigned char flash_dread_decrypt_check(unsigned long addr, unsigned long plain_len, unsigned char *plain_buf);

/**
 * @brief       This function serves to decrypt the read data from the flash at the specified address and compare it with the plain text in 4*IO read mode.
 * @param[in]   addr        - slave base address + the access address of flash.The base address of device0 is 0.
 *                          If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   plain_len   - the length(in byte, must be above 0) of content needs to read out from the page.
 * @param[out]  plain_buf   - the start address of the plain buffer(ram address).
 * @return      0: check pass; 1: check fail.
 * @note        cmd:1x, addr:4x, data:4x, dummy:6
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ unsigned char flash_4read_decrypt_check(unsigned long addr, unsigned long plain_len, unsigned char *plain_buf);

/**
 * @brief       This function writes the buffer's content to the flash with single mode.It is necessary to confirm whether this area
 *              has been erased before writing. If not, you need to erase and then write, otherwise the write may be unsuccessful
 *              and the data will become the wrong value. Note that when erasing, the minimum is erased by sector (4k bytes).
 *              Do not erase the useful information in other locations of the sector during erasing.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to write into the flash.
 * @param[in]   buf     - the start address of the content needs to write into(ram address).
 * @return      flash_page_program():    none.
 *              flash_page_program_ex(): DRV_API_SUCCESS / DRV_API_TIMEOUT.
 * @note        cmd:1x, addr:1x, data:1x
 *              the function support cross-page writing,which means the len of buf can bigger than 256.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 *
 *              Attention: The erase/write endurance of the flash data area is 100,000 cycles, and read operations do not affect the endurance.
 *              For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 */
_attribute_text_sec_ void flash_page_program(unsigned long addr, unsigned long len, unsigned char *buf);

_attribute_text_sec_ drv_api_status_e flash_page_program_ex(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function writes the buffer's content to the flash with quad page program mode.It is necessary to confirm whether this area
 *              has been erased before writing. If not, you need to erase and then write, otherwise the write may be unsuccessful
 *              and the data will become the wrong value. Note that when erasing, the minimum is erased by sector (4k bytes).
 *              Do not erase the useful information in other locations of the sector during erasing.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to write into the flash.
 * @param[in]   buf     - the start address of the content needs to write into(ram address).
 * @return      none.
 * @note        cmd:1x, addr:1x, data:4x
 *              the function support cross-page writing,which means the len of buf can bigger than 256.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 *
 *              Attention: The erase/write endurance of the flash data area is 100,000 cycles, and read operations do not affect the endurance.
 *              For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 */
_attribute_text_sec_ void flash_quad_page_program(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function writes the buffer's content to the flash with single mode in encrypt mode.It is necessary to confirm whether this area
 *              has been erased before writing. If not, you need to erase and then write, otherwise the write may be unsuccessful
 *              and the data will become the wrong value. Note that when erasing, the minimum is erased by sector (4k bytes).
 *              Do not erase the useful information in other locations of the sector during erasing.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to write into the flash.
 * @param[in]   buf     - the start address of the content needs to write into(ram address).
 * @return      none.
 * @note        cmd:1x, addr:1x, data:1x
 *              the function support cross-page writing,which means the len of buf can bigger than 256.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ void flash_page_program_encrypt(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function writes the buffer's content to the flash with quad page program mode in encrypt mode.It is necessary to confirm whether this area
 *              has been erased before writing. If not, you need to erase and then write, otherwise the write may be unsuccessful
 *              and the data will become the wrong value. Note that when erasing, the minimum is erased by sector (4k bytes).
 *              Do not erase the useful information in other locations of the sector during erasing.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   len     - the length(in byte, must be above 0) of content needs to write into the flash.
 * @param[in]   buf     - the start address of the content needs to write into(ram address).
 * @return      none.
 * @note        cmd:1x, addr:1x, data:4x
 *              the function support cross-page writing,which means the len of buf can bigger than 256.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ void flash_quad_page_program_encrypt(unsigned long addr, unsigned long len, unsigned char *buf);

/**
 * @brief       This function serves to read MID of flash(MAC id). Before reading UID of flash,
 *              you must read MID of flash. and then you can look up the related table to select
 *              the idcmd and read UID of flash.
 * @param[in]   device_num  - the number of slave device.
 * @return      MID of the flash.
 * @note        Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ unsigned int flash_read_mid_with_device_num(mspi_slave_device_num_e device_num);

/**
 * @brief       This function serves to read UID of flash.Before reading UID of flash, you must read MID of flash.
 *              and then you can look up the related table to select the idcmd and read UID of flash.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   idcmd   - different flash vendor have different read-uid command. E.g: GD/PUYA:0x4B; XTX: 0x5A.
 * @param[in]   buf     - store UID of flash.
 * @return      none.
 * @note        Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 */
_attribute_text_sec_ void flash_read_uid_with_device_num(mspi_slave_device_num_e device_num, unsigned char idcmd, unsigned char *buf);

/**
 * @brief       This function serves to set priority threshold. When the interrupt priority is greater than
 *              the maximum of the current interrupt threshold and the given interrupt threshold, flash process will disturb by interrupt.
 * @param[in]   preempt_en  - 1: the flash operation can be interrupted by an interrupt whose priority is
 *                               above the threshold.
 *                            0: global interrupts are disabled until the flash operation finishes.
 * @param[in]   threshold   - the interrupt priority threshold.
 * @return      none.
 * @note
 *              -# The correlation between flash_plic_preempt_config() and the flash functions that call sub-functions (all declared in flash_base.h) is as follows:
 *                  - When preempt_en = 1 and interrupt nesting is enabled (plic_preempt_feature_en):
 *                      - During the flash functions execution, the threshold of the PLIC is set to the maximum of the threshold before calling the interface and the given threshold value. \n
 *                        This means that when the external interrupt priority is greater than this maximum value, the execution of the flash function is disturbed by this interrupt.
 *                      - machine timer and software interrupt will definitely interrupt the flash functions execution, they are not controlled by the plic interrupt threshold
 *                  - In other cases(preempt_en = 0 or plic_preempt_feature_en = 0), global interrupts (including machine timer and software interrupt) will be turned off during the execution of the flash functions and will be restored when the flash functions exits.
 *              -# If the flash operation may be interrupted by an interrupt, it is necessary to ensure that the interrupt handling function and the function it calls must be in the RAM code. 
 */
_attribute_text_sec_ void flash_plic_preempt_config(unsigned char preempt_en, unsigned char threshold);

/**
 * @brief       This function is used to update the read configuration parameters of xip(eXecute In Place),
 *              this configuration will affect the speed of MCU fetching,
 *              this parameter needs to be consistent with the corresponding parameters in the flash datasheet.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   config  - xip configuration,reference structure flash_rd_xip_config_t
 *              note:the config parameter can be flash_common_cmd/flash_rd_xip_config_t to know the definition of each bit of config.
 * @return none
 */
_attribute_text_sec_ void flash_set_rd_xip_config_with_device_num(mspi_slave_device_num_e device_num, unsigned int config);

/**
 * @brief       This function is used to update the write configuration parameters of xip(eXecute In Place),
 *              this parameter needs to be consistent with the corresponding parameters in the flash datasheet.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   config  - xip configuration,reference structure flash_wr_xip_config_t
 * @return none
 */
_attribute_text_sec_ void flash_set_wr_xip_config_with_device_num(mspi_slave_device_num_e device_num, flash_wr_xip_config_t config);

/*******************************************************************************************************************
 *                                              Secondary interface
 ******************************************************************************************************************/

/**
 * @brief       This function serves to get flash vendor.
 * @param[in]   flash_mid - MID of the flash(4 bytes).
 * @return      0 - err, other - flash vendor.
 */
unsigned int flash_get_vendor(unsigned int flash_mid);

/**
 * @brief       This function serves to get flash capacity.
 * @param[in]   flash_mid - MID of the flash(4 bytes).
 * @return      flash capacity.
 */
flash_capacity_e flash_get_capacity(unsigned int flash_mid);

/**
 * @brief       This function serves to erase a block of 32k.
 * @param[in]   addr    - must be 0 or a multiple of 0x8000.
 * @return      none.
 * @note        Attention: The block erase takes a long time, please pay attention to feeding the dog in advance.
 *              The maximum block erase time is listed at the beginning of this document and is available for viewing.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 *
 *              Attention: The erase/write endurance of the flash data area is 100,000 cycles, and read operations do not affect the endurance.
 *              For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 */
_attribute_text_sec_ void flash_erase_block_32k(unsigned long addr);

/**
 * @brief       This function serves to erase a block of 64k.
 * @param[in]   addr    - must be 0 or a multiple of 0x10000.
 * @return      none.
 * @note        Attention: The block erase takes a long time, please pay attention to feeding the dog in advance.
 *              The maximum block erase time is listed at the beginning of this document and is available for viewing.
 *
 *              Attention: Before calling the FLASH function, please check the power supply voltage of the chip.
 *              Only if the detected voltage is greater than the safe voltage value, the FLASH function can be called.
 *              Taking into account the factors such as power supply fluctuations, the safe voltage value needs to be greater
 *              than the minimum chip operating voltage. For the specific value, please make a reasonable setting according
 *              to the specific application and hardware circuit.
 *
 *              Risk description: When the chip power supply voltage is relatively low, due to the unstable power supply,
 *              there may be a risk of error in the operation of the flash (especially for the write and erase operations.
 *              If an abnormality occurs, the firmware and user data may be rewritten, resulting in the final Product failure)
 *
 *              Attention: The erase/write endurance of the flash data area is 100,000 cycles, and read operations do not affect the endurance.
 *              For applications that frequently update data, please adopt a wear-leveling strategy to avoid a single area exceeding the endurance limit.
 */
_attribute_text_sec_ void flash_erase_block_64k(unsigned long addr);

/**
   Program/Erase Timeout

   Every program/erase operation (page program, sector/block erase, status register write, security
   register and OTP write) is bounded by an internal polling budget: the driver keeps reading the
   status register and gives up when the device stays busy longer than that. The budget is counted in
   polls instead of time on purpose: the driver must also work before the system clock is configured,
   where no reliable time base exists (sys_clk.cclk can still be 0) and the cycle counter is not
   available on every chip. It is sized to cover the longest program/erase time of the supported flash
   models with a wide margin, so a normal operation never reaches it; it only trips when the device is
   really stuck, and then flash_timeout_handler() decides what to do.

   The value is a build-time constant of the prebuilt library (FLASH_BUSY_TIMEOUT_LOOPS in
   flash_base.c). An application that needs an exact time limit should implement it above the driver,
   for example with a timer around the call.
 **/

/**
 * @brief     Read the MSPI error flags left by an XIP / manual command conflict.
 * @return    bit0: FLD_MSPI_XIP_REG_ARB_ERR is set, an XIP read and a manual command collided;
 *            bit1: reg_mspi_reg_xip_err_status recorded an XIP/register error address.
 *            Both bits can be set at the same time, 0 means no error was recorded.
 * @note      It only reads registers and never accesses flash, so it is RAM code and can also be
 *            called from an exception handler with XIP disabled. The encoding is the same as
 *            flash_timeout_info_t.mspi_error.
 */
unsigned char flash_get_mspi_error(void);

/**
 * @brief     Called when a program/erase operation does not finish within the driver's polling budget,
 *            before XIP is restored. It only decides the recovery policy, it must not issue any
 *            command.
 * @param[in] cmd        - the command that timed out.
 * @param[in] addr       - the address that command was issued to.
 * @param[in] mspi_error - MSPI error flags snapshot, 0 means the bus did not report an error:
 *                         bit0: FLD_MSPI_XIP_REG_ARB_ERR was set (XIP and manual command collided);
 *                         bit1: an XIP/register error address was recorded (see reg_mspi_reg_xip_err_*).
 * @return    FLASH_TIMEOUT_RECOVER_WAIT: keep polling without a time limit, the watchdog resets the
 *            chip if the device never recovers (default);
 *            FLASH_TIMEOUT_RECOVER_RESET: the driver calls drv_timeout_handler(DRV_API_ERROR_TIMEOUT_FLASH),
 *            which resets the chip by default.
 * @note      -# The library provides a default implementation that returns FLASH_TIMEOUT_RECOVER_WAIT,
 *               so the driver itself never resets the chip on a program/erase timeout.
 *            -# The function runs with XIP disabled: it MUST be executed from RAM, and it must not call
 *               any flash API that is not RAM code (flash_read_mid/flash_read_status are NOT usable).
 *            -# This function is weak, reimplement it in the application to change the policy.
 *            -# Under the default WAIT policy the watchdog is the only upper bound, so its period must
 *               be longer than the longest program/erase time plus the worst-case suspend duration,
 *               and feeding must not depend on interrupts or the main loop; feed it before a long
 *               erase if the period is shorter. With the watchdog disabled, a stuck device hangs
 *               forever.
 */
__attribute__((weak)) _attribute_ram_code_sec_optimize_o2_noinline_
flash_timeout_action_e flash_timeout_handler(unsigned int cmd, unsigned long addr, unsigned char mspi_error);

#if FLASH_ERASE_SUSPEND_ENABLE
/********************************************************************************************************
 *                                          Erase Suspend/Resume
 *
 * Suspending pauses an ongoing erase so that flash can be read again, resuming continues the erase.
 *
 * Reset and power loss:
 *  1. If the erase suspend/resume feature is used, call flash_check_suspend_and_recover() once,
 *     before any other flash interface at start-up, after the system clock is configured, from RAM
 *     code. A project that does not use this feature has no such interface to call.
 *  2. Reason: a reset clears the driver state but not the device. A flash that stays powered can
 *     still be in suspend state (SUS1 = 1), and such a device ignores program/erase commands while
 *     WIP stays 0, so an erase or a program reports success without doing anything.
 *  3. flash_check_suspend_and_recover() reads SUS1, resumes the suspended erase and waits for it to
 *     end. On FAILURE or TIMEOUT XIP stays off, call drv_timeout_handler() as FLASH_SUSPEND_TEST_MODE
 *     does, and do not return to flash code.
 *  4. Do not use flash_is_suspend() to decide anything at start-up: it reports the driver state of
 *     the current run, not the device state, and is 0 after a reset even if the device is still
 *     suspended.
 *
 * When to use:
 *  - During a flash operation the driver offers two ways to serve an interrupt:
 *      1. Keep interrupts disabled, which is the default: the operation finishes as fast as possible
 *         and the interrupt is served afterwards.
 *      2. Let an interrupt above a priority threshold preempt the operation, see
 *         flash_plic_preempt_config(). The interrupt handler and every function it calls must be
 *         located in RAM.
 *    Both are enough when the handler does not access flash, and most applications fall into this
 *    category.
 *  - Use erase suspend/resume only when the handler has to read flash, or run code that lives in
 *    flash, while an erase is running, for example the handler is too large or too dependent on flash
 *    data to be placed in RAM.
 *  - This is an optional feature for a few projects, not a general requirement, and a use case like
 *    the one above is worth an FAE evaluation. Supported models: GD25LQ16E and GD25LQ80E only. A
 *    project that uses this feature must re-evaluate it when the flash model changes, and must contact
 *    the FAE before enabling it on another model.
 *
 * XIP availability, every rule below follows from it:
 *  | state                      | code runs from | flash readable         |
 *  |----------------------------|----------------|------------------------|
 *  | erase/program in progress  | RAM only       | no                     |
 *  | erase suspended (SUS1 = 1) | flash (XIP on) | yes                    |
 *  | after a resume command     | RAM only       | no, until erase ends   |
 *
 *  - XIP is a chip-wide state, not a per-caller one: while the erase is running nobody can fetch code
 *    from flash, no matter who started the erase.
 *  - A successful suspend turns XIP on, a resume turns it off, and it stays on only after the erase
 *    call itself returns. So after a resume, go back to the erase polling loop and run RAM code only
 *    until the erase call returns.
 *
 * Erase interfaces that can be suspended:
 *  - flash_erase_sector() / flash_erase_sector_ex()
 *  - flash_erase_block_32k() / flash_erase_block_64k()
 *  The suspend has to be issued while one of these calls is still running, normally from an interrupt.
 *
 * Interfaces that may be called while the erase is suspended (only these read interfaces):
 *  - flash_dread(), flash_4read(), flash_dread_decrypt_check(), flash_4read_decrypt_check()
 *  - flash_read_mid_with_device_num(), flash_read_uid_with_device_num(), flash_read_otp()
 *
 * Not supported in the suspended window (a driver restriction, the device also refuses erase and
 * status register write commands there):
 *  - All program/erase interfaces: flash_page_program(), flash_quad_page_program(), flash_erase_xxx(),
 *    flash_write_status(), flash_write_otp(), flash_erase_otp(). Such a call does not return an error:
 *    the driver waits for the suspended erase to finish, and only this same flow can resume it, so the
 *    call hangs. Buffer the data in RAM and program it after flash_erase_resume() has returned.
 *
 * How to use it: the return value tells you what you own, and the code is always the same shape.
 * The XIP column is the flash bus state when the call returns, not a hint; "unchanged" means no
 * command was sent and XIP is exactly as the caller left it.
 *  | return               | XIP       | meaning                                    | action                     |
 *  |----------------------|-----------|--------------------------------------------|----------------------------|
 *  | DRV_API_SUCCESS      | on        | this call suspended the erase              | read, then resume          |
 *  | DRV_API_ALREADY_DONE | on        | the erase finished, nothing suspended      | read, do not resume        |
 *  | DRV_API_FAILURE      | unchanged | no erase or another owner: XIP untouched   | nothing to do, return      |
 *  |                      | / off     | a running erase rejected the command       | retry only this last case  |
 *  | DRV_API_TIMEOUT      | off       | SUS1 is set but the flash stayed busy      | stop, see below            |
 *
 *  - DRV_API_FAILURE has three causes, and only the last one changes XIP:
 *      1. no erase is in process (g_erase_in_process = 0): there is nothing to suspend, no command is
 *         sent and XIP is left untouched;
 *      2. another caller already owns the suspend (g_suspend_in_process = 1): this is a nested
 *         request, no command is sent and XIP is left untouched, on in the normal suspended window;
 *      3. the erase is running and did not take the command (SUS1 = 0, WIP = 1): the command was sent
 *         with XIP off, so XIP stays off.
 *    A failed suspend is therefore not automatically a "no flash access" state: cases 1 and 2 change
 *    nothing, so a read the caller was already allowed to do is still allowed, and only case 3 leaves
 *    XIP off and needs RAM code for every further step. A retry is optional: only the caller that
 *    still needs flash data has to retry.
 *  - On DRV_API_FAILURE from flash_erase_suspend(), check the state before retrying: when
 *    flash_is_suspend() is set the erase is already suspended (another caller owns it, do not retry),
 *    and when no erase is in process either (g_erase_in_process = 0) there is nothing to suspend, so
 *    do not retry. Only when an erase is running and it is not suspended yet can the suspend be
 *    retried, from RAM code.
 *  - On DRV_API_FAILURE from flash_erase_resume(), check flash_is_suspend() first: when it is cleared
 *    the erase is not suspended, nothing is left to resume, no retry is needed; when it is still set
 *    SUS1 was not cleared and the resume can be retried from RAM code. Mind that the resume turns XIP
 *    off, so after this call the caller must run RAM code only and must not read flash until the
 *    erase call returns.
 *  - Only the call that got DRV_API_SUCCESS may resume, because that call owns the suspend. The
 *    driver does not record who suspended, and it must not: a resume from another context would turn
 *    XIP off under the feet of the owner.
 *  - Do not call flash_erase_suspend() while the erase is already suspended: such a nested call gets
 *    DRV_API_FAILURE, sends no command and leaves XIP alone (on in the normal suspended window), so it
 *    may still read flash, but it must not resume: the suspend belongs to the caller that got
 *    DRV_API_SUCCESS. Check flash_is_suspend() first when a nested call is possible.
 *  - DRV_API_TIMEOUT means the device reported SUS1 but did not go idle within the driver's poll
 *    limit. The flash vendor guarantees that this case does not occur; if it does happen, check the
 *    flash status and reset the flash.
 *
 * Template, shown as an interrupt handler. The entry is RAM code, XIP is off until the suspend
 * succeeds; if the handler is too large for RAM, keep only the suspend in RAM and call a
 * flash-resident body after it:
 *      _attribute_ram_code_sec_ void flash_isr(void)
 *      {
 *          drv_api_status_e st = flash_erase_suspend(SLAVE0);
 *
 *          if (st == DRV_API_FAILURE || st == DRV_API_TIMEOUT) {
 *              return;                     // nothing suspended; XIP is off only when a running
 *                                          // erase rejected the command or timed out
 *          }
 *
 *          flash_isr_body();               // XIP is on here: read flash or run flash code
 *
 *          if (st == DRV_API_SUCCESS) {
 *              flash_erase_resume(SLAVE0); // last flash access, XIP is off again after it
 *          }
 *      }
 *
 * Task switch example: the suspend is in switch_out and the resume is in switch_in, two different
 * calls, so the ownership can not be a local variable. Keep it in the task control block, or use one
 * global owner because only one context can own the suspend at a time.
 *      static task_t *flash_susp_owner = NULL;
 *
 *      // before another task starts running
 *      int task_switch_out(task_t *task)
 *      {
 *          if (flash_susp_owner != NULL) {
 *              return 0;                   // this path already owns the suspend
 *          }
 *          if (flash_erase_suspend(SLAVE0) != DRV_API_SUCCESS) {
 *              return -1;                  // not suspended and XIP may be off: do not switch
 *          }
 *          flash_susp_owner = task;
 *          return 0;
 *      }
 *
 *      // when the task that owns the suspend runs again
 *      void task_switch_in(task_t *task)
 *      {
 *          if (flash_susp_owner == task) { // equivalent to flash_is_suspend() here
 *              flash_erase_resume(SLAVE0);
 *              flash_susp_owner = NULL;
 *          }
 *      }
 *
 * Restrictions:
 *  1. A minimum of 100us must elapse between a resume and the next suspend. If the next suspend is
 *     issued earlier than 100us, only that resume is ineffective: the erase makes no progress in this
 *     window (SUS1 stays set), and nothing else is affected. The following suspend/resume cycles and
 *     the erase operation itself are not affected. The application guarantees the interval, the driver
 *     does not check it: there is no reliable time base in every call context.
 *  2. After the suspend command is issued, the suspend takes effect within 20us at most.
 *  3. Only an erase can be suspended. A program can not be suspended: flash_erase_suspend() fails
 *     while a program is running, and a task switch has to wait for that program to finish. That
 *     bounds the worst task switch delay to one program time (typically 0.7ms), not one erase time.
 *
 * Notes:
 *  1. Resuming long after a suspend has no side effect; sector erase and block erase behave
 *     identically with respect to suspend/resume.
 *  2. Calling suspend/resume does not add extra time overhead to the flash erase operation.
 *  3. There is no limit on the number of suspend/resume cycles within a single erase operation.
 *  4. After suspend, the flash can enter Deep Power-Down (0xB9); it remains in the suspend state
 *     after wake-up and the ongoing erase operation is not lost.
 *  5. The driver is not reentrant: all program/erase calls must stay in one task, serialized by the
 *     upper layer lock held for the whole erase. The suspend/resume pair must not take that lock, an
 *     interrupt can not take it.
 *  6. A timer driven example, including the ownership across interrupts, is FLASH_SUSPEND_TEST_MODE
 *     in demo/vendor/Flash_Demo/app.c.
 *******************************************************************************************************/

/**
 * @brief       This function serves to suspend the ongoing flash erase operation.
 * @param[in]   device_num  - the number of slave device.
 * @retval      DRV_API_SUCCESS      -  the erase operation is suspended successfully (SUS1 = 1, WIP = 0),
 *              XIP is enabled again, the flash can be read and flash code can be fetched. This call
 *              owns the suspend, only it may call flash_erase_resume().
 * @retval      DRV_API_FAILURE      -  nothing is suspended. It is returned when there is no erase in
 *              process, when the erase is already suspended, or when the erase did not accept the
 *              command (SUS1 = 0, WIP = 1). The first two cases send no command and leave XIP
 *              untouched, so a read the caller was already allowed to do is still allowed; only the
 *              last case leaves XIP off. Check flash_is_suspend() and whether an erase is in process
 *              (g_erase_in_process) before retrying: if the erase is already suspended or no erase is
 *              running, there is nothing to suspend and no retry is needed; only a running, not yet
 *              suspended erase can be retried, from RAM code.
 * @retval      DRV_API_TIMEOUT      -  SUS1 is set but the flash stayed busy beyond the driver's poll
 *              limit, XIP stays off, do not access flash. The flash vendor guarantees that this case
 *              does not occur; if it does happen, check the flash status and reset the flash.
 * @retval      DRV_API_ALREADY_DONE -  the erase finished before the suspend took effect, nothing is
 *              suspended, no resume is needed and XIP is on.
 * @note        -# The caller, including the interrupt handler and every function it calls, must be
 *                  located in RAM, and must not access flash once XIP is off (the erase rejected the
 *                  suspend command, or TIMEOUT).
 *              -# The suspend has to be issued while flash_erase_sector() or flash_erase_block_32k()/
 *                  flash_erase_block_64k() is still running, normally from an interrupt. Only an
 *                  erase can be suspended, a program can not.
 *              -# Call flash_erase_resume() only when this call returns DRV_API_SUCCESS, and let at
 *                  least 100us elapse between a resume and the next suspend, refer to the
 *                  "Erase Suspend/Resume" section above.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_erase_suspend(mspi_slave_device_num_e device_num);

/**
 * @brief       This function serves to resume the suspended flash erase operation.
 * @param[in]   device_num  - the number of slave device.
 * @retval      DRV_API_SUCCESS      -  the resume command is accepted, SUS1 is cleared and the erase
 *              continues. XIP is always left disabled, so go back to the erase polling loop and run
 *              RAM code only until the erase call returns.
 * @retval      DRV_API_FAILURE      -  nothing is resumed, either because the erase is not in suspend
 *              state (no command is sent, there is nothing to retry) or because SUS1 was not cleared.
 *              XIP is also turned off in this case, so do not access flash. Check flash_is_suspend()
 *              first: when it is still set SUS1 was not cleared and the call can be retried from RAM
 *              code; when it is cleared the erase is not suspended and no retry is needed.
 * @note        -# Call this interface only after flash_erase_suspend() returned DRV_API_SUCCESS.
 *              -# XIP is turned off by this call and stays off, so the caller must run RAM code only
 *                  and must not read flash until the erase call returns.
 *              -# The caller, including the interrupt handler and every function it calls, must be
 *                  located in RAM, and must return to the erase polling loop after this call. Refer to
 *                  the "Erase Suspend/Resume" section above for the restrictions.
 *              -# At least 100us must elapse between this resume and the next suspend.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_erase_resume(mspi_slave_device_num_e device_num);

/**
 * @brief       This function serves to check whether the flash erase operation is in suspend state.
 * @retval      1  -  the erase suspended by flash_erase_suspend() is still in progress and has not
 *              been resumed yet.
 * @retval      0  -  no erase is suspended by the driver.
 * @note        It reports the driver state (g_suspend_in_process), not the device state: it is set
 *              only after flash_erase_suspend() returned DRV_API_SUCCESS, and it is cleared by a
 *              successful flash_erase_resume(). After a reset it reads 0 even if the device is still
 *              suspended, use flash_check_suspend_and_recover() at start-up in that case.
 */
_attribute_ram_code_sec_ _Bool flash_is_suspend(void);

/**
 * @brief       This function serves to check whether the flash is suspended and recover it.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   retry_times - how many extra resume commands are sent when the first one times
 *                           out; 0 means only one resume is sent.
 * @retval      DRV_API_SUCCESS      -  the flash is not suspended, or the suspended erase is resumed
 *              and completed.
 * @retval      DRV_API_FAILURE      -  the resume command failed within the driver's retry limit, XIP
 *              stays disabled.
 * @retval      DRV_API_TIMEOUT      -  the erase is not completed after the resume, XIP stays disabled.
 * @note        The caller, including the interrupt handler and every function it calls, must be
 *              located in RAM. When the flash is in suspend state, many flash commands cannot be
 *              executed. Call this interface in advance before issuing any command that is not
 *              allowed in suspend state.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_check_suspend_and_recover(mspi_slave_device_num_e device_num, unsigned char retry_times);

#endif /* FLASH_ERASE_SUSPEND_ENABLE */

/* ===== Flash erase/write image (RAM) =====
 * For a bootloader that must not contain any flash erase/write code (safety: a runaway bootloader
 * must not damage the flash).  The implementation is compiled once more from this driver
 * (-DFLASH_WRITE_AC_BUILD), downloaded into RAM by the tool when an update runs, and called
 * through the table below.  A build with -DFLASH_WRITE_AC_EN keeps only the two write
 * wrappers, they call the entry below and need no symbol of the image.  Nothing here exists in a
 * normal build.
 *
 * The address is not a driver constant: the project reserves the window in its link files and
 * passes it as FLASH_WRITE_AC_ADDR.  Only the table layout is fixed, both sides are built
 * from the same source and released together.
 */
#if defined(FLASH_WRITE_AC_EN) || defined(FLASH_WRITE_AC_BUILD)
#include "lib/include/core.h"   /* condition_fp, timeout_handler_fp */

#if defined(FLASH_WRITE_AC_BUILD) && !defined(FLASH_WRITE_AC_BUILD_H)
#error "image build: include lib/include/flash_write_ac_build.h before any driver header"
#endif

#if !defined(FLASH_WRITE_AC_ADDR)
#error "FLASH_WRITE_AC_ADDR is not defined: the project has to give the image address"
#endif

typedef struct
{
    /* Same parameters as flash_mspi_wr_ram() with mspi_wr = MSPI_WRITE. */
    int (*erase_write)(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len,
                       unsigned char is_encrypt, unsigned int w_en_cmd, unsigned int busy_cmd);

    /* Import table: refreshed by the write wrappers on every call, the project never touches it. */
    unsigned int (*wait_condition_fails_or_timeout)(condition_fp condition, unsigned int timeout_us,
                                                    timeout_handler_fp func, unsigned int err_code);
    void (*drv_timeout_handler)(unsigned int error_code);
    flash_timeout_action_e (*flash_timeout_handler)(unsigned int cmd, unsigned long addr, unsigned char mspi_error);

    unsigned int *drv_api_error_timeout_us;
    volatile flash_timeout_info_t *flash_timeout_info;
    volatile unsigned char *erase_in_process;
    volatile unsigned char *suspend_in_process;

    /* Length of the image in bytes, written by the image build from its link-time end symbol
     * (_flash_write_ac_end in flash_write_ac.link).  The wrapper bounds the tail check with it, so
     * a stale or truncated download is rejected instead of being executed. */
    unsigned int image_size;

    /* Last on purpose: erase_write stays the first word of the image.  Written by the image build
     * and checked by the wrappers before the indirect call.  If no image was loaded, the RAM here
     * is either undefined (load() never called, the content of an uninitialized SRAM) or a copy of
     * the unprogrammed flash, that is 0xFFFFFFFF (image never downloaded, 0xFF read from flash),
     * so the wrappers return -2 instead of calling whatever address is there. */
    unsigned int magic;
} flash_write_ac_t;

#define FLASH_WRITE_AC_MAGIC         0x21434146u     /* "FAC!" in memory order */
#define FLASH_WRITE_AC_TAIL_MAGIC    0x2E434146u     /* "FAC." in memory order, last word of the image */
#define FLASH_WRITE_AC_WINDOW_SIZE   0x1000u         /* must match the ASSERT in the link files */
#define FLASH_WRITE_AC               ((volatile flash_write_ac_t *)(FLASH_WRITE_AC_ADDR))

/**
 * @brief       Erase/write implementation of the downloaded image, same parameters as flash_mspi_wr_ram().
 * @param[in]   cmd        - the flash cmd and mspi control.
 * @param[in]   addr       - slave base address + the access address of flash. The base address of
 *                           device0 is 0.
 * @param[in]   data       - the buffer which stored the data you want to write to flash.
 * @param[in]   data_len   - the byte length you want to write.
 * @param[in]   is_encrypt - whether to encrypt or decrypt.
 * @param[in]   w_en_cmd   - the flash write enable cmd.
 * @param[in]   busy_cmd   - the flash read status cmd.
 * @return      0: operation completed; -1: device still busy (timeout).
 * @note        Built into the image only (-DFLASH_WRITE_AC_BUILD).  The bootloader calls it
 *              through FLASH_WRITE_AC->erase_write.
 */
int flash_write_ac(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len,
                          unsigned char is_encrypt, unsigned int w_en_cmd, unsigned int busy_cmd);
#endif /* FLASH_WRITE_AC_EN || FLASH_WRITE_AC_BUILD */
