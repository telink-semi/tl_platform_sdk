/********************************************************************************************************
 * @file    app.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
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
#include "common.h"

#if (FLASH_DEMO_MODE == FLASH_TEST_MODE)

/*
 * @note    It is used to verify the write protection function of the security registers.
 *          The default value of FLASH_OTP_LOCK is 0 , which prevents the security registers from being write protected when the user verifies the functions,
 *          resulting in the inability to use the erase and write functions.
 *          (The driver will open this macro when verifying this function.)
 */
#define FLASH_OTP_LOCK 0
/*
 * @note    The access space for flash has 64M, which can be allocated to one slave device or multiple slave devices.
 *          If multiple slave devices are used, a maximum of four slave devices can be assigned.
 *          By default, 64 MB of space is allocated to slave device 0.
 *          SLAVE_SPACE_DIV_EN=1, is a demo evenly divided among 4 slave devices.
 */
#define SLAVE_SPACE_DIV_EN 0

#if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)  || defined(MCU_CORE_TL523X)
    #define FLASH_ADDR          0x00d000
    #define FLASH_SECURITY_ADDR 0x001000

#elif defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_W92) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL781X) \
   || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)|| defined(MCU_CORE_TL325X)
    #define SLAVE_N             SLAVE0
    #define FLASH_ADDR          g_slave_base_addr[SLAVE_N] + 0x00d000
    #define FLASH_SECURITY_ADDR 0x001000
#endif
#define FLASH_BUFF_LEN 128

volatile unsigned char quad_support  = 0;
volatile unsigned char set_4line_ret = 0;
volatile unsigned int g_qe_status                     = 0;
unsigned char         Flash_Read_Buff[FLASH_BUFF_LEN] = {0};
unsigned char         Flash_Read_Buff2[FLASH_BUFF_LEN] = {0};
unsigned char         Flash_Read_Buff3[FLASH_BUFF_LEN] = {0};

unsigned char Flash_Write_Buff[FLASH_BUFF_LEN] =
{
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
};

typedef struct
{
    unsigned char erase_err                 : 1;
    unsigned char write_err                 : 1;
    unsigned char lock_err                  : 1;
    unsigned char unlock_err                : 1;

    unsigned char otp_erase_err             : 1;
    unsigned char otp_write_err             : 1;
    unsigned char otp_lock_err              : 1;
    unsigned char uid_err                   : 1;

    unsigned char read_decrypt_check_err    : 1;
    unsigned char flash_vendor_add_err      : 1;
    unsigned char flash_capacity_add_err    : 1;
    unsigned char flash_lock_init_add_err   : 1;

    unsigned char flash_unlock_init_add_err : 1;
    unsigned char writex4_err               : 1;
    unsigned char set_4line_err             : 1;
} err_status_t;

typedef struct
{
    unsigned char erase_check                 : 1;
    unsigned char write_check                 : 1;
    unsigned char lock_check                  : 1;
    unsigned char unlock_check                : 1;

    unsigned char otp_erase_check             : 1;
    unsigned char otp_write_check             : 1;
    unsigned char otp_lock_check              : 1;
    unsigned char umid_check                  : 1;

    unsigned char read_decrypt_check          : 1;
    unsigned char flash_vendor_add_check      : 1;
    unsigned char flash_capacity_add_check    : 1;
    unsigned char flash_lock_init_add_check   : 1;

    unsigned char flash_unlock_init_add_check : 1;
    unsigned char writex4_check               : 1;
    unsigned char set_4line_check             : 1;
} check_status_t;

volatile err_status_t   err_status;
volatile check_status_t check_status;
volatile unsigned short status1     = 0;
volatile unsigned short status2     = 0;
volatile unsigned short status3     = 0;
volatile unsigned short status4     = 0;
volatile unsigned short status5     = 0;
unsigned int            g_flash_mid = 0;
unsigned char           uid[16]     = {0};
#if defined(MCU_CORE_B91)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M, FLASH_SIZE_16M};
#elif defined(MCU_CORE_B92)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M, FLASH_SIZE_16M};
#elif defined(MCU_CORE_TL7518)
unsigned char flash_support_capacity[] = {FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL751X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_4M, FLASH_SIZE_8M};
#elif defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL781X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M};
#elif defined(MCU_CORE_TL321X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_128K, FLASH_SIZE_256K, FLASH_SIZE_512K, FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL322X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL522X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M, FLASH_SIZE_8M};
#elif defined(MCU_CORE_W92)
unsigned char flash_support_capacity[] = {FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL323X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_512K, FLASH_SIZE_1M, FLASH_SIZE_2M, FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL325X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M};
#elif defined(MCU_CORE_TL521X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_2M,FLASH_SIZE_4M};
#elif defined(MCU_CORE_TL523X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_128K, FLASH_SIZE_512K, FLASH_SIZE_1M};
#elif defined(MCU_CORE_TL711X)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_4M, FLASH_SIZE_8M};
#elif defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
unsigned char flash_support_capacity[] = {FLASH_SIZE_1M, FLASH_SIZE_4M, FLASH_SIZE_8M};
#endif
const unsigned char FLASH_CAP_CNT = sizeof(flash_support_capacity) / sizeof(*flash_support_capacity);

#if defined(MCU_CORE_B91)
/**
 * @brief       This function is used to set the use of four lines when reading and writing flash.
 * @return      1: success, 0: error, 2: parameter error, 3: mid is not supported.
 */
unsigned char flash_set_4line_read_write(unsigned int flash_mid)
{
    unsigned char status = flash_4line_en(flash_mid);
    if (status == 1) {
        flash_read_page = flash_4read;
        flash_set_xip_config(XIP_X4READ_CMD);
        flash_write_page = flash_quad_page_program;
    }
    return status;
}
#elif defined(MCU_CORE_B92)
/**
 * @brief       This function is used to set the use of four lines when reading and writing flash.
 * @return      1: success, 0: error, 2: parameter error, 3: mid is not supported.
 */
unsigned char flash_set_4line_read_write(unsigned int flash_mid)
{
    unsigned char status = flash_4line_en(flash_mid);
    if (status == 1) {
        flash_read_page = flash_4read;
        flash_set_xip_config(FLASH_X4READ_CMD);
        flash_write_page = flash_quad_page_program;
    }
    return status;
}
#elif defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
/**
 * @brief       This function is used to set the use of four lines when reading and writing flash.
 * @return      1: success, 0: error, 2: parameter error, 3: mid is not supported.
 */
