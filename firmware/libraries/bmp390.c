/******************************************************************************
 * @file        bmp390.c
 * @brief       Minimal BMP390 driver using I2C.
 *              Forced mode only, T in °C, p in Pa.
 *
 * @author      Michael Weilguni
 * @date        2026-06-30
 *
 * @copyright   MIT License
 ******************************************************************************/

#include "bmp390.h"
#include <stdbool.h>
#include <math.h>


#define BMP390_I2C_ADDR           (0x76 << 1)
#define BMP390_I2C_TIMEOUT_MS     100

#define BMP390_REG_CHIP_ID        0x00
#define BMP390_REG_STATUS         0x03
#define BMP390_REG_DATA           0x04
#define BMP390_REG_PWR_CTRL       0x1B
#define BMP390_REG_OSR            0x1C
#define BMP390_REG_ODR            0x1D
#define BMP390_REG_CONFIG         0x1F
#define BMP390_REG_CALIB          0x31
#define BMP390_REG_CMD            0x7E

#define BMP390_CHIP_ID            0x60
#define BMP390_CMD_SOFT_RESET     0xB6

extern I2C_HandleTypeDef          BMP390_I2C_PORT;

typedef struct
{
  double t1;
  double t2;
  double t3;

  double p1;
  double p2;
  double p3;
  double p4;
  double p5;
  double p6;
  double p7;
  double p8;
  double p9;
  double p10;
  double p11;

  double tLin;
} BMP390_CalibData;

static BMP390_CalibData bmp390Calib;

static bool bmp390ReadRegister(uint8_t reg, uint8_t *data, uint16_t len);
static bool bmp390WriteRegister(uint8_t reg, uint8_t data);
static bool bmp390ReadCalibrationData(void);
static double bmp390CompensateTemperature(uint32_t rawTemp);
static double bmp390CompensatePressure(uint32_t rawPress);

uint8_t bmp390Init(void)
{
  uint8_t chipId;

  if (!bmp390ReadRegister(BMP390_REG_CHIP_ID, &chipId, 1))
    return BMP390_ERROR_I2C;

  if (chipId != BMP390_CHIP_ID)
    return BMP390_ERROR_ID;

  if (!bmp390WriteRegister(BMP390_REG_CMD, BMP390_CMD_SOFT_RESET))
    return BMP390_ERROR_I2C;
  HAL_Delay(10);

  if (!bmp390ReadCalibrationData())
    return BMP390_ERROR_I2C;

  /*
   * OSR:
   * pressure x4, temperature x2
   * osr_p = 0b010, osr_t = 0b001
   */
  if (!bmp390WriteRegister(BMP390_REG_OSR, 0x0A))
    return BMP390_ERROR_I2C;

  /*
   * ODR is not very relevant in forced mode.
   * 50 Hz setting is harmless.
   */
  if (!bmp390WriteRegister(BMP390_REG_ODR, 0x02))
    return BMP390_ERROR_I2C;

  /*
   * IIR filter off.
   */
  if (!bmp390WriteRegister(BMP390_REG_CONFIG, 0x00))
    return BMP390_ERROR_I2C;

  /*
   * Enable pressure and temperature.
   * Sensor remains in sleep until Read() starts forced mode.
   */
  if (!bmp390WriteRegister(BMP390_REG_PWR_CTRL, 0x03))
    return BMP390_ERROR_I2C;

  return BMP390_OK;
}

uint8_t bmp390Read(float *temperature, float *pressure)
{
  uint8_t status;
  uint8_t data[6];

  uint32_t rawPress;
  uint32_t rawTemp;

  /*
   * Forced mode:
   * press_en = 1
   * temp_en  = 1
   * mode     = 01
   */
  if (!bmp390WriteRegister(BMP390_REG_PWR_CTRL, 0x13))
    return BMP390_ERROR_I2C;

  HAL_Delay(20);

  if (!bmp390ReadRegister(BMP390_REG_STATUS, &status, 1))
    return BMP390_ERROR_I2C;

  /*
   * Bit 5: data ready pressure
   * Bit 6: data ready temperature
   */
  if ((status & 0x60) != 0x60)
    return BMP390_ERROR_READY;

  /*
   * Burst read is important:
   * pressure and temperature values belong to the same measurement.
   */
  if (!bmp390ReadRegister(BMP390_REG_DATA, data, 6))
    return BMP390_ERROR_I2C;

  rawPress =  ((uint32_t)data[2] << 16) |
      ((uint32_t)data[1] << 8)  |
      ((uint32_t)data[0]);

  rawTemp =   ((uint32_t)data[5] << 16) |
      ((uint32_t)data[4] << 8)  |
      ((uint32_t)data[3]);

  double temp = bmp390CompensateTemperature(rawTemp);
  double press = bmp390CompensatePressure(rawPress);

  if (temperature != 0)
    *temperature = (float)temp;

  if (pressure != 0)
    *pressure = (float)press;

  return BMP390_OK;
}

