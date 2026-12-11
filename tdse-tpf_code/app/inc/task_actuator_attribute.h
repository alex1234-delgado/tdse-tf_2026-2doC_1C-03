
#ifndef TASK_ACTUATOR_ATTRIBUTE_H_
#define TASK_ACTUATOR_ATTRIBUTE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "game_types.h"
#include "task_system_attribute.h"

/* Estados internos de la tarea de actuadores */
typedef enum
{
    ST_ACTUATOR_WAIT_POWER = 0,
    ST_ACTUATOR_BLANK,
    ST_ACTUATOR_DISPLAY

} task_actuator_st_t;


/* Datos internos de task_actuator */
typedef struct
{
    task_actuator_st_t state;

    task_system_st_t last_system_state;

    uint8_t last_frame[GAME_ROWS][GAME_COLS];

    bool frame_valid;
    bool sound_enabled;

} task_actuator_dta_t;


extern task_actuator_dta_t task_actuator_dta;


#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_ATTRIBUTE_H_ */

