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




/// iRobot Create Sensor Data
typedef struct{

	uint32_t bumpLeft : 1;
	uint32_t bumpRight : 1;
	uint32_t lightBumperRight : 1;
	uint32_t lightBumperFrontRight : 1;
	uint32_t lightBumperCenterRight : 1;
	uint32_t lightBumperCenterLeft : 1;
	uint32_t lightBumperFrontLeft : 1;
	uint32_t lightBumperLeft : 1;
	uint16_t lightBumpLeftSignal;
	uint16_t lightBumpFrontLeftSignal;
	uint16_t lightBumpCenterLeftSignal;
	uint16_t lightBumpCenterRightSignal;
	uint16_t lightBumpFrontRightSignal;
	uint16_t lightBumpRightSignal;
} oi_bump;

typedef struct{
	uint32_t cliffLeft : 1;
	uint32_t cliffFrontLeft : 1;
	uint32_t cliffFrontRight : 1;
	uint32_t cliffRight : 1;
	uint16_t cliffLeftSignal;
	uint16_t cliffFrontLeftSignal;
	uint16_t cliffFrontRightSignal;
	uint16_t cliffRightSignal;

} oi_cliff;




typedef struct {
    double distance;
	double angle;
	int8_t requestedVelocity;
	int8_t requestedRadius;
	int16_t requestedRightVelocity;
	int16_t requestedLeftVelocity;
	int16_t leftEncoderCount;        
	int16_t rightEncoderCount;
} oi_motion;


typedef struct{
	uint32_t buttonClock : 1;
	uint32_t buttonSchedule : 1;
	uint32_t buttonDay : 1;
	uint32_t buttonHour : 1;
	uint32_t buttonMinute : 1;
	uint32_t buttonDock : 1;
	uint32_t buttonSpot : 1;
	uint32_t buttonClean : 1;
} oi_buttons;

typedef struct{
	int16_t leftMotorCurrent;
	int16_t rightMotorCurrent;
	int16_t mainBrushMotorCurrent;
	int16_t sideBrushMotorCurrent;
} oi_power;

typedef struct{
	char infraredCharOmni;
	char infraredCharLeft;
	char infraredCharRight;
} oi_infrared;


typedef struct{
	uint8_t chargingState;
	uint8_t chargingSourcesAvailable;
	uint16_t batteryVoltage;
	int16_t batteryCurrent;
	uint8_t batteryTemperature;
	uint16_t batteryCharge;
	uint16_t batteryCapacity;
} oi_battery;

typedef struct{
	uint8_t songNumber;
	uint8_t songPlaying;
	uint8_t oiMode;
	uint8_t numberOfStreamPackets;
	uint8_t stasis;
	uint32_t wheelDropLeft : 1;
	uint32_t wheelDropRight : 1;
	uint32_t wallSensor : 1;
	uint32_t virtualWall : 1;
	uint32_t overcurrentLeftWheel : 1;
	uint32_t overcurrentRightWheel : 1;
	uint32_t overcurrentMainBrush : 1;
	uint32_t overcurrentSideBrush : 1;
	uint16_t wallSignal;
	uint8_t dirtDetect;
} oi_misc;

typedef struct
{
    oi_cliff cliff;
    oi_bump bump;
    oi_motion motion;
	oi_battery battery;
	oi_buttons buttons;
	oi_power power;
	oi_infrared infrared;
	oi_misc misc;
} oi_t;

#define cliffLeft cliff.cliffLeft
#define cliffRight cliff.cliffRight
#define distance motion.distance
#define bumpLeft bump.bumpLeft
#define bumpRight bump.bumpRight
#define lightBumperRight bump.lightBumperRight
#define lightBumperFrontRight bump.lightBumperFrontRight
#define lightBumperCenterRight bump.lightBumperCenterRight
#define lightBumperCenterLeft bump.lightBumperCenterLeft
#define lightBumperFrontLeft bump.lightBumperFrontLeft
#define lightBumperLeft bump.lightBumperLeft

#define cliffFrontLeft cliff.cliffFrontLeft
#define cliffFrontRight cliff.cliffFrontRight
#define cliffLeftSignal cliff.cliffLeftSignal
#define cliffFrontLeftSignal cliff.cliffFrontLeftSignal
#define cliffFrontRightSignal cliff.cliffFrontRightSignal
#define cliffRightSignal cliff.cliffRightSignal

