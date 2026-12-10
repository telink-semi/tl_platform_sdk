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
// #include "app_config.h"
// #include "rpa_reg.h"
// #include "app_config/rf_app_config.h"
#include "common.h"

#if defined(MCU_CORE_TL652X) && (RF_MODE == TEST_RPA_PAESE)

#define RPA_GENERATE 0
#define RPA_PAESE 1

#define RPA_MODE RPA_GENERATE

const unsigned char rpa_key_buff[] = {
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
    0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x2e,0x2f,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x4b,0x4c,0x4d,0x4e,0x4f,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x5b,0x5c,0x5d,0x5e,0x5f,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x6b,0x6c,0x6d,0x6e,0x6f,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x7b,0x7c,0x7d,0x7e,0x7f,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x8b,0x8c,0x8d,0x8e,0x8f,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0x9b,0x9c,0x9d,0x9e,0x9f,
    0xa0,0xa1,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xab,0xac,0xad,0xae,0xaf,
    0xb0,0xb1,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xbb,0xbc,0xbd,0xbe,0xbf,
    0xc0,0xc1,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xcb,0xcc,0xcd,0xce,0xcf,
    0xd0,0xd1,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xdb,0xdc,0xdd,0xde,0xdf,
    0xe0,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xeb,0xec,0xed,0xee,0xef,
    0xf0,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,0xfb,0xfc,0xfd,0xfe,0xff
};

const unsigned char prand[] = {0xbd, 0x90, 0x64};
volatile unsigned char rpa_key_index = 16 * 5; /* index of rpa_key_buff, the value range is (0~16*15) */
volatile unsigned int rpa_hash = 0;
volatile unsigned int match_n = 0xff;
volatile unsigned int rpa_tick = 0;

/* ---- Software reference variables (hardware vs software) ---- */
volatile unsigned int sw_rpa_hash_val = 0;   /* Software-computed RPA hash (24-bit), matches hardware */
volatile unsigned int sw_match_n   = 0xff;   /* Software matched IRK index */
volatile unsigned int rpa_cmp_ok   = 0;      /* 1 = hardware and software results agree */

/********************************************************************************************************
 * Pure software AES-128 (ECB, single block) -- only for verifying hardware RPASE results,
 * does not depend on the hardware engine or mbedtls.
 * BLE RPA algorithm (Core Spec Vol6 PartB 1.3.2.3):
 *   hash(24bit) = AES128(key = IRK, data = prand(3B) || 13B zeros)
 *   RPA(48bit)  = hash || prand
 *******************************************************************************************************/
