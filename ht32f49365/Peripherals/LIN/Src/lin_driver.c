#include "lin_driver.h"

#include "ht32f493x5.h"
#include "ht32f493x5_crm.h"
#include "ht32f493x5_misc.h"
#include "ht32f493x5_gpio.h"
#include "ht32f493x5_usart.h"

#include "ht32f493x5_clock.h"



#define LIN_MAX_DATA_LENGTH		8


//send break, synchronize field, protected ID, ID, data, checksum
//one master, 15 slaves
/*
*   ID
*       0-59 or 0x00-0x3B       signals : unconditional / event triggered / sporadic
*       60-61 or 0x3C-0x3D      diagnostic
*       62 or 0x3E              user defined frame - any type of information
*       63 or 0x3F              reserved frame - not be used in LIN2.x
*           size : id
*               2 bytes : ID 0-31
*               4 bytes : ID 32-47
*               8 bytes : ID 48-63
*/

/*************************************************************************************************/


//UART Receive ISR
volatile uint8_t rx_buffer[8];
volatile uint8_t char_count = 0;
volatile uint8_t rx_flag = 0;

void USART1_IRQHandler(void)
{
	
	if(usart_interrupt_flag_get(USART1, USART_RDBF_FLAG) != RESET)
	{
		if(char_count < LIN_MAX_DATA_LENGTH)
		{
			rx_flag = 1;
			rx_buffer[char_count] = (uint8_t)usart_data_receive(USART1);
			char_count++;
		}
		else
		{
			char_count = 0;
		}
		//CLEAR the flag for next time
		usart_flag_clear(USART1, USART_RDBF_FLAG);
	}
}


//transmit with timeout
error_status USART1_TransmitString(uint8_t *data, uint8_t size, uint16_t timeout)
{
	uint16_t first_tick = SystemTick_GetTick();

	for(uint8_t i = 0; i < size; i++)
	{
		//check Tx buffer is empty
		while(usart_interrupt_flag_get(USART1, USART_TDBE_FLAG) == RESET);
		usart_data_transmit(USART1, data[i]);

		if((SystemTick_GetTick() - first_tick) > timeout)
		{
			return ERROR;
		}
	}

	return SUCCESS;
} 

//calculate protected ID : P1 P0 ID5 ID4 ID3 ID2 ID1 ID0
//P0 = ID0^ID1^ID2^ID4, P1 = ~(ID1^ID3^ID4^ID5)
static uint8_t LIN_PIDCalculation(uint8_t id)
{
    uint8_t p0, p1;
    uint8_t id_buf[6];
    uint8_t pid;
    uint8_t i;

    for(i = 0; i < 6; i++)
    {
        id_buf[i] = (id >> i) & 0x01;
    }

    p0 = (id_buf[0] ^ id_buf[1] ^ id_buf[2] ^ id_buf[4]) & 0x01;
    p1 = ~(id_buf[1] ^ id_buf[3] ^ id_buf[4] ^ id_buf[5]) & 0x01;

    pid = id & 0x3F;
    pid |= (p0 << 6) | (p1 << 7);

    return pid;
}

//Calculate checksum :  0xFF - sum of all
//classic without PID
static uint8_t LIN_CheckSumCalculation_Classic(uint8_t *data, uint8_t length)
{
    uint8_t i;
    uint16_t sum = 0;

    for(i = 0; i < length; i++)
    {
        sum += data[i];

        if(sum > 0xFF)
        {
            sum = (sum & 0xFF) + 1;
        }
    }

    return (uint8_t)(~sum);
}

//Enhanced checksum with PID
static uint8_t LIN_CheckSumCalculation_Enhanced(uint8_t pid, uint8_t *data, uint8_t length)
{
    uint8_t i;
    uint16_t sum = pid;

    for(i = 0; i < length; i++)
    {
        sum += data[i];

        if(sum > 0xFF)
        {
            sum = (sum & 0xFF) + 1;
        }
    }

    return (uint8_t)(~sum);
}

/*************************************************************************************************/

