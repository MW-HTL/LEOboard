/******************************************************************************
 * @file        ws2812.c
 * @brief       Minimal WS2812 driver using SPI.
 *              Works with compatible LEOboard IN-PI55TATPRPGP (U15 @ V1.0).
 *
 * @author      Michael Weilguni
 * @date        2026-06-29
 *
 * @copyright   MIT License
 ******************************************************************************/

#include "ws2812.h"

#define WS2812_BUFFER_LEN       12
#define WS2812_SPI_TIMEOUT_MS   100

static uint8_t ws2812Buffer[WS2812_BUFFER_LEN];

extern SPI_HandleTypeDef        WS2812_SPI_PORT;

static const uint8_t encodeTable[4] =
{
  0x44,
  0x47,
  0x74,
  0x77
};

static void ws2812EncodeByte(uint8_t data, uint8_t bufferIndex)
{
  uint8_t val;
  int8_t i;

  for (i = 3; i >= 0; i--)
  {
    val = (data >> (i << 1)) & 0x03;
    ws2812Buffer[bufferIndex++] = encodeTable[val];
  }
}

static void ws2812DelayUs(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t ticks = us * (SystemCoreClock / 1000000UL);

  while ((DWT->CYCCNT - start) < ticks)
    ;
}

uint8_t ws2812Update(void)
{
  if (HAL_SPI_Transmit(&WS2812_SPI_PORT, ws2812Buffer, WS2812_BUFFER_LEN, WS2812_SPI_TIMEOUT_MS) != HAL_OK)
    return WS2812_ERROR_SPI;

  ws2812DelayUs(100);

  return WS2812_OK;
}

uint8_t ws2812SetColor(uint8_t r, uint8_t g, uint8_t b)
{
  ws2812EncodeByte(g, 0);
  ws2812EncodeByte(r, 4);
  ws2812EncodeByte(b, 8);

  return ws2812Update();
}

uint8_t ws2812Init(void)
{
  /* Enable DWT cycle counter for microsecond delay. */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  return ws2812SetColor(0, 0, 0);
}
