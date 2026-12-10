/********************************************************************************************************
 * @file    flash_base.h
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
#include "compiler.h"
#include "flash.h"

extern _attribute_data_retention_sec_  volatile unsigned char g_erase_in_process;
extern _attribute_data_retention_sec_  volatile unsigned char g_suspend_in_process;
/**
 * @brief       This function serves to the interrupt protection of flash interface.
 * @return      the interrupt state before entering the critical section.
 * @note        _always_inline:the function is inlined to ensure security.
 */
_attribute_ram_code_sec_ unsigned int flash_reg_access_protect(void);

/**
 * @brief       This function serves to the interrupt restore of flash interface.
 * @param[in]   r - the interrupt state returned by flash_reg_access_protect.
 * @return      none.
 * @note        _always_inline:the function is inlined to ensure security.
 */
_attribute_ram_code_sec_ void flash_reg_access_restore(unsigned int r);

/**
 * @brief       This function reads or write the content from a page to the buf.
 * @param[in]   cmd         - the data fmt and cmd.
 * @param[in]   addr        - slave base address + the access address of flash.The base address of device0 is 0.
 *                          If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[out]  data        - the start address of the buffer.
 * @param[in]   data_len    - the length(in byte) of content needs to read out from the page.
 * @param[in]   is_is_encrypt   - whether to encrypt or decrypt.
 * @param[in]   mspi_wr     - Reading and writing to choose.
 * @param[in]   w_en_cmd    - the flash write enable cmd.
 * @param[in]   busy_cmd    - the flash read status cmd.
 * @return      0: operation completed; -1: device still busy (timeout).
 * @note       _always_inline : make it harder to crack encrypted data, so this interface is not allowed to be modified.
 */
_attribute_ram_code_sec_ int flash_mspi_wr_ram(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len, unsigned char is_encrypt, mspi_func_e mspi_wr, unsigned int w_en_cmd, unsigned int busy_cmd);

/**
 * @brief       This function reads the content from a page to the buf.
 * @param[in]   cmd     - the data fmt and cmd.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[out]  data    - the start address of the buffer.
 * @param[in]   data_len- the length(in byte) of content needs to read out from the page.
 * @return      none.
 */
_attribute_ram_code_sec_noinline_ void flash_mspi_read_ram(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len);

/**
 * @brief       This function serves to decrypt the read data from the flash at the specified address and compare it with the plain text in dual read mode.
 * @param[in]   cmd     - the data fmt and cmd.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[out]  data    - the start address of the plain buffer.
 * @param[in]   data_len- the length(in byte) of content needs to read out from the page.
 * @return      0: check pass; 1: check fail.
 * @note        the purpose the interface is all in ramcode : make it harder to crack encrypted data, so this interface is not allowed to be modified.
 */
_attribute_ram_code_sec_noinline_ unsigned char flash_mspi_read_decrypt_check_ram(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len);

/**
 * @brief       This function serves to write write data to flash(include erase,write status).
 * @param[in]   cmd     - the flash cmd and mspi control.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   data    - the buffer which stored the data you want to write to flash.
 * @param[in]   data_len- the length(in byte, must be above 0) you want to write.
 * @param[in]   w_en_cmd- the flash write enable cmd.
 * @param[in]   busy_cmd- the flash read status cmd.
 * @return      0: operation completed; -1: device still busy (timeout).
 *              -2: the erase/write image is not loaded (FLASH_WRITE_AC_EN only).
 */
_attribute_ram_code_sec_noinline_ int flash_mspi_write_ram(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len, unsigned int w_en_cmd, unsigned int busy_cmd);

/**
 * @brief       This function serves to write write data to flash(include erase,write status) in encrypt mode.
 * @param[in]   cmd     - the flash cmd and mspi control.
 * @param[in]   addr    - slave base address + the access address of flash.The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   data    - the buffer which stored the data you want to write to flash.
 * @param[in]   data_len- the length(in byte, must be above 0) you want to write.
 * @param[in]   w_en_cmd- the flash write enable cmd.
 * @param[in]   busy_cmd- the flash read status cmd.
 * @return      0: operation completed; -1: device still busy (timeout).
 *              -2: the erase/write image is not loaded (FLASH_WRITE_AC_EN only).
 */
