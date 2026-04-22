/*
 * cybot_oi.c
 *
 * Motor control, PID, and SPI command processing for the CyBot STM32 G474.
 *
 * Created on: Sep 22, 2025
 * Author: apmiller
 *
 * Migrated from UART byte-parser to SPI 32-byte frame dispatcher — March 2026.
 *
 * Communication model:
 *   The Pico 2 (SPI master) sends a 32-byte command frame.  Byte 0 is the
 *   opcode; remaining bytes carry payload (big-endian, padded with zeros).
 *   cybot_spi_process_frame() parses the frame and fills a 32-byte response
 *   buffer that the STM32 will transmit on the next SPI pass.
 *
 * What stayed the same:
 *   - PID controller (runs in TIM6 ISR via cybot_oi_run_pid_controller)
 *   - Encoder speed computation (cybot_oi_update_speed)
 *   - Motor hardware control (execute_drive, execute_leds, direction GPIOs)
 *   - Flash persistence (save_pid_to_flash, EEPROM emulation)
 *
 * What changed:
 *   - Removed:  UART handle, byte-by-byte parser, 80-byte sensor packet,
 *               ASCII PID telemetry, deferred-action flags & cybot_oi_run()
 *   - Added:    build_sensor_packet(), build_config_packet(),
 *               cybot_spi_process_frame(), cybot_oi_handle_flash_cleanup()
 */

#include "cybot_oi.h"
#include "cybot_protocol.h"
#include "eeprom_emul.h"
#include "main.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ══════════════════════════════════════════════════════════════════════
 *  External Hardware Handles (defined in main.c)
 * ══════════════════════════════════════════════════════════════════════ */

extern TIM_HandleTypeDef htim1; /* Left  Encoder              */
extern TIM_HandleTypeDef htim2; /* Left  PWM (PA1, CH2)       */
extern TIM_HandleTypeDef htim3; /* Right PWM (PB5, CH2)       */
extern TIM_HandleTypeDef htim4; /* Right Encoder              */

/* Flash status flag (defined in main.c) */
extern volatile uint8_t g_mem_status;

/* ══════════════════════════════════════════════════════════════════════
 *  Physical Constants
 * ══════════════════════════════════════════════════════════════════════ */

static const float WHEEL_DIAMETER_MM = 96.0f;
static const float wheel_circ_mm = 96.0f * M_PI;
static const float DT = 0.100f;                    /* 100 ms TIM6 period     */
static const float COUNTS_PER_REVOLUTION = 537.6f; /* 7 CPR × 4 × 19.2 gear */
static const float RPM_PER_CPS = 60.0f / 537.6f;

/* ══════════════════════════════════════════════════════════════════════
 *  Motor / Encoder State
 * ══════════════════════════════════════════════════════════════════════ */

/* Right motor */
static uint32_t right_enc_arr = 0;
static uint32_t right_prev_raw_count = 0;
volatile float g_right_rpm = 0.0f;

/* Left motor */
static uint32_t left_enc_arr = 0;
static uint32_t left_prev_raw_count = 0;
volatile float g_left_rpm = 0.0f;

/* ══════════════════════════════════════════════════════════════════════
 *  PID Controller Variables
 * ══════════════════════════════════════════════════════════════════════ */

float Kf = 4249.0f / 1400.0f; /* Feed-forward gain          */
float Kp = 1.0f;
float Ki = 10.0f;
float Kd = 0.0f;

float integral_R = 0;
float prev_error_R = 0;
volatile float target_velocity_mms_R = 0.0f;

float integral_L = 0;
float prev_error_L = 0;
volatile float target_velocity_mms_L = 0.0f;

/* Actual velocity (mm/s) — updated in PID ISR so build_sensor_packet can read
 * them */
static volatile float actual_velocity_mms_L = 0.0f;
static volatile float actual_velocity_mms_R = 0.0f;

/* ══════════════════════════════════════════════════════════════════════
 *  Hazard Sensor Variables
 * ══════════════════════════════════════════════════════════════════════ */
volatile uint8_t bump_L = 0;
volatile uint8_t bump_R = 0;

volatile uint8_t cliff_L = 0;
volatile uint8_t cliff_R = 0;

/* ══════════════════════════════════════════════════════════════════════
 *  IMU Variables
 * ══════════════════════════════════════════════════════════════════════ */
	uint16_t IMU_distance = 0;
	uint16_t IMU_angle = 0;

