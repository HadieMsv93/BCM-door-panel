
import can_doorPanel
import lin_doorPanel
import param_doorPanel
import lin_driver



class gateway:
	
    def __init__(self):
		
        #object composition >>> class inheritance
        #initialize LIN Bus
        self.lin = lin_driver.lin_driver()
        #use LIN command and status
        self.lin_door = lin_doorPanel.lin_door()
        #CAN
        self.can_door = can_doorPanel.can_door()



    #set value to door_msg dictionary 
    #id, seat numbe, command, position
    #return a tuple : Tuple[int, Any]
    def GateWay_CAN_to_LIN(self, id, seat_number, command):
 
        if id == param_doorPanel.CAN_COMMAND_ID["CAN_WINDOW_CMD"]:
            response = self.lin_door.LIN_SendCommand_Window(seat_number, command)

        elif id == param_doorPanel.CAN_COMMAND_ID["CAN_DOOR_CMD"]:
            response = self.lin_door.LIN_SendCommand_Door(seat_number, command)

        elif id == param_doorPanel.CAN_COMMAND_ID["CAN_MIRROR_CMD"]:
            response = self.lin_door.LIN_SendCommand_Mirror(seat_number, command)

        elif id == param_doorPanel.CAN_STATUS_ID["CAN_WINDOW_STATUS"]:
                response = self.lin_door.LIN_GetStatus_Window()

        elif id == param_doorPanel.CAN_STATUS_ID["CAN_DOOR_STATUS"]:
                response = self.lin_door.LIN_GetStatus_Door()

        elif id == param_doorPanel.CAN_STATUS_ID["CAN_MIRROR_STATUS"]:
                response = self.lin_door.LIN_GetStatus_Mirror()
    
        return response


    def Gateway_LIN_to_CAN(self, id, seat_number, command, position):

        if id == param_doorPanel.LIN_COMMAND_ID["LIN_WINDOW_CMD"]:
            response = self.can_door.CAN_GetCommand_Window()
                
        elif id == param_doorPanel.LIN_COMMAND_ID["LIN_DOOR_CMD"]:
            response = self.can_door.CAN_GetCommand_Door()
            
        elif id == param_doorPanel.LIN_COMMAND_ID["LIN_MIRROR_CMD"]:
            response = self.can_door.CAN_GetCommand_Mirror()
            
        elif id == param_doorPanel.LIN_STATUS_ID["LIN_WINDOW_STATUS"]:
            response = self.can_door.CAN_SendStatus_Window(seat_number, command, position)
            
        elif id == param_doorPanel.LIN_STATUS_ID["LIN_DOOR_STATUS"]:
            response = self.can_door.CAN_SendStatus_Door(seat_number, command)
                                        
        elif id == param_doorPanel.LIN_STATUS_ID["LIN_MIRROR_STATUS"]:
            response = self.can_door.CAN_SendStatus_Door(seat_number, command)
    
        return response

