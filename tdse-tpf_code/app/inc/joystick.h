
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/*==========================================================
 * DIRECCIONES DEL JOYSTICK
 *==========================================================*/

typedef enum
{
    JOYSTICK_DIR_NONE = 0,

    JOYSTICK_DIR_UP,
    JOYSTICK_DIR_DOWN,

    JOYSTICK_DIR_LEFT,
    JOYSTICK_DIR_RIGHT

} JOYSTICK_Direction;


/*==========================================================
 * FUNCIONES PUBLICAS
 *==========================================================*/

/* Inicializa el ADC y DMA del joystick */
void JOYSTICK_Init(void);

/* Tarea periódica: ejecutar cada 10 ms */
void JOYSTICK_Task(void);

/* Devuelve la lectura ADC del eje X */
uint16_t JOYSTICK_GetRawX(void);

/* Devuelve la lectura ADC del eje Y */
uint16_t JOYSTICK_GetRawY(void);

/* Devuelve la dirección validada */
JOYSTICK_Direction JOYSTICK_GetDirection(void);

/* Indica si el joystick está centrado */
uint8_t JOYSTICK_IsCentered(void);

#endif