/* ══════════════════════════════════════════════════════════════════════
 *  Flash / Deferred Cleanup
 * ══════════════════════════════════════════════════════════════════════ */

volatile uint8_t g_flash_cleanup_needed = 0;

/* PID telemetry enable flag — kept for PID_TOGGLE opcode compatibility,
 * but telemetry now lives inside sensor_packet_t, not ASCII UART strings. */
volatile uint8_t g_pid_telemetry_enabled = 0;

/* ══════════════════════════════════════════════════════════════════════
 *  Flash Persistence
 * ══════════════════════════════════════════════════════════════════════ */

void save_pid_to_flash(void) {
  EE_WriteVariable32bits(VIRT_ADDR_KP, *(uint32_t *)&Kp);
  EE_WriteVariable32bits(VIRT_ADDR_KI, *(uint32_t *)&Ki);
  EE_WriteVariable32bits(VIRT_ADDR_KD, *(uint32_t *)&Kd);
  g_flash_cleanup_needed = 1;
}

/* ══════════════════════════════════════════════════════════════════════
 *  Motor Command Helpers (unchanged)
 * ══════════════════════════════════════════════════════════════════════ */

/**
 * @brief Accept and store velocity targets for both motors.
 *        Resets PID integrator if the target changes significantly.
 */
static void execute_drive(int16_t right_wheel_mms, int16_t left_wheel_mms) {
  const float CHANGE_THRESHOLD = 5.0f;

  if (fabs((float)right_wheel_mms - target_velocity_mms_R) > CHANGE_THRESHOLD) {
    integral_R = 0;
    prev_error_R = 0;
  }
  if (fabs((float)left_wheel_mms - target_velocity_mms_L) > CHANGE_THRESHOLD) {
    integral_L = 0;
    prev_error_L = 0;
  }

  target_velocity_mms_R = (float)right_wheel_mms;
  target_velocity_mms_L = (float)left_wheel_mms;
}

/**
 * @brief Simple LED control (matches original OI opcode 139).
 */
static void execute_leds(uint8_t led_bits, uint8_t power_color,
                         uint8_t power_intensity) {
  if (led_bits & 0x04) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
  } else {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
  }
}

/* ══════════════════════════════════════════════════════════════════════
 *  Sensor & Config Packet Builders
 * ══════════════════════════════════════════════════════════════════════ */

/**
 * @brief Build a 32-byte sensor_packet_t from live motor/encoder data.
 *
 * This replaces the old 80-byte UART packet.  All telemetry data that
 * used to be sent as "PID:..." ASCII is now packed into struct fields.
 */
