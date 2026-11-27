
#ifndef TASK_SYSTEM_ATTRIBUTE_H_
#define TASK_SYSTEM_ATTRIBUTE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "game_types.h"

/* Eventos recibidos desde task_sensor */
typedef enum
{
    EV_SYS_NONE = 0,

    EV_SYS_PAUSE_PRESSED,
    EV_SYS_PAUSE_RELEASED,

    EV_SYS_SOUND_PRESSED,
    EV_SYS_SOUND_RELEASED,

    EV_SYS_JOYSTICK_UP,
    EV_SYS_JOYSTICK_DOWN,
    EV_SYS_JOYSTICK_LEFT,
    EV_SYS_JOYSTICK_RIGHT

} task_system_ev_t;


/* Estados de la máquina de estados principal */
typedef enum
{
    TASK_SYSTEM_STATE_MENU = 0,
    TASK_SYSTEM_STATE_PLAYING,
    TASK_SYSTEM_STATE_PAUSED,
    TASK_SYSTEM_STATE_GAME_OVER,
    TASK_SYSTEM_STATE_SETUP

} task_system_st_t;


/* Datos de la tarea de sistema */
typedef struct
{
    task_system_st_t state;

    uint32_t game_tick;
    uint32_t game_period;

    bool sound_enabled;

} task_system_dta_t;


#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_ATTRIBUTE_H_ */

