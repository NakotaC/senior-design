#ifndef TM4C123GH6PM_H
#define TM4C123GH6PM_H

// Fake stub for desktop compilation
// Only define what your code actually uses

#include <stdint.h>

/* Example fake registers (add more if compiler complains) */
#define SYSCTL_RCGCGPIO_R   (*(volatile uint32_t *)0)
#define SYSCTL_RCGCUART_R   (*(volatile uint32_t *)0)
#define GPIO_PORTB_DATA_R  (*(volatile uint32_t *)0)
#define GPIO_PORTC_AFSEL_R   (*(volatile uint32_t *)0)
#define GPIO_PORTC_PCTL_R   (*(volatile uint32_t *)0)
#define GPIO_PORTC_DEN_R   (*(volatile uint32_t *)0)
#define GPIO_PORTC_DIR_R   (*(volatile uint32_t *)0)
#define GPIO_PORTC_DIR_R  (*(volatile uint32_t *)0)
#define GPIO_PORTF_LOCK_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_CR_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_DEN_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_DIR_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_IBE_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_IEV_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_IM_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_ICR_R   (*(volatile uint32_t *)0)
#define GPIO_PORTF_RIS_R  (*(volatile uint32_t *)0)
#define NVIC_EN0_R   (*(volatile uint32_t *)0)
#define UART4_CTL_R   (*(volatile uint32_t *)0)
#define UART4_IBRD_R   (*(volatile uint32_t *)0)
#define UART4_FBRD_R   (*(volatile uint32_t *)0)
#define UART4_LCRH_R   (*(volatile uint32_t *)0)
#define UART4_CC_R   (*(volatile uint32_t *)0)
#define UART4_FR_R   (*(volatile uint32_t *)0)
#define UART4_DR_R   (*(volatile uint32_t *)0)
#define UART_CC_CS_SYSCLK  (*(volatile uint32_t *)0)
#define UART_CTL_UARTEN   (*(volatile uint32_t *)0)
#define UART_CTL_RXE   (*(volatile uint32_t *)0)
#define UART_CTL_TXE   (*(volatile uint32_t *)0)
#define UART_LCRH_WLEN_8   (*(volatile uint32_t *)0)
#define UART_FR_TXFF   (*(volatile uint32_t *)0)
#define UART_FR_RXFE   (*(volatile uint32_t *)0)
#define SYSCTL_RCGCGPIO_R2   4
#define SYSCTL_RCGCUART_R4   16
#define SYSCTL_RCGCGPIO_R5   32
#define INT_GPIOF   30

static inline void IntRegister(int interruptNum, void (*handler)(void)) {
    // no-op
}

static inline void IntMasterEnable(void) {
    // no-op
}

#endif