static void build_sensor_packet(sensor_packet_t *pkt, uint8_t type) {
  memset(pkt, 0, sizeof(sensor_packet_t));

  //Proper packet creation allowing for partial packets
  if(type == OI_SENSOR_DISTANCE || type == OI_SENSOR_DISTANCE_HAZARD
      || type == OI_SENSOR_DISTANCE_IMU || type == OI_SENSOR_DISTANCE_MOTOR
      || type == OI_SENSOR_DISTANCE_IMU_HAZARD || type == OI_SENSOR_ALL
      || type == OI_SENSOR_DISTANCE_IMU_HAZARD || type == OI_SENSOR_DISTANCE_IMU_MOTOR
      || type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR){

	  /* Encoder counts — raw timer values */
	 	  pkt->left_encoder = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
	 	  pkt->right_encoder = 65535 - (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);

	 	  /* Velocity (×10 for 0.1 mm/s resolution) */
	 	  pkt->target_vel_L = (int16_t)(target_velocity_mms_L * 10.0f);
	 	  pkt->actual_vel_L = (int16_t)(actual_velocity_mms_L * 10.0f);
	 	  pkt->target_vel_R = (int16_t)(target_velocity_mms_R * 10.0f);
	 	  pkt->actual_vel_R = (int16_t)(actual_velocity_mms_R * 10.0f);

  }
  if (type == OI_SENSOR_MOTOR || type == OI_SENSOR_IMU_MOTOR
     || type == OI_SENSOR_DISTANCE_MOTOR || type == OI_SENSOR_HAZARD_MOTOR
     || type == OI_SENSOR_IMU_HAZARD_MOTOR || type == OI_SENSOR_DISTANCE_IMU_MOTOR
     || type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || type == OI_SENSOR_ALL){

	  /* Motor diagnostics */
	  	  pkt->pwm_L = (uint16_t)__HAL_TIM_GET_COMPARE(&htim2, TIM_CHANNEL_2);
	  	  pkt->pwm_R = (uint16_t)__HAL_TIM_GET_COMPARE(&htim3, TIM_CHANNEL_2);
	  	  pkt->integral_L = (int16_t)integral_L;
	  	  pkt->integral_R = (int16_t)integral_R;

 }
  if (type == OI_SENSOR_HAZARD || type == OI_SENSOR_IMU_HAZARD
      || type == OI_SENSOR_DISTANCE_HAZARD || type == OI_SENSOR_HAZARD_MOTOR
      || type == OI_SENSOR_DISTANCE_HAZARD || type == OI_SENSOR_IMU_HAZARD
      || type == OI_SENSOR_DISTANCE_IMU_HAZARD || type == OI_SENSOR_IMU_HAZARD_MOTOR
      || type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR || type == OI_SENSOR_ALL){

	  /* Hazard Sensor Values*/
	  //Alexis: changed to read sensor val directly
	  pkt->bump_L = (HAL_GPIO_ReadPin(GPIOC, BUMP_LEFT_Pin) == GPIO_PIN_RESET);
	  pkt->bump_R = (HAL_GPIO_ReadPin(GPIOC, BUMP_RIGHT_Pin) == GPIO_PIN_RESET);
	  pkt->cliff_L = (uint8_t)cliff_L;
	  pkt->cliff_R = (uint8_t)cliff_R;

	  /* Reset the hazard interrupt pin and re-arm sensors	*/
	  HAL_GPIO_WritePin(GPIOC, TIVA_INT_Pin, GPIO_PIN_RESET);
	  //Alexis: Testing
//	  	  bump_L = 0;
//		  bump_R = 0;
  }

   if (type == OI_SENSOR_IMU || type == OI_SENSOR_IMU_HAZARD
       || type == OI_SENSOR_IMU_MOTOR || type == OI_SENSOR_DISTANCE_IMU
       || type == OI_SENSOR_DISTANCE_IMU_HAZARD || type == OI_SENSOR_DISTANCE_IMU_MOTOR
       || type == OI_SENSOR_IMU_HAZARD_MOTOR || type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR
       || type == OI_SENSOR_ALL){

		  //TODO Add IMU to packet and add handling

		  pkt->IMU_Distance = (uint16_t) IMU_distance;
		  pkt->IMU_Angle = (uint16_t) IMU_angle;

   }
  if (type == OI_SENSOR_BATTERY || type == OI_SENSOR_ALL){
	  //TODO Add battery to packet and add handling
  }



}

/**
 * @brief Build an 8-byte config_packet_t with current PID gains.
 *
 * Response to OI_OPCODE_CONFIG_READ (172).  Placed at the start of
 * the 32-byte TX buffer (remaining bytes are zero-padded).
 */
static void build_config_packet(config_packet_t *pkt) {
  pkt->kp_x1000 = (int16_t)(Kp * 1000.0f);
  pkt->ki_x1000 = (int16_t)(Ki * 1000.0f);
  pkt->kd_x1000 = (int16_t)(Kd * 1000.0f);
  pkt->mem_status = g_mem_status;
  pkt->_pad = 0;
}

uint8_t oi_spi_process_opcode(uint8_t opcode, uint8_t *tx_packet){

	 int length = 0;

	 switch (opcode){

	 case OI_SENSOR_DISTANCE...OI_SENSOR_ALL:
		length = oi_transaction_length(opcode);
	 	 build_sensor_packet((sensor_packet_t *)tx_packet, opcode);
	 	 break;

	 case OI_OPCODE_DRIVE_WHEELS: {
		 length = 4;
	    break;
	  }

	  /* ── Stop (opcode 173) ─────────────────────────────────────────── */
	  case OI_OPCODE_STOP:
		  length = 1;
	    break;

	  /* ── LEDs (opcode 139) ─────────────────────────────────────────── */
	  case OI_OPCODE_LEDS:
		  length = 3;
	    break;

	  /* ── Echo (opcode 169) — latency test ──────────────────────────── */
	  case OI_OPCODE_ECHO:
	    /* Echo back the payload byte in tx_frame[0] */
	    length = 1;
	    break;

	  default:
	      length = 0;
	      break;
	 }
	 return length;

}

