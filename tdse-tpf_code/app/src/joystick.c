
#include "joystick.h"
#include "main.h"

/*==========================================================
 * CONFIGURACION GENERAL
 *==========================================================*/

#define JOYSTICK_ADC_MAX              4095U

/* Centro inicial: se ajustará con mediciones reales */
#define JOYSTICK_CENTER_X             2048U
#define JOYSTICK_CENTER_Y             2048U

/* Umbrales para ingresar en una dirección */
#define JOYSTICK_THRESHOLD_LOW        1200U
#define JOYSTICK_THRESHOLD_HIGH       2800U

/* Umbrales de salida: histéresis */
#define JOYSTICK_RELEASE_LOW          1500U
#define JOYSTICK_RELEASE_HIGH         2500U

/* Temporización */
#define JOYSTICK_TASK_PERIOD_MS       10U
#define JOYSTICK_VALIDATION_TIME_MS   30U

/* Filtro digital IIR */
#define JOYSTICK_FILTER_DIVISOR       4U

/*==========================================================
 * ADC Y DMA
 *==========================================================*/

extern ADC_HandleTypeDef hadc1;

/*
 * [0] = ADC1_IN8 = PB0 = X
 * [1] = ADC1_IN9 = PB1 = Y
 */

static volatile uint16_t adc_buffer[2];

/*==========================================================
 * VARIABLES INTERNAS
 *==========================================================*/

static uint16_t filtered_x;
static uint16_t filtered_y;

static JOYSTICK_Direction direction;
static JOYSTICK_Direction candidate_direction;

static uint16_t candidate_elapsed_ms;

static uint8_t initialized;

/*==========================================================
 * FILTRO DIGITAL
 *==========================================================*/

static uint16_t JOYSTICK_Filter(uint16_t previous,
                                uint16_t sample)
{
    int32_t difference;
    int32_t result;

    difference = (int32_t)sample - (int32_t)previous;

    result = (int32_t)previous +
             difference / JOYSTICK_FILTER_DIVISOR;

    if (result < 0)
    {
        result = 0;
    }
    else if (result > (int32_t)JOYSTICK_ADC_MAX)
    {
        result = JOYSTICK_ADC_MAX;
    }

    return (uint16_t)result;
}

/*==========================================================
 * DETECCION DE DIRECCION
 *==========================================================*/

static JOYSTICK_Direction JOYSTICK_DetectDirection(void)
{
    int32_t delta_x;
    int32_t delta_y;

    uint32_t magnitude_x;
    uint32_t magnitude_y;

    delta_x = (int32_t)filtered_x -
              (int32_t)JOYSTICK_CENTER_X;

    delta_y = (int32_t)filtered_y -
              (int32_t)JOYSTICK_CENTER_Y;

    magnitude_x = (delta_x < 0) ?
                  (uint32_t)(-delta_x) :
                  (uint32_t)delta_x;

    magnitude_y = (delta_y < 0) ?
                  (uint32_t)(-delta_y) :
                  (uint32_t)delta_y;

    /*
     * Histéresis:
     * Se mantiene la dirección anterior hasta superar
     * el umbral de liberación correspondiente.
     */

    if ((direction == JOYSTICK_DIR_LEFT) &&
        (filtered_x < JOYSTICK_RELEASE_LOW) &&
        (magnitude_x >= magnitude_y))
    {
        return JOYSTICK_DIR_LEFT;
    }

    if ((direction == JOYSTICK_DIR_RIGHT) &&
        (filtered_x > JOYSTICK_RELEASE_HIGH) &&
        (magnitude_x >= magnitude_y))
    {
        return JOYSTICK_DIR_RIGHT;
    }

    if ((direction == JOYSTICK_DIR_UP) &&
        (filtered_y < JOYSTICK_RELEASE_LOW) &&
        (magnitude_y >= magnitude_x))
    {
        return JOYSTICK_DIR_UP;
    }

    if ((direction == JOYSTICK_DIR_DOWN) &&
        (filtered_y > JOYSTICK_RELEASE_HIGH) &&
        (magnitude_y >= magnitude_x))
    {
        return JOYSTICK_DIR_DOWN;
    }

    /*
     * Detección de una nueva dirección.
     */

    if ((filtered_x < JOYSTICK_THRESHOLD_LOW) &&
        (magnitude_x > magnitude_y))
    {
        return JOYSTICK_DIR_LEFT;
    }

    if ((filtered_x > JOYSTICK_THRESHOLD_HIGH) &&
        (magnitude_x > magnitude_y))
    {
        return JOYSTICK_DIR_RIGHT;
    }

    if ((filtered_y < JOYSTICK_THRESHOLD_LOW) &&
        (magnitude_y > magnitude_x))
    {
        return JOYSTICK_DIR_UP;
    }

    if ((filtered_y > JOYSTICK_THRESHOLD_HIGH) &&
        (magnitude_y > magnitude_x))
    {
        return JOYSTICK_DIR_DOWN;
    }

    return JOYSTICK_DIR_NONE;
}

