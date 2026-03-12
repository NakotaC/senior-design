/*
 * open_interface.c
 *
 *  Created on: 
 *      Author: 
 */


/*
 * Open Interface
 *
 *  Created on: 
 *      Author: 
 */

#include "open_interface.h"



void oi_STM_INT_EN(void){
SYSCTL_RCGCGPIO_R |= BIT2;                  // enable clock to GPIO Port C
while ((SYSCTL_PRGPIO_R & BIT2) == 0) {};
GPIO_PORTC_DEN_R    |= BIT7;                // digital enable PC7
GPIO_PORTC_DIR_R    &= ~BIT7;               // set PC7 as input
GPIO_PORTC_PUR_R    &= ~BIT7;                // disable pull-up resistor on PC7

//Port C Interrupt Setup
GPIO_PORTC_IM_R     &= ~BIT7;              // mask PC7 interrupt while configuring
GPIO_PORTC_IS_R     &= ~BIT7;              // edge-sensitive (not level)
GPIO_PORTC_IBE_R    &= ~BIT7;              // interrupt controlled by IEV (not both edges)
GPIO_PORTC_IEV_R    |= BIT7;              // trigger on rising edge
GPIO_PORTC_ICR_R    |=  BIT7;              // clear any prior interrupt flag
GPIO_PORTC_IM_R     |=  BIT7;              // unmask PC7 interrupt

//NVIC Setup for Port C (IRQ #2)
NVIC_PRI0_R = (NVIC_PRI0_R & 0xFF0FFFFF) | 0x00200000; // set priority 1 (bits 21-23)
NVIC_EN0_R  |= BIT2;                        // enable IRQ 2 (GPIO Port C)

//Register Handler and Enable Interrupts
IntRegister(INT_GPIOC, GPIOC_Handler);
IntMasterEnable();
}

void GPIOC_Handler(void) {
    if (GPIO_PORTC_MIS_R & BIT7) {       // confirm PC7 triggered
        hazardDetected = 0x01;
        GPIO_PORTC_ICR_R |= BIT7;        // clear the interrupt flag
       
    }
}
