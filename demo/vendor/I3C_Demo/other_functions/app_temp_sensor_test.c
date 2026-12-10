/********************************************************************************************************
 * @file    app_temp_sensor_test.c
 *
 * @brief   This is the source file for Telink RISC-V MCU
 *
 * @author  Driver Group
 * @date    2025
 *
 * @par     Copyright (c) 2025, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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

#if(I3C_MODE    ==       TMEP_SENSOR_TEST)
/**
* When using I3C to connect to the corresponding slave device, make sure the chip's
* I3C IO voltage level matches the slave device's IO voltage level.
* The IO level of danio's PC0/1/2/3 is 3.3V.
* The IO level of danio's PC4/5/6/7 is configured via the chip's VDD-I3C pin,
* selectable between 1.0V and 1.8V.
*/
//#define I3C_SLAVE_TMP_139 //1.0V
#define I3C_SLAVE_P3T1750DP //1.8V OR 3.3V

i3c_master_config_t g_master_config;
i3c_master_transfer_t g_master_transfer;
#define EXAMPLE_I2C_BAUDRATE        1000000
#define EXAMPLE_I3C_PP_BAUDRATE     12000000
#define EXAMPLE_I3C_OD_BAUDRATE     1000000

unsigned char g_address_list[8] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37};
volatile i3c_common_return_status_e result = I3C_STATUS_SUCCESS;
unsigned char g_master_txbuff[16] = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
unsigned char g_master_rxBuff[16];

volatile unsigned char g_is_ibi_master_req_flag=0;
volatile unsigned char g_ibi_master_req_flag_is_ack=0;
volatile unsigned char g_ibi_master_req_address =0;
volatile unsigned char g_is_ibi_hotjoin_flag =0;
volatile unsigned char g_ibi_hotjoin_is_ack=0;
volatile unsigned char g_ibi_hotjoin_address=0;
volatile unsigned char g_is_ibi_normal_flag=0;
volatile unsigned char g_ibi_normal_is_ack=0;
volatile unsigned char g_ibi_normal_address=0;
volatile unsigned char g_ibiwon_has_data =0;
volatile unsigned char g_ibi_buff[8];
volatile unsigned char g_ibi_buff_size =0;
volatile unsigned char master_init_flag=0;

