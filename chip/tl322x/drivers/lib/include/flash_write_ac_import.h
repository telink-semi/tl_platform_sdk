/********************************************************************************************************
 * @file    flash_write_ac_import.h
 *
 * @brief   -DFLASH_WRITE_AC_BUILD only: redirect the few external symbols to the import table.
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
/*
 * The image is a separate binary, it cannot link the bootloader's symbols.  Everything it needs
 * from the other side goes through the table in flash.h:
 *  - the timeout machinery (configured by the project, callbacks the application may override);
 *  - the erase/suspend/timeout state, which the interrupt handlers and pm.c of the bootloader read
 *    while the image is running, so both sides must use the same instance.
 *
 * Include it AFTER all driver headers: the extern declarations must not be rewritten, only the
 * uses in the function bodies.  Included by flash_base.c and mspi.c.
 */
#pragma once

#include "flash.h"

#define wait_condition_fails_or_timeout     (FLASH_WRITE_AC->wait_condition_fails_or_timeout)
#define drv_timeout_handler                 (FLASH_WRITE_AC->drv_timeout_handler)
#define flash_timeout_handler               (FLASH_WRITE_AC->flash_timeout_handler)

#define g_drv_api_error_timeout_us          (*(FLASH_WRITE_AC->drv_api_error_timeout_us))
#define g_flash_timeout_info                (*(FLASH_WRITE_AC->flash_timeout_info))
#define g_erase_in_process                  (*(FLASH_WRITE_AC->erase_in_process))
#define g_suspend_in_process                (*(FLASH_WRITE_AC->suspend_in_process))
