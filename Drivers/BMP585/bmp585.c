/*
Driver for BMP585 sensor
Created by Isaac Rounds
*/


/* ---- Includes ---- */
#include "bmp585.h"

/* ---- Enums/Declares ---- */

struct bmp585_data
{
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
};

/* ---- Global variables---- */
struct bmp585_data bmp585;
/* ---- Private Function Declares ---- */
HAL_StatusTypeDef _bmp585_read_reg(uint8_t reg_addr, uint8_t *value);
HAL_StatusTypeDef _bmp585_write_reg(uint8_t reg_addr, uint8_t value);
/* ---- Public Function Definitions ---- */

bool bmp585_spi_init(SPI_HandleTypeDef *hspi, GPIO_TypeDef* cs_port, uint16_t cs_pin)
{
    uint8_t tx[2] = { 0x80 | 0x01, 0x00 }; /* SPI read bit (0x80) + CHIP_ID (0x01), dummy byte */
    uint8_t rx[2] = { 0 };

    HAL_GPIO_WritePin(cs_port, cs_pin, RESET);
    HAL_SPI_TransmitReceive(hspi, tx, rx, 2, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(cs_port, cs_pin, SET);

    bmp585.hspi = hspi;
    bmp585.cs_port = cs_port;
    bmp585.cs_pin = cs_pin;

    return rx[1] == 0x51; 
}


/* ---- Private Function Definitions ---- */

HAL_StatusTypeDef _bmp585_write_reg(uint8_t reg_addr, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)(reg_addr & 0x7F), value }; // MSB = 0 for SPI write

    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(bmp585.hspi, tx, sizeof(tx), HAL_MAX_DELAY);
    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_SET);

    return status;
}

HAL_StatusTypeDef _bmp585_read_reg(uint8_t reg_addr, uint8_t *value)
{
    uint8_t tx[2] = { (uint8_t)(reg_addr | 0x80), 0x00 }; // MSB = 1 for SPI read, dummy byte
    uint8_t rx[2] = { 0 };

    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(bmp585.hspi, tx, rx, sizeof(tx), HAL_MAX_DELAY);
    HAL_GPIO_WritePin(bmp585.cs_port, bmp585.cs_pin, GPIO_PIN_SET);

    if (status == HAL_OK) // only update read value if HAL_OK
    {
        *value = rx[1];
    }

    return status;
}