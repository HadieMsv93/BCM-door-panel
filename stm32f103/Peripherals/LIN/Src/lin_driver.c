#include "lin_driver.h"

#include "main.h"


extern UART_HandleTypeDef huart1;


#define LIN_MAX_DATA_LENGTH		8


//UART Receive ISR
volatile uint8_t rx_buffer[1];


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART1)
	{
		HAL_UART_Receive_IT(&huart1, rx_buffer, 1);
	}
}


//send break, synchronize field, protected ID, ID, data, checksum
//one master, 15 slaves
/*
*   ID
*       0-59 or 0x00-0x3B       signals : unconditional / event triggered / sporadic
*       60-61 or 0x3C-0x3D      diagnostic
*       62 or 0x3E              user defined frame - any type of information
*       63 or 0x3F              reserved frame - not be used in LIN2.x
*           size : id
*               2 bytes : ID 0-31
*               4 bytes : ID 32-47
*               8 bytes : ID 48-63
*/



/*************************************************************************************************/

//calculate protected ID : P1 P0 ID5 ID4 ID3 ID2 ID1 ID0
//P0 = ID0^ID1^ID2^ID4, P1 = ~(ID1^ID3^ID4^ID5)
static uint8_t LIN_PIDCalculation(uint8_t id)
{
    uint8_t p0, p1;
    uint8_t id_buf[6];
    uint8_t pid;
    uint8_t i;

    for(i = 0; i < 6; i++)
    {
        id_buf[i] = (id >> i) & 0x01;
    }

    p0 = (id_buf[0] ^ id_buf[1] ^ id_buf[2] ^ id_buf[4]) & 0x01;
    p1 = ~(id_buf[1] ^ id_buf[3] ^ id_buf[4] ^ id_buf[5]) & 0x01;

    pid = id & 0x3F;
    pid |= (p0 << 6) | (p1 << 7);

    return pid;
}

//Calculate checksum :  0xFF - sum of all
//classic without PID
static uint8_t LIN_CheckSumCalculation_Classic(uint8_t *data, uint8_t length)
{
    uint8_t i;
    uint16_t sum = 0;

    for(i = 0; i < length; i++)
    {
        sum += data[i];

        if(sum > 0xFF)
        {
            sum = (sum & 0xFF) + 1;
        }
    }

    return (uint8_t)(~sum);
}

//Enhanced checksum with PID
static uint8_t LIN_CheckSumCalculation_Enhanced(uint8_t pid, uint8_t *data, uint8_t length)
{
    uint8_t i;
    uint16_t sum = pid;

    for(i = 0; i < length; i++)
    {
        sum += data[i];

        if(sum > 0xFF)
        {
            sum = (sum & 0xFF) + 1;
        }
    }

    return (uint8_t)(~sum);
}

/*************************************************************************************************/

//Initialize UART to LIN mode
//HAL_StatusTypeDef LIN_Master_Init(void)



//start LIN communication by sending a LIN Header : break, synch:0x55, PID
HAL_StatusTypeDef LIN_Master_SendHeaderFrame(uint8_t id)
{
	uint8_t pid;
	uint8_t sync = 0x55;

	//calculate PID
	pid = LIN_PIDCalculation(id);

	//send break
	if( HAL_LIN_SendBreak(&huart1) != HAL_OK )
	{
		return HAL_ERROR;
	}
	//send synch
	if( HAL_UART_Transmit(&huart1, &sync, 1, 10) != HAL_OK )
	{
		return HAL_ERROR;
	}
	//send PID
	if( HAL_UART_Transmit(&huart1, &pid, 1, 10) != HAL_OK )
	{
		return HAL_ERROR;
	}

	return HAL_OK;
}


//master send data, ID, data, length - send checksum too
HAL_StatusTypeDef LIN_Master_Response(lin_frame_t *frame)
{
	uint8_t pid;
	uint8_t checksum;

	//check data length
	if(frame->data_length > LIN_MAX_DATA_LENGTH)
	{
		return HAL_ERROR;
	}

	//calculate PID
	pid = LIN_PIDCalculation(frame->id);
	//Calculate enhanced checksum
	checksum = LIN_CheckSumCalculation_Enhanced(pid, frame->data, frame->data_length);

	//send LIN Header frame
	if( LIN_Master_SendHeaderFrame(frame->id) != HAL_OK )
	{
		return HAL_ERROR;
	}

	//send data
	if( HAL_UART_Transmit(&huart1, frame->data, frame->data_length, 100) != HAL_OK )
	{
		return HAL_ERROR;
	}

	//send enhanced checksum
	if( HAL_UART_Transmit(&huart1, &checksum, 1, 10) != HAL_OK )
	{
		return HAL_ERROR;
	}

	return HAL_OK;
}


//master request data - get data and checksum
HAL_StatusTypeDef LIN_Master_Request(lin_frame_t *frame)
{
	uint8_t pid;
	uint8_t checksum, cal_checksum;

	//check data length
	if(frame->data_length > LIN_MAX_DATA_LENGTH)
	{
		return HAL_ERROR;
	}

	//send LIN Header frame
	if( LIN_Master_SendHeaderFrame(frame->id) != HAL_OK )
	{
		return HAL_ERROR;
	}

	//Receive data
	//wait for interrupt
	if(HAL_UART_Receive_IT(&huart1, frame->data, frame->data_length) != HAL_OK)
	{
		return HAL_TIMEOUT;
	}
	//checksum from RxComplete call back
	checksum = rx_buffer[0];


	//UART Receive without interrupt and ISR
	/*
	if( HAL_UART_Receive(&huart1, frame->data, frame->data_length, 50) != HAL_OK)
	{
		return HAL_TIMEOUT;
	}
	//receive checksum
	if( HAL_UART_Receive(&huart1, &checksum, 1, 20) != HAL_OK)
	{
		return HAL_TIMEOUT;
	}
	*/

	//calculate PID
	pid = LIN_PIDCalculation(frame->id);
	//Calculate enhanced checksum
	cal_checksum = LIN_CheckSumCalculation_Enhanced(pid, frame->data, frame->data_length);
	//check receiving data correctly
	if(checksum != cal_checksum)
	{
		return HAL_ERROR;
	}

	return HAL_OK;
}