i3c_register_ibi_addr_t ibi_addr_register={
        .address = {0},
        .ibi_has_payload = 0,
};
volatile unsigned char alg_0x7d_read1 = 0;
volatile unsigned char alg_0x7d_read2 = 0;
volatile unsigned int g_i3c_count = 0;
volatile unsigned int g_i3c_result = 0;
void user_init(void)
{
    alg_0x7d_read1 = analog_read_reg8(0x7d);
    analog_write_reg8(0x7d,0x80);
    alg_0x7d_read2 = analog_read_reg8(0x7d);

    gpio_function_en((gpio_pin_e)GPIO_FC_PB1);
    gpio_output_en((gpio_pin_e)GPIO_FC_PB1);
    gpio_input_dis((gpio_pin_e)GPIO_FC_PB1);
    gpio_set_high_level((gpio_pin_e)GPIO_FC_PB1);

    gpio_function_en((gpio_pin_e)GPIO_FC_PB2);
    gpio_output_dis((gpio_pin_e)GPIO_FC_PB2);
    gpio_input_en((gpio_pin_e)GPIO_FC_PB2);
    gpio_set_digital_pulldown((gpio_pin_e)GPIO_FC_PB2);

    gpio_function_en(GPIO_FC_PC0);
    gpio_function_en(GPIO_FC_PC1);
    gpio_function_en(GPIO_FC_PC2);
    gpio_function_en(GPIO_FC_PC3);
    gpio_function_en(GPIO_FC_PC4);
    gpio_function_en(GPIO_FC_PC5);
    gpio_function_en(GPIO_FC_PC6);
    gpio_function_en(GPIO_FC_PC7);

#if 1
#if(I3C_CHN == 0)
    i3c_master_set_pin(I3C_CHN,GPIO_FC_PC1,GPIO_FC_PC0,GPIO_NONE_PIN);
#else
    i3c_master_set_pin(I3C_CHN,GPIO_FC_PC3,GPIO_FC_PC2,GPIO_NONE_PIN);
#endif
#else
    i3c_master_set_pin(I3C_CHN,I3C_GPIO_SDA_PIN,I3C_GPIO_SCL_PIN,GPIO_NONE_PIN);
#endif
    g_master_config.master_en                      = I3C_MASTER_ON;
    g_master_config.timeout_dis                    = 1;
    g_master_config.baudrate_hz.i2c_baud           = EXAMPLE_I2C_BAUDRATE;
    g_master_config.baudrate_hz.i3c_pushpull_baud  = EXAMPLE_I3C_PP_BAUDRATE;
    g_master_config.baudrate_hz.i3c_opendrain_baud = EXAMPLE_I3C_OD_BAUDRATE;
    g_master_config.opendrain_stop_en              = false;
#if defined(MCU_CORE_TL322X)
    g_master_config.clk_src.clk_src                = CLK_XTAL_24M;
    g_master_config.clk_src.clk_src_div            = 4;
#elif defined(MCU_CORE_TL521X)
    g_master_config.clk_src.clk_src                = CLK_XTAL_24M;
    g_master_config.clk_src.clk_src_div            = 4;
#elif defined(MCU_CORE_TL753X)
    g_master_config.clk_src.clk_src                = CLK_XTAL_24M;
    g_master_config.clk_src.clk_src_div            = 4;
#elif defined(MCU_CORE_TL781X)
    g_master_config.clk_src.clk_src_div            = 1;
#endif
    master_init_flag = i3c_master_init(I3C_CHN,&g_master_config);

    i3c_master_set_irq_mask(I3C_CHN,I3C_MASTER_SLAVESTART_FLAG|I3C_MASTER_ARBITRATIONWON_FLAG|I3C_MASTER_COMPLETE_FLAG|I3C_MASTER_SLAVE2MASTER_FLAG);
    i3c_master_set_watermarks(I3C_CHN, I3C_TX_TRIGGER_UNTIL_ONE_LESS_THAN_FULL, I3C_RX_TRIGGER_ON_NOT_EMPTY);

#if !defined(MCU_CORE_TL781X)
    core_interrupt_enable();

#if (I3C_CHN  ==  0)
    plic_interrupt_enable(IRQ_I3C0);
#elif(I3C_CHN  ==  1)
    plic_interrupt_enable(IRQ_I3C1);
#endif
#elif defined(MCU_CORE_TL781X)
    clic_init();
#if (I3C_CHN  ==  0)
    clic_interrupt_enable(IRQ_I3C0);
#elif(I3C_CHN  ==  1)
    clic_interrupt_enable(IRQ_I3C1);
#endif
    core_interrupt_enable();
#endif
    while(1){
        if(gpio_get_level(GPIO_FC_PB2) == 1){
            break;
        }
    }
    g_i3c_count = 1;
#ifdef I3C_SLAVE_P3T1750DP
    result      = i3c_master_process_daa(I3C_CHN, g_address_list, 8);
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
#endif
#ifdef I3C_SLAVE_TMP_139
    //  SETAASA:format(0x29):re/start + 0x7e/w/ack + broadcast setaasa ccc + is_stop
    unsigned char setaasa[1] = {0x29};
    g_master_transfer.slave_address = 0x7E;
    g_master_transfer.data         = setaasa;
    g_master_transfer.data_size     = 1;
    g_master_transfer.bus_type      = I3C_TYPEI3CSDR;
    g_master_transfer.flags        = I3C_TRANSFER_DEFAULT_FLAG;
    g_master_transfer.ibi_response  = I3C_IBI_RESPACK_MANDATORY;
    g_master_transfer.direction = I3C_WRITE;
    result = i3c_master_write(I3C_CHN,&g_master_transfer);
    g_i3c_result = result;
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
    g_i3c_count = 2;

#endif

    i3c_master_register_ibi(I3C_CHN,&ibi_addr_register);
    g_i3c_count = 3;
}

