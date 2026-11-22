try:
    from typing import Any, Optional, List, Tuple
except ImportError:
    pass

import param_doorPanel
import lin_driver




class lin_door:

    def __init__(self):

        #object composition >>> class inheritance
        self.lin = lin_driver.lin_driver()

    #window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
    def LIN_SendCommand_Window(self, seat, command):

        data = bytearray(2)
        data[0] = seat
        data[1] = command
        id = param_doorPanel.LIN_COMMAND_ID["LIN_WINDOW_CMD"]

        if self.lin.LIN_Master_Response(id, data) == param_doorPanel.ERROR:
            return param_doorPanel.ERROR 


    def LIN_GetStatus_Window(self) -> Tuple[int, Any]:

        id = param_doorPanel.LIN_STATUS_ID["LIN_WINDOW_STATUS"]

        if self.lin.LIN_Master_Request(id, 3) == None:
            err =  param_doorPanel.ERROR 
        #if not error is occured
        data = self.lin.LIN_Master_Request(id, 3)

        return err, data


    #door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
    def LIN_SendCommand_Door(self, seat, command):

        data = bytearray(2)
        data[0] = seat
        data[1] = command
        id = param_doorPanel.LIN_COMMAND_ID["LIN_DOOR_CMD"]

        if self.lin.LIN_Master_Response(id, data) == param_doorPanel.ERROR:
            return param_doorPanel.ERROR 
        

    def LIN_GetStatus_Door(self) -> Tuple[int, Any]:

        id = param_doorPanel.LIN_STATUS_ID["LIN_DOOR_STATUS"]

        if self.lin.LIN_Master_Request(id, 2) == None:
            err =  param_doorPanel.ERROR 
        #if not error is occured
        data = self.lin.LIN_Master_Request(id, 2)

        return err, data



    #mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
    def LIN_SendCommand_Mirror(self, seat, command):

        data = bytearray(2)
        data[0] = seat
        data[1] = command
        id = param_doorPanel.LIN_COMMAND_ID["LIN_MIRROR_CMD"]

        if self.lin.LIN_Master_Response(id, data) == param_doorPanel.ERROR:
            return param_doorPanel.ERROR 



    def LIN_GetStatus_Mirror(self) -> Tuple[int, Any]:

        id = param_doorPanel.LIN_STATUS_ID["LIN_MIRROR_STATUS"]

        if self.lin.LIN_Master_Request(id, 2) == None:
            err =  param_doorPanel.ERROR 
        #if not error is occured
        data = self.lin.LIN_Master_Request(id, 2)

        return err, data


