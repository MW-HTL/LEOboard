/******************************************************************************
 * @file        ssd1306.h
 * @brief       Minimal SSD1306, 128x64 OLED display driver using I2C, 128x64.
 *
 * @author      Michael Weilguni
 * @date        2026-06-30
 *
 * @copyright   MIT License
 ******************************************************************************/

#ifndef SSD1306_H_
#define SSD1306_H_

#include "stm32g4xx_hal.h"
#include <stdint.h>

/* Adapt these defines if needed. */
#define SSD1306_I2C_PORT      hi2c4
#define SSD1306_WIDTH         128
#define SSD1306_HEIGHT        64

#define SSD1306_OK            0
#define SSD1306_ERROR_I2C     1

typedef enum
{
  SSD1306_BLACK = 0,
  SSD1306_WHITE = 1
} SSD1306_Color_t;

uint8_t ssd1306Init(void);
uint8_t ssd1306Update(void);
void ssd1306Fill(SSD1306_Color_t color);
void ssd1306Clear(void);

void ssd1306DrawPixel(uint8_t x, uint8_t y, SSD1306_Color_t color);
void ssd1306DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, SSD1306_Color_t color);
void ssd1306DrawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, SSD1306_Color_t color);
void ssd1306FillRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, SSD1306_Color_t color);
void ssd1306DrawBitmap(uint8_t x, uint8_t y, const uint8_t *bitmap, uint8_t w, uint8_t h, SSD1306_Color_t color);

void ssd1306SetCursor(uint8_t x, uint8_t y);
void ssd1306WriteChar(char ch);
void ssd1306WriteString(const char *str);

#endif /* SSD1306_H_ */