unsigned char flash_set_4line_read_write(unsigned int flash_mid)
{
    unsigned char status = flash_4line_en(flash_mid);
    if (status == 1) {
        flash_read_page = flash_4read;
        flash_set_rd_xip_config(FLASH_X4READ_CMD);
        flash_write_page = flash_quad_page_program;
    }
    return status;
}
#elif defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) \
   || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)|| defined(MCU_CORE_TL325X)
/**
 * @brief       This function is used to set the use of four lines when reading and writing flash.
 * @param[in]   device_num  - the number of slave device.
 * @return      1: success, 0: error, 2: mid is not supported.
 */
unsigned char flash_set_4line_read_write_with_device_num(mspi_slave_device_num_e device_num, unsigned int flash_mid)
{
    unsigned char status = flash_4line_en_with_device_num(device_num, flash_mid);
    if (status == 1) {
        flash_read_page = flash_4read;
#if defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
        flash_set_rd_xip_config_with_device_num(device_num, FLASH_XIP_X4READ_CMD);
#else
        flash_set_rd_xip_config_with_device_num(device_num, FLASH_X4READ_CMD);
#endif
        flash_write_page = flash_quad_page_program;
    }
    return status;
}
#endif
#if defined(MCU_CORE_B91)
void flash_mid182085_test(void)
{
    int i;

    status1 = flash_read_status_mid182085();
    flash_lock_mid182085(FLASH_LOCK_LOW_256K_MID182085);
    status2 = flash_read_status_mid182085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid182085();
    status3 = flash_read_status_mid182085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid182085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid182085(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid182085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid182085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid182085();
    flash_lock_otp_mid182085(FLASH_LOCK_OTP_0x001000_1024B_MID182085);
    status5 = flash_read_status_mid182085();
    flash_erase_otp_mid182085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid182085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B91)
void flash_mid14345e_test(void)
{
    int i;

    status1 = flash_read_status_mid14345e();
    flash_lock_mid14345e(FLASH_LOCK_LOW_64K_MID14345E);
    status2 = flash_read_status_mid14345e();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid14345e();
    status3 = flash_read_status_mid14345e();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid14345e(FLASH_SECURITY_ADDR);
    flash_read_otp_mid14345e(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid14345e(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid14345e(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid14345e();
    flash_lock_otp_mid14345e(FLASH_LOCK_OTP_0x001000_1024B_MID14345E);
    status5 = flash_read_status_mid14345e();
    flash_erase_otp_mid14345e(FLASH_SECURITY_ADDR);
    flash_read_otp_mid14345e(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
void flash_mid146085_test(void)
{
    int i;

    status1 = flash_read_status_mid146085();
    flash_lock_mid146085(FLASH_LOCK_LOW_64K_MID146085);
    status2 = flash_read_status_mid146085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid146085();
    status3 = flash_read_status_mid146085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid146085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid146085(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid146085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid146085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid146085();
    flash_lock_otp_mid146085(FLASH_LOCK_OTP_0x001000_512B_MID146085);
    status5 = flash_read_status_mid146085();
    flash_erase_otp_mid146085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid146085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
void flash_mid156085_test(void)
{
    int i;

    status1 = flash_read_status_mid156085();
    flash_lock_mid156085(FLASH_LOCK_LOW_64K_MID156085);
    status2 = flash_read_status_mid156085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid156085();
    status3 = flash_read_status_mid156085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid156085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid156085(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid156085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid156085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid156085();
    flash_lock_otp_mid156085(FLASH_LOCK_OTP_0x001000_1024B_MID156085);
    status5 = flash_read_status_mid156085();
    flash_erase_otp_mid156085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid156085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL523X)
void flash_mid1471cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1471cd();
    flash_lock_mid1471cd(FLASH_LOCK_LOW_64K_MID1471CD);
    status2 = flash_read_status_mid1471cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1471cd();
    status3 = flash_read_status_mid1471cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1471cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1471cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1471cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1471cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1471cd();
    flash_lock_otp_mid1471cd(FLASH_LOCK_OTP_0x001000_512B_MID1471CD);
    status5 = flash_read_status_mid1471cd();
    flash_erase_otp_mid1471cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1471cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL323X)
void flash_mid1571cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1571cd();
    flash_lock_mid1571cd(FLASH_LOCK_LOW_64K_MID1571CD);
    status2 = flash_read_status_mid1571cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1571cd();
    status3 = flash_read_status_mid1571cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1571cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1571cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1571cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1571cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1571cd();
    flash_lock_otp_mid1571cd(FLASH_LOCK_OTP_0x001000_1024B_MID1571CD);
    status5 = flash_read_status_mid1571cd();
    flash_erase_otp_mid1571cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1571cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL323X)
void flash_mid1660cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1660cd();
    flash_lock_mid1660cd(FLASH_LOCK_LOW_64K_MID1660CD);
    status2 = flash_read_status_mid1660cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1660cd();
    status3 = flash_read_status_mid1660cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1660cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1660cd();
    flash_lock_otp_mid1660cd(FLASH_LOCK_OTP_0x001000_1024B_MID1660CD);
    status5 = flash_read_status_mid1660cd();
    flash_erase_otp_mid1660cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X)|| defined(MCU_CORE_TL323X)
void flash_mid166085_test(void)
{
    int i;
    status1 = flash_read_status_mid166085();
    flash_lock_mid166085(FLASH_LOCK_LOW_64K_MID166085);
    status2 = flash_read_status_mid166085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid166085();
    status3 = flash_read_status_mid166085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid166085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid166085(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid166085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid166085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid166085();
    flash_lock_otp_mid166085(FLASH_LOCK_OTP_0x001000_1024B_MID166085);
    status5 = flash_read_status_mid166085();
    flash_erase_otp_mid166085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid166085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
void flash_mid1560c8_test(void)
{
    int i;

    status1 = flash_read_status_mid1560c8();
    flash_lock_mid1560c8(FLASH_LOCK_LOW_64K_MID1560C8);
    status2 = flash_read_status_mid1560c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1560c8();
    status3 = flash_read_status_mid1560c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1560c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1560c8(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1560c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1560c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1560c8();
    flash_lock_otp_mid1560c8(FLASH_LOCK_OTP_0x001000_1024B_MID1560C8);
    status5 = flash_read_status_mid1560c8();
    flash_erase_otp_mid1560c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1560c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}

void flash_mid1460c8_test(void)
{
    int i;

    status1 = flash_read_status_mid1460c8();
    flash_lock_mid1460c8(FLASH_LOCK_LOW_64K_MID1460C8);
    status2 = flash_read_status_mid1460c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1460c8();
    status3 = flash_read_status_mid1460c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1460c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1460c8(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1460c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1460c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1460c8();
    flash_lock_otp_mid1460c8(FLASH_LOCK_OTP_0x001000_1024B_MID1460C8);
    status5 = flash_read_status_mid1460c8();
    flash_erase_otp_mid1460c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1460c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_B92)
void flash_mid1660c8_test(void)
{
    int i;
    status1 = flash_read_status_mid1660c8();
    flash_lock_mid1660c8(FLASH_LOCK_LOW_64K_MID1660C8);
    status2 = flash_read_status_mid1660c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1660c8();
    status3 = flash_read_status_mid1660c8();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1660c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660c8(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1660c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1660c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1660c8();
    flash_lock_otp_mid1660c8(FLASH_LOCK_OTP_0x001000_1024B_MID1660C8);
    status5 = flash_read_status_mid1660c8();
    flash_erase_otp_mid1660c8(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660c8(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL781X) \
 || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT) || defined(MCU_CORE_TL325X)
void flash_mid146085_test(void)
{
    int i;

    status1 = flash_read_status_mid146085_with_device_num(SLAVE_N);
    flash_lock_mid146085_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID146085);
    status2 = flash_read_status_mid146085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid146085_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid146085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid146085_with_device_num(SLAVE_N);
    flash_lock_otp_mid146085_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_512B_MID146085);
    status5 = flash_read_status_mid146085_with_device_num(SLAVE_N);
    flash_erase_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid146085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL781X) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
void flash_mid156085_test(void)
{
    int i;

    status1 = flash_read_status_mid156085_with_device_num(SLAVE_N);
    flash_lock_mid156085_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID156085);
    status2 = flash_read_status_mid156085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid156085_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid156085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid156085_with_device_num(SLAVE_N);
    flash_lock_otp_mid156085_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID156085);
    status5 = flash_read_status_mid156085_with_device_num(SLAVE_N);
    flash_erase_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid156085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL781X)
void flash_mid1560c8_test(void)
{
    int i;

    status1 = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
    flash_lock_mid1560c8_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID1560C8);
    status2 = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1560c8_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
    flash_lock_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID1560C8);
    status5 = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
    flash_erase_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1560c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}

void flash_mid1460c8_test(void)
{
    int i;

    status1 = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
    flash_lock_mid1460c8_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID1460C8);
    status2 = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1460c8_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
    flash_lock_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID1460C8);
    status5 = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
    flash_erase_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1460c8_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
void flash_mid166085_test(void)
{
    int i;

    status1 = flash_read_status_mid166085_with_device_num(SLAVE_N);
    flash_lock_mid166085_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID166085);
    status2 = flash_read_status_mid166085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid166085_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid166085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid166085_with_device_num(SLAVE_N);
    flash_lock_otp_mid166085_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID166085);
    status5 = flash_read_status_mid166085_with_device_num(SLAVE_N);
    flash_erase_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid166085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
void flash_mid176085_test(void)
{
    int i;

    status1 = flash_read_status_mid176085_with_device_num(SLAVE_N);
    flash_lock_mid176085_with_device_num(SLAVE_N, FLASH_LOCK_LOW_128K_MID176085);
    status2 = flash_read_status_mid176085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid176085_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid176085_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid176085_with_device_num(SLAVE_N);
    flash_lock_otp_mid176085_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID176085);
    status5 = flash_read_status_mid176085_with_device_num(SLAVE_N);
    flash_erase_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid176085_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL753X)
void flash_mid1660cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
    flash_lock_mid1660cd_with_device_num(SLAVE_N, FLASH_LOCK_LOW_64K_MID1660CD);
    status2 = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1660cd_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
    flash_lock_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID1660CD);
    status5 = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
    flash_erase_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}

void flash_mid174120_test(void)
{
    int i;

    status1 = flash_read_status_mid174120_with_device_num(SLAVE_N);
    flash_lock_mid174120_with_device_num(SLAVE_N, FLASH_LOCK_LOW_128K_MID174120);
    status2 = flash_read_status_mid174120_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid174120_with_device_num(SLAVE_N);
    status3 = flash_read_status_mid174120_with_device_num(SLAVE_N);
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid174120_with_device_num(SLAVE_N);
    flash_lock_otp_mid174120_with_device_num(SLAVE_N, FLASH_LOCK_OTP_0x001000_1024B_MID174120);
    status5 = flash_read_status_mid174120_with_device_num(SLAVE_N);
    flash_erase_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR);
    flash_read_otp_mid174120_with_device_num(SLAVE_N, FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL523X)
void flash_mid1151cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1151cd();
    flash_lock_mid1151cd(FLASH_LOCK_LOW_64K_MID1151CD);
    status2 = flash_read_status_mid1151cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1151cd();
    status3 = flash_read_status_mid1151cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1151cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1151cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1151cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1151cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1151cd();
    flash_lock_otp_mid1151cd(FLASH_LOCK_OTP_0x001000_512B_MID1151CD);
    status5 = flash_read_status_mid1151cd();
    flash_erase_otp_mid1151cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1151cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL321X)