/*==========================================================
 * VALIDACION TEMPORAL
 *==========================================================*/

static void JOYSTICK_UpdateDirection(void)
{
    JOYSTICK_Direction detected;

    detected = JOYSTICK_DetectDirection();

    /*
     * Si cambia la dirección candidata,
     * comienza una nueva validación.
     */

    if (detected != candidate_direction)
    {
        candidate_direction = detected;
        candidate_elapsed_ms = JOYSTICK_TASK_PERIOD_MS;
    }
    else
    {
        if (candidate_elapsed_ms < JOYSTICK_VALIDATION_TIME_MS)
        {
            candidate_elapsed_ms += JOYSTICK_TASK_PERIOD_MS;
        }
    }

    /*
     * Se acepta únicamente después de 30 ms
     * de estabilidad.
     */

    if (candidate_elapsed_ms >=
        JOYSTICK_VALIDATION_TIME_MS)
    {
        direction = candidate_direction;
    }
}

/*==========================================================
 * INICIALIZACION
 *==========================================================*/

void JOYSTICK_Init(void)
{
    initialized = 0U;

    direction = JOYSTICK_DIR_NONE;
    candidate_direction = JOYSTICK_DIR_NONE;

    candidate_elapsed_ms = 0U;

    filtered_x = JOYSTICK_CENTER_X;
    filtered_y = JOYSTICK_CENTER_Y;

    adc_buffer[0] = JOYSTICK_CENTER_X;
    adc_buffer[1] = JOYSTICK_CENTER_Y;

    /* Calibración ADC */

    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
    {
        return;
    }

    /* Inicio de adquisición DMA circular */

    if (HAL_ADC_Start_DMA(&hadc1,
                          (uint32_t *)adc_buffer,
                          2U) != HAL_OK)
    {
        return;
    }

    /*
     * El muestreo se consulta cada 10 ms desde JOYSTICK_Task().
     * Se deshabilitan las interrupciones HT y TC del DMA circular para evitar
     * ~150.000 IRQs/s innecesarias mientras el hardware DMA actualiza adc_buffer.
     */
    if (hadc1.DMA_Handle != NULL)
    {
        __HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_HT | DMA_IT_TC);
    }

    initialized = 1U;
}

/*==========================================================
 * TAREA PERIODICA
 *==========================================================*/

void JOYSTICK_Task(void)
{
    uint16_t sample_x;
    uint16_t sample_y;

    if (initialized == 0U)
    {
        return;
    }

    /* Captura de muestras DMA */

    sample_x = adc_buffer[0];
    sample_y = adc_buffer[1];

    /* Filtrado digital */

    filtered_x = JOYSTICK_Filter(filtered_x, sample_x);
    filtered_y = JOYSTICK_Filter(filtered_y, sample_y);

    /* Detección y validación de dirección */

    JOYSTICK_UpdateDirection();
}

/*==========================================================
 * CONSULTAS PUBLICAS
 *==========================================================*/

uint16_t JOYSTICK_GetRawX(void)
{
    return adc_buffer[0];
}

uint16_t JOYSTICK_GetRawY(void)
{
    return adc_buffer[1];
}

JOYSTICK_Direction JOYSTICK_GetDirection(void)
{
    return direction;
}

uint8_t JOYSTICK_IsCentered(void)
{
    return (direction == JOYSTICK_DIR_NONE);
}

