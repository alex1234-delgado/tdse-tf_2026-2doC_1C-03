
#include "main.h"
#include "board.h"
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
    return (HAL_GPIO_ReadPin(BTN_ST_PA_PORT, BTN_ST_PA_PIN) == BTN_ST_PA_PRESSED);
}

bool BUTTONS_IsSoundPressed(void)
{
    return (HAL_GPIO_ReadPin(BTN_SOUND_PORT, BTN_SOUND_PIN) == BTN_SOUND_PRESSED);
}