static bool bmp390ReadRegister(uint8_t reg, uint8_t *data, uint16_t len)
{
  return HAL_I2C_Mem_Read(&BMP390_I2C_PORT,
      BMP390_I2C_ADDR,
      reg,
      I2C_MEMADD_SIZE_8BIT,
      data,
      len,
      BMP390_I2C_TIMEOUT_MS) == HAL_OK;
}

static bool bmp390WriteRegister(uint8_t reg, uint8_t data)
{
  return HAL_I2C_Mem_Write(&BMP390_I2C_PORT, BMP390_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, BMP390_I2C_TIMEOUT_MS) == HAL_OK;
}

static uint16_t U16(uint8_t lsb, uint8_t msb)
{
  return (uint16_t)((uint16_t) msb << 8 | lsb);
}

static int16_t S16(uint8_t lsb, uint8_t msb)
{
  return (int16_t)((uint16_t) msb << 8 | lsb);
}

static bool bmp390ReadCalibrationData(void)
{
  uint8_t c[21];

  if (!bmp390ReadRegister(BMP390_REG_CALIB, c, 21))
    return false;

  uint16_t nvmT1  = U16(c[0],  c[1]);
  uint16_t nvmT2  = U16(c[2],  c[3]);
  int8_t   nvmT3  = (int8_t)c[4];

  int16_t  nvmP1  = S16(c[5],  c[6]);
  int16_t  nvmP2  = S16(c[7],  c[8]);
  int8_t   nvmP3  = (int8_t)c[9];
  int8_t   nvmP4  = (int8_t)c[10];
  uint16_t nvmP5  = U16(c[11], c[12]);
  uint16_t nvmP6  = U16(c[13], c[14]);
  int8_t   nvmP7  = (int8_t)c[15];
  int8_t   nvmP8  = (int8_t)c[16];
  int16_t  nvmP9  = S16(c[17], c[18]);
  int8_t   nvmP10 = (int8_t)c[19];
  int8_t   nvmP11 = (int8_t)c[20];

  bmp390Calib.t1  = (double)nvmT1 / pow(2.0, -8);
  bmp390Calib.t2  = (double)nvmT2 / pow(2.0, 30);
  bmp390Calib.t3  = (double)nvmT3 / pow(2.0, 48);

  bmp390Calib.p1  = ((double)nvmP1 - pow(2.0, 14)) / pow(2.0, 20);
  bmp390Calib.p2  = ((double)nvmP2 - pow(2.0, 14)) / pow(2.0, 29);
  bmp390Calib.p3  = (double)nvmP3  / pow(2.0, 32);
  bmp390Calib.p4  = (double)nvmP4  / pow(2.0, 37);
  bmp390Calib.p5  = (double)nvmP5  / pow(2.0, -3);
  bmp390Calib.p6  = (double)nvmP6  / pow(2.0, 6);
  bmp390Calib.p7  = (double)nvmP7  / pow(2.0, 8);
  bmp390Calib.p8  = (double)nvmP8  / pow(2.0, 15);
  bmp390Calib.p9  = (double)nvmP9  / pow(2.0, 48);
  bmp390Calib.p10 = (double)nvmP10 / pow(2.0, 48);
  bmp390Calib.p11 = (double)nvmP11 / pow(2.0, 65);

  return true;
}

static double bmp390CompensateTemperature(uint32_t rawTemp)
{
  double partialData1;
  double partialData2;

  partialData1 = (double)rawTemp - bmp390Calib.t1;
  partialData2 = partialData1 * bmp390Calib.t2;

  bmp390Calib.tLin = partialData2 +
      partialData1 * partialData1 * bmp390Calib.t3;

  return bmp390Calib.tLin;
}

static double bmp390CompensatePressure(uint32_t rawPress)
{
  double partialData1;
  double partialData2;
  double partialData3;
  double partialData4;
  double partialOut1;
  double partialOut2;

  partialData1 = bmp390Calib.p6 * bmp390Calib.tLin;
  partialData2 = bmp390Calib.p7 * bmp390Calib.tLin * bmp390Calib.tLin;
  partialData3 = bmp390Calib.p8 * bmp390Calib.tLin * bmp390Calib.tLin * bmp390Calib.tLin;

  partialOut1 = bmp390Calib.p5 + partialData1 + partialData2 + partialData3;

  partialData1 = bmp390Calib.p2 * bmp390Calib.tLin;
  partialData2 = bmp390Calib.p3 * bmp390Calib.tLin * bmp390Calib.tLin;
  partialData3 = bmp390Calib.p4 * bmp390Calib.tLin * bmp390Calib.tLin * bmp390Calib.tLin;

  partialOut2 = (double)rawPress *
      (bmp390Calib.p1 + partialData1 + partialData2 + partialData3);

  partialData1 = (double)rawPress * (double)rawPress;
  partialData2 = bmp390Calib.p9 + bmp390Calib.p10 * bmp390Calib.tLin;
  partialData3 = partialData1 * partialData2;
  partialData4 = partialData3 +
      (double)rawPress * (double)rawPress * (double)rawPress * bmp390Calib.p11;

  return partialOut1 + partialOut2 + partialData4;
}
