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

    uint8_t bump_L;
    uint8_t bump_R;

    uint8_t cliff_left;
    uint8_t cliff_right;

    uint16_t IMU_Distance;
    uint16_t IMU_Angle;

    uint16_t battery_voltage;

  /* Reserved for future sensors — IR, etc. (2 B)          */
  uint8_t reserved[2];

} oi_packet_t;


/* Compile-time check: ensure the struct matches SENSOR_PACKET_SIZE */
_Static_assert(sizeof(oi_packet_t) == ALL_SENSOR_PACKET_SIZE,
               "sensor_packet_t size mismatch — update SENSOR_PACKET_SIZE");

//Initializes Open Interface
void oi_init(void);

//Updates all of the sensors (Added for backwards compatibility)
void oi_update(oi_packet_t *packet);

void oi_setWheels(int16_t left_motor_mms, int16_t right_motor_mms);

//Updates the specific packet or group that's passed as an argument
void oi_update_packet(oi_packet_t *packet, uint8_t packet_type);

void parse_sensor_data(oi_packet_t *packet, uint8_t *buf, uint8_t packet_type);

//Initializes the interrupt pin to alert for hazards
void oi_STM_Interrupt_EN(void);

//Interrupt handler for the interrupt pin
void GPIOC_Handler(void);

//Initializes the Tiva as the master of a SPI connection
void spi_master_init(void);

/*Runs the SPI clock and sends the data given as an argument.
* Returns any data recieved from the slave microcontroller.
*/
uint8_t spi_transfer(uint8_t data);

void spi_receive_bytes(uint8_t *buf, uint8_t len);

//Pulls the SPI select pin low to initiate SPI transaction
void spi_cs_select(void);

//Pulls the SPI select pin high to stop SPI transaction
void spi_cs_deselect(void);

//Delays by number of clock cycles given as argument
void simple_delay(uint32_t count);

//Calculates the distance using the encoder counts
short distance_encoder(uint16_t encoder_L, uint16_t encoder_R);

/*Calculates the angle based on the encoder counts.
* Follows Right Hand Rule (positive in Counter-Clockwise direction)
*/
short angle_encoder(uint16_t encoder_L, uint16_t encoder_R);


void oi_updateBump(oi_packet_t *self);
void oi_updateCliff(oi_packet_t *self);
void oi_updateMotion(oi_packet_t *self);
void oi_updateButtons(oi_packet_t *self);
void oi_updatePower(oi_packet_t *self);
void oi_updateInfrared(oi_packet_t *self);
void oi_updateBattery(oi_packet_t *self);
void oi_updateMisc(oi_packet_t *self);
void readPacket(uint8_t sensorBuffer[]);

#endif /* OPEN_INTERFACE_H_ */
