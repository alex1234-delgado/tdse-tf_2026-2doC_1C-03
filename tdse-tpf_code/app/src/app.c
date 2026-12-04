
#include "main.h"
#include <stddef.h>
/* Demo includes */
#include "logger.h"
#include "dwt.h"
#include <stdbool.h>
/* Application & Tasks includes */
#include "board.h"
#include "app_it.h"

#include "task_sensor_interface.h"
#include "task_system_interface.h"
#include "task_actuator_interface.h"

/********************** macros and definitions *******************************/

#define TASK_X_NOE_INI       0ul
#define TASK_X_LET_INI       0ul
#define TASK_X_BCET_INI 0xFFFFFFFFUL
#define TASK_X_WCET_INI       0ul

/********************** typedef ***********************************************/

typedef struct
{
    void (*task_init)(void *);
    void (*task_update)(void *);
    void *parameters;

} task_cfg_t;

typedef struct
{
    uint32_t NOE;
    uint32_t LET;
    uint32_t BCET;
    uint32_t WCET;

} task_dta_t;

/********************** task adapters ****************************************/

/* SENSOR -------------------------------------------------- */

static void task_sensor_init_adapter(void *parameters)
{
    (void)parameters;
    task_sensor_init();
}

static void task_sensor_update_adapter(void *parameters)
{
    (void)parameters;
    task_sensor_update();
}

/* SYSTEM -------------------------------------------------- */

static void task_system_init_adapter(void *parameters)
{
    (void)parameters;
    task_system_init();
}

static void task_system_update_adapter(void *parameters)
{
    (void)parameters;
    task_system_update();
}

/* ACTUATOR ------------------------------------------------ */

static void task_actuator_init_adapter(void *parameters)
{
    (void)parameters;
    task_actuator_init();
}

static void task_actuator_update_adapter(void *parameters)
{
    (void)parameters;
    task_actuator_update();
}

/********************** task configuration ***********************************/

/*
 * Orden de inicialización:
 *
 * 1. SYSTEM: recupera configuración desde EEPROM.
 * 2. SENSOR: inicializa entradas.
 * 3. ACTUATOR: inicializa salidas.
 */

static const task_cfg_t task_init_cfg_list[] =
{
    {
        task_system_init_adapter,
        task_system_update_adapter,
        NULL
    },

    {
        task_sensor_init_adapter,
        task_sensor_update_adapter,
        NULL
    },

    {
        task_actuator_init_adapter,
        task_actuator_update_adapter,
        NULL
    }
};

/*
 * Orden de ejecución periódica:
 *
 * 1. SENSOR   - Escrutar
 * 2. SYSTEM   - Procesar
 * 3. ACTUATOR - Actuar
 */

static const task_cfg_t task_cfg_list[] =
{
    {
        task_sensor_init_adapter,
        task_sensor_update_adapter,
        NULL
    },

    {
        task_system_init_adapter,
        task_system_update_adapter,
        NULL
    },

    {
        task_actuator_init_adapter,
        task_actuator_update_adapter,
        NULL
    }
};

#define TASK_QTY \
    (sizeof(task_cfg_list) / sizeof(task_cfg_list[0]))

/********************** internal data definition *****************************/

const char *p_app =
    "Bare Metal - Event-Triggered Systems (ETS)";

const char *p_app_ =
    "App - Snake STM32";

const char *p_app__ =
    "(Update by Time Code, period = 1mS)";

/********************** external data declaration ****************************/

uint32_t g_app_cnt;
uint32_t g_app_runtime_us;

static task_dta_t task_dta_list[TASK_QTY];

/********************** external functions definition ************************/

void app_init(void)
{
    /* Application information */

    LOGGER_INFO(" ");
    LOGGER_INFO("%s is running - Tick [mS] = %lu",
                GET_NAME(app_init),
                HAL_GetTick());

    LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app);
    LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app_);
    LOGGER_INFO(" %s is a %s", GET_NAME(app), p_app__);

    /* Initialize application counters */

    g_app_cnt = 0U;
    g_app_runtime_us = 0U;

    LOGGER_INFO(" %s = %lu",
                GET_NAME(g_app_cnt),
                g_app_cnt);

    /* Initialize DWT cycle counter */

    cycle_counter_init();

    /*
     * Initialize tasks.
     *
     * SYSTEM must be initialized before ACTUATOR,
     * because ACTUATOR accesses SYSTEM information.
     */

    for (size_t index = 0; index < TASK_QTY; index++)
    {
        (*task_init_cfg_list[index].task_init)(
            task_init_cfg_list[index].parameters);
    }

    /* Initialize task execution statistics */

    for (size_t index = 0; index < TASK_QTY; index++)
    {
        task_dta_list[index].NOE = TASK_X_NOE_INI;
        task_dta_list[index].LET = TASK_X_LET_INI;
        task_dta_list[index].BCET = TASK_X_BCET_INI;
        task_dta_list[index].WCET = TASK_X_WCET_INI;
    }

    /* Initialize application interrupts */

    app_it_init();
}

void app_update(void)
{
    bool b_time_update_required = false;

    /* Protect shared resource */

    __asm("CPSID i");

    if (g_app_tick_cnt > 0U)
    {
        g_app_tick_cnt--;
        b_time_update_required = true;
    }

    __asm("CPSIE i");

    /* Check if it's time to run tasks */

    while (b_time_update_required)
    {
        g_app_cnt++;
        g_app_runtime_us = 0U;

        /* Execute tasks in Escrutar-Procesar-Actuar order */

        for (size_t index = 0; index < TASK_QTY; index++)
        {
            cycle_counter_reset();

            (*task_cfg_list[index].task_update)(
                task_cfg_list[index].parameters);

            /* Update execution statistics */

            task_dta_list[index].NOE++;

            task_dta_list[index].LET =
                cycle_counter_get_time_us();

            if (task_dta_list[index].BCET >
                task_dta_list[index].LET)
            {
                task_dta_list[index].BCET =
                    task_dta_list[index].LET;
            }

            if (task_dta_list[index].WCET <
                task_dta_list[index].LET)
            {
                task_dta_list[index].WCET =
                    task_dta_list[index].LET;
            }

            g_app_runtime_us += task_dta_list[index].LET;
        }

        /* Protect shared resource */

        __asm("CPSID i");

        if (g_app_tick_cnt > 0U)
        {
            g_app_tick_cnt--;
            b_time_update_required = true;
        }
        else
        {
            b_time_update_required = false;
        }

        __asm("CPSIE i");
    }
}

/********************** end of file ******************************************/

