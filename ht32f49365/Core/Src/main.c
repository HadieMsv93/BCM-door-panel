#include "gateway_doorPanel.h"

#include "ht32f493x5_clock.h"



int main(void)
{

    //initialize
    system_clock_config();
    delay_init();
    Gateway_CAN_LIN_Init();
    

    //send command from BCM to door panel
	gateway_msg_t bcm_msg;
    
    //close all window automatically
    bcm_msg.id					= CAN_WINDOW_CMD;
    bcm_msg.payload.seat_number	= SIDE_ALL;
    bcm_msg.payload.command		= WINDOW_AUTO_CLOSE;

    GateWay_CAN_to_LIN(&bcm_msg);

    while(1)
    {

    }

}