/* ══════════════════════════════════════════════════════════════════════
 *  SPI Frame Dispatcher
 * ══════════════════════════════════════════════════════════════════════ */

/**
 * @brief Process a complete 32-byte SPI command frame.
 *
 * Parses opcode at rx_frame[0], performs the requested action, and
 * loads tx_frame with any response data for the next SPI transfer.
 *
 * Frame layout (Pico → STM32):
 *   [0]      opcode
 *   [1..N]   payload (opcode-dependent, big-endian)
 *   [N+1..31] zero padding
 */
void cybot_spi_process_frame(const uint8_t *rx_frame, uint8_t *tx_frame,
                             size_t len, uint8_t opcode) {
  memset(tx_frame, 0, len);

  switch (opcode) {

  /* ── ANY Sensor query (opcode 68-100 currently) ─────────────────────────────────── */
  case OI_SENSOR_DISTANCE...OI_SENSOR_ALL:
//    /*Build sensor packet with the requested sensors*/
//    build_sensor_packet((sensor_packet_t *)tx_frame, opcode);
    break;

  /* ── Drive wheels (opcode 145) ─────────────────────────────────── */
  case OI_OPCODE_DRIVE_WHEELS: {
//    int16_t right = (int16_t)((rx_frame[0] << 8) | rx_frame[1]);
//    int16_t left = (int16_t)((rx_frame[2] << 8) | rx_frame[3]);
	  //Alexis: Testing fixing cast
	  int16_t right = (int16_t)(((uint16_t)rx_frame[0] << 8) | rx_frame[1]);
	  int16_t left  = (int16_t)(((uint16_t)rx_frame[2] << 8) | rx_frame[3]);
    execute_drive(right, left);
    printf("SPI: DRIVE R=%d L=%d\r\n", right, left);
    break;
  }

  /* ── Stop (opcode 173) ─────────────────────────────────────────── */
  case OI_OPCODE_STOP:
    execute_drive(0, 0);
    printf("SPI: STOP\r\n");
    break;

  /* ── LEDs (opcode 139) ─────────────────────────────────────────── */
  case OI_OPCODE_LEDS:
    execute_leds(rx_frame[1], rx_frame[2], rx_frame[3]);
    break;

  /* ── Echo (opcode 169) — latency test ──────────────────────────── */
  case OI_OPCODE_ECHO:
    /* Echo back the payload byte in tx_frame[0] */
    tx_frame[0] = rx_frame[1];
    break;

  /* ── PID toggle (opcode 170) ───────────────────────────────────── */
  case OI_OPCODE_PID_TOGGLE:
    g_pid_telemetry_enabled = (rx_frame[1] != 0);
    printf("SPI: PID telem %s\r\n", g_pid_telemetry_enabled ? "ON" : "OFF");
    break;

  /* ── PID set gains (opcode 171) ────────────────────────────────── */
  case OI_OPCODE_PID_SET: {
    /* Payload: 6 bytes — Kp, Ki, Kd as int16 ×1000, big-endian */
    int16_t new_p = (int16_t)((rx_frame[1] << 8) | rx_frame[2]);
    int16_t new_i = (int16_t)((rx_frame[3] << 8) | rx_frame[4]);
    int16_t new_d = (int16_t)((rx_frame[5] << 8) | rx_frame[6]);

    Kp = (float)new_p / 1000.0f;
    Ki = (float)new_i / 1000.0f;
    Kd = (float)new_d / 1000.0f;

    /* Reset integrators so motors don't jump */
    integral_L = 0;
    integral_R = 0;
    prev_error_L = 0;
    prev_error_R = 0;

    /* Persist to flash (deferred erase in main loop) */
    save_pid_to_flash();

    printf("SPI: PID SET Kp=%.3f Ki=%.3f Kd=%.3f\r\n", Kp, Ki, Kd);
    break;
  }

  /* ── Config read (opcode 172) ──────────────────────────────────── */
  case OI_OPCODE_CONFIG_READ:
    build_config_packet((config_packet_t *)tx_frame);
    printf("SPI: CONFIG READ\r\n");
    break;

  /* ── Start / Safe / Full / Baud — acknowledge but no action ───── */
  case OI_OPCODE_START:
  case OI_OPCODE_SAFE:
  case OI_OPCODE_FULL:
  case OI_OPCODE_BAUD:
    /* These opcodes are part of the OI spec for mode transitions.
     * Currently the STM32 doesn't enforce OI modes — acknowledge
     * silently and do nothing. */
    break;

  /* ── Unknown / zero-padding (ignore) ──────────────────────────── */
  default:
    /* Opcode 0 is common (empty frame / Pico sending zeros for
     * pass-2 read). Don't log it to avoid spamming VCP. */
    if (opcode != 0) {
      printf("SPI: Unknown opcode 0x%02X\r\n", opcode);
    }
    break;
  }
}

