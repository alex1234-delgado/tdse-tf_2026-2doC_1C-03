
#include "main.h"

#include "task_sensor_attribute.h"
#include "task_sensor_interface.h"

#include "task_system_interface.h"

/*#include "buttons.h"*/
#include "joystick.h"

/* Macros ------------------------------------------------*/

#define TASK_SENSOR_BUTTON_DEBOUNCE_MS    (50U)
#define TASK_SENSOR_JOYSTICK_PERIOD_MS    (10U)

/* Private data ------------------------------------------*/

static const task_sensor_cfg_t task_sensor_cfg_list[] =
{
    {
        ID_BTN_PAUSE,
        GPIOB,
        PAUSE_Pin,
        GPIO_PIN_RESET,
        TASK_SENSOR_BUTTON_DEBOUNCE_MS,
        EV_SYS_PAUSE_RELEASED,
        EV_SYS_PAUSE_PRESSED
    },

    {
        ID_BTN_SOUND,
        GPIOB,
        SOUND_Pin,
        GPIO_PIN_RESET,
        TASK_SENSOR_BUTTON_DEBOUNCE_MS,
        EV_SYS_SOUND_RELEASED,
        EV_SYS_SOUND_PRESSED
    }
};

task_sensor_dta_t task_sensor_dta_list[TASK_SENSOR_BUTTON_COUNT];

static uint32_t joystick_tick;
static JOYSTICK_Direction joystick_last_direction;

/* Private functions -------------------------------------*/

static void task_sensor_button_statechart(uint32_t index);
static void task_sensor_joystick_update(void);

/* Initialization ---------------------------------------*/

void task_sensor_init(void)
{
    uint32_t i;

    // BUTTONS_Init();
    JOYSTICK_Init();

    for (i = 0U; i < TASK_SENSOR_BUTTON_COUNT; i++)
    {
        task_sensor_dta_list[i].tick = 0U;
        task_sensor_dta_list[i].state = ST_BTN_UP;
        task_sensor_dta_list[i].event = EV_BTN_NONE;
    }

    joystick_tick = 0U;
    joystick_last_direction = JOYSTICK_DIR_NONE;
}

/* Periodic update: call every 1 ms ----------------------*/

void task_sensor_update(void)
{
    uint32_t i;

    /* Update button Statecharts */

    for (i = 0U; i < TASK_SENSOR_BUTTON_COUNT; i++)
    {
        task_sensor_button_statechart(i);
    }

    /* Update joystick every 10 ms */

    joystick_tick++;

    if (joystick_tick >= TASK_SENSOR_JOYSTICK_PERIOD_MS)
    {
        joystick_tick = 0U;
        task_sensor_joystick_update();
    }
}

/* Button Statechart -------------------------------------*/

static void task_sensor_button_statechart(uint32_t index)
{
    const task_sensor_cfg_t *cfg;
    task_sensor_dta_t *dta;

    GPIO_PinState pin_state;
    bool button_pressed;

    cfg = &task_sensor_cfg_list[index];
    dta = &task_sensor_dta_list[index];

    pin_state = HAL_GPIO_ReadPin(cfg->gpio_port, cfg->pin);

    button_pressed = (pin_state == cfg->pressed);

    dta->event = EV_BTN_NONE;

    switch (dta->state)
    {
        case ST_BTN_UP:

            if (button_pressed)
            {
                dta->tick = 0U;
                dta->state = ST_BTN_FALLING;
            }

            break;

        case ST_BTN_FALLING:

            if (!button_pressed)
            {
                dta->tick = 0U;
                dta->state = ST_BTN_UP;
            }
            else
            {
                dta->tick++;

                if (dta->tick >= cfg->tick_max)
                {
                    dta->tick = 0U;
                    dta->state = ST_BTN_DOWN;
                    dta->event = EV_BTN_DOWN;

                    put_event_task_system(cfg->signal_down);
                }
            }

            break;

        case ST_BTN_DOWN:

            if (!button_pressed)
            {
                dta->tick = 0U;
                dta->state = ST_BTN_RISING;
            }

            break;

        case ST_BTN_RISING:

            if (button_pressed)
            {
                dta->tick = 0U;
                dta->state = ST_BTN_DOWN;
            }
            else
            {
                dta->tick++;

                if (dta->tick >= cfg->tick_max)
                {
                    dta->tick = 0U;
                    dta->state = ST_BTN_UP;
                    dta->event = EV_BTN_UP;

                    put_event_task_system(cfg->signal_up);
                }
            }

            break;

        default:

            dta->tick = 0U;
            dta->state = ST_BTN_UP;

            break;
    }
}

/* Joystick update ---------------------------------------*/

static void task_sensor_joystick_update(void)
{
    JOYSTICK_Direction direction;

    JOYSTICK_Task();

    direction = JOYSTICK_GetDirection();

    if (direction == joystick_last_direction)
    {
        return;
    }

    joystick_last_direction = direction;

    switch (direction)
    {
        case JOYSTICK_DIR_UP:
            put_event_task_system(EV_SYS_JOYSTICK_UP);
            break;

        case JOYSTICK_DIR_DOWN:
            put_event_task_system(EV_SYS_JOYSTICK_DOWN);
            break;

        case JOYSTICK_DIR_LEFT:
            put_event_task_system(EV_SYS_JOYSTICK_LEFT);
            break;

        case JOYSTICK_DIR_RIGHT:
            put_event_task_system(EV_SYS_JOYSTICK_RIGHT);
            break;

        case JOYSTICK_DIR_NONE:
        default:
            break;
    }
}

