/*
 * open_interface.h
 *
 * Contains all functionality to interface with the IRobot Create V2
 * Communication over UART4 at 115200
 *
 * @author Noah Bergman
 * @date 03/11/2016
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

// Packets
#define OI_SENSOR_PACKET_DISTANCE 1
#define OI_SENSOR_PACKET_IMU 2
#define OI_SENSOR_PACKET_CLIFT 4
#define OI_SENSOR_PACKET_BUMP 16
#define OI_SENSOR_PACKET_INFRARED 32
#define OI_SENSOR_PACKET_BATTERY 64
#define OI_SENSOR_PACKET_MOTORS 128
#define OI_SENSOR_PACKET_ALL 255

// Op codes
#define OI_OPCODE_START 128
#define OI_OPCODE_POWER 133 // POWER DOWN ROOMBA
#define OI_OPCODE_SENSORS 142
#define OI_OPCODE_DRIVE_WHEELS 145
#define OI_OPCODE_DRIVE_PWM 146
#define OI_OPCODE_RESET 7 // RESET ROOMBA - GO TO
#define OI_OPCODE_STOP 173

/// Defining sensor data structure
typedef struct
{
    uint16_t requestedVelocity;
    uint16_t requestedRadius;
    uint16_t requestedRightVelocity;
    uint16_t requestedLeftVelocity;
    uint16_t leftEncoderCount;
    uint16_t rightEncoderCount;
} oi_distance;

extern oi_distance oi_distance_global;

typedef struct
{
    uint16_t distance;
    uint16_t angle;
} oi_imu;

extern oi_imu oi_imu_global;

typedef struct {
	uint8_t cliffLeft : 1;
	uint8_t cliffFrontLeft : 1;
	uint8_t cliffFrontRight : 1;
	uint8_t cliffRight : 1;
	uint16_t cliffLeftSignal;
	uint16_t cliffFrontLeftSignal;
	uint16_t cliffFrontRightSignal;
	uint16_t cliffRightSignal;
} oi_cliff;

extern oi_cliff oi_cliff_global;

typedef struct {
    uint8_t bumpLeft : 1;
	uint8_t bumpRight : 1;
    uint8_t lightBumperRight : 1;
	uint8_t lightBumperFrontRight : 1;
	uint8_t lightBumperCenterRight : 1;
	uint8_t lightBumperCenterLeft : 1;
	uint8_t lightBumperFrontLeft : 1;
	uint8_t lightBumperLeft : 1;
	uint16_t lightBumpLeftSignal;
	uint16_t lightBumpFrontLeftSignal;
	uint16_t lightBumpCenterLeftSignal;
	uint16_t lightBumpCenterRightSignal;
	uint16_t lightBumpFrontRightSignal;
	uint16_t lightBumpRightSignal;
} oi_bump;

extern oi_bump oi_bump_global;

typedef struct {
    uint8_t infraredCharOmni;
    uint8_t infraredCharLeft;
    uint8_t infraredCharRight;
} oi_infrared;

extern oi_infrared oi_infrared_global;

typedef struct {
    uint8_t chargingState;
    uint8_t chargingSourcesAvailable;
    uint16_t batteryVoltage;
    int16_t batteryCurrent;
    uint8_t batteryTemperature;
    uint16_t batteryCharge;
    uint16_t batteryCapacity;
} oi_battery;

extern oi_battery oi_battery_global;

typedef struct {
    int16_t leftMotorCurrent;
    int16_t rightMotorCurrent;
} oi_motors;

extern oi_motors oi_motors_global;

///Initialize open interface
void oi_init();

void oi_close();

///Update sensor data
void oi_update(uint8_t);

/// \brief Set direction and speed of the robot's wheels
/// \param linear velocity in mm/s values range from -500 -> 500 of right wheel
/// \param linear velocity in mm/s values range from -500 -> 500 of left wheel
void oi_setWheels(int16_t right_wheel, int16_t left_wheel);

//initializes interrupt and gpio to handle button press to end OI
void oi_shutoff_init(void);

//used to handle interrupt to shut off OI
void GPIOF_Handler(void);

//used to get the current moved degrees from encoder count
static double oi_getDegrees();

// Get the number of radians moved since last call
static double oi_getRadians();

// Gets the distance moved since the last call to getDistance
static double oi_getDistance();

// Sets the calibration factor for the motors. Defualt is 1
void oi_setMotorCalibration(double left, double right);

// Gets the encoder calibration value for the left encoder
double oi_getMotorCalibrationLeft(void);

// Gets the encoder calibration for the right encoder
double oi_getMotorCalibrationRight(void);

#endif /* OPEN_INTERFACE_H_ */