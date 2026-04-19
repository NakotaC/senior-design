/**
 * @file cybot_protocol.h
 * @brief Shared protocol definitions for Pico 2 ↔ STM32 G474 SPI communication.
 *
 * This header is included by BOTH the Pico 2 (SPI master) and the
 * STM32 G474 Nucleo (SPI slave).  It defines the binary packet formats
 * and opcode constants that travel over the SPI bus.
 *
 * Keep this file free of platform-specific includes so it compiles
 * cleanly under both the Pico SDK and STM32 HAL toolchains.
 */

#ifndef CYBOT_PROTOCOL_H
#define CYBOT_PROTOCOL_H

#include <stdint.h>

/* ── Protocol Version ─────────────────────────────────────────────── */

#define CYBOT_PROTOCOL_VERSION 1

/* ── OI Opcodes (Pico → Nucleo) ───────────────────────────────────
 *
 * Standard opcodes match the original iRobot Create OI spec so that
 * higher-level code (open_interface.c) doesn't need to change.
 * Custom opcodes (≥ 169) are CyBot extensions.
 */

#define OI_OPCODE_START 128
#define OI_OPCODE_BAUD 129
#define OI_OPCODE_SAFE 131
#define OI_OPCODE_FULL 132
#define OI_OPCODE_LEDS 139
#define OI_OPCODE_SENSORS 142
#define OI_OPCODE_DRIVE_WHEELS 145
#define OI_OPCODE_STOP 173

/* CyBot-specific opcodes */
#define OI_OPCODE_ECHO 169        /* Latency test: send 1 byte, get it back  */
#define OI_OPCODE_PID_TOGGLE 170  /* 1 byte: 0 = disable, 1 = enable         */
#define OI_OPCODE_PID_SET 171     /* 6 bytes: Kp, Ki, Kd (int16 × 1000)      */
#define OI_OPCODE_CONFIG_READ 172 /* 0 bytes: request config_packet_t back */

//* Sensor group for full-packet request */
#define OI_SENSOR_ALL 100
#define OI_SENSOR_DISTANCE 68
#define OI_SENSOR_IMU 69
#define OI_SENSOR_HAZARD 71
#define OI_SENSOR_BATTERY 72
#define OI_SENSOR_MOTOR 73
#define OI_SENSOR_DISTANCE_IMU 74
#define OI_SENSOR_DISTANCE_HAZARD 75
#define OI_SENSOR_DISTANCE_MOTOR 76
#define OI_SENSOR_IMU_HAZARD 77
#define OI_SENSOR_IMU_MOTOR 78
#define OI_SENSOR_HAZARD_MOTOR 79
#define OI_SENSOR_DISTANCE_IMU_HAZARD 80
#define OI_SENSOR_DISTANCE_IMU_MOTOR 81
#define OI_SENSOR_DISTANCE_HAZARD_MOTOR 82
#define OI_SENSOR_IMU_HAZARD_MOTOR 83
#define OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR 84


#define ALL_SENSOR_PACKET_SIZE 32
#define DISTANCE_PACKET_SIZE 12        // MAY NEED TO UPDATE THIS
#define MOTOR_PACKET_SIZE 8           // MAY NEED TO UPDATE THIS
#define HAZARD_PACKET_SIZE 4          // MAY NEED TO UPDATE THIS
#define IMU_PACKET_SIZE 4            // MAY NEED TO UPDATE THIS
#define BATTERY_PACKET_SIZE 2         // MAY NEED TO UPDATE THIS

/* ── Sensor Packet (Nucleo → Pico) ────────────────────────────────
 *
 * Compact, extensible packet returned by the Nucleo on sensor query.
 * To add a new sensor: shrink reserved[], add the field above it,
 * and bump CYBOT_PROTOCOL_VERSION.
 */

typedef struct __attribute__((packed)) {
  /* Encoder counts — raw timer values for distance/angle on Pico (4 B) */
  uint16_t left_encoder;
  uint16_t right_encoder;

  /* Velocity — replaces the old "PID:..." ASCII telemetry (8 B)         */
  int16_t target_vel_L; /* mm/s, ×10 for 0.1 mm/s resolution          */
  int16_t actual_vel_L;
  int16_t target_vel_R;
  int16_t actual_vel_R;

  /* Motor diagnostics (8 B)                                             */
  uint16_t pwm_L; /* Current duty cycle (0–4249)                 */
  uint16_t pwm_R;
  int16_t integral_L; /* PID I-term (for windup monitoring)          */
  int16_t integral_R;

  /*Hazard Sensors (4 B)*/
  uint8_t bump_L;
  uint8_t bump_R;
  uint8_t cliff_L;
  uint8_t cliff_R;

  uint16_t IMU_Distance;
  uint16_t IMU_Angle;

  uint16_t battery_voltage;

	/* Reserved for future sensors — IR, etc. (2 B)          */
	uint8_t reserved[2];

} sensor_packet_t;

/* Compile-time check: ensure the struct matches SENSOR_PACKET_SIZE */
_Static_assert(sizeof(sensor_packet_t) == ALL_SENSOR_PACKET_SIZE,
               "sensor_packet_t size mismatch — update SENSOR_PACKET_SIZE");

/* ── Config Packet (Nucleo → Pico, opcode 172 response) ──────────── */

#define CONFIG_PACKET_SIZE 8

typedef struct __attribute__((packed)) {
  int16_t kp_x1000;   /* Kp × 1000 (e.g. 1.0 → 1000)                */
  int16_t ki_x1000;   /* Ki × 1000                                   */
  int16_t kd_x1000;   /* Kd × 1000                                   */
  uint8_t mem_status; /* 0 = loaded from flash, 1 = defaults          */
  uint8_t _pad;
} config_packet_t;

_Static_assert(sizeof(config_packet_t) == CONFIG_PACKET_SIZE,
               "config_packet_t size mismatch — update CONFIG_PACKET_SIZE");

/* ── Flag Bits ────────────────────────────────────────────────────── */

#define FLAG_PID_ACTIVE (1 << 0)
#define FLAG_FLASH_DIRTY (1 << 1)

#endif /* CYBOT_PROTOCOL_H */
