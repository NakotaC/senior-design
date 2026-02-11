/*
 * servo.h
 *
 *  Created on: Apr 10, 2025
 *      Author: apmiller
 */

#ifndef SERVO_H_
#define SERVO_H_

#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>
#include "driverlib/interrupt.h"
#include "button.h"
#include "lcd.h"

void servo_init(void);
int turnDegree(int degree);
void servoCal(void);

#endif /* SERVO_H_ */
