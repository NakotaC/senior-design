/* main.c */
#include <stdint.h>
#include <time.h>
#include "Timer.h"
#include <stdio.h>
#include "open_interface.h"
#include "uart.h"
#include "inc/hw_memmap.h"
#include "driverlib/debug.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

void simple_delay(uint32_t count) {
    volatile uint32_t i;
    for (i = 0; i < count; i++);
}

int main(void) {
    oi_init();
    uart_init();
    timer_init();

    char temp_buff[100];

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint8_t cliff_left = 0;
    uint8_t cliff_right = 0;

    uint16_t IMU_Distance = 0;
    uint16_t IMU_Angle = 0;

    

    while(1) {
       


    }
}
