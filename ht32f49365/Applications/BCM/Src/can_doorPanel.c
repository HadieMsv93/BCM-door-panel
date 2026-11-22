
#include "can_doorPanel.h"

#include <stdlib.h>

#include "ht32f493x5_crm.h"
#include "ht32f493x5_misc.h"
#include "ht32f493x5_gpio.h"
#include "ht32f493x5_can.h"
#include "ht32f493x5_clock.h"


//received command from CAN network
volatile uint8_t buf_window[2];
volatile uint8_t buf_door[2];
volatile uint8_t buf_mirror[2];

//receiving is happen
volatile uint8_t flag_can_rx = 0;



//FIFO 0 ISR
void USBFS_L_CAN1_RX0_IRQHandler(void)
{
	uint8_t RxData[2];

	//check the flag
	if(can_flag_get(CAN1, CAN_RF0MN_FLAG) != RESET)
	{
		can_rx_message_type canRx_msgStruct;
		//receive CAN message
		can_message_receive(CAN1, CAN_RX_FIFO0, &canRx_msgStruct);

		RxData[0] = canRx_msgStruct.data[0];
		RxData[1] = canRx_msgStruct.data[1];

		//set the receiving flag
		flag_can_rx = 1;

		switch(canRx_msgStruct.standard_id)
		{
			case CAN_WINDOW_CMD:
				buf_window[0] = RxData[0];
				buf_window[1] = RxData[1];
				break;

			case CAN_DOOR_CMD:
				buf_door[0] = RxData[0];
				buf_door[1] = RxData[1];
				break;

			case CAN_MIRROR_CMD:
				buf_mirror[0] = RxData[0];
				buf_mirror[1] = RxData[1];
				break;
		}

		//clear the flag
		can_flag_clear(CAN1, CAN_RF0MN_FLAG);
	}

}



//initialize CAN bus
error_status CAN_Init(void)
{
	//enable GPIO clock
	crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
	//enable clock of IO multiplexer
	crm_periph_clock_enable(CRM_IOMUX_PERIPH_CLOCK, TRUE);
	//select can_tx and can_rx between pb9&pb8 or pd1&pd0
	gpio_pin_remap_config(CAN1_GMUX_0010, TRUE);
	//CAN_TX : PB9, CAN_RX : PB8
	gpio_init_type gpio_initStruct;
	gpio_default_para_init(&gpio_initStruct);
	//PB9 : CAN_TX
	gpio_initStruct.gpio_out_type		= GPIO_OUTPUT_PUSH_PULL;
	gpio_initStruct.gpio_pull			= GPIO_PULL_NONE;
	gpio_initStruct.gpio_drive_strength	= GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_initStruct.gpio_mode			= GPIO_MODE_MUX;
	gpio_initStruct.gpio_pins			= GPIO_PINS_9;
	gpio_init(GPIOB, &gpio_initStruct);
	//PB8 : CAN_RX
	gpio_initStruct.gpio_out_type		= GPIO_OUTPUT_PUSH_PULL;
	gpio_initStruct.gpio_pull			= GPIO_PULL_NONE;
	gpio_initStruct.gpio_drive_strength	= GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_initStruct.gpio_mode			= GPIO_MODE_INPUT;
	gpio_initStruct.gpio_pins			= GPIO_PINS_8;
	gpio_init(GPIOB, &gpio_initStruct);
	
	//enable CAN bus
	crm_periph_clock_enable(CRM_CAN1_PERIPH_CLOCK, TRUE);
	//CAN config
	can_base_type canBase;
	can_default_para_init(&canBase);
	canBase.mode_selection		= CAN_MODE_COMMUNICATE;
	canBase.ttc_enable			= FALSE;
	canBase.aebo_enable			= TRUE;
	canBase.aed_enable			= TRUE;
	canBase.prsf_enable			= FALSE;
	canBase.mdrsel_selection	= CAN_DISCARDING_FIRST_RECEIVED;
	canBase.mmssr_selection		= CAN_SENDING_BY_ID;
	can_base_init(CAN1, &canBase);
	/* can baudrate, set baudrate = pclk/(baudrate_div *(1 + bts1_size + bts2_size)) */
	can_baudrate_type canBaud;
	can_baudrate_default_para_init(&canBaud);
	canBaud.baudrate_div	= 10;
	canBaud.rsaw_size		= CAN_RSAW_3TQ;
	canBaud.bts1_size		= CAN_BTS1_8TQ;
	canBaud.bts2_size		= CAN_BTS2_3TQ;
	if(can_baudrate_set(CAN1, &canBaud) != SUCCESS)
	{
		return ERROR;
	}

	//enable CAN RX interrupt
	nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
	//ht32f493x5.h interrupt vector table
	nvic_irq_enable(USBFS_L_CAN1_RX0_IRQn, 0x00, 0x00);
	can_interrupt_enable(CAN1, CAN_RF0MIEN_INT, TRUE);

	return SUCCESS;
}


