#include <assert.h>
#include <string.h>
#include <stdint.h>
#include "open_interface.h"
#include "open_interface_test.h"   // prototype for testing


void test_distance_only(void)
{
    uint8_t packet[] = {
        0x34, 0x12,  // requestedVelocity = 0x1234
        0x78, 0x56,  // requestedRadius   = 0x5678
        0xBC, 0x9A,  // rightVelocity     = 0x9ABC
        0xF0, 0xDE   // leftVelocity      = 0xDEF0
    };

    oi_parsePacket(OI_SENSOR_PACKET_DISTANCE, packet);
    
    assert(oi_distance_global.requestedVelocity == 0x1234);
    assert(oi_distance_global.requestedRadius == 0x5678);
    assert(oi_distance_global.requestedRightVelocity == 0x9ABC);
    assert(oi_distance_global.requestedLeftVelocity == 0xDEF0);
}

void test_distance_and_imu(void)
{
    uint8_t packet[] = {
        // Distance (8 bytes)
        0x01,0x00, 0x02,0x00, 0x03,0x00, 0x04,0x00,
        // IMU (4 bytes)
        0x10,0x00, 0x20,0x00
    };

    oi_parsePacket(OI_SENSOR_PACKET_DISTANCE | OI_SENSOR_PACKET_IMU, packet);

    assert(oi_imu_global.distance == 0x0010);
    assert(oi_imu_global.angle == 0x0020);
}

void test_cliff_bits(void)
{
    uint8_t packet[] = {
        0b00001101 
    };

    oi_parsePacket(OI_SENSOR_PACKET_CLIFT, packet);

    assert(oi_cliff_global.cliffLeft == 1);
    assert(oi_cliff_global.cliffFrontLeft == 0);
    assert(oi_cliff_global.cliffFrontRight == 1);
    assert(oi_cliff_global.cliffRight == 1);
}

void test_all_bits(void) {
    uint8_t packet[] = {
        // Distance (8 bytes)
        0xF4, 0x20,  // requestedVelocity = 0x20F4
        0x28, 0x66,  // requestedRadius   = 0x6628
        0x13, 0xA9,  // rightVelocity     = 0xA913
        0xF0, 0xDE,   // leftVelocity      = 0xDEF0

        // IMU (4 bytes)
        0xA0,0x00, 
        0x70,0x50,

        //cliff (9 bytes)
        0b00000110,
        0x34,0x12,
        0x78,0x56,
        0x45,0x00,
        0x33,0xF2,

        //bump (13 bytes)
        0b10101010,
        0x81,0x39,
        0xD3,0x4B,
        0x05,0x61,
        0x7B,0xC8,
        0x09,0xFA,
        0xEF,0xBE,

        //infrared (3 bytes)
        0x12, 0x34, 0x56,

        //battery (9 bytes)
        0x78,0x56,
        0x1A,0x34,
        0x12,
        0xEF, 0xCD,
        0xAB,0x90,

        //motors (4 bytes)
        0x12,0x34,
        0x56,0x78
    };

    oi_parsePacket(OI_SENSOR_PACKET_ALL, packet);

    assert(oi_distance_global.requestedVelocity == 0x20F4);
    assert(oi_distance_global.requestedRadius == 0x6628);
    assert(oi_distance_global.requestedRightVelocity == 0xA913);
    assert(oi_distance_global.requestedLeftVelocity == 0xDEF0);

    assert(oi_imu_global.distance == 0x00A0);
    assert(oi_imu_global.angle == 0x5070);

    assert(oi_cliff_global.cliffLeft == 0);
    assert(oi_cliff_global.cliffFrontLeft == 1);
    assert(oi_cliff_global.cliffFrontRight == 1);
    assert(oi_cliff_global.cliffRight == 0);
    assert(oi_cliff_global.cliffLeftSignal == 0x1234);
    assert(oi_cliff_global.cliffFrontLeftSignal == 0x5678);
    assert(oi_cliff_global.cliffFrontRightSignal == 0x0045);
    assert(oi_cliff_global.cliffRightSignal == 0xF233);  

    assert(oi_bump_global.bumpLeft == 0);
    assert(oi_bump_global.bumpRight == 1);
    assert(oi_bump_global.lightBumperRight == 0);
    assert(oi_bump_global.lightBumperFrontRight == 1);
    assert(oi_bump_global.lightBumperCenterRight == 0);
    assert(oi_bump_global.lightBumperCenterLeft == 1);
    assert(oi_bump_global.lightBumperFrontLeft == 0);
    assert(oi_bump_global.lightBumperLeft == 1);
    assert(oi_bump_global.lightBumpLeftSignal == 0x3981);
    assert(oi_bump_global.lightBumpFrontLeftSignal == 0x4BD3);
    assert(oi_bump_global.lightBumpCenterLeftSignal == 0x6105);
    assert(oi_bump_global.lightBumpCenterRightSignal == 0xC87B);
    assert(oi_bump_global.lightBumpFrontRightSignal == 0xFA09);
    assert(oi_bump_global.lightBumpRightSignal == 0xBEEF); 

    assert(oi_infrared_global.infraredCharOmni == 0x12);
    assert(oi_infrared_global.infraredCharLeft == 0x34);   
    assert(oi_infrared_global.infraredCharRight == 0x56);

    assert(oi_battery_global.batteryVoltage == 0x5678);
    assert(oi_battery_global.batteryCurrent == 0x341A);
    assert(oi_battery_global.batteryTemperature == 0x12);
    assert(oi_battery_global.batteryCharge == 0xCDEF);
    assert(oi_battery_global.batteryCapacity == 0x90AB);

    assert(oi_motors_global.leftMotorCurrent == 0x3412);
    assert(oi_motors_global.rightMotorCurrent == 0x7856);
}

int main(void)
{
    printf("[DESKTOP START TEST]\n");
    test_distance_only();
    printf("Distance OK!\n");

    test_distance_and_imu();
    printf("Distance and IMU OK!\n");

    test_cliff_bits();
    printf("Cliff bits OK!\n");

    test_all_bits();
    printf("All bits OK!\n");

    printf("[DESKTOP END TEST]\n");

    return 0;
}