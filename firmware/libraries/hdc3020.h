/******************************************************************************
 * @file        hdc3020.h
 * @brief       Minimal HDC3020 driver using I2C.
 *
 * @author      Michael Weilguni
 * @date        2026-06-30
 *
 * @copyright   MIT License
 ******************************************************************************/

#ifndef HDC3020_H_
#define HDC3020_H_

#include "stm32g4xx_hal.h"

#define HDC3020_I2C_PORT          hi2c2  /* select I2C */

#define HDC3020_OK                0
#define HDC3020_ERROR_I2C         1
#define HDC3020_ERROR_CRC         2
#define HDC3020_ERROR_PARAM       3

#define HDC3020_MODE_LOW_NOISE    0     /* highest precision */
#define HDC3020_MODE_MEDIUM_1     1
#define HDC3020_MODE_MEDIUM_2     2
#define HDC3020_MODE_LOW_POWER    3     /* lowest power consumption */

uint8_t hdc3020Read(float *temperature, float *humidity, uint8_t mode);
uint8_t hdc3020CalcDewPoint(float temperature, float humidity, float *dewpoint);

uint8_t hdc3020Reset(void);
uint8_t hdc3020HeaterOn(void);
uint8_t hdc3020HeaterOff(void);

uint8_t hdc3020ReadStatusRegister(uint8_t status[2]);
uint8_t hdc3020ClearStatusRegister(void);
uint8_t hdc3020ReadNistID(uint8_t id[6]);

const char *hdc3020GetErrorString(uint8_t status);

#endif /* HDC3020_H_ */
