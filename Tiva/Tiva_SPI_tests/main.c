/* main.c */
#include <stdint.h>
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

    // Ensure CS starts deselected (High)
    spi_cs_deselect();

    uart_sendStr("\n\r=== Tiva -> Nucleo Echo Test ===\n\r");

    uint8_t tx_char = 'A';
    uint8_t rx_echo = 0;
    char debug_buf[50];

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

     //Enable UART0
    ConfigureUART0();

    while(1) {
        // send
        spi_cs_select();       // pull select low
        spi_transfer(tx_char); // Send 'A'
        spi_cs_deselect();     // pull select high
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, GPIO_PIN_3);
        // wait for nucleo
        simple_delay(2000);

        // Read echo
        spi_cs_select();       // select low
        rx_echo = spi_transfer(0x00); // give data
        spi_cs_deselect();     // select high

        // Verify
        sprintf(debug_buf, "Sent: %c | Recv: %c\n\r", tx_char, rx_echo);
        uart_sendStr(debug_buf);
        UARTprintf("%s", debug_buf);

        // Cycle character
        tx_char++;
        if (tx_char > 'Z') tx_char = 'A';
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, 0x0);
        simple_delay(500000);
    }
}
