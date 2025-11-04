/*
 * imu.h
 *
 *  Created on: Nov 1, 2025
 *      Author: avag0
 */

#ifndef INC_IMU_H_
#define INC_IMU_H_

#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_i2c.h"
#include <stdbool.h>

#define IMU_PWR_MODE_NORMAL 0x00
#define IMU_CHIP_ID         0x00
#define IMU_ACC_ID          0x01
#define IMU_MAG_ID          0x02
#define IMU_GYR_ID_R        0x03
#define IMU_SW_REV_MSB      0x04
#define IMU_SW_REV_LSB      0x05
#define IMU_BL_VER_R        0x06
#define IMU_PAGE_ID         0x07
#define IMU_ACC_DATAX_LSB   0x08
#define IMU_ACC_DATAX_MSB   0x09
#define IMU_ACC_DATAY_LSB   0x0A
#define IMU_ACC_DATAY_MSB   0x0B
#define IMU_OPR_MODE_NDOF   0x0C
#define IMU_ACC_DATAZ_LSB   0x0C
#define IMU_ACC_DATAZ_MSB   0x0D
#define IMU_MAG_DATAX_LSB   0x0E
#define IMU_MAG_DATAX_MSB   0x0F
#define IMU_MAG_DATAY_LSB   0x10
#define IMU_MAG_DATAY_MSB   0x11
#define IMU_MAG_DATAZ_LSB   0x12
#define IMU_MAG_DATAZ_MSB   0x13
#define IMU_GYR_DATAX_LSB   0x14
#define IMU_GYR_DATAX_MSB   0x15
#define IMU_GYR_DATAY_LSB   0x16
#define IMU_GYR_DATAY_MSB   0x17
#define IMU_GYR_DATAZ_LSB   0x18
#define IMU_GYR_DATAZ_MSB   0x19
#define IMU_EUL_HEAD_LSB    0x1A
#define IMU_EUL_HEAD_MSB    0x1B
#define IMU_EUL_ROLL_LSB    0x1C
#define IMU_EUL_ROLL_MSB    0x1D
#define IMU_EUL_PTCH_LSB    0x1E
#define IMU_EUL_PTCH_MSB    0x1F
#define IMU_QUA_DATAW_LSB   0x20
#define IMU_QUA_DATAW_MSB   0x21
#define IMU_QUA_DATAX_LSB   0x22
#define IMU_QUA_DATAX_MSB   0x23
#define IMU_QUA_DATAY_LSB   0x24
#define IMU_QUA_DATAY_MSB   0x25
#define IMU_QUA_DATAZ_LSB   0x26
#define IMU_QUA_DATAZ_MSB   0x27
#define IMU_LIA_DATAX_LSB   0x28
#define IMU_LIA_DATAX_MSB   0x29
#define IMU_LIA_DATAY_LSB   0x2A
#define IMU_LIA_DATAY_MSB   0x2B
#define IMU_LIA_DATAZ_LSB   0x2C
#define IMU_LIA_DATAZ_MSB   0x2D
#define IMU_GRV_DATAX_LSB   0x2E
#define IMU_GRV_DATAX_MSB   0x2F
#define IMU_GRV_DATAY_LSB   0x30
#define IMU_GRV_DATAY_MSB   0x31
#define IMU_GRV_DATAZ_LSB   0x32
#define IMU_GRV_DATAZ_MSB   0x33
#define IMU_TEMP            0x34
#define IMU_CALIB_STAT      0x35
#define IMU_SYS_STATUS      0x39
#define IMU_UNIT_SEL        0x3B
#define IMU_OPR_MODE        0x3D
#define IMU_PWR_MODE        0x3E
#define IMU_SYS_TRIGGER     0x3F

#define IMU_I2C_ADDR (0x29 << 1)
#define IMU_EXPECTED_CHIP_ID 0xA0

typedef struct {
    int16_t x;      /**< Magnetometer X component */
    int16_t y;      /**< Magnetometer Y component */
    int16_t z;      /**< Magnetometer Z component */
    float heading;  /**< Magnetometer heading, given in degrees. 0 Degrees represents north */
} mag_t;

/* --------------------------------------------------------------
   Error codes returned by IMU_Init()
   -------------------------------------------------------------- */
typedef enum {
    IMU_OK = 0,
    IMU_ERR_I2C_READ_CHIP_ID,      // 1
    IMU_ERR_WRONG_CHIP_ID,         // 2
    IMU_ERR_WRITE_PAGE_ID,         // 3
    IMU_ERR_WRITE_PWR_MODE,        // 4
    IMU_ERR_ENTER_CONFIG,          // 5
    IMU_ERR_SOFT_RESET,            // 6
    IMU_ERR_ENTER_NDOF,            // 7
    IMU_ERR_COUNT
} imu_t;

HAL_StatusTypeDef IMU_Write(uint8_t reg, uint8_t data);
HAL_StatusTypeDef IMU_Read(uint8_t reg, uint8_t *data);
imu_t IMU_Init(void);
uint8_t* IMU_readRegBytes(uint8_t regAddr, size_t dataLen);
mag_t* IMU_getMag();

#endif /* INC_IMU_H_ */
