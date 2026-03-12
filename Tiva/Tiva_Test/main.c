/* main.c */
#include <stdint.h>
#include <time.h>
#include "Timer.h"
#include <stdio.h>
#include "spi.h"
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
    spi_master_init();
    uart_init();
    timer_init();
    oi_STM_INT_EN();

    //Enable UART0
    ConfigureUART0();

    // Ensure CS starts deselected (High)
    spi_cs_deselect();

    UARTprintf("\n\r=== Tiva -> Nucleo Echo Test ===\n\r");

    uint8_t opcode = 0;
    uint8_t rx_uart = 0;
    uint8_t rx_echo = 0;
    char debug_buf[250];
    char temp_buff[100];

    uint8_t bump_left = 0;
    uint8_t bump_right = 0;

    uint8_t cliff_left = 0;
    uint8_t cliff_right = 0;

     uint8_t IMU_Distance = 0;
    uint8_t IMU_Angle = 0;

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
        //Get command from Term if there is no hazard detected
        opcode = 0xFF;
        if(hazardDetected){
            opcode = HAZARD_PACKET;
        } else {
        continue;
         rx_uart = UARTgetc();
          opcode = rx_uart;
        }
       
       
        // send
        spi_cs_select();       // pull select low
        spi_transfer(opcode); // Send opcode
        spi_cs_deselect();     // pull select high
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, GPIO_PIN_3);
        // wait for nucleo
        simple_delay(500);
        strcpy(debug_buf, "");
        //Read data
        if(opcode & HAZARD_PACKET){
         spi_cs_select();       // select low
            bump_left = spi_transfer(0xFF);
            bump_right = spi_transfer(0xFF);
            cliff_left = spi_transfer(0xFF);
            cliff_right = spi_transfer(0xFF);
             spi_cs_deselect();     // select high
                  sprintf(temp_buff, "Sent: Hazard | Recv: bump_left %d, bump_right %d\n\r     cliff_left %d, cliff_right %d\n\r", bump_left, bump_right, cliff_left, cliff_right);
                    strcat(debug_buf, temp_buff);
        } 
        if (opcode & IMU_PACKET){
            spi_cs_select();       // select low
            IMU_Distance = spi_transfer(0xFF);
            IMU_Angle = spi_transfer(0xFF);
                  sprintf(temp_buff, "Sent: IMU | Recv: Distance %d, Angle %d\n\r", IMU_Distance, IMU_Angle);

                    strcat(debug_buf, temp_buff);
        }


        UARTprintf("%s", debug_buf);


        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, 0x0);
        simple_delay(500000);
    }
}
