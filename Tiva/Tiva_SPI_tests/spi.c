#include "spi.h"
#include "inc/tm4c123gh6pm.h"

volatile bool g_spi_data_ready = false;
volatile uint8_t g_spi_rx_byte = 0;

void handshake_pin_init(void) {
    // Enable Port C clock
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R2;
    // Wait for clock to be ready
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R2) == 0) {};

    // Set PC7 as a digital output
    GPIO_PORTC_DEN_R |= (1 << 7);
    GPIO_PORTC_DIR_R |= (1 << 7);

    // Start with the pin HIGH
    GPIO_PORTC_DATA_R |= (1 << 7);
}

void spi_slave_init(void)
{
    // Initialize pin to trigger interrupt on STM
    handshake_pin_init();

    // Enable Clocks for GPIO Port A and SSI0
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0; // Enable clock to GPIOA
    SYSCTL_RCGCSSI_R |= SYSCTL_RCGCSSI_R0;   // Enable clock to SSI0

    // Wait for the clocks to be ready
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0) {};
    while ((SYSCTL_PRSSI_R & SYSCTL_PRSSI_R0) == 0) {};

    // Configure GPIO Pins for SSI0 function
    // PA2: CLK, PA3: FSS (CS), PA4: RX (MISO), PA5: TX (MOSI)
    GPIO_PORTA_DEN_R |= (1 << 5) | (1 << 4) | (1 << 3) | (1 << 2);
    GPIO_PORTA_AFSEL_R |= (1 << 5) | (1 << 4) | (1 << 3) | (1 << 2);
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & 0xFF0000FF) | 0x00222200;


    // Configure the SSI0 module for slave operation
    SSI0_CR1_R = 0; // Disable SSI0 while configuring
    SSI0_CR1_R |= SSI_CR1_MS;  // Set as slave
    SSI0_CC_R = 0; // Use system clock
    SSI0_CPSR_R = 2; // Set clock prescaler to 2

    // Configure for Freescale/Motorola SPI format, 8-bit data
    SSI0_CR0_R = (SSI0_CR0_R & ~(SSI_CR0_FRF_M | SSI_CR0_DSS_M)) | SSI_CR0_FRF_MOTO | SSI_CR0_DSS_8;


    // Enable SPI receive interrupts
    // Clear any pending interrupts
    SSI0_ICR_R = (1 << 1) | (1 << 0); // Clear RXIC and RTIC

    // Unmask the RX FIFO interrupt (RXIM)
    SSI0_IM_R |= (1 << 1);

    // Enable SSI0 interrupts in the NVIC (IRQ 7)
    NVIC_EN0_R |= (1 << 7);

    // Point interrupt to handler
    IntRegister(INT_SSI0, SSI0_Handler);

    // Enable interrupts on Tiva
    IntMasterEnable();

    SSI0_CR1_R |= SSI_CR1_SSE; // Enable SSI0
}

void spi_master_init(void) {
    // 1. Enable Clocks
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0; // Enable clock to GPIOA
    SYSCTL_RCGCSSI_R  |= SYSCTL_RCGCSSI_R0;  // Enable clock to SSI0

    // Wait for the clocks to be ready
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0) {};
    while ((SYSCTL_PRSSI_R  & SYSCTL_PRSSI_R0)  == 0) {};

    // 2. Configure GPIO Pins (CHANGED for Manual CS)
    // PA2 (CLK), PA4 (RX), PA5 (TX) use afsel
    GPIO_PORTA_AFSEL_R |= (1 << 5) | (1 << 4) | (1 << 2);
    GPIO_PORTA_DEN_R   |= (1 << 5) | (1 << 4) | (1 << 2);

    // Configure PCTL for PA2, PA4, PA5 (SSI0)
    // Clear the nibbles for pins 2,4,5 and set them to 2
    GPIO_PORTA_PCTL_R  &= ~0x00FF0F00;
    GPIO_PORTA_PCTL_R  |=  0x00220200;

    // PA3 (CS) SETUP
    GPIO_PORTA_DEN_R   |= (1 << 3);
    GPIO_PORTA_DIR_R   |= (1 << 3); // Output
    GPIO_PORTA_DATA_R  |= (1 << 3); // Initialize High

    // 3. Configure SSI0
    SSI0_CR1_R = 0; // Disable SSI0

    // Clear MS bit for Master
    SSI0_CR1_R &= ~SSI_CR1_MS;

    // Set Clock Prescale
    // System Clock (16MHz) / 4 = 4 MHz
    SSI0_CC_R = 0;
    SSI0_CPSR_R = 2;

    //Mode 0 (SPO=0, SPH=0), 8-bit data
    SSI0_CR0_R = (0 << 8) | SSI_CR0_FRF_MOTO | SSI_CR0_DSS_8;

    SSI0_CR1_R |= SSI_CR1_SSE; // Enable SSI0
}

uint8_t spi_transfer(uint8_t data) {
    // Drain FIFO
    while ((SSI0_SR_R & SSI_SR_RNE) != 0) {
        volatile uint32_t junk = SSI0_DR_R;
    }

    // Wait until TX FIFO is not full
    while ((SSI0_SR_R & SSI_SR_TNF) == 0) {};

    // Send Data
    SSI0_DR_R = data;

    // Wait until the SSI is not busy
    while ((SSI0_SR_R & SSI_SR_BSY) != 0) {};

    // Read new data
    return (uint8_t)(SSI0_DR_R & 0xFF);
}

// Pull CS Low to start communication
void spi_cs_select(void) {
    GPIO_PORTA_DATA_R &= ~(1 << 3);
}

// Push CS High to stop communication
void spi_cs_deselect(void) {
    GPIO_PORTA_DATA_R |= (1 << 3);
}

void SSI0_Handler(void)
{
    // Transaction is over, pull the line back HIGH (inactive)
    GPIO_PORTC_DATA_R |= (1 << 7);

    // Read the data from the master
    g_spi_rx_byte = SSI0_DR_R;

    // Clear the interrupt flag (clear the Receive Timeout flag too, just in case)
    SSI0_ICR_R = (1 << 1) | (1 << 0); // Clear RXIC and RTIC

    // Set flag for transfer complete
    g_spi_data_ready = true;

}

uint8_t spi_receive(void) {
    // Wait until the Receive FIFO is Not Empty
    while ((SSI0_SR_R & SSI_SR_RNE) == 0) {}
    return (uint8_t)(SSI0_DR_R & 0xFF);
}


void spi_transmit(uint8_t data) {
    // Wait until the Transmit FIFO is Not Full
    while ((SSI0_SR_R & SSI_SR_TNF) == 0) {}
    SSI0_DR_R = data;
}

void spi_sendstring(char SPIString){

}


