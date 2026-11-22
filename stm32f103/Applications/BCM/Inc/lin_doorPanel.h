#ifndef _LIN_BODY_H_
#define _LIN_BODY_H_


#include "main.h"

#include "door_panel_params.h"



//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
HAL_StatusTypeDef LIN_SendCommand_Window(door_msg_t *msg);
HAL_StatusTypeDef LIN_GetStatus_Window(door_msg_t *msg);

//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef LIN_SendCommand_Door(door_msg_t *msg);
HAL_StatusTypeDef LIN_GetStatus_Door(door_msg_t *msg);

//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef LIN_SendCommand_Mirror(door_msg_t *msg);
HAL_StatusTypeDef LIN_GetStatus_Mirror(door_msg_t *msg);



#endif
