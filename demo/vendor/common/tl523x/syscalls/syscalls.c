/********************************************************************************************************
 * @file    syscalls.c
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
#if defined(MCU_CORE_TL523X)
#include <errno.h>
#include <stddef.h>

#include <stdio.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/stat.h>

__attribute__((used)) int link(char *old, char *new)
{
     (void)old;
     (void)new;
    return -1;
}

__attribute__((used)) int _close(int file)
{
     (void)file;
    return -1;
}

__attribute__((used)) int _fstat_r(struct _reent *ptr, int fd, struct stat *st)
{
    (void)ptr;
    (void)fd;
    (void)st;
    errno = ENOSYS;
    return -1;
}

__attribute__((used)) int _fstat(int file, struct stat *st)
{
     (void)file;
     (void)st;

    return 0;
}

__attribute__((used)) int _isatty(int file)
{
     (void)file;


    return 1;
}

__attribute__((used)) int _lseek(int file, int ptr, int dir)
{
     (void)file;
     (void)ptr;
     (void)dir;

    return 0;
}

__attribute__((used)) int _read(int file, char *ptr, int len)
{
     (void)file;
     (void)ptr;
     (void)len;
    return 0;
}

__attribute__((used)) void abort(void)
{
    /* Abort called */
    while (1)
        ;
}

#endif
