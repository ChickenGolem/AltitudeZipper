/*
Driver for BMP585 sensor
Created by Isaac Rounds
*/


/* ---- Includes ---- */
#include "bmp585.h"

/* ---- Enums/Declares ---- */

#define BMP585_SPI_READ_BIT        0x80U
#define BMP585_SPI_WRITE_BIT  0x7FU
#define BMP585_MAX_READ_BURST_LEN  64U

#define BMP585_REG_CHIP_ID      0x01U
#define BMP585_REG_FIFO_SEL     0x18U
#define BMP585_REG_DSP_IIR      0x31U
#define BMP585_REG_OSR_CONFIG   0x36U
#define BMP585_REG_ODR_CONFIG   0x37U
#define BMP585_REG_CMD          0x7EU

#define BMP585_CHIP_ID_VAL      0x51U
#define BMP585_CMD_SOFT_RESET   0xB6U

/* Example: press_en=1 (0x40), osr_p=1x (0x00), osr_t=1x (0x00) */
#define BMP585_OSR_TP_1X        0x40U

/* Example: deep_dis=0, odr=1 Hz (0x1C << 2 = 0x70), pwr_mode=normal (0x01) */ //NOTE double check deep_dis value.
#define BMP585_ODR_1HZ_NORMAL  0x70U

#define BMP585_OSR_press_4x_temp_1x 0x50U

#define BMP585_REG_TEMP_XLSB     0x1DU
#define BMP585_REG_INT_STATUS    0x27U

#define BMP585_PWR_MODE_MASK     0x03U
#define BMP585_PWR_MODE_FORCED   0x02U
#define BMP585_INT_DRDY_DATA_REG 0x01U
#define BMP585_REG_INT_CONFIG 0x14U
#define BMP585_REG_INT_SOURCE 0x15U

#define BMP585_INT_DRDY_DATA_EN 0x01U
#define BMP585_INT_CONFIG 0x0E

typedef struct 
{
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
}bmp585_data;

typedef struct {
    uint8_t reg_addr;
    uint8_t value;
} bmp585_reg_write_t;

/* ---- Global variables---- */
bmp585_data bmp585;
/* ---- Private Function Declares ---- */
HAL_StatusTypeDef bmp585_read_regs(uint8_t start_reg, uint16_t count, uint8_t *out_data);
HAL_StatusTypeDef _bmp585_write_regs(const bmp585_reg_write_t *regs, size_t count);
HAL_StatusTypeDef _bmp585_write_reg(uint8_t reg_addr, uint8_t value);
static int32_t bmp585_sign_extend_24(uint32_t raw24);
/* ---- Public Function Definitions ---- */

bool bmp585_spi_init(SPI_HandleTypeDef *hspi, GPIO_TypeDef* cs_port, uint16_t cs_pin)
{
    bmp585.hspi = hspi;
    bmp585.cs_port = cs_port;
    bmp585.cs_pin = cs_pin;

    uint8_t dummy = 0U;
    uint8_t chip_id = 0U;

    // hardcoded delay for init. dummy spi read to switch to SPI mode.
    HAL_Delay(2U);
    if (bmp585_read_regs(BMP585_REG_CHIP_ID, 1U, &dummy) != HAL_OK) {
        return false;
    }
    if (bmp585_read_regs(BMP585_REG_CHIP_ID, 1U, &chip_id) != HAL_OK) {
        return false;
    }
    if (chip_id != BMP585_CHIP_ID_VAL) { //checks for valid chip id
        return false;
    }

    // conducts soft reset, then waits for power up time
    if (_bmp585_write_reg(BMP585_REG_CMD, BMP585_CMD_SOFT_RESET) != HAL_OK) {
        return false;
    }
    HAL_Delay(2U);

    // FIFO off
    if (_bmp585_write_reg(BMP585_REG_FIFO_SEL, 0x00U) != HAL_OK) {
        return false;
    }
    //IIR bypass filter off, no filtering
    if (_bmp585_write_reg(BMP585_REG_DSP_IIR, 0x00U) != HAL_OK) {
        return false;
    }

    // set Over sampling rate as well as pres_en status
    if (_bmp585_write_reg(BMP585_REG_OSR_CONFIG, BMP585_OSR_press_4x_temp_1x) != HAL_OK) {
        return false;
    }

    // set output data rate
    if (_bmp585_write_reg(BMP585_REG_ODR_CONFIG, BMP585_ODR_1HZ_NORMAL) != HAL_OK) {
        return false;
    }

    if (_bmp585_write_reg(BMP585_REG_INT_CONFIG, 0b1011) != HAL_OK) {
    	return false;
    }

    // enable data read ready (drdy)
    if (_bmp585_write_reg(BMP585_REG_INT_SOURCE, BMP585_INT_DRDY_DATA_EN) != HAL_OK) {
    	return false;
    }

    uint8_t int_config;
    if (bmp585_read_regs(BMP585_REG_INT_CONFIG, 1U, &int_config) != HAL_OK) {
        return false;
    }

    uint8_t int_en;
        if (bmp585_read_regs(BMP585_REG_INT_SOURCE, 1U, &int_en) != HAL_OK) {
            return false;
        }

    uint8_t int_status;
    if (bmp585_read_regs(BMP585_REG_INT_STATUS, 1U, &int_status) != HAL_OK) {
            return false;
        }


    return true;
}

