/********************************************************************************************************
 * @file    app.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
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
#include "common.h"

#if defined(MCU_CORE_TL523X)
spi_pin_config_t spi_pin_config = {
    .spi_csn_pin       = GPIO_FC_PC7,
    .spi_clk_pin       = GPIO_FC_PC6,
    .spi_mosi_io0_pin  = GPIO_FC_PC5,
    .spi_miso_io1_pin  = GPIO_FC_PC4,
 };
#endif

#define SPI_MODULE_SEL GSPI_MODULE

#if (SPI_DEVICE==SPI_MASTER_DEVICE)

#define DATA_BYTE_LEN 16
unsigned char spi_rx_buff[DATA_BYTE_LEN] __attribute__((aligned(4))) = {0x00};
#define SPI_B85M_READ_CMD  0x80
#define SPI_B85M_WRITE_CMD 0x00

typedef struct
{
    unsigned char address[3];
    unsigned char cmd;
    unsigned char data[DATA_BYTE_LEN];
} spi_b85m_slave_protocol_t;

spi_b85m_slave_protocol_t __attribute__((aligned(4))) spi_tx_buff = {
    .address = {0x84, 0x1c, 0x18},
    .cmd     = SPI_B85M_WRITE_CMD,
    .data    = {0xAA, 0x10, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xBB},
};
#endif

void user_init(void)
{
    delay_ms(50);
    //1.init the LED pin,for indication
    gpio_function_en(LED1);
    gpio_output_en(LED1);
    gpio_input_dis(LED1);
    gpio_set_high_level(LED1);                //LED On

    gpio_function_en(LED2);
    gpio_output_en(LED2);
    gpio_input_dis(LED2);
    gpio_set_low_level(LED2);                //LED Off

#if (SPI_DEVICE==SPI_MASTER_DEVICE)
    spi_master_init(SPI_MODULE_SEL,(unsigned char)(CLOCK_SYS_CLOCK_HZ/(2*500000)-1),SPI_MODE0);
#elif (SPI_DEVICE==SPI_SLAVE_DEVICE)
    spi_slave_init(SPI_MODULE_SEL, (unsigned char)(CLOCK_SYS_CLOCK_HZ/(2*500000)-1),SPI_MODE0);
    plic_interrupt_enable(IRQ_HOST_CMD_EN);
    core_interrupt_enable();
#endif

#if SHARE_MODE
    spi_set_3line_mode(SPI_MODULE_SEL);   //Connect the MASTER's DI and the slave's DI if you want to use this mode
#endif
    spi_set_pin(&spi_pin_config);
}
void main_loop (void)
{
    delay_ms(50);
    gpio_toggle(LED1);
#if (SPI_DEVICE==SPI_MASTER_DEVICE)
    spi_tx_buff.cmd = SPI_B85M_WRITE_CMD;
    spi_master_write(SPI_MODULE_SEL, (unsigned char *)&spi_tx_buff, sizeof(spi_tx_buff));
    spi_tx_buff.cmd = SPI_B85M_READ_CMD;
    //DATA_BYTE_LEN shouldn't set to 0. Write address and command first, then read.
    spi_master_write_read(SPI_MODULE_SEL, (unsigned char *)&spi_tx_buff, sizeof(spi_tx_buff.address) + sizeof(spi_tx_buff.cmd), (unsigned char *)spi_rx_buff, DATA_BYTE_LEN);
    for (unsigned char i = 0; i < DATA_BYTE_LEN; i++) {
        if (spi_tx_buff.data[i] != (spi_rx_buff[i])) {
            gpio_set_high_level(LED2); //LED on indicate data error
        }
    }
    spi_tx_buff.data[2]++;
#endif
}
