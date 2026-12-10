/********************************************************************************************************
 * @file    sysmem.c
 *
 * @brief   This is the source file for tl523x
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
#if 0
#include <errno.h>
#include <stddef.h>

#include <stdio.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/stat.h>

extern char _heap_start;
extern char _heap_end;

static char* _heap_ptr = &_heap_start;

__attribute__((used)) void* _sbrk(ptrdiff_t incr)
{
  char* prev = _heap_ptr;
  char* next = _heap_ptr + incr;

  if (next > &_heap_end) {
    errno = ENOMEM;
    return (void*)-1;
  }

  _heap_ptr = next;
  return prev;
}

#endif