_attribute_ram_code_sec_noinline_ int flash_mspi_write_encrypt_ram(unsigned int cmd, unsigned long addr, unsigned char *data, unsigned long data_len, unsigned int w_en_cmd, unsigned int busy_cmd);

/**
 * @brief       This function serves to set flash write command.This function interface is only used internally by flash,
 *              and is currently included in the H file for compatibility with other SDKs. When using this interface,
 *              please ensure that you understand the precautions of flash before using it.
 * @param[in]   addr - slave base address. The base address of device0 is 0.
 *                      If there are multiple devices, the base address of other devices is determined by the mspi_slave_device_addr_space_config() function.
 * @param[in]   cmd - set command.
 * @return      none.
 */
_attribute_ram_code_sec_optimize_o2_noinline_ void flash_send_cmd(unsigned long addr, unsigned int cmd);

/**
 * @brief       This function is used to update the read configuration parameters of xip(eXecute In Place),
 *              this configuration will affect the speed of MCU fetching,
 *              this parameter needs to be consistent with the corresponding parameters in the flash datasheet.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   config  - xip configuration,reference structure flash_rd_xip_config_t
 * @return none
 */
_attribute_ram_code_sec_noinline_ void flash_set_rd_xip_config_sram(mspi_slave_device_num_e device_num, unsigned int config);

/**
 * @brief       This function is used to update the write configuration parameters of xip(eXecute In Place),
 *              this parameter needs to be consistent with the corresponding parameters in the flash datasheet.
 * @param[in]   config  - xip configuration,reference structure flash_wr_xip_config_t
 * @return none
 */
_attribute_ram_code_sec_noinline_ void flash_set_wr_xip_config_sram(mspi_slave_device_num_e device_num, flash_wr_xip_config_t config);

/**
 * @brief       This function serves to read the high byte status register of the flash in RAM code.
 * @param[in]   device_num  - the number of slave device.
 * @return      the value of the high byte status register.
 * @note        -# This interface is only used by flash_erase_suspend() and flash_erase_resume(),
 *                  and must not be called from any other code.
 *              -# The XIP is not switched in this function, the caller must ensure that XIP has been disabled before calling this function. 
                   Flash_reg_access_protect() and flash_reg_access_restore() are deliberately not called here to 
 *                 avoid the greater risk of switching interrupts and XIP again (e.g. enabling XIP before erasing the actual suspend).
 *              -# This function is used to confirm the SUS1 bit after the erase suspend/resume command is sent. 
 */
_attribute_ram_code_sec_noinline_ unsigned char flash_get_status_high_ram(mspi_slave_device_num_e device_num);

