/*
 * spi.h
 *
 *  Created on: Oct 13, 2025
 *      Author: apmiller
 */

#ifndef SPI_H_
#define SPI_H_

#include <inc/tm4c123gh6pm.h>
#include <stdint.h>
#include <stdbool.h>
#include "driverlib/interrupt.h"

extern volatile bool g_spi_data_ready;
extern volatile uint8_t g_spi_rx_byte;

/**
 * @brief Initializes SSI0 as a slave and configures the handshake pin (PC7).
 */
void spi_slave_init(void);

/**
 * @brief Initializes SSI0 as a master
 */
void spi_master_init(void);

uint8_t spi_transfer(uint8_t data);

void spi_cs_select(void);

void spi_cs_deselect(void);

void SSI0_Handler(void);

uint8_t spi_receive(void);

void spi_transmit(uint8_t data);

void spi_sendstring(char SPIString);

#endif /* SPI_H_ */
