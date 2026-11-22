
#include <stdbool.h>

#include "Peripherals/SysTick/Inc/clock_config.h"

#include "driverlib/sysctl.h"
#include "driverlib/systick.h"




//External crystal : 16 MHZ
//PLL
//system devider
void SystemClockConfig(void)
{
    //fixed PLL : 400 MHz, MAX System clock : 80 MHz, internal divided : 2 -> 2.5
    SysCtlClockSet(SYSCTL_OSC_MAIN | SYSCTL_USE_PLL |SYSCTL_XTAL_16MHZ | SYSCTL_SYSDIV_2_5);
}



/************************* system tick timer ************************************/

//increment value
volatile static uint32_t mili_tick = 0;

//systick ISR
//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
void SysTick_Handler(void)
{
    mili_tick++;

}


void SysTick_Init(void)
{
    //disable system tick during the configuration
    SysTickDisable();
    //system clock = 80 MHz, 1 mSec = 1 KHz -> period = 79999 + 1
    SysTickPeriodSet((SysCtlClockGet() / 1000) - 1);
    
    //when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
    //system tick interrupt service routine
    //SysTickIntRegister(SysTick_Handler);

    //enable system tick interrupt every 1 mili second 
    SysTickIntEnable();
    //enable system tick timer
    SysTickEnable();
}


uint32_t SysTick_GetTick(void)
{
    return mili_tick;
}


/**************************** Delay *******************************/

void Delay_ms(uint32_t dly_ms)
{
    uint32_t start_time;
    start_time = mili_tick;

    while((mili_tick - start_time) < dly_ms)
    {

    }
}


void Delay_us(uint32_t dly_us)
{
    //3 clocks per loop
    uint32_t micro_one = (SysCtlClockGet() / 3) / 1000000;
    SysCtlDelay(micro_one * dly_us);
}

