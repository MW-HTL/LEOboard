/******************************************************************************
 * @file        bmp390.h
 * @brief       Minimal BMP390 driver using I2C.
 *              Forced mode only, T in °C, p in Pa.
 *
 * @author      Michael Weilguni
 * @date        2026-06-30
 *
 * @copyright   MIT License
 ******************************************************************************/

#ifndef BMP390_H_
#define BMP390_H_

#include "stm32g4xx_hal.h"
#define BMP390_I2C_PORT      hi2c2    /* select I2C */

#define BMP390_OK            0
#define BMP390_ERROR_I2C     1
#define BMP390_ERROR_ID      2
#define BMP390_ERROR_READY   3

uint8_t bmp390Init(void);
uint8_t bmp390Read(float *temperature, float *pressure);

#endif