void flash_mid1271cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1271cd();
    flash_lock_mid1271cd(FLASH_LOCK_LOW_128K_MID1271CD);
    status2 = flash_read_status_mid1271cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1271cd();
    status3 = flash_read_status_mid1271cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1271cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1271cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1271cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1271cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1271cd();
    flash_lock_otp_mid1271cd(FLASH_LOCK_OTP_0x001000_512B_MID1271CD);
    status5 = flash_read_status_mid1271cd();
    flash_erase_otp_mid1271cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1271cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL523X)
void flash_mid1371cd_test(void)
{
    int i;

    status1 = flash_read_status_mid1371cd();
    flash_lock_mid1371cd(FLASH_LOCK_LOW_64K_MID1371CD);
    status2 = flash_read_status_mid1371cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1371cd();
    status3 = flash_read_status_mid1371cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1371cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1371cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1371cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1371cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1371cd();
    flash_lock_otp_mid1371cd(FLASH_LOCK_OTP_0x001000_512B_MID1371CD);
    status5 = flash_read_status_mid1371cd();
    flash_erase_otp_mid1371cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1371cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL523X)
void flash_mid114485_test(void)
{
    int i;

    status1 = flash_read_status_mid114485();
    flash_lock_mid114485(FLASH_LOCK_LOW_64K_MID114485);
    status2 = flash_read_status_mid114485();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid114485();
    status3 = flash_read_status_mid114485();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;
}
#endif

