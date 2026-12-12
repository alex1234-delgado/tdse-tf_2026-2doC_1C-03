
#ifndef MATRIX_H
#define MATRIX_H

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* Dimensiones del tablero */
#define MATRIX_ROWS             8
#define MATRIX_COLS             16

/* Cantidad de controladores MAX7219 */
#define MATRIX_DEVICES          2

/* Estados de los LEDs */
typedef enum
{
    MATRIX_LED_OFF = 0,
    MATRIX_LED_ON  = 1

} MATRIX_LED_STATE;

/* Asegura líneas de control SPI (CS/LOAD) en reposo antes de habilitar 5 V */
void MATRIX_BusIdle(void);

/* Inicialización del módulo */
void MATRIX_Init(void);

/* Limpieza del tablero */
void MATRIX_Clear(void);

/* Control individual de LEDs */
void MATRIX_SetPixel(uint8_t row,
                     uint8_t col,
                     MATRIX_LED_STATE state);

/* Consulta del estado de un LED */
bool MATRIX_GetPixel(uint8_t row, uint8_t col);

/* Actualización física de las matrices */
void MATRIX_Update(void);

/* Control de intensidad */
void MATRIX_SetBrightness(uint8_t intensity);

/* Reasegura registros de control de ambos MAX7219 */
void MATRIX_RefreshConfig(uint8_t intensity);

#endif

