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

        

        if(bump_left == 1){
            //oi_setWheels(0, 0);
            oi_setWheels(-100, -100);
            simple_delay(5000);
            oi_setWheels(100, -100);
            simple_delay(5000);
        }else{
            oi_setWheels(100, 100);
        }

        //ignore for now
        // short angle = 0;

        // // start turning left (left backward, right forward)
        // oi_setWheels(-100, 100);

        // while (angle < 90)
        // {
        //     oi_update(&oi_packet);
        //     bump_left = oi_packet.bump_L;
        //     bump_right = oi_packet.bump_R;

        //     angle += angle_encoder(
        //          oi_packet.left_encoder,
        //          oi_packet.right_encoder
        //     );
        // }

        // oi_setWheels(0, 0);
        // simple_delay(10000);

    }
}
