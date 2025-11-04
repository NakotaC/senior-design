/*
 * imu.c
 *
 *  Created on: Nov 1, 2025
 *      Author: Ava Fischer
 */

#include "imu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

extern I2C_HandleTypeDef hi2c3;

HAL_StatusTypeDef IMU_Write(uint8_t reg, uint8_t data) {
    return HAL_I2C_Mem_Write(&hi2c3, IMU_I2C_ADDR, reg, 1, &data, 1, HAL_MAX_DELAY);
}

HAL_StatusTypeDef IMU_Read(uint8_t reg, uint8_t *data) {
    return HAL_I2C_Mem_Read(&hi2c3, IMU_I2C_ADDR, reg, 1, data, 1, HAL_MAX_DELAY);
}

imu_t IMU_Init(void) {

	uint8_t id = 0;
	HAL_StatusTypeDef st;

	HAL_Delay(650);

	/* 1. Read CHIP_ID */
	st = IMU_Read(IMU_CHIP_ID, &id);
	if (st != HAL_OK) return IMU_ERR_I2C_READ_CHIP_ID; //failing
	if (id != IMU_EXPECTED_CHIP_ID) return IMU_ERR_WRONG_CHIP_ID;

	/* 2. Page 0 */
	if (IMU_Write(IMU_PAGE_ID, 0x00) != HAL_OK) return IMU_ERR_WRITE_PAGE_ID;

	/* 3. Normal power */
	if (IMU_Write(IMU_PWR_MODE, 0x00) != HAL_OK) return IMU_ERR_WRITE_PWR_MODE;

	/* 4. Enter CONFIG mode */
	if (IMU_Write(IMU_OPR_MODE, 0x00) != HAL_OK) return IMU_ERR_ENTER_CONFIG;
	HAL_Delay(20);

	/* 5. Soft-reset */
	if (IMU_Write(IMU_SYS_TRIGGER, 0x20) != HAL_OK) return IMU_ERR_SOFT_RESET;
	HAL_Delay(650);

	/* 6. Enter NDOF */
	if (IMU_Write(IMU_OPR_MODE, 0x0C) != HAL_OK) return IMU_ERR_ENTER_NDOF;
	HAL_Delay(50);

	return IMU_OK;
}

uint8_t* IMU_readRegBytes(uint8_t regAddr, size_t dataLen){

    uint8_t* ret = malloc(sizeof(uint8_t) * dataLen);
    if (ret == NULL) return NULL;

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c3,
        IMU_I2C_ADDR,
        regAddr,
        I2C_MEMADD_SIZE_8BIT,
        ret,
        dataLen,
        HAL_MAX_DELAY
    );

    if (status != HAL_OK) {
        free(ret);
        return NULL;
    }

    return ret;
}

mag_t* IMU_getMag() {

    mag_t* mag = malloc(sizeof(mag_t));
    if(!mag) return NULL;

    uint8_t* magReadings= IMU_readRegBytes(IMU_MAG_DATAX_LSB, 6);
    if(!magReadings){
    	free(mag);
    	return NULL;
    }


    mag->x = (int16_t) (magReadings[0] + (magReadings[1] << 8));
    mag->y = (int16_t) (magReadings[2] + (magReadings[3] << 8));
    mag->z = (int16_t) (magReadings[4] + (magReadings[5] << 8));

    mag->heading = atan2f(mag->y, mag->x) * 180.0f/M_PI;
    if (mag->heading < 0.0f) mag->heading += 360.0f;

    free(magReadings);
    return mag;
}