static const unsigned char sw_aes_sbox[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const unsigned char sw_aes_rcon[11] = {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};

static unsigned char sw_xtime(unsigned char x)
{
    return (unsigned char)((x << 1) ^ (((x >> 7) & 1) * 0x1b));
}

/* AES-128 key expansion: 16B key -> 176B round keys */
static void sw_aes128_key_expand(const unsigned char key[16], unsigned char rk[176])
{
    unsigned char temp[4];
    int i, j;

    for (i = 0; i < 16; i++) {
        rk[i] = key[i];
    }

    for (i = 4; i < 44; i++) {
        for (j = 0; j < 4; j++) {
            temp[j] = rk[(i - 1) * 4 + j];
        }
        if (i % 4 == 0) {
            unsigned char t = temp[0];
            temp[0] = sw_aes_sbox[temp[1]] ^ sw_aes_rcon[i / 4];
            temp[1] = sw_aes_sbox[temp[2]];
            temp[2] = sw_aes_sbox[temp[3]];
            temp[3] = sw_aes_sbox[t];
        }
        for (j = 0; j < 4; j++) {
            rk[i * 4 + j] = rk[(i - 4) * 4 + j] ^ temp[j];
        }
    }
}

/* AES-128 ECB single-block encryption */
static void sw_aes128_encrypt_block(const unsigned char rk[176], const unsigned char in[16], unsigned char out[16])
{
    unsigned char s[16];
    int i, round;

    for (i = 0; i < 16; i++) {
        s[i] = in[i] ^ rk[i];   /* AddRoundKey(0) */
    }

    for (round = 1; round < 10; round++) {
        for (i = 0; i < 16; i++) {
            s[i] = sw_aes_sbox[s[i]];            /* SubBytes */
        }
        {   /* ShiftRows */
            unsigned char t;
            t = s[1];  s[1]  = s[5];  s[5]  = s[9];  s[9]  = s[13]; s[13] = t;
            t = s[2];  s[2]  = s[10]; s[10] = t;
            t = s[6];  s[6]  = s[14]; s[14] = t;
            t = s[15]; s[15] = s[11]; s[11] = s[7];  s[7]  = s[3];  s[3]  = t;
        }
        for (i = 0; i < 16; i += 4) {            /* MixColumns */
            unsigned char a0 = s[i], a1 = s[i + 1], a2 = s[i + 2], a3 = s[i + 3];
            unsigned char t  = a0 ^ a1 ^ a2 ^ a3;
            s[i]     = a0 ^ sw_xtime(a0 ^ a1) ^ t;
            s[i + 1] = a1 ^ sw_xtime(a1 ^ a2) ^ t;
            s[i + 2] = a2 ^ sw_xtime(a2 ^ a3) ^ t;
            s[i + 3] = a3 ^ sw_xtime(a3 ^ a0) ^ t;
        }
        for (i = 0; i < 16; i++) {
            s[i] ^= rk[round * 16 + i];          /* AddRoundKey */
        }
    }

    for (i = 0; i < 16; i++) {
        s[i] = sw_aes_sbox[s[i]];                /* Final round: SubBytes */
    }
    {   /* ShiftRows */
        unsigned char t;
        t = s[1];  s[1]  = s[5];  s[5]  = s[9];  s[9]  = s[13]; s[13] = t;
        t = s[2];  s[2]  = s[10]; s[10] = t;
        t = s[6];  s[6]  = s[14]; s[14] = t;
        t = s[15]; s[15] = s[11]; s[11] = s[7];  s[7]  = s[3];  s[3]  = t;
    }
    for (i = 0; i < 16; i++) {
        out[i] = s[i] ^ rk[160 + i];             /* Final round AddRoundKey */
    }
}

static void sw_aes128_encrypt(const unsigned char key[16], const unsigned char in[16], unsigned char out[16])
{
    unsigned char rk[176];
    sw_aes128_key_expand(key, rk);
    sw_aes128_encrypt_block(rk, in, out);
}

/* Software RPA hash -- convention verified against hardware/PC:
 *   key     = byte-reversed little-endian C IRK array (irk_c_arr[::-1])
 *   block   = 13 bytes of 0 || prand reversed at block tail (matches register value 0x6490bd)
 *   hash    = last 3 bytes (tail) of AES output */
static unsigned int sw_rpa_hash(const unsigned char irk_le[16], const unsigned char prand_in[3])
{
    unsigned char key[16];
    unsigned char in[16] = {0};
    unsigned char out[16];
    int i;

    for (i = 0; i < 16; i++) {
        key[i] = irk_le[15 - i];   /* little-endian C array -> big-endian key */
    }
    in[13] = prand_in[2];
    in[14] = prand_in[1];
    in[15] = prand_in[0];

    sw_aes128_encrypt(key, in, out);

    return ((unsigned int)out[13] << 16) | ((unsigned int)out[14] << 8) | (unsigned int)out[15];
}

_attribute_ram_code_sec_noinline_ void user_init(void)
{
    /*initialize LEDs*/
    gpio_function_en(LED1);
    gpio_output_en(LED1);
    gpio_input_dis(LED1);

    reg_embase_addr = (unsigned int)rpa_key_buff; //set the embase addr

#if (RPA_MODE == RPA_GENERATE)
    rpa_tick = stimer_get_tick();
    reg_aes_irk_ptr = rpa_key_index;

    for (unsigned int i = 0; i < 3; i++)
    {
        reg_aes_rpase_cnt |= (prand[i] & 0XFF) << (8 * (i));
    }
    reg_aes_rpase_cnt = reg_aes_rpase_cnt | FLD_AES_GEN_RES;
    reg_aes_rpase_cnt = reg_aes_rpase_cnt | FLD_AES_RPASE_EN;
    reg_aes_rpase_cnt = reg_aes_rpase_cnt | FLD_AES_RPASE_START;

    while ((reg_aes_hash_status & FLD_AES_RPASE_STA) != BIT(30))
        ;

    rpa_hash = reg_aes_hash_status & 0xFFFFFF;
    // reg_aes_hash_status = reg_aes_hash_status | FLD_AES_RPASE_STA_CLR;

    rpa_tick = stimer_get_tick() - rpa_tick;

    /* Software comparison: hardware uses IRK at reg_rpa_irk_ptr=16*4, i.e. IRK index 4 (0-based), same prand */
    sw_rpa_hash_val = sw_rpa_hash((const unsigned char *)&rpa_key_buff[rpa_key_index], prand);
    rpa_cmp_ok = (sw_rpa_hash_val == rpa_hash) ? 1 : 0;

#elif (RPA_MODE == RPA_PAESE)
    rpa_tick = stimer_get_tick();
    // unsigned char phash[] = {0xb3, 0x97, 0x34};// matched 1st IRK for match_n = 0
    unsigned char phash[] =  {0xfc, 0x33, 0xab};// matched 8th IRK for match_n = 7 
    // unsigned char phash[] = {0x4a, 0x38, 0x78}; // matched 16th IRK for match_n = 0xf 

    for (unsigned int i = 0; i < 3; i++)
    {
        reg_aes_rpase_cnt |= (prand[i] & 0XFF) << (8 * (i));
        reg_aes_hash_status |= (phash[i] & 0XFF) << (8 * (i));
    }

    reg_aes_rpase_cnt |= FLD_AES_IRK_NUM;
    reg_aes_rpase_cnt &= ~FLD_AES_GEN_RES;
    reg_aes_rpase_cnt |= FLD_AES_RPASE_EN;
    reg_aes_rpase_cnt |= FLD_AES_RPASE_START;

    while ((reg_aes_hash_status & FLD_AES_RPASE_STA) != BIT(30))
        ;

    if (reg_aes_hash_status & FLD_AES_HASH_MATCH)
        match_n = (reg_aes_hash_status & FLD_AES_IRK_CNT) >> 24;
    
    // reg_aes_hash_status = reg_aes_hash_status | FLD_AES_RPASE_STA_CLR;

    rpa_tick = stimer_get_tick() - rpa_tick;

    /* Software comparison: iterate the IRK list (256B = 16 IRKs), compute hash for each and
       compare with phash to verify the hardware match result */
    unsigned int ph = (unsigned int)phash[0] | ((unsigned int)phash[1] << 8) | ((unsigned int)phash[2] << 16);
    sw_match_n = 0xff;
    for (unsigned int i = 0; i < sizeof(rpa_key_buff) / 16; i++) {
        if (sw_rpa_hash((const unsigned char *)&rpa_key_buff[i * 16], prand) == ph) {
            sw_match_n = i;
            break;
        }
    }
    rpa_cmp_ok = (sw_match_n == match_n) ? 1 : 0;
#endif
}

void main_loop(void)
{
    while(1){
        gpio_toggle(LED1);
        delay_ms(500);
    }
}
#endif