int oi_transaction_length(uint8_t packet_type){
    int packet_size = 0;
    if(packet_type == OI_SENSOR_DISTANCE || packet_type == OI_SENSOR_DISTANCE_HAZARD
        || packet_type == OI_SENSOR_DISTANCE_IMU || packet_type == OI_SENSOR_DISTANCE_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_ALL
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR){
        packet_size += DISTANCE_PACKET_SIZE;
    }
    if (packet_type == OI_SENSOR_IMU || packet_type == OI_SENSOR_IMU_HAZARD
        || packet_type == OI_SENSOR_IMU_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR
        || packet_type == OI_SENSOR_ALL){
        packet_size += IMU_PACKET_SIZE;
    }
    if (packet_type == OI_SENSOR_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_HAZARD_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet_size += HAZARD_PACKET_SIZE;
    }
     if (packet_type == OI_SENSOR_MOTOR || packet_type == OI_SENSOR_IMU_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_MOTOR || packet_type == OI_SENSOR_HAZARD_MOTOR
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet_size += MOTOR_PACKET_SIZE;

    }
    if (packet_type == OI_SENSOR_BATTERY || packet_type == OI_SENSOR_ALL){
        packet_size += BATTERY_PACKET_SIZE;
    }
    //Adding 2 extra bytes for the reserved in the ALL_SENSORS packet
    if (packet_type == OI_SENSOR_ALL){
    	packet_size += 2;
    }

    if( packet_size == 0){
        //Invalid packet type
        return 0;
    }
    return packet_size;
}

/* ══════════════════════════════════════════════════════════════════════
 *  Deferred Flash Cleanup
 * ══════════════════════════════════════════════════════════════════════ */

void cybot_oi_handle_flash_cleanup(void) {
  if (g_flash_cleanup_needed) {
    /* Only erase flash if motors are effectively stopped (flash
     * erase disables interrupts and takes several milliseconds). */
    if (fabs(target_velocity_mms_L) < 1.0f &&
        fabs(target_velocity_mms_R) < 1.0f) {
      __disable_irq();
      EE_CleanUp();
      __enable_irq();
      g_flash_cleanup_needed = 0;
    }
  }
}

/* ══════════════════════════════════════════════════════════════════════
 *  Encoder Initialisation
 * ══════════════════════════════════════════════════════════════════════ */

void cybot_oi_encoder_init(void) {
  /* Right = TIM4 */
  right_enc_arr = __HAL_TIM_GET_AUTORELOAD(&htim4);
  right_prev_raw_count = __HAL_TIM_GET_COUNTER(&htim4);

  /* Left = TIM1 */
  left_enc_arr = __HAL_TIM_GET_AUTORELOAD(&htim1);
  left_prev_raw_count = __HAL_TIM_GET_COUNTER(&htim1);
}

/* ══════════════════════════════════════════════════════════════════════
 *  Speed Calculation (called from TIM6 ISR)
 * ══════════════════════════════════════════════════════════════════════ */

