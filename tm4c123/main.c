#include "Peripherals/SysTick/Inc/clock_config.h"
#include "Applications/BCM/Inc/gateway_doorPanel.h"



/**
 * main.c
 */
int main(void)
{
    //initialize
    SystemClockConfig();
    SysTick_Init();
	//BCM
    Gateway_CAN_LIN_Init();
    

    //send command from BCM to door panel
	gateway_msg_t bcm_msg;
    
    //close all window automatically
    bcm_msg.id					= CAN_WINDOW_CMD;
    bcm_msg.payload.seat_number	= SIDE_ALL;
    bcm_msg.payload.command		= WINDOW_AUTO_CLOSE;

    GateWay_CAN_to_LIN(&bcm_msg);

	//wait
	Delay_ms(100);


    while(1)
    {

    }


	return 0;
}
