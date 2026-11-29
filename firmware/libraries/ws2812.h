/******************************************************************************
 * @file        ws2812.h
 * @brief       Minimal single WS2812 driver using SPI.
 *              Works with compatible LEOboard IN-PI55TATPRPGP (U15 @ V1.0).
 *
 * @author      Michael Weilguni
 * @date        2026-06-29
 *
 * @copyright   MIT License
 ******************************************************************************/

#ifndef WS2812_H_
#define WS2812_H_

#include "stm32g4xx_hal.h"

#define WS2812_SPI_PORT        hspi2     /* select SPI */

#define WS2812_OK              0
#define WS2812_ERROR_SPI       1

/* SPI settings
 * - transmit only master
 * - NSS signal disabled
 * - frame format: motorola
 * - data size: 8 bits
 * - first bit: MSB first
 * - baud rate: 3 .. 4 Mbit/s
 * - GPIO medium speed
 */

uint8_t ws2812Init(void);
uint8_t ws2812SetColor(uint8_t r, uint8_t g, uint8_t b);
uint8_t ws2812Update(void);

#endif /* WS2812_H_ */
