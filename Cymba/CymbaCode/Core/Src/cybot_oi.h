/*
 * cybot_oi.h
 *
 * Motor control & SPI frame processing for the CyBot STM32 G474.
 *
 * Created on: Sep 22, 2025
 * Author: apmiller
 *
 * Migrated from UART byte-parser to SPI frame dispatcher — March 2026.
 */

#ifndef SRC_CYBOT_OI_H_
#define SRC_CYBOT_OI_H_

#include "stm32g4xx_hal.h"
#include <stddef.h>


/* ── Globals exported for use by main.c / ISRs ──────────────────────── */

extern volatile float g_right_rpm;
extern volatile float g_left_rpm;

/* ── Flash Persistence ──────────────────────────────────────────────── */

/**
 * @brief Save current PID gains (Kp, Ki, Kd) to emulated EEPROM.
 */
void save_pid_to_flash(void);

uint8_t oi_spi_process_opcode(uint8_t opcode, uint8_t *tx_packet);
int oi_transaction_length(uint8_t packet_type);
//static void build_sensor_packet(sensor_packet_t *pkt, uint8_t type);

/* ── SPI Frame Processing (replaces old UART byte parser) ───────────── */

/**
 * @brief  Process a 32-byte SPI command frame and prepare the response.
 *
 * Called from main() whenever a complete SPI transfer finishes.
 * Parses the opcode in rx_frame[0] and dispatches to the appropriate
 * handler. For opcodes that require a response (SENSORS, CONFIG_READ,
 * ECHO) the response is written into tx_frame; otherwise tx_frame is
 * zeroed.
 *
 * @param rx_frame  Pointer to the received 32-byte buffer (from Pico).
 * @param tx_frame  Pointer to the transmit buffer (loaded for next pass).
 * @param len       Frame length, must be SENSOR_PACKET_SIZE (32).
 */
void cybot_spi_process_frame(const uint8_t *rx_frame, uint8_t *tx_frame,
                             size_t len, uint8_t opcode);

/* ── Deferred Flash Cleanup ─────────────────────────────────────────── */

/**
 * @brief  Run deferred flash erase if safe (motors idle).
 *
 * Call this from the main loop. Flash erase is slow and disables
 * interrupts, so it is deferred until both motor targets are near zero.
 */
void cybot_oi_handle_flash_cleanup(void);

/* ── Encoder / PID (unchanged from UART era) ────────────────────────── */

/**
 * @brief Initialise encoder-related variables (call once at startup).
 */
void cybot_oi_encoder_init(void);

/**
 * @brief Calculate motor speeds from encoder deltas.
 *        Called from TIM6 ISR at ~10 Hz.
 */
void cybot_oi_update_speed(void);

/**
 * @brief Run one iteration of the PID velocity controller.
 *        Called from TIM6 ISR immediately after cybot_oi_update_speed().
 */
void cybot_oi_run_pid_controller(void);

void cybot_oi_set_bump(uint8_t LeftorRight);

#endif /* SRC_CYBOT_OI_H_ */
