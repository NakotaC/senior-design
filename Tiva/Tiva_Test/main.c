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

int main(void){
    oi_init();
    uart_init();
    timer_init();
    simple_delay(10000);
    oi_setWheels(0, 0);

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint16_t left_encoder = 0;
    uint16_t right_encoder = 0;

oi_packet_t oi_packet = {0};



    while(1) {

        oi_update(&oi_packet);
        bump_left = oi_packet.bump_L;
        bump_right = oi_packet.bump_R;

        left_encoder = oi_packet.left_encoder;
        right_encoder = oi_packet.right_encoder;
        oi_distance_encoder(&oi_packet);
         
        double distance = 0;
        double neg = 0;


    
    oi_update(&oi_packet);
    oi_distance_encoder(&oi_packet); 

    oi_setWheels(100, 100);

    while (distance < 1000) {
        uart_sendStr("Distance: ");
        uart_sendInt((int)distance);
        uart_sendStr(" mm\n");
        oi_update(&oi_packet);
        bump_left  = oi_packet.bump_L;
        bump_right = oi_packet.bump_R;
        distance  += oi_distance_encoder(&oi_packet);
    }

    oi_setWheels(0, 0);
    simple_delay(10000000);

    }
}
