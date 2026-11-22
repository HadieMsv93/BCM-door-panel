
#ifndef _CAN_BODY_H_
#define _CAN_BODY_H_


#include "main.h"

#include "door_panel_params.h"





//get command data of CAN Network and send it to LIN Network
//get status data of LIN Network and send it to CAN Network


//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
HAL_StatusTypeDef CAN_GetCommand_Window(door_msg_t *msg);
HAL_StatusTypeDef CAN_SendStatus_Window(door_msg_t *msg);

//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef CAN_GetCommand_Door(door_msg_t *msg);
HAL_StatusTypeDef CAN_SendStatus_Door(door_msg_t *msg);

//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef CAN_GetCommand_Mirror(door_msg_t *msg);
HAL_StatusTypeDef CAN_SendStatus_Door(door_msg_t *msg);



#endif
