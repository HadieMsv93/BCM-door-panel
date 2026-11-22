
#include <stdbool.h>

#include "Peripherals/LIN/Inc/lin_driver.h"
#include "Peripherals/SysTick/Inc/clock_config.h"

#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/interrupt.h"
#include "inc/hw_gpio.h"
#include "inc/hw_uart.h"
#include "inc/hw_ints.h"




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


void USART0_IRQHandler(void)
{
	//get status of interrupt source
	uint32_t status;
	status = UARTIntStatus(UART0_BASE, true);
	//clear status flag
	UARTIntClear(UART0_BASE, status);

	if(status & UART_INT_RX)
	{
		if(char_count < LIN_MAX_DATA_LENGTH)
		{
			rx_flag = 1;
			rx_buffer[char_count] = (uint8_t)UARTCharGetNonBlocking(UART0_BASE);
			char_count++;
		}
		else
		{
			char_count = 0;
		}
	}
}


//transmit with timeout
error_status USART1_TransmitString(uint8_t *data, uint8_t size, uint16_t timeout)
{
	uint16_t first_tick = SysTick_GetTick();

	for(uint8_t i = 0; i < size; i++)
	{
		//check Tx buffer is empty
		//get status of interrupt source
		//use blocking mode
		UARTCharPut(UART0_BASE, data[i]);

		if((SysTick_GetTick() - first_tick) > timeout)
		{
			return ERROR;
		}
	}

	return SUCCESS;
} 

//LIN break - 13 bits
static void LIN_BreakSend(void)
{
	//send LIN bus break - 13 dominant bits
	//check TX shift register is empty
	while(!UARTBusy(UART0_BASE));
	//keep UART break for 13 bits to dominant
	//9600 bits per a second -> how much in micro seconds
	uint32_t micro_bits = 1000000 / 9600;
	UARTBreakCtl(UART0_BASE, true);
	Delay_us(13*micro_bits);
	//keep break 1 bit tp recessive
	UARTBreakCtl(UART0_BASE, true);
	Delay_us(1*micro_bits);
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
	//enable clock of USART0, GPIOA : PA0:RX, PA1:TX
	SysCtlPeripheralEnable(GPIO_PORTA_BASE);
	SysCtlPeripheralEnable(UART0_BASE);
	//wait for clock enabling
	while(!SysCtlPeripheralReady(GPIO_PORTA_BASE));
	while(!SysCtlPeripheralReady(UART0_BASE));

	//set GPIO mode to alternate mode
	GPIOPinConfigure(GPIO_PA0_U0RX);
	GPIOPinConfigure(GPIO_PA1_U0TX);
	//set pins as uart0 pins configuration : push-pull, 2Amper
	GPIOPinTypeUART(GPIO_PORTA_BASE, (GPIO_PIN_0 | GPIO_PIN_1));

	//UART0 configuration
	//9600 baud rate, non parity, 1 stop bit
	UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600, (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));

	//register UART0 ISR from flash to SRAM
	//UARTIntRegister(UART0_BASE, USART0_IRQHandler);
	//because we do not need to change ISR, call ISR in startup.c statically

	//enable RX Interrupt
	UARTIntClear(UART0_BASE, UART_INT_RX);
	UARTIntEnable(UART0_BASE, UART_INT_RX);
	//Enable UART0 in Nested Vector interrupt controller - NVIC
	IntEnable(INT_UART0_TM4C123);
	//Enable general interrupt
	IntMasterEnable();

	//enable UART0
	UARTEnable(UART0_BASE);
}



//start LIN communication by sending a LIN Header : break, synch:0x55, PID
error_status LIN_Master_SendHeaderFrame(uint8_t id)
{
	uint8_t pid;
	uint8_t sync = 0x55;

	//calculate PID
	pid = LIN_PIDCalculation(id);

	//send LIN break
	LIN_BreakSend();
	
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
	Delay_ms(50);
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

