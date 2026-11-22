
#ERROR STATUS
ERROR   = 0
SUCCESS = 1


#*************** CAN IDs ********************

#BIT 3 = 0
CAN_COMMAND_ID = {
                        "CAN_WINDOW_CMD"	: 0x350,
                        "CAN_DOOR_CMD"		: 0x360,
                        "CAN_MIRROR_CMD"	: 0x370
                    } 


#BIT 3 = 1
CAN_STATUS_ID = {
                    "CAN_WINDOW_STATUS" 	: 0x380,
                    "CAN_DOOR_STATUS" 	    : 0x390,
                    "CAN_MIRROR_STATUS" 	: 0x3A0
                } 


#*************** LIN IDs ********************

#BIT 3 = 0
LIN_COMMAND_ID = {
                    "LIN_WINDOW_CMD"	: 0x05,
                    "LIN_DOOR_CMD"		: 0x06,
                    "LIN_MIRROR_CMD"	: 0x07
                }


#BIT 3 = 1
LIN_STATUS_ID = {
                    "LIN_WINDOW_STATUS" 	: 0x08,
                    "LIN_DOOR_STATUS" 	    : 0x09,
                    "LIN_MIRROR_STATUS" 	: 0x0A
                }


#***************** COMMAND & STATUS *****************

SEAT_POSITION = {
                    "SIDE_DRIVER"	    : 0x01,
                    "SIDE_COPILOT"	    : 0x02,
                    "SIDE_REAR_LEFT"    : 0x04,
                    "SIDE_REAR_RIGHT"	: 0x08,
                    "SIDE_ALL"		    : 0x0F
                }



#window
#command : move : up/down, front left window, front right window, back right window, back left window
#status : MOVING_UP, MOVING_DOWN, WINDOW_POSITION:%d, SIDE_DRIVER, SIDE_PASSENGER_FRONT, SIDE_PASSENGER_BACK_LEFT, SIDE_PASSENGER_BACK_RIGHT
#Data : byte 0 = seats, byte 1 = move, byte 2 = position percentage
WINDOW_CMD = {
                "WINDOW_MOVE_UP"		: 0x01,
                "WINDOW_MOVE_DOWN"		: 0x02,
                "WINDOW_AUTO_CLOSE"		: 0x04,
                "WINDOW_AUTO_OPEN"		: 0x08,
                "WINDOW_STOP"			: 0xF0
            }

WINDOW_STATUS = {
                "WINDOW_MOVING_UP"			: 0x01,
                "WINDOW_MOVING_DOWN"		: 0x02,
                "WINDOW_FULLY_CLOSED"		: 0x04,
                "WINDOW_FULLY_OPENED"		: 0x08,
                "WINDOW_STOPPED"			: 0xF0
            }


#door
#command : 4 doors SEPERATELY : child security lock : inside : lock and outside : open, lock/unlock : connect/disconnect electrical circuit, open/close : physical position
#status : CHILD_LOCKED, CHILD_UNLOCKED, LOCKED, UNLOCKED, OPENED, CLOSED
#Data : byte 0 = seats, byte 1 = move
DOOR_CMD = {
                "DDOR_LOCK_ELECTRICAL"			: 0x01,
                "DDOR_UNLOCK_ELECTRICAL"		: 0x02,
                "DDOR_OPEN_REQUEST_PHYSICAL"	: 0x04,
                "DDOR_CLOSE_REQUEST_PHYSICAL"	: 0x08,
                "DDOR_CHILD_SECURITY_LOCK"		: 0x10,
                "DDOR_CHILD_SECURITY_UNLOCK"	: 0x20
        } 

DOOR_STATUS = {
                "DDOR_LOCKED_ELECTRICALLY"		: 0x01,
                "DDOR_UNLOCKED_ELECTRICALLY"	: 0x02,
                "DDOR_OPENED_PHYSICALLY"		: 0x04,
                "DDOR_CLOSED_PHYSICALLY"		: 0x08,
                "DDOR_CHILD_SECURITY_LOCKED"	: 0x10,
                "DDOR_CHILD_SECURITY_UNLOCKED"	: 0x20
            } 



#side mirror
#command : move : x-axis : right/left, y-axis : up/down, fold, unfold - heater : on/off, left mirror, right mirror
#status : MOVING_UP, MOVING_DOWN, MOVING_RIGHT, MOVING_LEFT, FOLDED, UNFOLDED, HEATING_ON, HEATING_OFF, SIDE_DRIVER, SIDE_PASSENGER_FRONT
#Data : byte 0 = seats, byte 1 = move
MIRROR_CMD = {
                "MIRROR_MOVE_RIGHT"		: 0x01,
                "MIRROR_MOVE_LEFT"		: 0x02,
                "MIRROR_MOVE_UP"		: 0x04,
                "MIRROR_MOVE_DOWN"		: 0x08,
                "MIRROR_FOLD"			: 0x10,
                "MIRROR_UNFOLD"			: 0x20,
                "MIRROR_HEAT_ON"		: 0x40,
                "MIRROR_HEAT_OFF"		: 0x80,
                "MIRROR_STOP"			: 0xF0
            }


MIRROR_STATUS = {
                    "MIRROR_MOVING_RIGHT"	    : 0x01,
                    "MIRROR_MOVING_LEFT"	    : 0x02,
                    "MIRROR_MOVING_UP"		    : 0x04,
                    "MIRROR_MOVING_DOWN"	    : 0x08,
                    "MIRROR_FOLDED_MIRROR"	    : 0x10,
                    "MIRROR_UNFOLDED_MIRROR"    : 0x20,
                    "MIRROR_HEATING_ON"		    : 0x40,
                    "MIRROR_HEATING_OFF"	    : 0x80,
                    "MIRROR_STOPPED"		    : 0xF0
                }





