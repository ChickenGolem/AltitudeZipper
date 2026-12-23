/*
Driver for BMP585 sensor
Created by Isaac Rounds
*/

#ifndef BMP585_DRIVER_H
#define BMP585_DRIVER_H

/* ---- Includes ---- */
#include <stdint.h>
#include <stdbool.h>
#include "stm32u0xx_hal.h"


#ifdef __cplusplus
extern "C" {
#endif

/* ---- Enums/Defines ---- */

/* ---- Global Variables ---- */

/* ---- Public Function Declarations ---- */
bool bmp585_spi_init(SPI_HandleTypeDef *hspi, GPIO_TypeDef *cs_port, uint16_t cs_pin);
bool bmp585_request_read_forced(); //currently takes 10ms
bool bmp585_read_forced(float *temp_c, float *press_pa);
bool read_int(uint8_t *int_status);

#ifdef __cplusplus
}
#endif

#endif /* BMP585_DRIVER_H */