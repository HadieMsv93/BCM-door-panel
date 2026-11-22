#include "lin_doorPanel.h"
#include "lin_driver.h"
#include "main.h"

#include <stdlib.h>






//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef LIN_SendCommand_Window(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_WINDOW_CMD;
	frame->data_length = 2;

	frame->data[0] = (SEAT_POSITION_t)msg->seat_number;
	frame->data[1] = (WINDOW_CMD_t)msg->command;

	status_return = LIN_Master_Response(frame);

	//free
	free(frame);

	return status_return;
}


HAL_StatusTypeDef LIN_GetStatus_Window(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_WINDOW_STATUS;
	frame->data_length = 3;

	status_return = LIN_Master_Request(frame);

	msg->seat_number = frame->data[0];
	msg->command = frame->data[1];
	msg->position = frame->data[2];

	//free
	free(frame);

	return status_return;
}




//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef LIN_SendCommand_Door(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_DOOR_CMD;
	frame->data_length = 2;

	frame->data[0] = (SEAT_POSITION_t)msg->seat_number;
	frame->data[1] = (DOOR_CMD_t)msg->command;

	status_return = LIN_Master_Response(frame);

	//free
	free(frame);

	return status_return;
}

HAL_StatusTypeDef LIN_GetStatus_Door(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_DOOR_STATUS;
	frame->data_length = 2;

	status_return = LIN_Master_Request(frame);

	msg->seat_number = frame->data[0];
	msg->command = frame->data[1];

	//free
	free(frame);

	return status_return;
}



//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
HAL_StatusTypeDef LIN_SendCommand_Mirror(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_MIRROR_CMD;
	frame->data_length = 2;

	frame->data[0] = (SEAT_POSITION_t)msg->seat_number;
	frame->data[1] = (MIRROR_CMD_t)msg->command;

	status_return = LIN_Master_Response(frame);

	//free
	free(frame);

	return status_return;
}


HAL_StatusTypeDef LIN_GetStatus_Mirror(door_msg_t *msg)
{
	HAL_StatusTypeDef status_return;

	//malloc - calloc
	lin_frame_t *frame = (lin_frame_t *)calloc(1, sizeof(lin_frame_t));

	frame->id = LIN_MIRROR_STATUS;
	frame->data_length = 2;

	status_return = LIN_Master_Request(frame);

	msg->seat_number = frame->data[0];
	msg->command = frame->data[1];

	//free
	free(frame);

	return status_return;
}



