/********************************************************************************************************
 * @file    flash_write_ac_build.h
 *
 * @brief   -DFLASH_WRITE_AC_BUILD only: drop the RAM/flash section attributes.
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
 * The image is linked at a fixed address and copied to RAM as a whole, so the "this function must
 * live in .ram_code / this variable in .retention_data" attributes have no meaning here.
 *
 * They are not harmless either: with _attribute_ram_code_sec_ every function of flash_base.c lands
 * in one .ram_code input section, and --gc-sections can only drop a section as a whole, so the
 * functions the image does not use (read path, suspend/resume, wrappers) would be linked too and
 * the image would not fit the RAM window.  Empty attributes give each function its own
 * .text.<name> section again, which --gc-sections trims by reachability.
 *
 * Include it BEFORE any driver header: the attributes are attached when the headers declare the
 * functions, they must already be empty at that point.
 */
#pragma once

#define FLASH_WRITE_AC_BUILD_H   /* checked by flash.h */

#include "compiler.h"

#undef _attribute_ram_code_sec_
#define _attribute_ram_code_sec_

#undef _attribute_ram_code_sec_noinline_
#define _attribute_ram_code_sec_noinline_       __attribute__((noinline))

#undef _attribute_ram_code_sec_optimize_o2_
#define _attribute_ram_code_sec_optimize_o2_    __attribute__((optimize("O2")))

#undef _attribute_ram_code_sec_optimize_o2_noinline_
#define _attribute_ram_code_sec_optimize_o2_noinline_   __attribute__((noinline)) __attribute__((optimize("O2")))

#undef _attribute_data_retention_sec_
#define _attribute_data_retention_sec_
