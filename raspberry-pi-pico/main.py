import gateway_doorPanel
import param_doorPanel
import time


def main():


    #door panel gateway class
    bcm_door = gateway_doorPanel.gateway()
	
    #close all window automatically
    id          = param_doorPanel.CAN_COMMAND_ID["CAN_WINDOW_CMD"]
    seat_number = param_doorPanel.SEAT_POSITION["SIDE_ALL"]
    command     = param_doorPanel.WINDOW_CMD["WINDOW_AUTO_CLOSE"]
    #send command from BCM to door panel
    bcm_door.GateWay_CAN_to_LIN(id, seat_number, command)

    #delay 100 ms
    time.sleep_ms(100)