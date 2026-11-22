#ifndef _GATEWAY_LIN_CAN_DOOR_PANEL_
#define _GATEWAY_LIN_CAN_DOOR_PANEL_


#include "main.h"

#include "door_panel_params.h"





typedef struct
{
	uint16_t id;
	door_msg_t payload;

} gateway_msg_t;





HAL_StatusTypeDef GateWay_CAN_to_LIN(gateway_msg_t *msg);

HAL_StatusTypeDef Gateway_LIN_to_CAN(gateway_msg_t *msg);



#endif
