/* main.c */
#include <stdint.h>
#include <time.h>
#include "Timer.h"
#include <stdio.h>
#include "spi.h"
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
    spi_master_init();
    uart_init();
    timer_init();

    //Enable UART0
    ConfigureUART0();

    // Ensure CS starts deselected (High)
    spi_cs_deselect();

    UARTprintf("\n\r=== Tiva -> Nucleo Echo Test ===\n\r");

    uint8_t opcode = 0;
    uint8_t rx_uart = 0;
    uint8_t rx_echo = 0;
    char debug_buf[150];

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint8_t cliff_left = 0;
    uint8_t cliff_right = 0;

    uint32_t start_time, end_time, delta_time  = 0;

    //
    // Enable the GPIO port that is used for the on-board LED.
    //
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);

    //
    // Check if the peripheral access is enabled.
    //
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF))
    {
    }

    //
    // Enable the GPIO pin for the LED (PF3).  Set the direction as output, and
    // enable the GPIO pin for digital function.
    //
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_3);



    while(1) {
        //Get command from Term
        rx_uart = UARTgetc();
        opcode = rx_uart - '0';
        // send
        
        start_time = timer_getMicros();
        spi_cs_select();       // pull select low
        spi_transfer(opcode); // Send opcode
        spi_cs_deselect();     // pull select high
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, GPIO_PIN_3);
        // wait for nucleo
        simple_delay(500);

        //Read data
        switch (opcode) {
            //All data
        case 0:
         spi_cs_select();       // select low
            bump_left = spi_transfer(0xFF);
            bump_right = spi_transfer(0xFF);
            cliff_left = spi_transfer(0xFF);
            cliff_right = spi_transfer(0xFF);
             spi_cs_deselect();     // select high
              end_time = timer_getMicros();
              if (end_time < start_time) {
                delta_time = (65535 - start_time) + end_time;
                } else {
                delta_time = end_time - start_time;
                }
                timer_stop();
           sprintf(debug_buf, "Sent: all_sensors | Recv: bump_left %d, bump_right %d\n\r     cliff_left %d, cliff_right %d in %d MicroSeconds\n\r\n\r\0", bump_left, bump_right, cliff_left, cliff_right, delta_time);
        break;
        //bump
        case 1:
            spi_cs_select();       // select low
            bump_left = spi_transfer(0xFF);
            bump_right = spi_transfer(0xFF);
            spi_cs_deselect();     // select high
            timer_stop();
        sprintf(debug_buf, "Sent: bump | Recv: left %d, right %d\n\r\n\r\0", bump_left, bump_right);
        break;

        default:
        break;
        }


        UARTprintf("%s", debug_buf);


        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, 0x0);
        simple_delay(500000);
    }
}