#if !defined(FLASH_WRITE_AC_EN)
/**
 * @brief       This function serves to send the erase suspend command to the flash in RAM code and to
 *              wait until the erase is really suspended (SUS1 = 1, WIP = 0).
 * @param[in]   device_num  - the number of slave device.
 * @retval      DRV_API_SUCCESS      -  the command is accepted and the flash has entered the idle
 *              state (SUS1 = 1, WIP = 0); g_suspend_in_process is set and XIP has been re-enabled, so
 *              this call owns the suspend and the caller may fetch code / read flash until it calls
 *              flash_erase_resume_ram().
 * @retval      DRV_API_FAILURE      -  nothing is suspended and the erase keeps running;
 *              g_suspend_in_process stays 0 and XIP stays disabled. It is returned when there is no
 *              erase in process, when the erase is already suspended by another caller, or when the
 *              flash is still erasing and did not accept the command (SUS1 = 0, WIP = 1). In the last
 *              case the command can be retried from RAM code.
 * @retval      DRV_API_TIMEOUT      -  the command is accepted (SUS1 = 1) but WIP stayed 1 for
 *              FLASH_SUSPEND_TIMEOUT_LOOPS polls, so the flash is not idle yet; g_suspend_in_process
 *              stays 0 and XIP stays disabled, because the erase is still finishing its current step.
 *              The flash vendor guarantees that this case does not occur; if it does happen, check
 *              the flash status and reset the flash.
 * @retval      DRV_API_ALREADY_DONE -  SUS1 = 0 and WIP = 0, the erase had already finished before
 *              the command took effect, so nothing is suspended and no resume is needed;
 *              g_suspend_in_process stays 0 and XIP has been re-enabled.
 * @note        -# Internal use only, call flash_erase_suspend() instead.
 *              -# It must be executed from RAM: XIP is already disabled by the erase interface when
 *                 this function is entered, and it stays disabled on FAILURE and TIMEOUT, so neither
 *                 the caller nor the functions it calls may access flash in those cases.
 *              -# mspi_stop_xip() is called again only for idempotency; XIP is re-enabled inside this
 *                 function only when the flash is idle (SUCCESS / ALREADY_DONE).
 *              -# The command and the status polling run with all interrupts disabled, see
 *                 flash_suspend_resume_protect(), so no other context can change the erase state
 *                 between these two steps.
 *              -# Only the call that gets DRV_API_SUCCESS owns the suspend and may call
 *                 flash_erase_resume_ram(); FAILURE / TIMEOUT / ALREADY_DONE always leave
 *                 g_suspend_in_process cleared.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_erase_suspend_ram(mspi_slave_device_num_e device_num);

/**
 * @brief       This function serves to send the erase resume command to the flash in RAM code and to
 *              confirm that the erase continues (SUS1 = 0).
 * @param[in]   device_num  - the number of slave device.
 * @retval      DRV_API_SUCCESS      -  the command is accepted and SUS1 is cleared, the erase
 *              continues; g_suspend_in_process is cleared and the driver no longer reports a
 *              suspended erase.
 * @retval      DRV_API_FAILURE      -  nothing is resumed, either because the erase is not in suspend
 *              state (g_suspend_in_process = 0, no command is sent) or because SUS1 was not cleared.
 *              In the second case g_suspend_in_process stays 1 and the call can be retried from RAM
 *              code.
 * @note        -# Internal use only, call flash_erase_resume() instead, and only after
 *                 flash_erase_suspend_ram() returned DRV_API_SUCCESS.
 *              -# XIP is always disabled when this function returns, whatever the result is: the
 *                 erase is running again or is still suspended, so flash must not be accessed. XIP is
 *                 re-enabled only by the erase interface after the erase has finished, so return to
 *                 the erase polling loop and run RAM code only.
 *              -# It must be executed from RAM, and the caller, including the interrupt handler and
 *                 every function it calls, must not access flash before XIP is restored.
 *              -# The command and the SUS1 polling run with all interrupts disabled, see
 *                 flash_suspend_resume_protect(), so no other context can change the erase state in
 *                 between.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_erase_resume_ram(mspi_slave_device_num_e device_num);

/**
 * @brief       This function serves to check whether the flash is suspended and recover it in RAM code.
 * @param[in]   device_num  - the number of slave device.
 * @param[in]   retry_times - how many extra resume commands are sent when the first one times
 *                           out; 0 means only one resume is sent.
 * @retval      DRV_API_SUCCESS      -  the flash is not suspended, or the suspended erase is resumed
 *              and completed.
 * @retval      DRV_API_FAILURE      -  the resume command failed within the retry limit, XIP stays
 *              disabled.
 * @retval      DRV_API_TIMEOUT      -  the erase is not completed after the resume, the timeout
 *              recovery has been applied.
 * @note        Internal use only, call flash_check_suspend_and_recover() instead.
 */
_attribute_ram_code_sec_noinline_ drv_api_status_e flash_check_suspend_and_recover_ram(mspi_slave_device_num_e device_num, unsigned char retry_times);
#endif /* !FLASH_WRITE_AC_EN */
