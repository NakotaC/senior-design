/*
 * open_interface.h
 *
 * Contains all functionality to interface with the Cymba
 * Communication over SPIX at XMHz
 *
 * @author 
 * @date
 *
 *
 *
 */

#ifndef OPEN_INTERFACE_H_
#define OPEN_INTERFACE_H_

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "Timer.h"
#include <inc/tm4c123gh6pm.h>
#include "lcd.h"


#define M_PI 3.14159265358979323846
#define BIT0        0x01
#define BIT1        0x02
#define BIT2        0x04
#define BIT3        0x08
#define BIT4        0x10
#define BIT5        0x20
#define BIT6        0x40
#define BIT7        0x80

#define HAZARD_PACKET 0x01
#define IMU_PACKET 0x02
#define MOTOR_PACKET 0x03

//Initializes Open Interface
void oi_init(void);

//Updates all of the sensors (Added for backwards compatibility)
void oi_update(void);

void oi_update_packet(uiint8_t packet);

//Initializes the interrupt pin
void oi_STM_Interrupt_EN(void);

void GPIOC_Handler(void);

void spi_master_init(void);

uint8_t spi_transfer(uint8_t data);

void spi_cs_select(void);

void spi_cs_deselect(void);


#endif /* OPEN_INTERFACE_H_ */
