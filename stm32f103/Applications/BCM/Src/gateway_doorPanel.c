
#include "gateway_doorPanel.h"
#include "lin_doorPanel.h"
#include "can_doorPanel.h"





HAL_StatusTypeDef GateWay_CAN_to_LIN(gateway_msg_t *msg)
{
	HAL_StatusTypeDef response;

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


HAL_StatusTypeDef Gateway_LIN_to_CAN(gateway_msg_t *msg)
{
	HAL_StatusTypeDef response;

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
