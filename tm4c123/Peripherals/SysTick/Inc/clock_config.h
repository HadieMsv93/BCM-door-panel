#ifndef _CLOCK_CONFIGURE_H
#define _CLOCK_CONFIGURE_H

#include <stdint.h>


//External crystal : 16 MHZ
//PLL
void SystemClockConfig(void);


//system timer
void SysTick_Init(void);


uint32_t SysTick_GetTick(void);



//delay
void Delay_ms(uint32_t dly_ms);


void Delay_us(uint32_t dly_us);



#endif