void cybot_oi_update_speed(void) {
  /* ── Right Motor (TIM4) ───────────────────────────────────────── */
  uint32_t current_raw_R = __HAL_TIM_GET_COUNTER(&htim4);
  int32_t delta_R = (int32_t)current_raw_R - (int32_t)right_prev_raw_count;
  int32_t half_R = (int32_t)((right_enc_arr + 1) / 2);
  if (delta_R > half_R)
    delta_R -= (int32_t)(right_enc_arr + 1);
  if (delta_R < -half_R)
    delta_R += (int32_t)(right_enc_arr + 1);
  delta_R = -delta_R; /* Reverse encoder direction */

  right_prev_raw_count = current_raw_R;
  g_right_rpm = RPM_PER_CPS * ((float)delta_R / DT);

  /* ── Left Motor (TIM1) ────────────────────────────────────────── */
  uint32_t current_raw_L = __HAL_TIM_GET_COUNTER(&htim1);
  int32_t delta_L = (int32_t)current_raw_L - (int32_t)left_prev_raw_count;
  int32_t half_L = (int32_t)((left_enc_arr + 1) / 2);
  if (delta_L > half_L)
    delta_L -= (int32_t)(left_enc_arr + 1);
  if (delta_L < -half_L)
    delta_L += (int32_t)(left_enc_arr + 1);

  left_prev_raw_count = current_raw_L;
  g_left_rpm = RPM_PER_CPS * ((float)delta_L / DT);
}

/* ══════════════════════════════════════════════════════════════════════
 *  PID Controller (called from TIM6 ISR)
 * ══════════════════════════════════════════════════════════════════════ */

static float pid_update(float input, float setpoint, float kP, float kI,
                        float kD, float *integral, float *lastError) {
  float error = setpoint - input;
  *integral += error * DT;

  /* Anti-windup clamp */
  if (*integral > 100.0f)
    *integral = 100.0f;
  if (*integral < -100.0f)
    *integral = -100.0f;

  float dE = (error - *lastError) / DT;
  *lastError = error;

  return (kP * error) + (kI * *integral) + (kD * dE);
}

void cybot_oi_run_pid_controller(void) {
  float output_R = 0.0f;
  float output_L = 0.0f;

  float local_target_R = target_velocity_mms_R;
  float local_target_L = target_velocity_mms_L;

  if (fabs(local_target_R) > 0.001f || fabs(local_target_L) > 0.001f) {
    /* Wake STSPIN from standby */
    HAL_GPIO_WritePin(GPIOB, MOT_STDBY_Pin, GPIO_PIN_SET);

    /* Compute actual velocity in mm/s from RPM */
    float current_mms_R = g_right_rpm * (wheel_circ_mm / 60.0f);
    float current_mms_L = g_left_rpm * (wheel_circ_mm / 60.0f);

    /* Store for sensor packet readout */
    actual_velocity_mms_R = current_mms_R;
    actual_velocity_mms_L = current_mms_L;

    /* PID */
    output_R = pid_update(current_mms_R, local_target_R, Kp, Ki, Kd,
                          &integral_R, &prev_error_R);
    output_L = pid_update(current_mms_L, local_target_L, Kp, Ki, Kd,
                          &integral_L, &prev_error_L);

    /* Feed-forward */
    output_R += Kf * local_target_R;
    output_L += Kf * local_target_L;

    /* Clamp to PWM range */
    if (output_R < -4249.0f)
      output_R = -4249.0f;
    if (output_R > 4249.0f)
      output_R = 4249.0f;
    if (output_L < -4249.0f)
      output_L = -4249.0f;
    if (output_L > 4249.0f)
      output_L = 4249.0f;

    /* Right motor direction + PWM */
    if (output_R < 0)
      HAL_GPIO_WritePin(GPIOB, DIR_A_Pin, GPIO_PIN_RESET);
    else
      HAL_GPIO_WritePin(GPIOB, DIR_A_Pin, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, (uint16_t)fabs(output_R));

    /* Left motor direction + PWM */
    if (output_L < 0)
      HAL_GPIO_WritePin(GPIOA, DIR_B_Pin, GPIO_PIN_RESET);
    else
      HAL_GPIO_WritePin(GPIOA, DIR_B_Pin, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, (uint16_t)fabs(output_L));

  } else {
    /* Motors idle — put STSPIN into standby */
    HAL_GPIO_WritePin(GPIOB, MOT_STDBY_Pin, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
    integral_R = 0;
    prev_error_R = 0;
    integral_L = 0;
    prev_error_L = 0;
    actual_velocity_mms_R = 0.0f;
    actual_velocity_mms_L = 0.0f;
  }
}

void cybot_oi_set_bump(uint8_t LeftorRight){
	if(LeftorRight == 0){
		bump_L = 1;
	} else if (LeftorRight == 1){
		bump_R = 1;
	}
}
