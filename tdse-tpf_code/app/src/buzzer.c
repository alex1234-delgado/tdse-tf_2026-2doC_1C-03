#include "main.h"
#include "buzzer.h"

/* ============================================================
 * CONFIGURACION
 * ============================================================ */

#define BUZZER_TIMER              TIM2
#define BUZZER_CHANNEL            TIM_CHANNEL_2

#define BUZZER_MIN_FREQUENCY      100U
#define BUZZER_MAX_FREQUENCY      5000U

/* ============================================================
 * DATOS INTERNOS
 * ============================================================ */

extern TIM_HandleTypeDef htim2;

static bool buzzer_initialized = false;
static bool buzzer_busy = false;

static uint32_t buzzer_end_tick = 0U;

/* ============================================================
 * FUNCIONES INTERNAS
 * ============================================================ */

/*
 * Obtiene la frecuencia del reloj que alimenta al contador
 * del TIM2, teniendo en cuenta el prescaler del bus APB1.
 */
static uint32_t BUZZER_GetTimerClock(void)
{
    uint32_t pclk1;
    uint32_t timer_clock;
    uint32_t ppre1;

    pclk1 = HAL_RCC_GetPCLK1Freq();

    ppre1 = RCC->CFGR & RCC_CFGR_PPRE1;

    if (ppre1 == RCC_HCLK_DIV1)
    {
        timer_clock = pclk1;
    }
    else
    {
        timer_clock = pclk1 * 2U;
    }

    return timer_clock;
}

/*
 * Calcula y configura el periodo PWM correspondiente
 * a la frecuencia solicitada.
 */
static bool BUZZER_SetFrequency(uint32_t frequency_hz)
{
    uint32_t timer_clock;
    uint32_t counter_clock;
    uint32_t period;
    uint32_t compare;

    if ((frequency_hz < BUZZER_MIN_FREQUENCY) ||
        (frequency_hz > BUZZER_MAX_FREQUENCY))
    {
        return false;
    }

    timer_clock = BUZZER_GetTimerClock();

    counter_clock = timer_clock /
                    (htim2.Init.Prescaler + 1U);

    if (counter_clock < frequency_hz)
    {
        return false;
    }

    period = counter_clock / frequency_hz;

    if (period < 2U)
    {
        return false;
    }

    period--;

    compare = (period + 1U) / 2U;

    __HAL_TIM_SET_AUTORELOAD(&htim2, period);

    __HAL_TIM_SET_COMPARE(&htim2,
                          BUZZER_CHANNEL,
                          compare);

    __HAL_TIM_SET_COUNTER(&htim2, 0U);

    return true;
}

/* ============================================================
 * FUNCIONES PUBLICAS
 * ============================================================ */

bool BUZZER_Init(void)
{
    HAL_StatusTypeDef status;

    buzzer_initialized = false;
    buzzer_busy = false;
    buzzer_end_tick = 0U;

    /*
     * Duty cycle en cero: buzzer silenciado.
     */
    __HAL_TIM_SET_COMPARE(&htim2,
                          BUZZER_CHANNEL,
                          0U);

    /*
     * Iniciar PWM del canal 2 del TIM2.
     */
    status = HAL_TIM_PWM_Start(&htim2,
                               BUZZER_CHANNEL);

    if (status != HAL_OK)
    {
        return false;
    }

    buzzer_initialized = true;

    return true;
}


bool BUZZER_PlayTone(uint32_t frequency_hz,
                     uint32_t duration_ms)
{
    if (!buzzer_initialized)
    {
        return false;
    }

    if (duration_ms == 0U)
    {
        BUZZER_Stop();
        return true;
    }

    if (!BUZZER_SetFrequency(frequency_hz))
    {
        return false;
    }

    buzzer_end_tick = HAL_GetTick() + duration_ms;

    buzzer_busy = true;

    return true;
}


void BUZZER_Stop(void)
{
    if (!buzzer_initialized)
    {
        return;
    }

    __HAL_TIM_SET_COMPARE(&htim2,
                          BUZZER_CHANNEL,
                          0U);

    buzzer_busy = false;
}


void BUZZER_Task(void)
{
    if ((!buzzer_initialized) || (!buzzer_busy))
    {
        return;
    }

    /*
     * Comparacion segura ante el desbordamiento
     * del contador HAL_GetTick().
     */
    if ((int32_t)(HAL_GetTick() - buzzer_end_tick) >= 0)
    {
        BUZZER_Stop();
    }
}


bool BUZZER_IsBusy(void)
{
    return buzzer_busy;
}
