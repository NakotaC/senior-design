// /*
// *
// *   uart.c
// *
// *
// *
// *   @author
// *   @date
// */

// #include <inc/tm4c123gh6pm.h>
// #include <stdint.h>
// #include "uart.h"
// #include <stdbool.h>
// #include "inc/hw_memmap.h"
// #include "inc/hw_types.h"
// #include "driverlib/debug.h"
// #include "driverlib/fpu.h"
// #include "driverlib/gpio.h"
// #include "driverlib/pin_map.h"
// #include "driverlib/rom.h"
// #include "driverlib/rom_map.h"
// #include "driverlib/sysctl.h"
// #include "driverlib/uart.h"
// #include "utils/uartstdio.h"

// #define BIT2 0x2


// void uart_init(void){
// 	//TODO
//   //enable clock to GPIO port B
//   SYSCTL_RCGCGPIO_R |= BIT2;

//   //enable clock to UART1
//   SYSCTL_RCGCUART_R |= BIT2;

//   //wait for GPIOB and UART1 peripherals to be ready
//   while ((SYSCTL_PRGPIO_R & BIT2) == 0) {};
//   while ((SYSCTL_PRUART_R & BIT2) == 0) {};

//   //enable alternate functions on port B pins
//   GPIO_PORTB_AFSEL_R |= 0x3;

//   //enable digital functionality on port B pins
//   GPIO_PORTB_DEN_R |= 0x3;

//   //enable UART1 Rx and Tx on port B pins
//   GPIO_PORTB_PCTL_R &= ~0x000000FF;     // Force 0's in the desired locations
//   GPIO_PORTB_PCTL_R |= 0x11;

//   //calculate baud rate
//   uint16_t iBRD = 0x8; //use equations
//   uint16_t fBRD = 0x2C; //use equations

//   //turn off UART1 while setting it up
//   UART1_CTL_R &= ~0x1;

//   //set baud rate
//   //note: to take effect, there must be a write to LCRH after these assignments
//   UART1_IBRD_R = iBRD;
//   UART1_FBRD_R = fBRD;

//   //set frame, 8 data bits, 1 stop bit, no parity, no FIFO
//   //note: this write to LCRH must be after the BRD assignments
//   UART1_LCRH_R = 0x60;

//   //use system clock as source
//   //note from the datasheet UARTCCC register description:
//   //field is 0 (system clock) by default on reset
//   //Good to be explicit in your code
//   UART1_CC_R = 0x0;

//   //re-enable UART1 and also enable RX, TX (three bits)
//   //note from the datasheet UARTCTL register description:
//   //RX and TX are enabled by default on reset
//   //Good to be explicit in your code
//   //Be careful to not clear RX and TX enable bits
//   //(either preserve if already set or set them)
//   UART1_CTL_R |= 0x0301;

// }

// void uart_sendChar(char data){
// 	//TODO
//     while(UART1_FR_R & 0x20){
//     }

//     UART1_DR_R = data;
// }

// char uart_receive(void){
// 	//TODO
//     char data = 0;

//     while(UART1_FR_R & UART_FR_RXFE){
//     }
//     data = (char)(UART1_DR_R & 0xFF);

//     return data;
// }

// char uart_receive_nonblocking(void){
//     char data = (char)(UART1_DR_R & 0xFF);

//     return data;
// }

// void uart_sendStr(const char *data){
// 	//TODO for reference see lcd_puts from lcd.c file
//     while(*data != '\0'){
//         uart_sendChar(*data);
//         data++;
//     }
// }

// void ConfigureUART0(void)
// {
//     //
//     // Enable the GPIO Peripheral used by the UART.
//     //
//     MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

//     //
//     // Enable UART0
//     //
//     MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

//     //
//     // Configure GPIO Pins for UART mode.
//     //
//     MAP_GPIOPinConfigure(GPIO_PA0_U0RX);
//     MAP_GPIOPinConfigure(GPIO_PA1_U0TX);
//     MAP_GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

//     //
//     // Use the internal 16MHz oscillator as the UART clock source.
//     //
//     UARTClockSourceSet(UART0_BASE, UART_CLOCK_PIOSC);

//     //
//     // Initialize the UART for console I/O.
//     //
//     UARTStdioConfig(0, 115200, 16000000);
// }
#include "uart.h"
#include <stdint.h>
#include <stdbool.h>      
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/uart.h"
#include "driverlib/pin_map.h"

void uart_init(void) {
    // Enable UART0 and GPIOA clocks
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    // Wait for peripherals to be ready
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0));
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));

    // Configure PA0 (RX) and PA1 (TX) for UART
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    // Configure UART: 115200 baud, 8N1
    UARTConfigSetExpClk(
        UART0_BASE,
        SysCtlClockGet(),
        115200,
        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE
    );

    UARTEnable(UART0_BASE);
}

void uart_sendChar(char c) {
    UARTCharPut(UART0_BASE, c);
}

void uart_sendStr(const char *str) {
    while (*str) {
        UARTCharPut(UART0_BASE, *str++);
    }
}

void uart_sendInt(int num) {
    if (num < 0) {
        uart_sendChar('-');
        num = -num;
    }

    if (num == 0) {
        uart_sendChar('0');
        return;
    }

    char buf[12];
    int i = 0;

    while (num > 0) {
        buf[i++] = '0' + (num % 10);
        num /= 10;
    }

    // Digits are reversed, print backwards
    while (i--) {
        uart_sendChar(buf[i]);
    }
}

