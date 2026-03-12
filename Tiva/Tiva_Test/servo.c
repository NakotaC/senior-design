/*
 * servo.c
 *
 *  Created on: Apr 10, 2025
 *      Author: apmiller
 */

#include "servo.h"

#define BIT1 0x2
#define BIT5 0x20

void servo_init(void){
    SYSCTL_RCGCGPIO_R |= BIT1 ; //enable clock to gpio portb
    while ((SYSCTL_PRGPIO_R & BIT1) == 0) {}; //wait until port ready

    GPIO_PORTB_DEN_R |= BIT5; // digital enable portb pin 5
    GPIO_PORTB_DIR_R |= BIT5; //set direction as output
    GPIO_PORTB_AFSEL_R |= BIT5; // enable alternate function pin 5

    GPIO_PORTB_PCTL_R |= 0x700000; // set timer in pctl pin 5 (timer1B)

    SYSCTL_RCGCTIMER_R |= BIT1;// enable clock for timer
    while((SYSCTL_PRTIMER_R & BIT1) == 0){}; //wait until timer ready

    TIMER1_CTL_R |= 0xC00; // this is probably wrong
    TIMER1_CFG_R |= 0x4; // enable 16 bit config
    TIMER1_TBMR_R |= 0x000A; //also could be wrong

    TIMER1_TBPR_R = 0x04; //load prescaler
    TIMER1_TBILR_R = 0xE200; //load timer (combined make 0x4E200)

    //    angle -> seconds -> clock cycles
    //    90 -> 1.5 ms -> 24000 //set difference below?
    TIMER1_TBPMR_R  = 0x04;
    TIMER1_TBMATCHR_R = 0x8440;

    TIMER1_CTL_R |= 0x100;
}

int turnDegree(int degree){
    float seconds = ((degree/180.0)*0.001)+ 0.001;

    int originalMinCycles = 0.001 * 16000000; //¿
    int originalMaxCycles = 0.002 * 16000000;

    int range = originalMaxCycles - originalMinCycles;
    int matchVal = (degree/180) * range;
    //1.5 ms or 0.0015 s
    int clockCycles = seconds * 16000000;

    matchVal = 320000 - clockCycles;

    TIMER1_TBPMR_R  = matchVal>>16;
    TIMER1_TBMATCHR_R = matchVal & 0xFFFF;

    return clockCycles;
}

void servoCal(void){
    uint8_t button;
    int currentDegree = 90;
    int calSide = 0;//0 for right, 1 for left
    int rightCalVal, leftCalVal;
    button_init();
    lcd_printf("B1 to turn left\nB2 to turn right\nB4 to save value");
    button = button_getButton();

    while(1){
        button = button_getButton();
        if(button == 1){
            turnDegree(currentDegree +1);
            currentDegree++;
            button=0;
        } else if(button == 2){
            turnDegree(currentDegree -1);
            currentDegree--;
            button=0;
        } else if(button == 4){
            button = 0;
            if(calSide == 1){
                leftCalVal = turnDegree(currentDegree);
                break;
            }
            rightCalVal = turnDegree(currentDegree);
        }
    }
    lcd_printf("right value: %d\nleft value: %d\n", rightCalVal, leftCalVal);
}