//Initialize UART to LIN mode
void LIN_Master_Init(void)
{
	//USART1_TX = PA9, USART1_RX = PA10
	gpio_init_type gpio_InitStruct;
	//enable clock Of GPIOA
	crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);

	//MUX mode to USART1
	gpio_default_para_init(&gpio_InitStruct);
	//TX - PA9
	gpio_InitStruct.gpio_pins			= GPIO_PINS_9;
	gpio_InitStruct.gpio_drive_strength	= GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_InitStruct.gpio_out_type		= GPIO_OUTPUT_PUSH_PULL;
	gpio_InitStruct.gpio_pull			= GPIO_PULL_NONE;
	gpio_InitStruct.gpio_mode			= GPIO_MODE_MUX;
	gpio_init(GPIOA, &gpio_InitStruct);
	//RX - PA10
	gpio_InitStruct.gpio_pins			= GPIO_PINS_10;
	gpio_InitStruct.gpio_drive_strength	= GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_InitStruct.gpio_out_type		= GPIO_OUTPUT_PUSH_PULL;
	gpio_InitStruct.gpio_pull			= GPIO_PULL_NONE;
	gpio_InitStruct.gpio_mode			= GPIO_MODE_INPUT;
	gpio_init(GPIOA, &gpio_InitStruct);
	
	//USART1
	//enable clock
	crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);
	//enable receive interrupt
	//set priority and enable the interrupt
	nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
	nvic_irq_enable(USART1_IRQn, 0, 0);

	//data : 8 bit, 1 stop bit, no parity, 9600 baud rate
	usart_init(USART1, 9600, USART_DATA_8BITS, USART_STOP_1_BIT);
	usart_parity_selection_config(USART1, USART_PARITY_NONE);
	
	//enable Rx interrupt
	usart_interrupt_enable(USART1, USART_RDBF_INT, TRUE);
	//disable break interrupt
	usart_interrupt_enable(USART1, USART_BF_INT, FALSE);

	//Enable TX & RX mode
	usart_transmitter_enable(USART1, TRUE);
	usart_receiver_enable(USART1, TRUE);
	//LIN 11 BIT
	usart_break_bit_num_set(USART1, USART_BREAK_11BITS);
	//LIN mode
	usart_lin_mode_enable(USART1, TRUE);
	//enable uart
	usart_enable(USART1, TRUE);
}



//start LIN communication by sending a LIN Header : break, synch:0x55, PID
error_status LIN_Master_SendHeaderFrame(uint8_t id)
{
	uint8_t pid;
	uint8_t sync = 0x55;

	//calculate PID
	pid = LIN_PIDCalculation(id);

	//send break
	usart_break_send(USART1);
	
	//send synch
	if(USART1_TransmitString(&sync, 1, 10) != SUCCESS)
	{
		return ERROR;
	}
	
	//send PID
	if( USART1_TransmitString(&pid, 1, 10) != SUCCESS )
	{
		return ERROR;
	}

	return SUCCESS;
}


//master send data, ID, data, length - send checksum too
error_status LIN_Master_Response(lin_frame_t *frame)
{
	uint8_t pid;
	uint8_t checksum;

	//check data length
	if(frame->data_length > LIN_MAX_DATA_LENGTH)
	{
		return ERROR;
	}

	//calculate PID
	pid = LIN_PIDCalculation(frame->id);
	//Calculate enhanced checksum
	checksum = LIN_CheckSumCalculation_Enhanced(pid, frame->data, frame->data_length);

	//send LIN Header frame
	if( LIN_Master_SendHeaderFrame(frame->id) != SUCCESS )
	{
		return ERROR;
	}

	//send data
	if( USART1_TransmitString(frame->data, frame->data_length, 100) != SUCCESS )
	{
		return ERROR;
	}

	//send enhanced checksum
	if( USART1_TransmitString(&checksum, 1, 10) != SUCCESS )
	{
		return ERROR;
	}

	return SUCCESS;
}


//master request data - get data and checksum
error_status LIN_Master_Request(lin_frame_t *frame)
{
	uint8_t pid;
	uint8_t checksum, cal_checksum;

	//check data length
	if(frame->data_length > LIN_MAX_DATA_LENGTH)
	{
		return ERROR;
	}

	//send LIN Header frame
	if( LIN_Master_SendHeaderFrame(frame->id) != SUCCESS )
	{
		return ERROR;
	}

	//Receive data
	//wait for interrupt
	while((!rx_flag) & (!char_count));
	//wait 50 ms
	delay_ms(50);
	for(uint8_t i = 0; i < (char_count - 1); i++)
	{
		frame->data[i] = rx_buffer[i];
	}

	//data length
	frame->data_length = char_count;
	//checksum from RxComplete call back
	checksum = rx_buffer[(char_count-1)];


	//clear rx ISR flag
	rx_flag = 0;
	char_count = 0;

	//calculate PID
	pid = LIN_PIDCalculation(frame->id);
	//Calculate enhanced checksum
	cal_checksum = LIN_CheckSumCalculation_Enhanced(pid, frame->data, frame->data_length);
	//check receiving data correctly
	if(checksum != cal_checksum)
	{
		return ERROR;
	}

	return SUCCESS;
}

