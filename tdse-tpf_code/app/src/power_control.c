#include "main.h"
#include "power_control.h"

/* Estado interno */
static bool power_enabled = false;


/* Inicializacion */
void POWER_CONTROL_Init(void)
{
    /*
     * GPIO configurado previamente mediante CubeMX.
     * Estado inicial seguro: alimentacion deshabilitada.
     */
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_RESET);

    power_enabled = false;
}


/* Habilitar alimentacion */
void POWER_CONTROL_Enable(void)
{
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_SET);

    power_enabled = true;
}


/* Deshabilitar alimentacion */
void POWER_CONTROL_Disable(void)
{
    HAL_GPIO_WritePin(CN_FUENTE_GPIO_Port,
                     CN_FUENTE_Pin,
                     GPIO_PIN_RESET);

    power_enabled = false;
}


/* Consultar estado */
bool POWER_CONTROL_IsEnabled(void)
{
    return power_enabled;
}
