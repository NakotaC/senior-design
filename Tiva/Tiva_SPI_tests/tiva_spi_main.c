//#include <stdint.h>
//#include <stdio.h>
//#include "spi.h"
//
//void simple_delay() {
//    volatile uint32_t i;
//    for (i = 0; i < 2000000; i++);
//}
//
//int main(void) {
//    // 1. Initialize the SPI peripheral in slave mode
//    spi_slave_init();
//
//    uint8_t tx_data_byte = 'A';
//
//    while(1) {
//
//        // Wait spi bus to be fee
//        if ( (GPIO_PORTC_DATA_R & (1 << 7)) && (g_spi_data_ready == false) ) {
//
//            simple_delay();
//            simple_delay();
//
//            // Wait until transmit FIFO is is not full
//            while ((SSI0_SR_R & SSI_SR_TNF) == 0) {}
//
//            SSI0_DR_R = tx_data_byte;
//            GPIO_PORTC_DATA_R &= ~(1 << 7);
//
//            tx_data_byte++;
//                        if (tx_data_byte > 'Z') {
//                            tx_data_byte = 'A';
//                        }
//        }
//
//        // Check if a transfer just finished, reset
//        if (g_spi_data_ready == true) {
//            g_spi_data_ready = false;
//        }
//    }
//}
