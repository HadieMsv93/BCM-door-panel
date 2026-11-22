try:
    from typing import Any, Optional, List, Tuple
except ImportError:
    pass

#mcp2515 - spi 
import time
import sys
from machine import SPI, Pin
from canbus import Can, CanError, CanMsg, CanMsgFlag
import param_doorPanel



class can_door:

    def __init__(self):

        #initialize SPI
        self.spi = SPI(0,baudrate=100000,polarity=0,phase=0,bits=8,firstbits=SPI.MSB,sck=Pin(18),mosi=Pin(19),miso=Pin(16))
        self.cs = Pin(17, Pin.OUT)

        # setup CAN controller module
        self.can = Can(spi=self.spi,spics=self.cs)
        # Initialize CAN bus clock parameters
        self.resp = self.can.begin()
        #check error receiption
        if self.resp != CanError.ERROR_OK:
            print("An Error Occured when initializing CAN Bus!")
            sys.exit(1)
        print("CAN Bus initialized successfully!")

        #set mask filter - not extended ID
        self.mask_std = 0x0300
        self.is_extd = False
        self.can.init_mask(0,self.mask_std,self.is_extd)


    #window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
    def CAN_GetCommand_Window(self) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_WINDOW_CMD"]

        if self.can.recv():
        
            #receive CAN frame 
            err, msg = self.can.recv()
            #check error
            if err == CanError.ERROR_OK:
                err = param_doorPanel.SUCCESS
            err = param_doorPanel.ERROR

            #check id
            if msg.can_id != id:
                err = param_doorPanel.SUCCESS

        return err, msg
    

    def CAN_SendStatus_Window(self, seat_number, command, position) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_WINDOW_STATUS"]
        data = (seat_number, command, position)
        #CAN frame
        msg = CanMsg(id=id, data=data)
        #send to CAN Bus
        err = self.can.send(msg)
        #check error
        if err == CanError.ERROR_OK:
            err = param_doorPanel.SUCCESS
        err = param_doorPanel.ERROR

        return err, msg


    #door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
    def CAN_GetCommand_Door(self) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_DOOR_CMD"]

        if self.can.recv():
        
            #receive CAN frame 
            err, msg = self.can.recv()
            #check error
            if err == CanError.ERROR_OK:
                err = param_doorPanel.SUCCESS
            err = param_doorPanel.ERROR

            #check id
            if msg.can_id != id:
                err = param_doorPanel.SUCCESS

        return err, msg


    def CAN_SendStatus_Door(self, seat_number, command) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_DOOR_STATUS"]
        data = (seat_number, command)
        #CAN frame
        msg = CanMsg(id=id, data=data)
        #send to CAN Bus
        err = self.can.send(msg)
        #check error
        if err == CanError.ERROR_OK:
            err = param_doorPanel.SUCCESS
        err = param_doorPanel.ERROR

        return err, msg
	


    #mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
    def CAN_GetCommand_Mirror(self) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_MIRROR_CMD"]

        if self.can.recv():
        
            #receive CAN frame 
            err, msg = self.can.recv()
            #check error
            if err == CanError.ERROR_OK:
                err = param_doorPanel.SUCCESS
            err = param_doorPanel.ERROR

            #check id
            if msg.can_id != id:
                err = param_doorPanel.SUCCESS

        return err, msg
    

    def CAN_SendStatus_Mirror(self, seat_number, command) -> Tuple[int, Any]:

        #head frame
        id = param_doorPanel.CAN_STATUS_ID["CAN_DOOR_STATUS"]
        data = (seat_number, command)
        #CAN frame
        msg = CanMsg(id=id, data=data)
        #send to CAN Bus
        err = self.can.send(msg)
        #check error
        if err == CanError.ERROR_OK:
            err = param_doorPanel.SUCCESS
        err = param_doorPanel.ERROR

        return err, msg






        