#define lightBumpLeftSignal bump.lightBumpLeftSignal
#define lightBumpFrontLeftSignal bump.lightBumpFrontLeftSignal
#define lightBumpCenterLeftSignal bump.lightBumpCenterLeftSignal
#define lightBumpCenterRightSignal bump.lightBumpCenterRightSignal
#define lightBumpFrontRightSignal bump.lightBumpFrontRightSignal
#define lightBumpRightSignal bump.lightBumpRightSignal
#define angle motion.angle
#define requestedVelocity motion.requestedVelocity
#define requestedRadius motion.requestedRadius
#define requestedRightVelocity motion.requestedRightVelocity
#define requestedLeftVelocity motion.requestedLeftVelocity
#define leftEncoderCount motion.leftEncoderCount
#define rightEncoderCount motion.rightEncoderCount
#define buttonClock buttons.buttonClock
#define buttonSchedule buttons.buttonSchedule
#define buttonDay buttons.buttonDay
#define buttonHour buttons.buttonHour
#define buttonMinute buttons.buttonMinute
#define buttonDock buttons.buttonDock
#define buttonSpot buttons.buttonSpot
#define buttonClean buttons.buttonClean
#define leftMotorCurrent power.leftMotorCurrent
#define rightMotorCurrent power.rightMotorCurrent
#define mainBrushMotorCurrent power.mainBrushMotorCurrent
#define sideBrushMotorCurrent power.sideBrushMotorCurrent
#define infraredCharOmni infrared.infraredCharOmni
#define infraredCharLeft infrared.infraredCharLeft
#define infraredCharRight infrared.infraredCharRight
#define chargingState battery.chargingState
#define chargingSourcesAvailable battery.chargingSourcesAvailable
#define batteryVoltage battery.batteryVoltage
#define batteryCurrent battery.batteryCurrent
#define batteryTemperature battery.batteryTemperature
#define batteryCharge battery.batteryCharge
#define batteryCapacity battery.batteryCapacity
#define songNumber misc.songNumber
#define songPlaying misc.songPlaying
#define oiMode misc.oiMode
#define numberOfStreamPackets misc.numberOfStreamPackets
#define stasis misc.stasis
#define wheelDropLeft misc.wheelDropLeft
#define wheelDropRight misc.wheelDropRight
#define wallSensor misc.wallSensor
#define virtualWall misc.virtualWall
#define overcurrentLeftWheel misc.overcurrentLeftWheel
#define overcurrentRightWheel misc.overcurrentRightWheel
#define overcurrentMainBrush misc.overcurrentMainBrush
#define overcurrentSideBrush misc.overcurrentSideBrush
#define wallSignal misc.wallSignal
#define dirtDetect misc.dirtDetect
extern int counter;

void oi_updateBump(oi_t *self);
void oi_updateCliff(oi_t *self);
void oi_updateMotion(oi_t *self);
void oi_updateButtons(oi_t *self);
void oi_updatePower(oi_t *self);
void oi_updateInfrared(oi_t *self);
void oi_updateBattery(oi_t *self);
void oi_updateMisc(oi_t *self);
void readSinglePacket();
void readPacket(uint8_t sensorBuffer[]);

///Allocate and clear all memory for OI Struct
oi_t * oi_alloc();

///Free memory from pointer to Open Interface Struct
void oi_free(oi_t *self);


///Initialize open interface
void oi_init(oi_t *self);

void oi_close();

///Update sensor data
void oi_update(oi_t *self);

/// \brief Set the LEDS on the Create
/// \param play_led 0=off, 1=on
/// \param advance_led 0=off, 1=on
/// \param power_color (0-255), 0=green, 255=red
/// \param power_intensity (0-255) 0=off, 255=full intensity
void oi_setLeds(uint8_t play_led, uint8_t advance_led, uint8_t power_color, uint8_t power_intensity);

/// \brief Set direction and speed of the robot's wheels
/// \param linear velocity in mm/s values range from -500 -> 500 of right wheel
/// \param linear velocity in mm/s values range from -500 -> 500 of left wheel
void oi_setWheels(int16_t right_wheel, int16_t left_wheel);


/// \brief Load song sequence
/// \param An integer value from 0 - 15 that acts as a label for note sequence
/// \param An integer value from 1 - 16 indicating the number of notes in the sequence
/// \param A pointer to a sequence of notes stored as integer values
/// \param A pointer to a sequence of durations that correspond to the notes
void oi_loadSong(int song_index, int num_notes, unsigned char  *notes, unsigned char  *duration);

/// \brief Play song
/// \param An integer value from 0 - 15 that is a previously establish song index
void oi_play_song(int index);

/// Calls in built in demo to send the iRobot to an open home base
/// This will cause the iRobot to enter the Passive state
void go_charge(void);

char* oi_checkFirmware();

//initializes interrupt and gpio to handle button press to end OI
void oi_shutoff_init(void);

//used to handle interrupt to shut off OI
void GPIOF_Handler(void);

//used to get the current moved degrees from encoder count
static double oi_getDegrees(oi_t *self);

// Get the number of radians moved since last call
static double oi_getRadians(oi_t *self);

// Gets the distance moved since the last call to getDistance
static double oi_getDistance(oi_t *self);

// Sets the calibration factor for the motors. Defualt is 1
void oi_setMotorCalibration(double left, double right);

// Gets the encoder calibration value for the left encoder
double oi_getMotorCalibrationLeft(void);

// Gets the encoder calibration for the right encoder
double oi_getMotorCalibrationRight(void);

void oi_parseStruct(oi_t *self);

#endif /* OPEN_INTERFACE_H_ */
