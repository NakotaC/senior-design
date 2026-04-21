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

int main(void) {
    oi_init();
    uart_init();
    timer_init();

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint16_t left_encoder = 0;
    uint16_t right_encoder = 0;

    // uint8_t cliff_left = 0;
    // uint8_t cliff_right = 0;

    // uint16_t IMU_Distance = 0;
    // uint16_t IMU_Angle = 0;

oi_packet_t oi_packet = {0};



    while(1) {
        
    //      oi_setWheels(100, 100);

    //    simple_delay(10000000);

        oi_update(&oi_packet);
        bump_left = oi_packet.bump_L;
        bump_right = oi_packet.bump_R;

        left_encoder = oi_packet.left_encoder;
        right_encoder = oi_packet.right_encoder;

        oi_setWheels(100, 100);

        if(bump_left == 1 || bump_right == 1){
            oi_setWheels(-100, -100);
            simple_delay(1000);
            oi_setWheels(100, -100);
            simple_delay(1000);
        }


    }
}
