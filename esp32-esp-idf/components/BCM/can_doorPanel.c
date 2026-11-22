
#include "can_doorPanel.h"

#include <stdlib.h>

#include "esp_err.h"
#include "esp_log.h"
#include "hal/twai_types.h"
#include "esp_twai_onchip.h"
#include "esp_twai.h"
#include "esp_twai_types.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"




#define TWAI_GPIO_TX        	21
#define TWAI_GPIO_RX        	22

//the twai rx queue has 20 can_message_t
#define TWAI_QUEUE_MSG_NUM		20


static const char* TAG = "TWAI";

//a handle to TWAI controller
static twai_node_handle_t node_handle;

//FreeRTOS
//rx_done_irs -> RX_QUEUE -> TASK
static QueueHandle_t queue_twai_rx;

//can message - standard ID
typedef struct
{
	uint16_t id;
	uint8_t length;
	uint8_t data[8];

}can_message_t;



//received command from CAN network
volatile uint8_t buf_window[2];
volatile uint8_t buf_door[2];
volatile uint8_t buf_mirror[2];

volatile uint8_t flag_can_rx = 0;



//TWAI receive in ISR 
static bool twai_rx_callback(twai_node_handle_t handle, const twai_rx_done_event_data_t *edata, void *user_ctx)
{
	//do not let other tasks execute
	BaseType_t pxHigherPriorityTaskWoken = pdFALSE;
	
	//CAN B data - 8 bytes
	uint8_t rx_buffer[8];
	//twai frame
	twai_frame_t rx_frame = {
		.buffer 	= rx_buffer,
		.buffer_len	= sizeof(rx_buffer),
	};

	//check receive twai
	if(twai_node_receive_from_isr(node_handle, &rx_frame) == ESP_OK)
	{
		//send CAN message parameters to the queue
		can_message_t can_msg = {0};
		can_msg.id		= rx_frame.header.id;
		can_msg.length	= rx_frame.header.dlc;

		//copy can message to rx_buffer
		uint8_t length = can_msg.length;
		//CAN B has 8 bytes
		if(length > 8)
		{
			length = 8;
		}
		memcpy(can_msg.data, rx_buffer, length);

		//queue send
		xQueueSendFromISR(queue_twai_rx, &can_msg, &pxHigherPriorityTaskWoken);
	}

	//let another task will be execure
	pxHigherPriorityTaskWoken = pdTRUE;

	return pxHigherPriorityTaskWoken;
}


//process TWAI RX queue
static void twai_rx_task(void *pvParameters)
{
	can_message_t twai_msg;

	while(1)
	{
		if(xQueueReceive(queue_twai_rx, (void * const)&twai_msg, portMAX_DELAY) == pdTRUE)
		{
			switch (twai_msg.id)
			{
				case CAN_WINDOW_CMD:
					buf_window[0] = twai_msg.data[0];
					buf_window[1] = twai_msg.data[1];
					break;

				case CAN_DOOR_CMD:
					buf_door[0] = twai_msg.data[0];
					buf_door[1] = twai_msg.data[1];
					break;

				case CAN_MIRROR_CMD:
					buf_mirror[0] = twai_msg.data[0];
					buf_mirror[1] = twai_msg.data[1];
					break;

				default:
					ESP_LOGW(TAG, "UnKnown CAN ID! - 0x%lx", (unsigned long)twai_msg.id);
					break;
			}
		}
	}
}



//initialize CAN bus
error_status CAN_Init(void)
{
	esp_err_t resp;
	uint8_t err_count = 0;

	//create a queue to receive twai from ISR
	queue_twai_rx = xQueueCreate(TWAI_QUEUE_MSG_NUM, sizeof(can_message_t));
	//check create it correctly
	if(queue_twai_rx == NULL)
	{
		err_count++;
		ESP_LOGE(TAG, "Queue creation is failed!");
	}

	//create a task for procesing data
	xTaskCreate(twai_rx_task, "process twai rx", 4096, NULL, 10, NULL);

	//twia : v.6. - TWAI Module specification
	twai_onchip_node_config_t node_config = {
		.io_cfg.tx 			= TWAI_GPIO_TX,
		.io_cfg.rx			= TWAI_GPIO_RX,
		.bit_timing.bitrate	= 500000,
		.tx_queue_depth		= 5,
	};
	//Allocate a TWAI hardware node by specific init config structure
	resp = twai_new_node_onchip(&node_config, &node_handle);
	if(resp != ESP_OK)
	{
		err_count++;
		ESP_LOGE(TAG, "TWAI module is not created successfully, bc : %d", resp);
	}
	else
	{
		ESP_LOGI(TAG, "TWAI module is created successfully!");
	}

	//register TWAI RX callback
	twai_event_callbacks_t twai_event = {
		.on_rx_done = twai_rx_callback,
	};

	resp = twai_node_register_event_callbacks(node_handle, (const twai_event_callbacks_t *)&twai_event, NULL);
	if(resp != ESP_OK)
	{
		err_count++;
		ESP_LOGE(TAG, "TWAI RX ISR is not registerd successfully, bc : %d", resp);
	}
	else
	{
		ESP_LOGI(TAG, "TWAI RX ISR is registerd successfully!");
	}

	//set filter mask
	//disable node before configure filter
	twai_node_delete(node_handle);
	//door panel : 0x0300
	twai_mask_filter_config_t mask_cfg = {
		.id		= 0x350,
		.mask	= 0x300,
		.is_ext	= false,
	};

	resp = twai_node_config_mask_filter(node_handle, 0, (const twai_mask_filter_config_t *)&mask_cfg);
	if(resp != ESP_OK)
	{
		err_count++;
		ESP_LOGE(TAG, "TWAI filter module is not configured successfully, bc : %d", resp);
	}
	else
	{
		ESP_LOGI(TAG, "TWAI filter module is configured successfully!");
	}

	//Enable the TWAI node
	resp = twai_node_enable(node_handle);
	if(resp != ESP_OK)
	{
		err_count++;
		ESP_LOGE(TAG, "TWAI module is not enabled successfully, bc : %d", resp);
	}
	else
	{
		ESP_LOGI(TAG, "TWAI is Initialized successfully!");
	}


	//return error if an error occure in any steps
	if(!err_count)
	{
		return ERROR;
	}

	return SUCCESS;
}