//set can filter
//door panel : 0x0300
void CAN_FilterMaskSTD(void)
{
	can_filter_init_type canFilter;
	can_filter_default_para_init(&canFilter);
	canFilter.filter_activate_enable	= TRUE;
	canFilter.filter_mode				= CAN_FILTER_MODE_ID_MASK;
	canFilter.filter_fifo				= CAN_FILTER_FIFO0;
	canFilter.filter_number				= 0;
	canFilter.filter_bit				= CAN_FILTER_32BIT;
	canFilter.filter_id_high			= 0;
	canFilter.filter_id_low				= 0;
	canFilter.filter_mask_high			= (0x300 << 5);
	canFilter.filter_mask_low			= 0;
	can_filter_init(CAN1, &canFilter);
}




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
	uint8_t transmit_mailbox;

	//head frame
	can_tx_message_type canTx_msgStruct;
	canTx_msgStruct.standard_id	= CAN_WINDOW_STATUS;
	canTx_msgStruct.extended_id	= 0;
	canTx_msgStruct.id_type		= CAN_ID_STANDARD;
	canTx_msgStruct.frame_type	= CAN_TFT_DATA;
	canTx_msgStruct.dlc			= 3;
	canTx_msgStruct.data[0]		= (SEAT_POSITION_t)msg->seat_number;
	canTx_msgStruct.data[1]		= (WINDOW_STATUS_t)msg->command;
	canTx_msgStruct.data[2] 	= (uint8_t)msg->position;
	//payload data : data of LIN master that connect to window
	transmit_mailbox = can_message_transmit(CAN1, &canTx_msgStruct);
	//wait for sending data successfully
	if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
	{
		delay_ms(50);
		if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
		{
			return ERROR;
		}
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
	uint8_t transmit_mailbox;

	//head frame
	can_tx_message_type canTx_msgStruct;
	canTx_msgStruct.standard_id	= CAN_DOOR_STATUS;
	canTx_msgStruct.extended_id	= 0;
	canTx_msgStruct.id_type		= CAN_ID_STANDARD;
	canTx_msgStruct.frame_type	= CAN_TFT_DATA;
	canTx_msgStruct.dlc			= 2;
	canTx_msgStruct.data[0]		= (SEAT_POSITION_t)msg->seat_number;
	canTx_msgStruct.data[1]		= (WINDOW_STATUS_t)msg->command;
	//payload data : data of LIN master that connect to window
	transmit_mailbox = can_message_transmit(CAN1, &canTx_msgStruct);
	//wait for sending data successfully
	if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
	{
		delay_ms(50);
		if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
		{
			return ERROR;
		}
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
	uint8_t transmit_mailbox;

	//head frame
	can_tx_message_type canTx_msgStruct;
	canTx_msgStruct.standard_id	= CAN_MIRROR_STATUS;
	canTx_msgStruct.extended_id	= 0;
	canTx_msgStruct.id_type		= CAN_ID_STANDARD;
	canTx_msgStruct.frame_type	= CAN_TFT_DATA;
	canTx_msgStruct.dlc			= 2;
	canTx_msgStruct.data[0]		= (SEAT_POSITION_t)msg->seat_number;
	canTx_msgStruct.data[1]		= (WINDOW_STATUS_t)msg->command;
	//payload data : data of LIN master that connect to window
	transmit_mailbox = can_message_transmit(CAN1, &canTx_msgStruct);
	//wait for sending data successfully
	if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
	{
		delay_ms(50);
		if(can_transmit_status_get(CAN1, (can_tx_mailbox_num_type)transmit_mailbox) != CAN_TX_STATUS_SUCCESSFUL)
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

