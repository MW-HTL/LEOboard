/******************************************************************************
 * @file        hdc3020.c
 * @brief       Minimal HDC3020 driver using I2C.
 *
 * @author      Michael Weilguni
 * @date        2026-06-30
 *
 * @copyright   MIT License
 ******************************************************************************/

#include "hdc3020.h"
#include <math.h>

#define HDC3020_I2C_ADDRESS       (0x44 << 1)
#define HDC3020_I2C_TIMEOUT_MS    100

#define CRC8_POLY                 0x31
#define CRC8_START                0xFF

extern I2C_HandleTypeDef HDC3020_I2C_PORT;

static HAL_StatusTypeDef hdc3020Write(uint8_t *data, uint16_t len)
{
  return HAL_I2C_Master_Transmit(&HDC3020_I2C_PORT, HDC3020_I2C_ADDRESS, data, len, HDC3020_I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef hdc3020ReadRaw(uint8_t *data, uint16_t len)
{
  return HAL_I2C_Master_Receive(&HDC3020_I2C_PORT, HDC3020_I2C_ADDRESS, data, len, HDC3020_I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef hdc3020WriteCommand(uint16_t command)
{
  uint8_t tx[2];

  tx[0] = command >> 8;
  tx[1] = command & 0xFF;

  return hdc3020Write(tx, 2);
}

static uint8_t hdc3020CalcCrc8(uint8_t *data, uint8_t len)
{
  uint8_t crc = CRC8_START;

  for (uint8_t i = 0; i < len; i++)
  {
    crc ^= data[i];

    for (uint8_t bit = 0; bit < 8; bit++)
    {
      if (crc & 0x80)
        crc = (crc << 1) ^ CRC8_POLY;
      else
        crc <<= 1;
    }
  }

  return crc;
}

uint8_t hdc3020Read(float *temperature, float *humidity, uint8_t mode)
{
  uint16_t command;
  uint32_t delayMs;
  uint8_t rx[6];
  uint16_t rawTemp;
  uint16_t rawHum;

  if (temperature == NULL || humidity == NULL) return HDC3020_ERROR_PARAM;

  switch (mode)
  {
  case HDC3020_MODE_LOW_NOISE:
    command = 0x2400;
    delayMs = 16;
    break;

  case HDC3020_MODE_MEDIUM_1:
    command = 0x240B;
    delayMs = 8;
    break;

  case HDC3020_MODE_MEDIUM_2:
    command = 0x2416;
    delayMs = 4;
    break;

  case HDC3020_MODE_LOW_POWER:
    command = 0x24FF;
    delayMs = 2;
    break;

  default:
    return HDC3020_ERROR_PARAM;
  }

  if (hdc3020WriteCommand(command) != HAL_OK) return HDC3020_ERROR_I2C;

  HAL_Delay(delayMs);

  if (hdc3020ReadRaw(rx, 6) != HAL_OK) return HDC3020_ERROR_I2C;

  if (rx[2] != hdc3020CalcCrc8(&rx[0], 2)) return HDC3020_ERROR_CRC;
  if (rx[5] != hdc3020CalcCrc8(&rx[3], 2)) return HDC3020_ERROR_CRC;

  rawTemp = (rx[0] << 8) | rx[1];
  rawHum  = (rx[3] << 8) | rx[4];

  *temperature = -45.0f + (175.0f * rawTemp) / 65535.0f;
  *humidity    = 100.0f * rawHum / 65535.0f;

  return HDC3020_OK;
}

uint8_t hdc3020CalcDewPoint(float temperature, float humidity, float *dewpoint)
{
  float a;
  float b;
  float gamma;

  if (dewpoint == NULL) return HDC3020_ERROR_PARAM;
  if (humidity <= 0.0f || humidity > 100.0f) return HDC3020_ERROR_PARAM;

  if (temperature >= 0.0f)
  {
    a = 17.62f;
    b = 243.12f;
  }
  else
  {
    a = 22.46f;
    b = 272.62f;
  }

  gamma = ((a * temperature) / (b + temperature)) + logf(humidity / 100.0f);
  *dewpoint = (b * gamma) / (a - gamma);

  return HDC3020_OK;
}

uint8_t hdc3020Reset(void)
{
  if (hdc3020WriteCommand(0x30A2) != HAL_OK) return HDC3020_ERROR_I2C;

  HAL_Delay(2);

  return HDC3020_OK;
}

uint8_t hdc3020HeaterOn(void)
{
  if (hdc3020WriteCommand(0x306D) != HAL_OK) return HDC3020_ERROR_I2C;

  return HDC3020_OK;
}

uint8_t hdc3020HeaterOff(void)
{
  if (hdc3020WriteCommand(0x3066) != HAL_OK) return HDC3020_ERROR_I2C;

  return HDC3020_OK;
}

uint8_t hdc3020ReadStatusRegister(uint8_t status[2])
{
  uint8_t rx[3];

  if (status == NULL) return HDC3020_ERROR_PARAM;

  if (hdc3020WriteCommand(0xF32D) != HAL_OK) return HDC3020_ERROR_I2C;
  if (hdc3020ReadRaw(rx, 3) != HAL_OK) return HDC3020_ERROR_I2C;

  if (rx[2] != hdc3020CalcCrc8(&rx[0], 2)) return HDC3020_ERROR_CRC;

  status[0] = rx[0];
  status[1] = rx[1];

  return HDC3020_OK;
}

uint8_t hdc3020ClearStatusRegister(void)
{
  if (hdc3020WriteCommand(0x3041) != HAL_OK) return HDC3020_ERROR_I2C;

  return HDC3020_OK;
}

uint8_t hdc3020ReadNistID(uint8_t id[6])
{
  uint16_t commands[3] = {0x3683, 0x3684, 0x3685};
  uint8_t rx[3];

  if (id == NULL) return HDC3020_ERROR_PARAM;

  for (uint8_t i = 0; i < 3; i++)
  {
    if (hdc3020WriteCommand(commands[i]) != HAL_OK) return HDC3020_ERROR_I2C;
    if (hdc3020ReadRaw(rx, 3) != HAL_OK) return HDC3020_ERROR_I2C;

    if (rx[2] != hdc3020CalcCrc8(&rx[0], 2)) return HDC3020_ERROR_CRC;

    id[i * 2]     = rx[0];
    id[i * 2 + 1] = rx[1];
  }

  return HDC3020_OK;
}

const char *hdc3020GetErrorString(uint8_t status)
{
  switch (status)
  {
  case HDC3020_OK:          return "Success";
  case HDC3020_ERROR_I2C:   return "I2C Error";
  case HDC3020_ERROR_CRC:   return "CRC Error";
  case HDC3020_ERROR_PARAM: return "Parameter Error";
  default:                  return "Unknown Error";
  }
}
