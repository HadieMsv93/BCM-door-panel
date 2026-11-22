#ifndef _GATEWAY_LIN_CAN_DOOR_PANEL_
#define _GATEWAY_LIN_CAN_DOOR_PANEL_



#include "door_panel_params.h"

#include "ht32f493x5.h"

#include <stdint.h>




typedef struct
{
	uint16_t id;
	door_msg_t payload;

} gateway_msg_t;




void Gateway_CAN_LIN_Init(void);


error_status GateWay_CAN_to_LIN(gateway_msg_t *msg);

error_status Gateway_LIN_to_CAN(gateway_msg_t *msg);



#endif