bool bmp585_request_read_forced()
{
    uint8_t int_config;
    if (bmp585_read_regs(0x15, 1U, &int_config) != HAL_OK) {
        return false;
    }

    // read current ODR config
    uint8_t odr_cfg = 0U;
    if (bmp585_read_regs(BMP585_REG_ODR_CONFIG, 1U, &odr_cfg) != HAL_OK) {
        return false;
    }

    // transition to standby mode
    uint8_t standby_cfg = (uint8_t)((odr_cfg & ~BMP585_PWR_MODE_MASK) | 0x00U);
    if (_bmp585_write_reg(BMP585_REG_ODR_CONFIG, standby_cfg) != HAL_OK) {
        return false;
    }

    HAL_Delay(3U); // T_standby is 2.5

    // transition to forced mode
    uint8_t forced_cfg = (uint8_t)((odr_cfg & ~BMP585_PWR_MODE_MASK) | BMP585_PWR_MODE_FORCED);
    if (_bmp585_write_reg(BMP585_REG_ODR_CONFIG, forced_cfg) != HAL_OK) {
        return false;
    }

    return true;
}

bool bmp585_read_forced(float *temp_c, float *press_pa)
{
    if ((temp_c == NULL) || (press_pa == NULL)) {
        return false;
    }

    // read temp and press
    uint8_t buf[6] = { 0 };
    if (bmp585_read_regs(BMP585_REG_TEMP_XLSB, 6U, buf) != HAL_OK) {
        return false;
    }

    uint32_t raw_t = ((uint32_t)buf[2] << 16) | ((uint32_t)buf[1] << 8) | (uint32_t)buf[0];
    uint32_t raw_p = ((uint32_t)buf[5] << 16) | ((uint32_t)buf[4] << 8) | (uint32_t)buf[3];

    int32_t signed_t = bmp585_sign_extend_24(raw_t);
    int32_t signed_p = bmp585_sign_extend_24(raw_p);

    *temp_c = (float)signed_t / 65536.0f; /* 2^16 fractional bits [°C] */
    *press_pa = (float)signed_p / 64.0f;   /* 2^6  fractional bits [Pa] */

    // set output data rate, should allow return to deep standby
    if (_bmp585_write_reg(BMP585_REG_ODR_CONFIG, BMP585_ODR_1HZ_NORMAL) != HAL_OK) {
        return false;
    }
    return true;
}

bool read_int(uint8_t *int_status)
{
    if (int_status == NULL) {
        return false;
    }

    if (bmp585_read_regs(BMP585_REG_INT_STATUS, 1U, int_status) != HAL_OK) {
        return false;
    }

    return true;
}


/* ---- Private Function Definitions ---- */

static int32_t bmp585_sign_extend_24(uint32_t raw24)
{
    if ((raw24 & 0x00800000UL) != 0UL) {
        raw24 |= 0xFF000000UL;
    }
    return (int32_t)raw24;
}

// writes to multiple BMP585 registers via SPI. Uses list of struct bmp585_reg_write_t's
HAL_StatusTypeDef _bmp585_write_regs(const bmp585_reg_write_t *regs, size_t count)
{
    if ((regs == NULL) && (count > 0U)) {
        return HAL_ERROR;
    }

    for (size_t i = 0U; i < count; i++) {
        uint8_t tx[2] = {
            (uint8_t)(regs[i].reg_addr & BMP585_SPI_WRITE_BIT), /* MSB = 0 for SPI write */
            regs[i].value
        };

        HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_RESET);
        HAL_StatusTypeDef status = HAL_SPI_Transmit(bmp585.hspi, tx, sizeof(tx), HAL_MAX_DELAY);
        HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_SET);

        if (status != HAL_OK) {
            return status;
        }
    }

    return HAL_OK;
}

HAL_StatusTypeDef _bmp585_write_reg(uint8_t reg_addr, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)(reg_addr & 0x7F), value }; // MSB = 0 for SPI write

    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(bmp585.hspi, tx, sizeof(tx), HAL_MAX_DELAY);
    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_SET);

    return status;
}

// reads regs. Can do multiple but will only do 1 if count == 1. stores output in point passed in.
HAL_StatusTypeDef bmp585_read_regs(uint8_t start_reg, uint16_t count, uint8_t *out_data)
{
    if ((out_data == NULL) || (count == 0U) || (count > BMP585_MAX_READ_BURST_LEN)) {
        return HAL_ERROR;
    }

    uint8_t tx[1U + BMP585_MAX_READ_BURST_LEN] = { 0 };
    uint8_t rx[1U + BMP585_MAX_READ_BURST_LEN] = { 0 };

    tx[0] = (uint8_t)(start_reg | BMP585_SPI_READ_BIT);

    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(bmp585.hspi,
                                                       tx,
                                                       rx,
                                                       (uint16_t)(1U + count),
                                                       HAL_MAX_DELAY);
    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_SET);

    if (status != HAL_OK) {
        return status;
    }

    for (uint16_t i = 0U; i < count; i++) {
        out_data[i] = rx[1U + i];
    }

    return HAL_OK;
}