/*******************************************************************************************************************************/



//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
error_status CAN_GetCommand_Window(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_window[0];
		msg->command		= buf_window[1];

		return SUCCESS;
	}

	return ERROR;
}

error_status CAN_SendStatus_Window(door_msg_t *msg)
{
	esp_err_t resp;
	uint8_t tx_buffer[3];
	//data
	tx_buffer[0]	= (SEAT_POSITION_t)msg->seat_number;
	tx_buffer[1]	= (WINDOW_STATUS_t)msg->command;
	tx_buffer[2]	= (uint8_t)msg->position;

	twai_frame_t wndw_frame;
	wndw_frame.header.id	= CAN_WINDOW_STATUS;
	wndw_frame.header.ide	= false;
	wndw_frame.header.rtr	= false;
	wndw_frame.buffer		= tx_buffer;
	wndw_frame.buffer_len 	= 3;

	//Transmit a TWAI frame
	resp = twai_node_transmit(node_handle, (const twai_frame_t *)&wndw_frame, portMAX_DELAY);
	if(resp != ESP_OK)
	{
		ESP_LOGE(TAG, "TWAI module is not created successfully, bc : %d", resp);
		return ERROR;
	}

	return SUCCESS;
}



//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status CAN_GetCommand_Door(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_door[0];
		msg->command		= buf_door[1];

		return SUCCESS;
	}
	
	return ERROR;
}

error_status CAN_SendStatus_Door(door_msg_t *msg)
{
	esp_err_t resp;
	uint8_t tx_buffer[2];
	//data
	tx_buffer[0]	= (SEAT_POSITION_t)msg->seat_number;
	tx_buffer[1]	= (WINDOW_STATUS_t)msg->command;

	twai_frame_t door_frame;
	door_frame.header.id	= CAN_DOOR_STATUS;
	door_frame.header.ide	= false;
	door_frame.header.rtr	= false;
	door_frame.buffer		= tx_buffer;
	door_frame.buffer_len 	= 2;

	//Transmit a TWAI frame
	resp = twai_node_transmit(node_handle, (const twai_frame_t *)&door_frame, portMAX_DELAY);
	if(resp != ESP_OK)
	{
		ESP_LOGE(TAG, "TWAI module is not created successfully, bc : %d", resp);
		return ERROR;
	}

	return SUCCESS;
}


//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status CAN_GetCommand_Mirror(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_mirror[0];
		msg->command		= buf_mirror[1];

		return SUCCESS;
	}
	
	return ERROR;
}

error_status CAN_SendStatus_Mirror(door_msg_t *msg)
{
	esp_err_t resp;
	uint8_t tx_buffer[2];
	//data
	tx_buffer[0]	= (SEAT_POSITION_t)msg->seat_number;
	tx_buffer[1]	= (WINDOW_STATUS_t)msg->command;

	twai_frame_t mirror_frame;
	mirror_frame.header.id	= CAN_DOOR_STATUS;
	mirror_frame.header.ide	= false;
	mirror_frame.header.rtr	= false;
	mirror_frame.buffer		= tx_buffer;
	mirror_frame.buffer_len = 2;

	//Transmit a TWAI frame
	resp = twai_node_transmit(node_handle, (const twai_frame_t *)&mirror_frame, portMAX_DELAY);
	if(resp != ESP_OK)
	{
		ESP_LOGE(TAG, "TWAI module is not created successfully, bc : %d", resp);
		return ERROR;
	}

	return SUCCESS;
}

