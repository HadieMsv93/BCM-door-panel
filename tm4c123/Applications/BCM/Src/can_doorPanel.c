#include <stdlib.h>
#include <stdbool.h>

#include "Applications/BCM/Inc/can_doorPanel.h"

#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/can.h"
#include "driverlib/interrupt.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "inc/hw_can.h"



//message number in CANINT register 
#define CAN_MSG_NUM_WINDOW_CMD				1
#define CAN_MSG_NUM_WINDOW_STS				2
#define CAN_MSG_NUM_DOOR_CMD				3
#define CAN_MSG_NUM_DOOR_STS				4
#define CAN_MSG_NUM_MIRROR_CMD				5
#define CAN_MSG_NUM_MIRROR_STS				6



//received command from CAN network
volatile uint8_t buf_window_cmd[2];
volatile uint8_t buf_window_sts[3];
volatile uint8_t buf_door_cmd[2];
volatile uint8_t buf_door_sts[2];
volatile uint8_t buf_mirror_cmd[2];
volatile uint8_t buf_mirror_sts[2];

//error flag
volatile uint8_t flag_error = 0;
//Error handling -> get CANSTS register
volatile uint32_t reg_status_control = 0;

//a flag to check receive / transmit message is occure
//each CAN ID has a separate message object buffer 
volatile uint8_t flag_window_cmd = 0;
volatile uint8_t flag_window_sts = 0;
volatile uint8_t flag_door_cmd = 0;
volatile uint8_t flag_door_sts = 0;
volatile uint8_t flag_mirror_cmd = 0;
volatile uint8_t flag_mirror_sts = 0;
//counting data length to check send / receive full of data successfully
volatile uint8_t count_window_cmd = 0;
volatile uint8_t count_window_sts = 0;
volatile uint8_t count_door_cmd = 0;
volatile uint8_t count_door_sts = 0;
volatile uint8_t count_mirror_cmd = 0;
volatile uint8_t count_mirror_sts = 0;

//CAN message
static tCANMsgObject Msg_window_cmd = {0}; 
static tCANMsgObject Msg_window_sts = {0}; 
static tCANMsgObject Msg_door_cmd = {0}; 
static tCANMsgObject Msg_door_sts = {0};
static tCANMsgObject Msg_mirror_cmd = {0};  
static tCANMsgObject Msg_mirror_sts = {0};  



//CAN ISR
void CAN0_IRQHandler(void)
{
	uint32_t status;

	//get status of CAN interrupt source - CANINT register
	//if choose CAN_INT_STS_OBJECT then read CANMSG1INT & CANMSG2INT
	status = CANIntStatus(CAN0_BASE, CAN_INT_STS_CAUSE);

	//CANINT REG : 0:pending, 0x8000:status, 1-64:message number
	//check status flag that any error is occured
	if(status == CAN_INT_INTID_STATUS)
	{
		//clear the status flag by reading status register
		reg_status_control = CANStatusGet(CAN0_BASE, CAN_STS_CONTROL);

		//an error is occure
		flag_error = 1;
	}
	
	
	//check status if CAN receive successfully for message 1
	else if(status == CAN_MSG_NUM_WINDOW_CMD)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_WINDOW_CMD);

		//receive CAN frame in interrupt mode
		CANMessageGet(CAN0_BASE, CAN_MSG_NUM_WINDOW_CMD, &Msg_window_cmd, 0);

		//message is received
		flag_window_cmd = 1;
		//counting data
		count_window_cmd++;
		//no error 
		flag_error = 0;
	}
	//check status if CAN send successfully for message 2
	else if(status == CAN_MSG_NUM_WINDOW_STS)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_WINDOW_STS);

		//message is received
		flag_window_sts = 1;
		//counting data
		count_window_sts++;
		//no error 
		flag_error = 0;
	}
	
	//check status if CAN receive successfully for message 3
	else if(status == CAN_MSG_NUM_DOOR_CMD)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_DOOR_CMD);

		//receive CAN frame in interrupt mode
		CANMessageGet(CAN0_BASE, CAN_MSG_NUM_DOOR_CMD, &Msg_door_cmd, 0);

		//message is received
		flag_door_cmd = 1;
		//counting data
		count_door_cmd++;
		//no error 
		flag_error = 0;
	}
	//check status if CAN send successfully for message 4
	else if(status == CAN_MSG_NUM_DOOR_STS)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_DOOR_STS);

		//message is received
		flag_door_sts = 1;
		//counting data
		count_door_sts++;
		//no error 
		flag_error = 0;
	}
	
	//check status if CAN receive successfully for message 5
	else if(status == CAN_MSG_NUM_MIRROR_CMD)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_MIRROR_CMD);

		//receive CAN frame in interrupt mode
		CANMessageGet(CAN0_BASE, CAN_MSG_NUM_MIRROR_CMD, &Msg_mirror_cmd, 0);

		//message is received
		flag_mirror_cmd = 1;
		//counting data
		count_mirror_cmd++;
		//no error 
		flag_error = 0;
	}
	//check status if CAN send successfully for message 6
	else if(status == CAN_MSG_NUM_MIRROR_STS)
	{
		//clear the message 1 flag
		CANIntClear(CAN0_BASE, CAN_MSG_NUM_MIRROR_STS);

		//message is received
		flag_mirror_sts = 1;
		//counting data
		count_mirror_sts++;
		//no error 
		flag_error = 0;
	}
}



