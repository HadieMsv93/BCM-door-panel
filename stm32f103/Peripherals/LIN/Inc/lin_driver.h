#ifndef _LIN_DRIVER_H_
#define _LIN_DRIVER_H_


#include "main.h"


//send break, synchronize field, protected ID, ID, data, checksum
//one master, 15 slaves

typedef struct
{
    //0-63
    char id;
    //data length : 2, 4, 8 bytes
    uint8_t data[8];
    uint8_t data_length;
    //checksum - 1 byte

} lin_frame_t;


//Initialize UART to LIN mode
//HAL_StatusTypeDef LIN_Master_Init(void);


//start LIN communication by sending a LIN Header : break, synch:0x55, PID
HAL_StatusTypeDef LIN_Master_SendHeaderFrame(uint8_t id);


//master send data, ID, data, length
HAL_StatusTypeDef LIN_Master_Response(lin_frame_t *frame);
//master request data
HAL_StatusTypeDef LIN_Master_Request(lin_frame_t *frame);



#endif