#if defined(MCU_CORE_TL321X)
void flash_mid1260b3_test(void)
{
    int i;

    status1 = flash_read_status_mid1260b3();
    flash_lock_mid1260b3(FLASH_LOCK_LOW_128K_MID1260B3);
    status2 = flash_read_status_mid1260b3();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1260b3();
    status3 = flash_read_status_mid1260b3();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1260b3(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1260b3(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1260b3(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1260b3(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1260b3();
    flash_lock_otp_mid1260b3(FLASH_LOCK_OTP_0x001000_256B_MID1260B3);
    status5 = flash_read_status_mid1260b3();
    flash_erase_otp_mid1260b3(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1260b3(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL321X)
void flash_mid124585_test(void)
{
    int i;

    status1 = flash_read_status_mid124585();
    flash_lock_mid124585(FLASH_LOCK_LOW_128K_MID124585);
    status2 = flash_read_status_mid124585();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid124585();
    status3 = flash_read_status_mid124585();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid124585(FLASH_SECURITY_ADDR);
    flash_read_otp_mid124585(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid124585(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid124585(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid124585();
    flash_lock_otp_mid124585(FLASH_LOCK_OTP_0x001000_256B_MID124585);
    status5 = flash_read_status_mid124585();
    flash_erase_otp_mid124585(FLASH_SECURITY_ADDR);
    flash_read_otp_mid124585(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X)
void flash_mid136085_test(void)
{
    int i;

    status1 = flash_read_status_mid136085();
    flash_lock_mid136085(FLASH_LOCK_LOW_64K_MID136085);
    status2 = flash_read_status_mid136085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid136085();
    status3 = flash_read_status_mid136085();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid136085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid136085(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid136085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid136085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid136085();
    flash_lock_otp_mid136085(FLASH_LOCK_OTP_0x001000_512B_MID136085);
    status5 = flash_read_status_mid136085();
    flash_erase_otp_mid136085(FLASH_SECURITY_ADDR);
    flash_read_otp_mid136085(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif
#if defined(MCU_CORE_TL521X)
void flash_mid1660cd_test(void)
{
    int i;
    status1 = flash_read_status_mid1660cd();
    flash_lock_mid1660cd(FLASH_LOCK_LOW_64K_MID1660CD);
    status2 = flash_read_status_mid1660cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.lock_check = 1;

    flash_unlock_mid1660cd();
    status3 = flash_read_status_mid1660cd();
    flash_erase_sector(FLASH_ADDR);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.unlock_err = 1;
            while (1)
                ;
        }
    }
    check_status.unlock_check = 1;

    flash_erase_otp_mid1660cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.otp_erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_erase_check = 1;

    flash_write_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_write_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_write_check = 1;

    #if FLASH_OTP_LOCK
    status4 = flash_read_status_mid1660cd();
    flash_lock_otp_mid1660cd(FLASH_LOCK_OTP_0x001000_1024B_MID1660CD);
    status5 = flash_read_status_mid1660cd();
    flash_erase_otp_mid1660cd(FLASH_SECURITY_ADDR);
    flash_read_otp_mid1660cd(FLASH_SECURITY_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.otp_lock_err = 1;
            while (1)
                ;
        }
    }
    check_status.otp_lock_check = 1;
    #endif
}
#endif

#if defined(MCU_CORE_TL751X)
static inline void flash_mspi_set_48Mclk(void)
{
    reg_mspi_clk_set = 0x24;
    sys_clk.mspi_clk = 48;
}
#endif

#if (FLASH_FUNCTION_MODE == FLASH_TEST)
volatile unsigned char info[8] = {0};
volatile unsigned char ok[8] = {0};
void user_init(void)
{
    //Since the bin code is protected in platform_init, FLASH_ADDR may be in the protected area,
    //and it is necessary to unprotect the address when erasing it
    //(the principle of bin code protection is that it is generally not recommended to put the data area in the protected area).
    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X) || defined(MCU_CORE_TL523X)
    flash_hal_user_handler_t flash_handler = {0};
    flash_handler.list = NULL;
    flash_handler.flash_cnt = 0;
    hal_flash_init(&flash_handler);
    hal_flash_unlock();
    g_flash_mid = flash_read_mid();
    #elif defined(MCU_CORE_TL751X) || defined(MCU_CORE_7518) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_W92) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL781X) \
       || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT) || defined(MCU_CORE_TL325X)
    hal_flash_unlock_with_device_num(SLAVE_N);
    g_flash_mid = flash_read_mid_with_device_num(SLAVE_N);
    #endif


    gpio_function_en(LED1);
    gpio_output_en(LED1);

    delay_ms(1000);

    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
    set_4line_ret = flash_set_4line_read_write(g_flash_mid);
    if (set_4line_ret == 1) {
        quad_support = 1;
        check_status.set_4line_check = 1;
    } else if (set_4line_ret != 3) { //3: flash does not support quad spi
        err_status.set_4line_err = 1;
        while (1)
            ;
    }

    #elif defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL7518) ||defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) \
       || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)|| defined(MCU_CORE_TL325X)
        #if defined(MCU_CORE_TL751X)
    flash_mspi_set_48Mclk();
        #endif
//        #if defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL721X)
    set_4line_ret = flash_set_4line_read_write_with_device_num(SLAVE_N, g_flash_mid);
    if (set_4line_ret == 1) {
        quad_support = 1;
        check_status.set_4line_check = 1;
    } else if (set_4line_ret != 3) {
        err_status.set_4line_err = 1;
        while (1);
    }
//        #endif
    #endif

    int i;
    flash_erase_sector(FLASH_ADDR);
    #if !defined(MCU_CORE_TL523X)
    flash_read_page = flash_dread;
    #else
    flash_read_page = flash_read_data;
    #endif
    flash_read_page(FLASH_ADDR, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != 0xff) {
            err_status.erase_err = 1;
            while (1)
                ;
        }
    }
    check_status.erase_check = 1;

    #if !defined(MCU_CORE_TL523X)
    flash_read_page  = flash_dread;
    #else
    flash_read_page = flash_read_data;
    #endif
    flash_write_page = flash_page_program;
    flash_write_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    flash_read_page(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff);
    for (i = 0; i < FLASH_BUFF_LEN; i++) {
        if (Flash_Read_Buff[i] != Flash_Write_Buff[i]) {
            err_status.write_err = 1;
            while (1)
                ;
        }
    }
    check_status.write_check = 1;

    #if !(defined(MCU_CORE_TL523X) || defined(MCU_CORE_TL781X))
    if (quad_support) {
        flash_read_page  = flash_4read;
        flash_write_page = flash_quad_page_program;

        flash_write_page(FLASH_ADDR + 0x80 + FLASH_BUFF_LEN, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
        flash_read_page(FLASH_ADDR + 0x80 + FLASH_BUFF_LEN, FLASH_BUFF_LEN, (unsigned char *)Flash_Read_Buff2);
        for (i = 0; i < FLASH_BUFF_LEN; i++) {
            if (Flash_Read_Buff2[i] != Flash_Write_Buff[i]) {
                err_status.writex4_err = 1;
                while (1)
                    ;
            }
        }
    }
    #endif

    #if defined(MCU_CORE_B91)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID182085:
        flash_mid182085_test();
        break;
    case MID14345E:
        flash_mid14345e_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_B92)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID1660C8:
        flash_mid1660c8_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL7518)
    switch (g_flash_mid) {
    case MID166085:
        flash_mid166085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL781X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL751X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID176085:
        flash_mid176085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL321X)
    switch (g_flash_mid) {
    case MID1151CD:
        flash_mid1151cd_test();
        break;
    case MID1271CD:
        flash_mid1271cd_test();
        break;
    case MID124585:
        flash_mid124585_test();
        break;
    case MID1260B3:
        flash_mid1260b3_test();
        break;
    case MID146085:
        flash_mid146085_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID136085:
        flash_mid136085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL322X)
    switch(g_flash_handler[SLAVE_N].mid)
    {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL522X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID176085:
        flash_mid176085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL323X)
    switch (g_flash_mid) {
    case MID136085:
        flash_mid136085_test();
        break;
    case MID146085:
        flash_mid146085_test();
        break;
    case MID1471CD:
        flash_mid1471cd_test();
        break;
    case MID1571CD:
        flash_mid1571cd_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID1660CD:
        flash_mid1660cd_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL521X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID1460C8:
        flash_mid1460c8_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID1560C8:
        flash_mid1560c8_test();
        break;
    case MID1660CD:
        flash_mid1660cd_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL523X)
    switch (g_flash_mid) {
    case MID114485:
        flash_mid114485_test();
        break;
    case MID1151CD:
        flash_mid1151cd_test();
        break;
    case MID1371CD:
        flash_mid1371cd_test();
        break;
    case MID1471CD:
        flash_mid1471cd_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL711X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID176085:
        flash_mid176085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL753X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID1660CD:
        flash_mid1660cd_test();
        break;
    case MID176085:
        flash_mid176085_test();
        break;
    case MID174120:
        flash_mid174120_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    case MID156085:
        flash_mid156085_test();
        break;
    case MID166085:
        flash_mid166085_test();
        break;
    case MID176085:
        flash_mid176085_test();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL325X)
    switch (g_flash_mid) {
    case MID146085:
        flash_mid146085_test();
        break;
    default:
        break;
    }
    #endif

    #if !(defined(MCU_CORE_B91) || defined(MCU_CORE_TL523X))
    flash_erase_sector(FLASH_ADDR);
    flash_write_page_encrypt(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    unsigned char check_result = flash_read_page_decrypt_check(FLASH_ADDR + 0x80, FLASH_BUFF_LEN, (unsigned char *)Flash_Write_Buff);
    if (check_result == 0) {
        check_status.read_decrypt_check = 1;
    } else {
        err_status.read_decrypt_check_err = 1;
    }
    #endif

    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X) || defined(MCU_CORE_TL523X)
    check_status.umid_check = flash_read_mid_uid_with_check((unsigned int *)(&(g_flash_mid)), uid);
    #elif defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL781X) \
       || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)|| defined(MCU_CORE_TL325X)
    check_status.umid_check = flash_read_mid_uid_with_check_with_device_num(SLAVE_N, (unsigned int *)(&(g_flash_mid)), uid);
    #endif
    err_status.uid_err = (!check_status.umid_check);
    if (flash_get_vendor(g_flash_mid)) {
        check_status.flash_vendor_add_check = 1;
    }
    else {
        err_status.flash_vendor_add_err = 1;
    }


    for (i = 0; i < FLASH_CAP_CNT; i++) {
        if (flash_get_capacity(g_flash_mid) == flash_support_capacity[i]) {
            check_status.flash_capacity_add_check = 1;
            break;
        }
    }
    if (check_status.flash_capacity_add_check != 1) {
        err_status.flash_capacity_add_err = 1;
    }
    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
    if (hal_flash_lock() == 1) {
        check_status.flash_lock_init_add_check = 1;
    } else {
        err_status.flash_lock_init_add_err = 1;
    }
    if (hal_flash_unlock() == 1) {
        check_status.flash_unlock_init_add_check = 1;
    } else {
        err_status.flash_unlock_init_add_err = 1;
    }
    #elif defined(MCU_CORE_TL7518) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL322X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_TL751X) || defined(MCU_CORE_TL711X) || defined(MCU_CORE_TL753X) || defined(MCU_CORE_TL781X) \
       || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)|| defined(MCU_CORE_TL325X)
    if (hal_flash_lock_with_device_num(SLAVE_N)) {
        check_status.flash_lock_init_add_check = 1;
    } else {
        err_status.flash_lock_init_add_err = 1;
    }
    if (hal_flash_unlock_with_device_num(SLAVE_N)) {
        check_status.flash_unlock_init_add_check = 1;
    } else {
        err_status.flash_unlock_init_add_err = 1;
    }
    #endif

//    gpio_set_high_level(LED1);
    //Since the bin code is protected in platform_init, FLASH_ADDR may be in the protected area,
    //and it is necessary to unprotect the address when erasing it
    //(the principle of bin code protection is that it is generally not recommended to put the data area in the protected area).
    //restore it to firmware protection.
    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X) || defined(MCU_CORE_TL523X)
    hal_flash_lock();
    #else
    hal_flash_lock_with_device_num(SLAVE_N);
    #endif
}
#endif

#if (FLASH_FUNCTION_MODE == FLASH_QE_ENABLE)
void user_init(void)
{
    #if defined(MCU_CORE_B91) || defined(MCU_CORE_B92) || defined(MCU_CORE_TL321X) || defined(MCU_CORE_TL323X) || defined(MCU_CORE_TL521X)
    g_flash_mid = flash_read_mid();
    #elif defined(MCU_CORE_TL751X) || defined(MCU_CORE_B931) || defined(MCU_CORE_TL721X) || defined(MCU_CORE_TL522X) || defined(MCU_CORE_W92) || defined(MCU_CORE_TL753X) \
       || defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
    g_flash_mid = flash_read_mid_with_device_num(SLAVE_N);
    #endif

    gpio_function_en(LED1);
    gpio_output_en(LED1);

    delay_ms(1000);

    #if defined(MCU_CORE_B91)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085(0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085();
        break;
    case MID156085:
        flash_write_status_mid156085(0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085();
        break;
    case MID166085:
        flash_write_status_mid166085(0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085();
        break;
    case MID182085:
        flash_write_status_mid182085(0x200, FLASH_WRITE_STATUS_QE_MID182085);
        g_qe_status = flash_read_status_mid182085();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_B92)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085(0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085();
        break;
    case MID156085:
        flash_write_status_mid156085(0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085();
        break;
    case MID166085:
        flash_write_status_mid166085(0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085();
        break;
    case MID1560C8:
        flash_write_status_mid1560c8(0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8();
        break;
    case MID1460C8:
        flash_write_status_mid1460c8(0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8();
        break;
    case MID1660C8:
        flash_write_status_mid1660c8(0x200, FLASH_WRITE_STATUS_QE_MID1660C8);
        g_qe_status = flash_read_status_mid1660c8();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL7518)
    switch (g_flash_mid) {
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL721X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID156085:
        flash_write_status_mid156085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085_with_device_num(SLAVE_N);
        break;
    case MID1460C8:
        flash_write_status_mid1460c8_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
        break;
    case MID1560C8:
        flash_write_status_mid1560c8_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL751X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    case MID176085:
        flash_write_status_mid176085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID176085);
        g_qe_status = flash_read_status_mid176085_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL321X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085(0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085();
        break;
    case MID1460C8:
        flash_write_status_mid1460c8(0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8();
        break;
    case MID136085:
        flash_write_status_mid136085(0x200, FLASH_WRITE_STATUS_QE_MID136085);
        g_qe_status = flash_read_status_mid136085();
        break;
    case MID156085:
        flash_write_status_mid156085(0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085();
        break;
    case MID1560C8:
        flash_write_status_mid1560c8(0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8();
        break;
    case MID166085:
        flash_write_status_mid166085(0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085();
        break;
    default:
        break;
    }
    #elif  defined(MCU_CORE_TL322X)
    switch(g_flash_handler[SLAVE_N].mid)
    {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID156085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085_with_device_num(SLAVE_N);
        break;
    case MID1460C8:
        flash_write_status_mid1460c8_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8_with_device_num(SLAVE_N);
        break;
    case MID1560C8:
        flash_write_status_mid1560c8_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8_with_device_num(SLAVE_N);
        break;
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL522X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID156085:
        flash_write_status_mid156085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085_with_device_num(SLAVE_N);
        break;
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    case MID176085:
        flash_write_status_mid176085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID176085);
        g_qe_status = flash_read_status_mid176085_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL323X)
    switch (g_flash_mid) {
    case MID136085:
        flash_write_status_mid136085(0x200, FLASH_WRITE_STATUS_QE_MID136085);
        g_qe_status = flash_read_status_mid136085();
        break;
    case MID146085:
        flash_write_status_mid146085(0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085();
        break;
    case MID1471CD:
        flash_write_status_mid1471cd(0x200, FLASH_WRITE_STATUS_QE_MID1471CD);
        g_qe_status = flash_read_status_mid1471cd();
        break;
    case MID1571CD:
        flash_write_status_mid1571cd(0x200, FLASH_WRITE_STATUS_QE_MID1571CD);
        g_qe_status = flash_read_status_mid1571cd();
        break;
    case MID1460C8:
        flash_write_status_mid1460c8(0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8();
        break;
    case MID156085:
        flash_write_status_mid156085(0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085();
        break;
    case MID1560C8:
        flash_write_status_mid1560c8(0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8();
        break;
    case MID166085:
        flash_write_status_mid166085(0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085();
        break;
    case MID1660CD:
        flash_write_status_mid1660cd(0x200, FLASH_WRITE_STATUS_QE_MID1660CD);
        g_qe_status = flash_read_status_mid1660cd();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL521X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085(0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085();
        break;
    case MID1460C8:
        flash_write_status_mid1460c8(0x200, FLASH_WRITE_STATUS_QE_MID1460C8);
        g_qe_status = flash_read_status_mid1460c8();
        break;
    case MID156085:
        flash_write_status_mid156085(0x200, FLASH_WRITE_STATUS_QE_MID156085);
        g_qe_status = flash_read_status_mid156085();
        break;
    case MID1560C8:
        flash_write_status_mid1560c8(0x200, FLASH_WRITE_STATUS_QE_MID1560C8);
        g_qe_status = flash_read_status_mid1560c8();
        break;
    case MID1660CD:
        flash_write_status_mid1660cd(0x200, FLASH_WRITE_STATUS_QE_MID1660CD);
        g_qe_status = flash_read_status_mid1660cd();
        break;
    default:
        break;
    }
    #elif defined(MCU_CORE_TL753X)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    case MID1660CD:
        flash_write_status_mid1660cd_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID1660CD);
        g_qe_status = flash_read_status_mid1660cd_with_device_num(SLAVE_N);
        break;
    case MID176085:
        flash_write_status_mid176085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID176085);
        g_qe_status = flash_read_status_mid176085_with_device_num(SLAVE_N);
        break;
    case MID174120:
        flash_write_status_mid174120_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID174120);
        g_qe_status = flash_read_status_mid174120_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }

    #elif defined(MCU_CORE_TL652X) || defined(MCU_CORE_TL652XT)
    switch (g_flash_mid) {
    case MID146085:
        flash_write_status_mid146085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID146085);
        g_qe_status = flash_read_status_mid146085_with_device_num(SLAVE_N);
        break;
    case MID166085:
        flash_write_status_mid166085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID166085);
        g_qe_status = flash_read_status_mid166085_with_device_num(SLAVE_N);
        break;
    case MID176085:
        flash_write_status_mid176085_with_device_num(SLAVE_N, 0x200, FLASH_WRITE_STATUS_QE_MID176085);
        g_qe_status = flash_read_status_mid176085_with_device_num(SLAVE_N);
        break;
    default:
        break;
    }
    #endif

    if (g_qe_status & BIT(9)) {
        while (1) {
            delay_ms(500);
            gpio_toggle(LED1);
        }
    } else {
        gpio_toggle(LED1);
        while (1) {
        }
    }
}
#endif

#elif(FLASH_DEMO_MODE ==  FLASH_LPC_PROTECT_MODE)
void user_init(void)
{
#if defined(MCU_CORE_TL321X)
    /**
    ===============================================================================
                        ##### power-down flash protection #####
    ===============================================================================
    -# Flash power-off protection solution is as follows:
    The LPC continuously monitors the voltage of PBx (PBx voltage is configured as high-level output in software).
    If during chip power-off the LPC detects PBx voltage drops below 2.0V, it triggers an LPC interrupt,
    in the LPC interrupt, MSPI is reset(​​holds MSPI in reset state), all clocks are reduced to 24MHz,
    and finally the MCU is reset(​​holds MCU in reset state),ensuring flash data won't be modified during power-off.

    -# The default hardware for lpc detection is PB4, you can select one of PB1-7
    according to the actual application.Once selected, this gpio cannot be used for other functions.

    -# lpc_flash_prot_config() and core_interrupt_enable() should be called as early as possible
    to activate flash power-down protection and core_interrupt_enable() needs to be added by yourself
    in the application.This maximizes the duration of flash protection.
    ===============================================================================
    */
    lpc_flash_prot_config(LPC_INPUT_PB4);
    core_interrupt_enable();
#endif
}

/* The suspend test needs both the demo mode and the driver feature switch. */
#elif (defined(MCU_CORE_TL322X) && (FLASH_DEMO_MODE == FLASH_SUSPEND_TEST_MODE) && FLASH_ERASE_SUSPEND_ENABLE)

#include "error_handler/error_handler.h"

#define FLASH_TEST_ADDR    0xa0000

unsigned char flash_write_test_sus[4096] =
{
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f,
    0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
    0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf,
    0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
    0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
    0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee, 0xef,
    0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
};
unsigned char flash_read_test_sus[4096] = {0};
unsigned char flash_read_test_sus_buf2[256] = {0};

volatile unsigned char erase_fail = 0;
volatile unsigned char erase_pass = 0;
volatile unsigned char write_fail = 0;
volatile unsigned char write_pass = 0;
volatile unsigned char irq_cnt = 0;
volatile unsigned char suspend_cnt = 0;
volatile unsigned char resume_cnt = 0;
volatile unsigned char suspend_phase = 0;        /* suspend/resume test phase state machine */
volatile unsigned char suspend_owned = 0;        /* 1: this ISR path suspended the erase and owes a resume */
volatile unsigned char suspend_timeout = 0;      /* 1: SUS1 was not reported, XIP stays off */
volatile unsigned char suspend_abort = 0;        /* 1: the erase is no longer suspendable, test aborted */
volatile unsigned char read_in_suspend_fail = 0;  /* 1: read-back mismatch while suspended */
volatile unsigned char suspend_reject_ok = 0;    /* 1: suspend while suspended correctly rejected */
volatile unsigned char suspend_no_erase_ok = 0;   /* 1: suspend without erase correctly rejected */

/**
 * @brief   Clean up an erase suspended by the previous run (MCU reset, flash still powered).
 * @note    The whole function is RAM code: the recovery keeps XIP disabled until the erase ends.
 *          Call it once, after the system clock is configured and before any other flash access.
 */
_attribute_ram_code_sec_noinline_ void flash_recover_suspended_erase(mspi_slave_device_num_e device_num)
{
    /* retry_times = 2: send the resume command up to two more times if it times out */
    if (flash_check_suspend_and_recover(device_num, 2) != DRV_API_SUCCESS) {
        /* XIP stays off here, the caller (flash code) can not run: reboot from RAM and never return. */
        drv_timeout_handler(DRV_API_ERROR_TIMEOUT_FLASH);
    }
}

void user_init(void)
{
    /* First flash access: clean up a suspended erase left by the previous run. */
    flash_recover_suspended_erase(SLAVE0);

    gpio_function_en(LED1);
    gpio_output_en(LED1);
    gpio_input_dis(LED1);

    /**
     * Set the interrupt priority of TIMER 0 to the highest IRQ_PRI_LEV3, the interrupt priority of flash to IRQ_PRI_LEV2,
     * timer0 can interrupt flash operation
     */
    flash_plic_preempt_config(1,IRQ_PRI_LEV2);
    plic_set_priority(IRQ_TIMER0,IRQ_PRI_LEV3);
    plic_preempt_feature_en(CORE_PREEMPT_PRI_MODE0);//enable preemptive priority interrupt feature.

    plic_interrupt_enable(IRQ_TIMER0);
    core_interrupt_enable();

    /*
     * Case: suspend must fail when no erase is in process.
     */
    if (flash_erase_suspend(SLAVE0) != DRV_API_SUCCESS)
    {
        suspend_no_erase_ok = 1;
    }

    timer_set_init_tick(TIMER0, 0);
    timer_set_cap_tick(TIMER0, 2 * sys_clk.pclk * 1000); //2ms
    timer_set_mode(TIMER0, TIMER_MODE_SYSCLK);
    timer_set_irq_mask(FLD_TMR0_MODE_IRQ);

    /*
     * Attention: Replace the interface according to the actual flash model, otherwise the erasing will not be successful.
     */
    flash_unlock_mid1560c8_with_device_num(SLAVE0);

    flash_write_page(FLASH_TEST_ADDR, 4096, (unsigned char *)flash_write_test_sus);

    flash_erase_sector(FLASH_TEST_ADDR+4096);
    /* Known data in another sector, it is read back while the erase of FLASH_TEST_ADDR is suspended. */
    flash_write_page(FLASH_TEST_ADDR+4096, 256, (unsigned char *)flash_write_test_sus);

    timer_start(TIMER0);

    flash_erase_sector(FLASH_TEST_ADDR);//To test the erase suspend and erase resume functions, timer interrupts flash erase during erase

    /* The erase has returned, so XIP is on again and flash-resident code may run. The timer is
     * stopped here instead of in the handler, because after a resume XIP is off until the erase
     * finishes and timer_stop() does not run from RAM. */
    timer_stop(TIMER0);

    //Attention: erase suspend and erase resume function test ends, and need to make sure that flash reading cannot be interrupted.
    flash_read_page(FLASH_TEST_ADDR, 4096, (unsigned char *)flash_read_test_sus);
    for (int j = 0; j < 4096; j++) {
        if (flash_read_test_sus[j] != 0xff) {
            erase_fail = 1;
            while(1);
        }
    }
    erase_pass = 1;

    flash_read_page(FLASH_TEST_ADDR+4096, 256, (unsigned char *)flash_read_test_sus_buf2);
    for (int k = 0; k < 256; k++) {
        if (flash_read_test_sus_buf2[k] != flash_write_test_sus[k]) {
            write_fail = 1;
            while(1);
        }
    }
    write_pass = 1;
}


#endif

#if defined(MCU_CORE_TL322X)
/**
   @note  Example of overriding the weak flash_timeout_handler() declared in flash.h.

    - The driver default keeps polling until the device finishes, the watchdog resets the chip if it
      never does. This example resets immediately on a bus error instead, because the command may
      never have reached the device.
    - It runs from RAM with XIP disabled, it must not call any API whose code is in flash.
    - g_flash_timeout_info keeps cmd/addr/mspi_error/recovered in the retention area, it can be read
      at boot to find out why the last run reset.
 **/
_attribute_data_retention_sec_ unsigned char g_flash_timeout_cnt = 0;

_attribute_ram_code_sec_optimize_o2_noinline_
flash_timeout_action_e flash_timeout_handler(unsigned int cmd, unsigned long addr, unsigned char mspi_error)
{
    (void)cmd;
    (void)addr;

    g_flash_timeout_cnt++;

    if (mspi_error) {
        return FLASH_TIMEOUT_RECOVER_RESET;
    }
    return FLASH_TIMEOUT_RECOVER_WAIT;
}
#endif

void main_loop(void)
{
    delay_ms(500);
    gpio_toggle(LED1);
}

#if(FLASH_DEMO_MODE ==  FLASH_LPC_PROTECT_MODE)
#if defined(MCU_CORE_TL321X)
_attribute_ram_code_sec_ void pm_level_irq_handler(void)
{
    pm_wakeup_status_e pm_wakeup_status = pm_get_wakeup_src();
    if (pm_wakeup_status & FLD_WAKEUP_STATUS_COMPARATOR) {
        mspi_reset_hold();
        RC_24M_CCLK_24M_HCLK_24M_PCLK_24M_MSPI_24M;
        sys_mcu_reset_hold();
    }
        pm_clr_irq_status(pm_wakeup_status);

}
PLIC_ISR_REGISTER(pm_level_irq_handler, IRQ_PM_LVL)
#endif

#elif (defined(MCU_CORE_TL322X) && (FLASH_DEMO_MODE == FLASH_SUSPEND_TEST_MODE) && FLASH_ERASE_SUSPEND_ENABLE)
/*
 * Suspend/resume test phases (one timer tick per phase step, 2ms period):
 *  phase 0: paired suspend -> short work -> resume, repeated 3 times.
 *  phase 1: suspend -> read another sector while suspended -> a second suspend
 *           must be rejected -> stay suspended, do NOT resume here.
 *  phase 2: the erase has been suspended for more than one timer period (>2ms).
 *           Resume now: this exercises the case where WIP reads 0 during a long
 *           suspend and the erase is still not finished.
 *
 * The handler follows the template in flash.h: only DRV_API_SUCCESS owns the resume,
 * DRV_API_FAILURE reads only, DRV_API_TIMEOUT touches nothing. suspend_owned carries
 * the ownership from one interrupt to the next, a local variable can not.
 *
 * XIP is off again from the resume until the erase finishes, so no flash-resident
 * function runs in this handler after the resume: the timer is stopped in user_init.
 *
 * Note: this test needs FLASH_ERASE_SUSPEND_ENABLE=1 in the project preprocessor options, and the flash
 * driver must be rebuilt with the same value, otherwise the suspend/resume API is compiled out.
 */
_attribute_ram_code_sec_ void timer0_irq_handler(void)
{
    drv_api_status_e st;

    if (timer_get_irq_status(FLD_TMR0_MODE_IRQ))
    {
        timer_clr_irq_status(FLD_TMR0_MODE_IRQ); //clear irq status

        if (suspend_phase == 0)
        {
            /* Phase 0: paired suspend -> work -> resume.
             * The 2ms tick period is far above the 100us that must elapse between the
             * previous resume and this suspend. */
            st = flash_erase_suspend(SLAVE0);

            if (st == DRV_API_TIMEOUT)
            {
                suspend_timeout = 1;        /* XIP is off: do not touch flash, retry next tick */
                return;
            }
            if (st == DRV_API_FAILURE)
            {
                return;                     /* not our suspend: read only, never resume */
            }
            if (st == DRV_API_ALREADY_DONE)
            {
                suspend_abort = 1;          /* erase finished before suspend: nothing to resume */
                return;
            }

            suspend_cnt++;

            /* XIP is on here, so flash-resident code may run in the suspended window. */
            for(int i=0; i<10; i++)
            {
                gpio_toggle(LED1);
                delay_us(100);
            }
            irq_cnt++;

            if (flash_erase_resume(SLAVE0) == DRV_API_SUCCESS)
            {
                resume_cnt++;
            }

            if(irq_cnt == 3)
            {
                suspend_phase = 1;
            }
        }
        else if (suspend_phase == 1)
        {
            /* Phase 1: suspend, read another sector, verify a second suspend is
             * rejected, then keep the erase suspended until the next timer interrupt.
             * Only a successful suspend sets suspend_owned, so only this path resumes. */
            st = flash_erase_suspend(SLAVE0);

            if (st == DRV_API_TIMEOUT)
            {
                suspend_timeout = 1;        /* XIP is off: do not touch flash */
                return;
            }
            if (st != DRV_API_SUCCESS)
            {
                /* The erase is no longer suspendable, the remaining steps can not run. */
                suspend_abort = 1;
                suspend_phase = 2;
                return;
            }

            suspend_cnt++;
            suspend_owned = 1;

            /* Read another sector while suspended and verify the content. */
            flash_read_page(FLASH_TEST_ADDR+4096, 256, (unsigned char *)flash_read_test_sus_buf2);
            for (int m = 0; m < 256; m++)
            {
                if (flash_read_test_sus_buf2[m] != flash_write_test_sus[m])
                {
                    read_in_suspend_fail = 1;
                }
            }

            /* Suspending while already suspended must fail. */
            if (flash_erase_suspend(SLAVE0) != DRV_API_SUCCESS)
            {
                suspend_reject_ok = 1;
            }

            /* Do NOT resume here: the erase stays suspended across timer ticks. */
            suspend_phase = 2;
        }
        else
        {
            /* Phase 2: resume after a long suspend (>2ms). Resume only if this path owns the
             * suspend, a blind resume would turn XIP off under the feet of the owner.
             * After the resume XIP is off again, so nothing that lives in flash may run here;
             * a timeout keeps the ownership and the next tick retries. */
            if (suspend_owned)
            {
                if (flash_erase_resume(SLAVE0) == DRV_API_SUCCESS)
                {
                    resume_cnt++;
                    suspend_owned = 0;
                }
            }
        }
    }
}
PLIC_ISR_REGISTER(timer0_irq_handler, IRQ_TIMER0)
#endif