//initialize CAN bus
error_status CAN_Init(void)
{
	//enable gpio and can clock
	//PB4 : CAN0_RX, PB5 : CAN0_TX
	SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
	SysCtlPeripheralEnable(SYSCTL_PERIPH_CAN0);

	//wait for clock is ready
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB));
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_CAN0));

	//set gpio B as alternative mode
	GPIOPinConfigure(GPIO_PB4_CAN0RX);
	GPIOPinConfigure(GPIO_PB5_CAN0TX);
	//set these pins as PB4:CAN0_RX, PB5:CAN0_TX pins
	GPIOPinTypeCAN(GPIO_PORTB_BASE, GPIO_INT_PIN_4 | GPIO_INT_PIN_5);

	//Initialize CAN0
	CANInit(CAN0_BASE);
	//Configure CAN0 bitrate - 500 k bits per second
	CANBitRateSet(CAN0_BASE, SysCtlClockGet(), 500000);

	//register CAN0 Interrupt service routine function from flash to SRAM
	//CANIntRegister(CAN0_BASE, CAN0_IRQHandler);
	//because we do not need to change ISR, call ISR in startup.c statically
	
	//enable CAN flag
	CANIntEnable(CAN0_BASE, (CAN_INT_MASTER | CAN_INT_STATUS | CAN_INT_ERROR));
	//enable CAN0 in NVIC table
	IntEnable(INT_CAN0_TM4C123);
	//enable global interrupt
	IntMasterEnable();

	//enable CAN0
	CANEnable(CAN0_BASE);
}


//set can filter
//door panel : 0x0300
void CAN_FilterMaskSTD(void)
{
	//each message has own filter and mask IDs
	//TX : initialize message parameters at fisrt time and commit it when want to send data
	//RX : initialize and commit message parameters at first time and use get to receive data
	//receive commands from CAN bus and send statuses to CAN bus

	//window - status
	Msg_window_sts.ui32MsgID	= CAN_WINDOW_STATUS;
	Msg_window_sts.ui32MsgIDMask= 0;
	Msg_window_sts.ui32Flags	= MSG_OBJ_TX_INT_ENABLE;
	Msg_window_sts.ui32MsgLen	= 3;

	//door - status
	Msg_door_sts.ui32MsgID		= CAN_DOOR_STATUS;
	Msg_door_sts.ui32MsgIDMask	= 0;
	Msg_door_sts.ui32Flags		= MSG_OBJ_TX_INT_ENABLE;
	Msg_door_sts.ui32MsgLen		= 2;
	Msg_door_sts.pui8MsgData	= &buf_door_sts[0];

	//mirror - status
	Msg_mirror_sts.ui32MsgID	= CAN_MIRROR_STATUS;
	Msg_mirror_sts.ui32MsgIDMask= 0;
	Msg_mirror_sts.ui32Flags	= MSG_OBJ_TX_INT_ENABLE;
	Msg_mirror_sts.ui32MsgLen	= 2;
	Msg_mirror_sts.pui8MsgData	= &buf_mirror_sts[0];


	//window - command
	Msg_window_cmd.ui32MsgID	= CAN_WINDOW_CMD;
	Msg_window_cmd.ui32MsgIDMask= 0x7FF;
	Msg_window_cmd.ui32Flags	= (MSG_OBJ_TX_INT_ENABLE | MSG_OBJ_USE_ID_FILTER);
	Msg_window_cmd.ui32MsgLen	= 2;
	Msg_window_cmd.pui8MsgData	= &buf_window_cmd[0];
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_WINDOW_CMD, &Msg_window_cmd, MSG_OBJ_TYPE_RX);

	//door - command
	Msg_door_cmd.ui32MsgID		= CAN_DOOR_CMD;
	Msg_door_cmd.ui32MsgIDMask	= 0x7FF;
	Msg_door_cmd.ui32Flags		= (MSG_OBJ_TX_INT_ENABLE | MSG_OBJ_USE_ID_FILTER);
	Msg_door_cmd.ui32MsgLen		= 2;
	Msg_door_cmd.pui8MsgData	= &buf_door_cmd[0];
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_DOOR_CMD, &Msg_door_cmd, MSG_OBJ_TYPE_RX);

	//mirror - command
	Msg_mirror_cmd.ui32MsgID	= CAN_MIRROR_CMD;
	Msg_mirror_cmd.ui32MsgIDMask= 0x7FF;
	Msg_mirror_cmd.ui32Flags	= (MSG_OBJ_TX_INT_ENABLE | MSG_OBJ_USE_ID_FILTER);
	Msg_mirror_cmd.ui32MsgLen	= 2;
	Msg_mirror_cmd.pui8MsgData	= &buf_mirror_cmd[0];
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_MIRROR_CMD, &Msg_mirror_cmd, MSG_OBJ_TYPE_RX);

}




