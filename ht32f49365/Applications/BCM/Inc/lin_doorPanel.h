#ifndef _LIN_BODY_H_
#define _LIN_BODY_H_


#include "door_panel_params.h"

#include "ht32f493x5.h"






//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
error_status LIN_SendCommand_Window(door_msg_t *msg);
error_status LIN_GetStatus_Window(door_msg_t *msg);

//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status LIN_SendCommand_Door(door_msg_t *msg);
error_status LIN_GetStatus_Door(door_msg_t *msg);

//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status LIN_SendCommand_Mirror(door_msg_t *msg);
error_status LIN_GetStatus_Mirror(door_msg_t *msg);



#endif
