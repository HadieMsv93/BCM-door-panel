
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "hal/uart_types.h"
#include "driver/uart.h"
#include "soc/clk_tree_defs.h"

#include "lin_driver.h"




#define LIN_MAX_DATA_LENGTH		8

#define LIN_UART_MODULE			UART_NUM_2
#define LIN_UART_TX_PIN			17
#define LIN_UART_RX_PIN			16
#define LIN_UART_BAUDRATE		9600
#define RX_QUEUE_BUF_SIZE		1024



static const char *TAG = "LIN_DRIVER";

// Handle for the FreeRTOS Queue that receives UART events
static QueueHandle_t uart2_queue;
//process receiving data
static QueueHandle_t data_queue;

typedef struct 
{
	uint8_t *data;
	int length;

} uart_rx_packet_t;


//request : rx_buffer
//0:length, 1-8: 8 bytes data, 9:checksum
static volatile uint8_t rx_buffer[10];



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


//UART Receive Interrupt -> event task
static void uart_event_task(void *pvParameters)
{
	uart_event_t event;
	uart_rx_packet_t rx_packet;
	rx_packet.data = (uint8_t *)malloc(RX_QUEUE_BUF_SIZE);

	//wait for receiving the queue
	for(;;)
	{
		//read data of queue and free the queue
		if(xQueueReceive(uart2_queue, (void * const)&event, (TickType_t)portMAX_DELAY))
		{
			//reset the buffer
			bzero(rx_packet.data, RX_QUEUE_BUF_SIZE);
			//which event is occured
			switch(event.type)
			{
				case UART_DATA:
					ESP_LOGI(TAG, "UART Received event %d bytes", event.size);
					//read event_queue and send it to  data queue
					rx_packet.length = uart_read_bytes(UART_NUM_2, (void *)rx_packet.data, event.size, portMAX_DELAY);
					//send to another queue to process this data
					xQueueSend(data_queue, &rx_packet, portMAX_DELAY);
					break;
				case UART_BREAK:
					ESP_LOGW(TAG, "Master LIN is received a Break frame!!");
					break;
				case UART_FIFO_OVF:
					ESP_LOGE(TAG, "The UART hardware buffer is fulled!");
					uart_flush_input(UART_NUM_2);
					xQueueReset(uart2_queue);
					break;
				case UART_BUFFER_FULL:
					ESP_LOGI(TAG, "The UART queue is full!");
					uart_flush_input(UART_NUM_2);
					xQueueReset(uart2_queue);
					break;
				default:
					ESP_LOGI(TAG, "The UART event type is %d.", event.type);
					break;
			}
		}
	}
}

//get LIN data from UART RX
static void LIN_GetRxData_task(void *pvParameters)
{
	uart_rx_packet_t rx_packet;
	//receiving data from event queue
	for(;;)
	{
		//read from queue, automatically delete old data queue
		if(xQueueReceive(data_queue, (void * const)&rx_packet, portMAX_DELAY))
		{
			ESP_LOGI(TAG, "Data is processing...");
			//data length + checksum
			rx_buffer[0] = rx_packet.length;
			for(uint8_t i = 0; i < rx_packet.length; i++)
			{
				rx_buffer[i+1] = rx_packet.data[i];
			}

			free(rx_packet.data);
		}
	}
}

/******************************************************************************************************/

//LIN break - 13 bits
static void LIN_BreakSend(void)
{
	//send LIN bus break - 13 dominant bits
	uint8_t dummy_break = 0x00;
	//keep UART break for 13 bits to dominant
	//9600 bits per a second -> how much in micro seconds -> 1000000 / 9600;
	uart_write_bytes_with_break(LIN_UART_MODULE, &dummy_break, 1, 13);
	//wait for TX FIFO is empty and break sending is fully finished
	uart_wait_tx_done(LIN_UART_MODULE, portMAX_DELAY);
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
	esp_err_t respns;

	//UART2 - LIN MODULE
	//9600 bits/second, 1 stop bit, no parity, 8 bits data length
	uart_config_t uart_config = {
		.baud_rate 	= LIN_UART_BAUDRATE,
		.data_bits	= UART_DATA_8_BITS,
		.parity		= UART_PARITY_DISABLE,
		.stop_bits	= UART_STOP_BITS_1,
		.flow_ctrl	= UART_HW_FLOWCTRL_DISABLE,
		.source_clk	= UART_SCLK_DEFAULT,
	};

	respns = uart_param_config(LIN_UART_MODULE, &uart_config);
	if(respns != ESP_OK)
	{
		ESP_LOGE(TAG, "AN error is occured when send uart_config_param!");
	}

	respns = uart_set_pin(LIN_UART_MODULE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
	if(respns != ESP_OK)
	{
		ESP_LOGE(TAG, "AN error is occured when send uart_set_pin!");
	}

	//write on the uart queue and handle event interrupt
	//set RX data buffer to 2 times of rx_buffer_size, 20 times of event queue, tx in blocking mode
	respns = uart_driver_install(LIN_UART_MODULE, 2 * RX_QUEUE_BUF_SIZE, 0, 20, &uart2_queue, 0);
	if(respns != ESP_OK)
	{
		ESP_LOGE(TAG, "AN error is occured when installing UART with interrupt mode");
	}

	//creat data queue
	data_queue = xQueueCreate(5, sizeof(uart_rx_packet_t));

	//create event task
	xTaskCreate(uart_event_task, "uart_event", 3072, NULL, 12, NULL);
	//creat get LIN data task
	xTaskCreate(LIN_GetRxData_task, "LIN_GetRxData", 2048, NULL, 11, NULL);
}



//start LIN communication by sending a LIN Header : break, synch:0x55, PID
error_status LIN_Master_SendHeaderFrame(uint8_t id)
{
	uint8_t pid;
	uint8_t sync = 0x55;
	uint8_t data[2];

	//calculate PID
	pid = LIN_PIDCalculation(id);

	data[0] = sync;
	data[1] = pid;

	//send LIN break
	LIN_BreakSend();
	
	//send synch and PID
	if(uart_write_bytes(LIN_UART_MODULE, (const void *)data, 2) == -1)
	{
		ESP_LOGE(TAG, "An Error is occured when sending LIN Header frame!");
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
	if( LIN_Master_SendHeaderFrame(frame->id) == ERROR)
	{
		ESP_LOGE(TAG, "An Error is occured when sending LIN Header!");
		return ERROR;
	}

	//send data
	if( uart_write_bytes(LIN_UART_MODULE, (const void *)frame->data, frame->data_length) == -1)
	{
		ESP_LOGE(TAG, "An Error is occured when sending LIN Data!");
		return ERROR;
	}

	//send enhanced checksum
	if( uart_write_bytes(LIN_UART_MODULE, (const void *)&checksum, 1) == -1 )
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
	uint8_t char_count = 0;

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
	//event
	//wait for process task is occured 
	while(!rx_buffer[0]);
	
	//data length + checksum
	char_count = rx_buffer[0];

	for(uint8_t i = 0; i < char_count; i++)
	{
		frame->data[i] = rx_buffer[i+1];
	}

	//data length
	frame->data_length = char_count - 1;
	//checksum from RxComplete call back - rx_buf[0] = length
	checksum = rx_buffer[char_count];

	//clear rx ISR flag
	char_count = 0;
	bzero(rx_buffer, 10);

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

