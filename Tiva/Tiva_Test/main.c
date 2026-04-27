/* main.c */
#include <stdint.h>
#include <time.h>
#include "Timer.h"
#include <stdio.h>
#include "open_interface.h"
#include "uart.h"
#include "movement.h"
#include "inc/hw_memmap.h"
#include "driverlib/debug.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

int main(void){
    oi_init();
    uart_init();
    timer_init();
    simple_delay(5000000);

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint16_t left_encoder = 0;
    uint16_t right_encoder = 0;

oi_packet_t oi_packet = {0};



    while(1) {
        oi_setWheels(100, 100);
        simple_delay(1000);
        oi_update(&oi_packet);
        simple_delay(1000);
        uart_sendStr("BUMP: ");
        uart_sendInt((int)oi_packet.bump_L);
        uart_sendStr("\n");

        if(oi_packet.bump_L){
            move_backward(&oi_packet, 500, 150);
            simple_delay(5000000);
            turn_right(&oi_packet, 90.0, 100);
            simple_delay(5000000);
        }

    //Square 
    // simple_delay(1000000);
    // move_forward(&oi_packet, 1000, 150);
    // simple_delay(5000000);
    // turn_right(&oi_packet, 90.0, 100);

    //bump backup 

    }
}
