

#ifndef BCM_INC_DOOR_PANEL_PARAMS_H_
#define BCM_INC_DOOR_PANEL_PARAMS_H_


#include <stdint.h>




#ifndef _ERROR_STATUS_
    #define _ERROR_STATUS_
    typedef enum
    {
        ERROR   = 0,
        SUCCESS = 1
    } error_status;
#endif


/*************** CAN IDs ********************/

//BIT 3 = 0
typedef enum
{
	CAN_WINDOW_CMD		= 0x350,
	CAN_DOOR_CMD		= 0x360,
	CAN_MIRROR_CMD		= 0x370

} CAN_COMMAND_ID_t;


//BIT 3 = 1
typedef enum
{
	CAN_WINDOW_STATUS 	= 0x380,
	CAN_DOOR_STATUS 	= 0x390,
	CAN_MIRROR_STATUS 	= 0x3A0

} CAN_STATUS_ID_t;


/*************** LIN IDs ********************/

//BIT 3 = 0
typedef enum
{
	LIN_WINDOW_CMD		= 0x05,
	LIN_DOOR_CMD		= 0x06,
	LIN_MIRROR_CMD		= 0x07

}LIN_COMMAND_ID_t;


//BIT 3 = 1
typedef enum
{
	LIN_WINDOW_STATUS 	= 0x08,
	LIN_DOOR_STATUS 	= 0x09,
	LIN_MIRROR_STATUS 	= 0x0A

} LIN_STATUS_ID_t;


/***************** COMMAND & STATUS *****************/


typedef enum
{
	SIDE_DRIVER		= 0x01,
	SIDE_COPILOT	= 0x02,
	SIDE_REAR_LEFT	= 0x04,
	SIDE_REAR_RIGHT	= 0x08,
	SIDE_ALL		= 0x0F

} SEAT_POSITION_t;



//window
//command : move : up/down, front left window, front right window, back right window, back left window
//status : MOVING_UP, MOVING_DOWN, WINDOW_POSITION:%d, SIDE_DRIVER, SIDE_PASSENGER_FRONT, SIDE_PASSENGER_BACK_LEFT, SIDE_PASSENGER_BACK_RIGHT
//Data : byte 0 = seats, byte 1 = move, byte 2 = position percentage
typedef enum
{
	WINDOW_MOVE_UP			= 0x01,
	WINDOW_MOVE_DOWN		= 0x02,
	WINDOW_AUTO_CLOSE		= 0x04,
	WINDOW_AUTO_OPEN		= 0x08,
	WINDOW_STOP				= 0xF0

} WINDOW_CMD_t;

typedef enum
{
	WINDOW_MOVING_UP			= 0x01,
	WINDOW_MOVING_DOWN			= 0x02,
	WINDOW_FULLY_CLOSED			= 0x04,
	WINDOW_FULLY_OPENED			= 0x08,
	WINDOW_STOPPED				= 0xF0

} WINDOW_STATUS_t;


//door
//command : 4 doors SEPERATELY : child security lock : inside : lock and outside : open, lock/unlock : connect/disconnect electrical circuit, open/close : physical position
//status : CHILD_LOCKED, CHILD_UNLOCKED, LOCKED, UNLOCKED, OPENED, CLOSED
//Data : byte 0 = seats, byte 1 = move
typedef enum
{
	DDOR_LOCK_ELECTRICAL			= 0x01,
	DDOR_UNLOCK_ELECTRICAL			= 0x02,
	DDOR_OPEN_REQUEST_PHYSICAL		= 0x04,
	DDOR_CLOSE_REQUEST_PHYSICAL		= 0x08,
	DDOR_CHILD_SECURITY_LOCK		= 0x10,
	DDOR_CHILD_SECURITY_UNLOCK		= 0x20

} DOOR_CMD_t;

typedef enum
{
	DDOR_LOCKED_ELECTRICALLY		= 0x01,
	DDOR_UNLOCKED_ELECTRICALLY		= 0x02,
	DDOR_OPENED_PHYSICALLY			= 0x04,
	DDOR_CLOSED_PHYSICALLY			= 0x08,
	DDOR_CHILD_SECURITY_LOCKED		= 0x10,
	DDOR_CHILD_SECURITY_UNLOCKED	= 0x20

} DOOR_STATUS_t;



//side mirror
//command : move : x-axis : right/left, y-axis : up/down, fold, unfold - heater : on/off, left mirror, right mirror
//status : MOVING_UP, MOVING_DOWN, MOVING_RIGHT, MOVING_LEFT, FOLDED, UNFOLDED, HEATING_ON, HEATING_OFF, SIDE_DRIVER, SIDE_PASSENGER_FRONT
//Data : byte 0 = seats, byte 1 = move
typedef enum
{
	MIRROR_MOVE_RIGHT		= 0x01,
	MIRROR_MOVE_LEFT		= 0x02,
	MIRROR_MOVE_UP			= 0x04,
	MIRROR_MOVE_DOWN		= 0x08,
	MIRROR_FOLD				= 0x10,
	MIRROR_UNFOLD			= 0x20,
	MIRROR_HEAT_ON			= 0x40,
	MIRROR_HEAT_OFF			= 0x80,
	MIRROR_STOP				= 0xF0

} MIRROR_CMD_t;


typedef enum
{
	MIRROR_MOVING_RIGHT		= 0x01,
	MIRROR_MOVING_LEFT		= 0x02,
	MIRROR_MOVING_UP		= 0x04,
	MIRROR_MOVING_DOWN		= 0x08,
	MIRROR_FOLDED_MIRROR	= 0x10,
	MIRROR_UNFOLDED_MIRROR	= 0x20,
	MIRROR_HEATING_ON		= 0x40,
	MIRROR_HEATING_OFF		= 0x80,
	MIRROR_STOPPED			= 0xF0

} MIRROR_STATUS_t;





typedef struct
{
	uint8_t seat_number;
	uint8_t command;
	uint8_t position;

} door_msg_t;


#endif /* BCM_INC_DOOR_PANEL_PARAMS_H_ */
