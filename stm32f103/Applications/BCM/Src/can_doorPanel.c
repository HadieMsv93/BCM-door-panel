
#include "can_doorPanel.h"
#include "main.h"

#include <stdlib.h>


extern CAN_HandleTypeDef hcan;


//received command from CAN network
volatile uint8_t buf_window[2];
volatile uint8_t buf_door[2];
volatile uint8_t buf_mirror[2];

//receiving is happen
volatile uint8_t flag_can_rx = 0;



//FIFO 0 ISR
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	CAN_RxHeaderTypeDef CANRxHeader;
	uint8_t RxData[2];

	if(HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &CANRxHeader, RxData) == HAL_OK)
	{
		//set the receiving flag
		flag_can_rx = 1;

		switch(CANRxHeader.StdId)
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
	}

}






//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
HAL_StatusTypeDef CAN_GetCommand_Window(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_window[0];
		msg->command		= buf_window[1];

		return HAL_OK;
	}

	return HAL_ERROR;
}

HAL_StatusTypeDef CAN_SendStatus_Window(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//head frame
	CAN_TxHeaderTypeDef CANTxHeader;
	CANTxHeader.StdId				= CAN_WINDOW_STATUS;
	CANTxHeader.ExtId				= 0;
	CANTxHeader.DLC					= 3;
	CANTxHeader.IDE					= CAN_ID_STD;
	CANTxHeader.RTR					= CAN_RTR_DATA;
	CANTxHeader.TransmitGlobalTime	= DISABLE;

	//payload data : data of LIN master that connect to window
	uint8_t TxData[3];
	TxData[0] = (SEAT_POSITION_t)msg->seat_number;
	TxData[1] = (WINDOW_STATUS_t)msg->command;
	TxData[2] = (uint8_t)msg->position;

	//auto select TxMail buffer
	uint32_t TxMailBuffer;
	//send data to CAN bus
	status_return = HAL_CAN_AddTxMessage(&hcan, &CANTxHeader, TxData, &TxMailBuffer);
	if(status_return != HAL_OK)
	{
		return status_return;
	}

	return HAL_OK;
}



//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef CAN_GetCommand_Door(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_door[0];
		msg->command		= buf_door[1];

		return HAL_OK;
	}

	return HAL_ERROR;
}

HAL_StatusTypeDef CAN_SendStatus_Door(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//head frame
	CAN_TxHeaderTypeDef CANTxHeader;
	CANTxHeader.StdId				= CAN_DOOR_STATUS;
	CANTxHeader.ExtId				= 0;
	CANTxHeader.DLC					= 2;
	CANTxHeader.IDE					= CAN_ID_STD;
	CANTxHeader.RTR					= CAN_RTR_DATA;
	CANTxHeader.TransmitGlobalTime	= DISABLE;

	//payload data : data of LIN master that connect to window
	uint8_t TxData[2];
	TxData[0] = (SEAT_POSITION_t)msg->seat_number;
	TxData[1] = (DOOR_STATUS_t)msg->command;

	//auto select TxMail buffer
	uint32_t TxMailBuffer;
	//send data to CAN bus
	status_return = HAL_CAN_AddTxMessage(&hcan, &CANTxHeader, TxData, &TxMailBuffer);
	if(status_return != HAL_OK)
	{
		return status_return;
	}

	return HAL_OK;
}


//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef CAN_GetCommand_Mirror(door_msg_t *msg)
{
	if(flag_can_rx)
	{
		//receive CAN frame in interrupt mode
		msg->seat_number 	= buf_mirror[0];
		msg->command		= buf_mirror[1];

		return HAL_OK;
	}

	return HAL_ERROR;
}

HAL_StatusTypeDef CAN_SendStatus_Mirror(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//head frame
	CAN_TxHeaderTypeDef CANTxHeader;
	CANTxHeader.StdId				= CAN_MIRROR_STATUS;
	CANTxHeader.ExtId				= 0;
	CANTxHeader.DLC					= 2;
	CANTxHeader.IDE					= CAN_ID_STD;
	CANTxHeader.RTR					= CAN_RTR_DATA;
	CANTxHeader.TransmitGlobalTime	= DISABLE;

	//payload data : data of LIN master that connect to window
	uint8_t TxData[2];
	TxData[0] = (SEAT_POSITION_t)msg->seat_number;
	TxData[1] = (MIRROR_STATUS_t)msg->command;

	//auto select TxMail buffer
	uint32_t TxMailBuffer;
	//send data to CAN bus
	status_return = HAL_CAN_AddTxMessage(&hcan, &CANTxHeader, TxData, &TxMailBuffer);
	if(status_return != HAL_OK)
	{
		return status_return;
	}

	return HAL_OK;
}

