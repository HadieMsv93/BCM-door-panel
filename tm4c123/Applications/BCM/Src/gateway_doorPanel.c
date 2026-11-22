
#include "Applications/BCM/Inc/gateway_doorPanel.h"
#include "Applications/BCM/Inc/lin_doorPanel.h"
#include "Applications/BCM/Inc/can_doorPanel.h"

#include "Peripherals/LIN/Inc/lin_driver.h"




void Gateway_CAN_LIN_Init(void)
{
	//initialize USART as master of LIN Network
	LIN_Master_Init();
	//initialize CAN bus
	CAN_Init();
	//set CAN filter
	CAN_FilterMaskSTD();
}



error_status GateWay_CAN_to_LIN(gateway_msg_t *msg)
{
	error_status response;

	switch(msg->id)
	{
		case CAN_WINDOW_CMD :
			response = LIN_SendCommand_Window(&msg->payload);
			break;
		case CAN_DOOR_CMD :
			response = LIN_SendCommand_Door(&msg->payload);
			break;
		case CAN_MIRROR_CMD :
			response = LIN_SendCommand_Mirror(&msg->payload);
			break;
		case CAN_WINDOW_STATUS :
			response = LIN_GetStatus_Window(&msg->payload);
			break;
		case CAN_DOOR_STATUS :
			response = LIN_GetStatus_Door(&msg->payload);
			break;
		case CAN_MIRROR_STATUS :
			response = LIN_GetStatus_Mirror(&msg->payload);
			break;
	}

	return response;
}


error_status Gateway_LIN_to_CAN(gateway_msg_t *msg)
{
	error_status response;

	switch(msg->id)
	{
		case LIN_WINDOW_CMD :
			response = CAN_GetCommand_Window(&msg->payload);
			break;
		case LIN_DOOR_CMD :
			response = CAN_GetCommand_Door(&msg->payload);
			break;
		case LIN_MIRROR_CMD :
			response = CAN_GetCommand_Mirror(&msg->payload);
			break;
		case LIN_WINDOW_STATUS :
			response = CAN_SendStatus_Window(&msg->payload);
			break;
		case LIN_DOOR_STATUS :
			response = CAN_SendStatus_Door(&msg->payload);
			break;
		case LIN_MIRROR_STATUS :
			response = CAN_SendStatus_Door(&msg->payload);
			break;
	}

	return response;
}