/////////////////////////////////////////////////////////////////////
// main loop flow
/////////////////////////////////////////////////////////////////////
unsigned char g_temp_reg=0x31;
unsigned short g_temp_value=0;

void main_loop (void)
{
#ifdef I3C_SLAVE_P3T1750DP
    g_temp_reg = 0;
    g_i3c_count = 4;
    g_master_transfer.slave_address = g_address_list[0];
    g_master_transfer.data         = (unsigned char*)&g_temp_reg;
    g_master_transfer.data_size     = sizeof(g_temp_reg);
    g_master_transfer.bus_type      = I3C_TYPEI3CSDR;
    g_master_transfer.flags        = I3C_TRANSFER_NOSTOP_FLAG;
    g_master_transfer.ibi_response  = I3C_IBI_RESPACK_MANDATORY;
    g_master_transfer.direction     = I3C_WRITE;
    result = i3c_master_write(I3C_CHN,&g_master_transfer);
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
    g_i3c_count = 5;
    g_master_transfer.slave_address = g_address_list[0];
    g_master_transfer.data         = (unsigned char*)&g_temp_value;
    g_master_transfer.data_size     = sizeof(g_temp_value);
    g_master_transfer.bus_type      = I3C_TYPEI3CSDR;
    g_master_transfer.flags        = I3C_TRANSFER_DEFAULT_FLAG;
    g_master_transfer.ibi_response  = I3C_IBI_RESPACK_MANDATORY;
    g_master_transfer.direction     = I3C_READ;
    result = i3c_master_read(I3C_CHN,&g_master_transfer);
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
    g_i3c_count = 6;
    while(1){};
#endif

#ifdef I3C_SLAVE_TMP_139
    g_i3c_count = 4;
    //read temp
    g_master_transfer.slave_address = 0x17;
    g_master_transfer.data         = (unsigned char*)&g_temp_reg;
    g_master_transfer.data_size     = sizeof(g_temp_reg);
    g_master_transfer.bus_type      = I3C_TYPEI3CSDR;
    g_master_transfer.flags        = I3C_TRANSFER_NOSTOP_FLAG;
    g_master_transfer.ibi_response  = I3C_IBI_RESPACK_MANDATORY;
    g_master_transfer.direction     = I3C_WRITE;
    result = i3c_master_write(I3C_CHN,&g_master_transfer);
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
    g_i3c_count = 5;
    g_master_transfer.slave_address =0x17;
    g_master_transfer.data         = (unsigned char*)&g_temp_value;
    g_master_transfer.data_size     = sizeof(g_temp_value);
    g_master_transfer.bus_type      = I3C_TYPEI3CSDR;
    g_master_transfer.flags        = I3C_TRANSFER_DEFAULT_FLAG;
    g_master_transfer.ibi_response  = I3C_IBI_RESPACK_MANDATORY;
    g_master_transfer.direction     = I3C_READ;
    result = i3c_master_read(I3C_CHN,&g_master_transfer);
    if (result != I3C_STATUS_SUCCESS)
    {
        while(1);
    }
    g_i3c_count = 6;
    while(1){};
#endif
}


