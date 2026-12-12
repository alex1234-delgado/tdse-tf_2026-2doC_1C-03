#include "main.h"
#include "power_control.h"

/* Estado interno */
static bool power_enabled = false;


/*
 * Control de la fuente externa de 5 V (CN_FUENTE en PA0):
 * Lógica ACTIVA EN BAJA:
 *   - GPIO_PIN_RESET (0 V)   -> Fuente externa de 5 V ENCENDIDA
 *   - GPIO_PIN_SET   (3,3 V) -> Fuente externa de 5 V APAGADA
 */

/* Inicializacion */
void POWER_CONTROL_Init(void)
{
    /*
     * GPIO configurado previamente mediante CubeMX.
     * Estado inicial seguro: alimentacion externa deshabilitada (nivel ALTO).
     */
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_SET);

    power_enabled = false;
}


/* Habilitar alimentacion (activo en baja) */
void POWER_CONTROL_Enable(void)
{
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_RESET);

    power_enabled = true;
}


/* Deshabilitar alimentacion (inactivo en alta) */
void POWER_CONTROL_Disable(void)
{
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_SET);

    power_enabled = false;
}


/* Consultar estado */
bool POWER_CONTROL_IsEnabled(void)
{
    return power_enabled;
}