//window	: send command and status -> Data : byte 0 = seats, byte 1 = command/status, byte 2 = position
error_status CAN_GetCommand_Window(door_msg_t *msg)
{
	//check receiving data and error occurrence
	if(flag_window_cmd & !flag_error)
	{
		//clear flags
		flag_window_cmd = 0;

		if(count_window_cmd != 2)
		{
			return ERROR;
		}

		//get function in can ISR -> use buffer
		msg->seat_number 	= buf_window_cmd[0];
		msg->command		= buf_window_cmd[1];

		count_window_cmd = 0;

		return SUCCESS;
	}

	return ERROR;
}

error_status CAN_SendStatus_Window(door_msg_t *msg)
{
	//get data from LIN Bus and send it to CAN Bus
	buf_window_sts[0] = (SEAT_POSITION_t)msg->seat_number;
	buf_window_sts[1] = (WINDOW_STATUS_t)msg->command;
	buf_window_sts[2] = (uint8_t)msg->position;

	Msg_window_sts.pui8MsgData	= buf_window_sts;
	//send data
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_WINDOW_STS, &Msg_window_sts, MSG_OBJ_TYPE_TX);

	if(flag_error)
	{
		return ERROR;
	}

	//wait for ending of transmiting data
	while(!flag_window_sts);
	//clear flags
	flag_window_sts = 0;
	//check 3 bytes data length send
	if(count_window_sts != 3)
	{
		count_window_sts = 0;
		return ERROR;
	}
	count_window_sts = 0;

	return SUCCESS;
}



//door		: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status CAN_GetCommand_Door(door_msg_t *msg)
{
	//check receiving data and error occurrence
	if(flag_door_cmd & !flag_error)
	{
		//clear flags
		flag_door_cmd = 0;

		if(count_door_cmd != 2)
		{
			return ERROR;
		}

		//get function in can ISR -> use buffer
		msg->seat_number 	= buf_door_cmd[0];
		msg->command		= buf_door_cmd[1];

		count_door_cmd = 0;

		return SUCCESS;
	}

	return ERROR;
}

error_status CAN_SendStatus_Door(door_msg_t *msg)
{
	//get data from LIN Bus and send it to CAN Bus
	buf_door_sts[0] = (SEAT_POSITION_t)msg->seat_number;
	buf_door_sts[1] = (WINDOW_STATUS_t)msg->command;

	Msg_door_sts.pui8MsgData	= buf_door_sts;
	//send data
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_DOOR_STS, &Msg_door_sts, MSG_OBJ_TYPE_TX);

	if(flag_error)
	{
		return ERROR;
	}

	//wait for ending of transmiting data
	while(!flag_door_sts);
	//clear flags
	flag_door_sts = 0;
	//check 2 bytes of data length send
	if(count_door_sts != 2)
	{
		count_door_sts = 0;
		return ERROR;
	}
	count_door_sts = 0;

	return SUCCESS;
}


//mirror	: send command and status -> Data : byte 0 = seats, byte 1 = command/status
error_status CAN_GetCommand_Mirror(door_msg_t *msg)
{
	//check receiving data and error occurrence
	if(flag_mirror_cmd & !flag_error)
	{
		//clear flags
		flag_mirror_cmd = 0;

		if(count_mirror_cmd != 2)
		{
			return ERROR;
		}

		//get function in can ISR -> use buffer
		msg->seat_number 	= buf_mirror_cmd[0];
		msg->command		= buf_mirror_cmd[1];

		count_mirror_cmd = 0;

		return SUCCESS;
	}

	return ERROR;
}

error_status CAN_SendStatus_Mirror(door_msg_t *msg)
{
	//get data from LIN Bus and send it to CAN Bus
	buf_mirror_sts[0] = (SEAT_POSITION_t)msg->seat_number;
	buf_mirror_sts[1] = (WINDOW_STATUS_t)msg->command;

	Msg_mirror_sts.pui8MsgData	= buf_mirror_sts;
	//send data
	CANMessageSet(CAN0_BASE, CAN_MSG_NUM_MIRROR_STS, &Msg_mirror_sts, MSG_OBJ_TYPE_TX);

	if(flag_error)
	{
		return ERROR;
	}

	//wait for ending of transmiting data
	while(!flag_mirror_sts);
	//clear flags
	flag_mirror_sts = 0;
	//check 2 bytes of data length send
	if(count_mirror_sts != 2)
	{
		count_mirror_sts = 0;
		return ERROR;
	}
	count_mirror_sts = 0;

	return SUCCESS;
}