_attribute_ram_code_sec_ void i3c_irq_handler(void){
  unsigned int status_flags = i3c_master_get_irq_status(I3C_CHN);
  unsigned char rx_count =0;
  i3c_master_get_fifo_count(I3C_CHN,&rx_count,NULL);
  i3c_ibi_type_e ibi_type;
  /* handle ibi event*/
  if(status_flags &I3C_MASTER_ARBITRATIONWON_FLAG){
      i3c_master_clr_irq_status(I3C_CHN,I3C_MASTER_ARBITRATIONWON_FLAG);
      ibi_type= i3c_master_get_ibi_type(I3C_CHN);
      switch (ibi_type)
      {
            case I3C_IBI_NORMAL:
                g_ibi_normal_address = i3c_get_ibi_address(I3C_CHN);
                break;
            case I3C_IBI_HOTJOIN:
                g_ibi_hotjoin_address = i3c_get_ibi_address(I3C_CHN);
                break;
            case I3C_IBI_MASTERREQUEST:
                g_ibi_master_req_address = i3c_get_ibi_address(I3C_CHN);
                break;
            default:
                break;
      }
      unsigned int master_status = i3c_master_get_state(I3C_CHN);
      /* User could rewrite the logic to handle the IBI event need to do manual ACK/NACK */
      if(master_status == I3C_MASTER_STATE_IBIACK){
          /* In this example directly ack the IBI event need master to do manual operation */
          i3c_master_emit_ibi_response(I3C_CHN,I3C_IBI_RESPACK);
      }else{
          if((rx_count ==0) && (status_flags &I3C_MASTER_COMPLETE_FLAG)) {
            i3c_master_clr_irq_status(I3C_CHN,I3C_MASTER_COMPLETE_FLAG);
            switch (ibi_type)
            {
                case I3C_IBI_NORMAL:
                    i3c_master_emit_request(I3C_CHN, I3C_REQUEST_EMITSTOP);
                    g_is_ibi_normal_flag=1;
                    g_ibi_normal_is_ack = i3c_master_get_ibi_response(I3C_CHN);
                    break;
                case I3C_IBI_HOTJOIN:
                    i3c_master_emit_request(I3C_CHN, I3C_REQUEST_EMITSTOP);
                    g_is_ibi_hotjoin_flag=1;
                    g_ibi_hotjoin_is_ack = i3c_master_get_ibi_response(I3C_CHN);
                    break;
                case I3C_IBI_MASTERREQUEST:
                    i3c_master_emit_request(I3C_CHN, I3C_REQUEST_EMITSTOP);
                    g_is_ibi_master_req_flag=1;
                    g_ibi_master_req_flag_is_ack = i3c_master_get_ibi_response(I3C_CHN);
                    break;
                default:
                    break;
            }
          }else{
              g_ibiwon_has_data =1;
              i3c_master_set_irq_mask(I3C_CHN, I3C_MASTER_RXREADY_FLAG);
          }
      }
      return;
   }
   if ((status_flags & (unsigned int)I3C_MASTER_RXREADY_FLAG))
   {

         if (g_ibiwon_has_data)
         {
             while (rx_count != 0)
             {
                 g_ibi_buff[g_ibi_buff_size++] = reg_i3c_mrdatab_0(I3C_CHN);
                 rx_count--;
             }
         }

    }

     /* Emit broadcast address to get slave IBI event */
     if ( (status_flags & (unsigned int)I3C_MASTER_SLAVESTART_FLAG))
     {
         i3c_master_clr_irq_status(I3C_CHN,I3C_MASTER_SLAVESTART_FLAG);
         /* Emit start + 0x7E */
         i3c_master_emit_request(I3C_CHN, I3C_REQUEST_AUTOIBI);
         return;
     }

     if (g_ibiwon_has_data && (status_flags &I3C_MASTER_COMPLETE_FLAG))
     {
         i3c_master_clr_irq_status(I3C_CHN,I3C_MASTER_COMPLETE_FLAG);
         i3c_master_emit_request(I3C_CHN, I3C_REQUEST_EMITSTOP);
         g_is_ibi_normal_flag=1;
         g_ibi_normal_is_ack = i3c_master_get_ibi_response(I3C_CHN);
         g_ibiwon_has_data=0;
         g_ibi_buff_size=0;
         i3c_master_clr_irq_mask(I3C_CHN,I3C_MASTER_RXREADY_FLAG);
     }
}

#if !defined(MCU_CORE_TL781X)

#if (I3C_CHN  ==  I3C0)
PLIC_ISR_REGISTER(i3c_irq_handler, IRQ_I3C0)
#elif(I3C_CHN  ==  I3C1)
PLIC_ISR_REGISTER(i3c_irq_handler, IRQ_I3C1)
#endif

#elif defined(MCU_CORE_TL781X)
#if (I3C_CHN  ==  0)
CLIC_ISR_REGISTER(i3c_irq_handler, IRQ_I3C0)
#elif (I3C_CHN  ==  1)
CLIC_ISR_REGISTER(i3c_irq_handler, IRQ_I3C1)
#endif
#endif
#endif












