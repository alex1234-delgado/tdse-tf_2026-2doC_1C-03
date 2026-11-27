
#include "main.h"
#include "buttons.h"

/*
 * Los botones estan conectados al GPIOB
 * y configurados con Pull-Up.
 *
 * Pulsado     = GPIO_PIN_RESET
 * Sin pulsar  = GPIO_PIN_SET
 */

void BUTTONS_Init(void)
{
    /*
     * No se inicializan GPIO aqui.
     * La configuracion corresponde a MX_GPIO_Init().
     */
}

bool BUTTONS_IsPausePressed(void)
{
    return (HAL_GPIO_ReadPin(GPIOB, PAUSE_Pin) == GPIO_PIN_RESET);
}

bool BUTTONS_IsSoundPressed(void)
{
    return (HAL_GPIO_ReadPin(GPIOB, SOUND_Pin) == GPIO_PIN_RESET);
}

