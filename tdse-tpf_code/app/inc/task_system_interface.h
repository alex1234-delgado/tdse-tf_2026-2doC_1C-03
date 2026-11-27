
#ifndef TASK_SYSTEM_INTERFACE_H_
#define TASK_SYSTEM_INTERFACE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#include "task_system_attribute.h"
#include "game_types.h"


/* ---------------------------------------------------------
 * Inicialización y ejecución periódica
 * --------------------------------------------------------- */

void task_system_init(void);

void task_system_update(void);


/* ---------------------------------------------------------
 * Interfaz de eventos
 * --------------------------------------------------------- */

void init_event_task_system(void);

void put_event_task_system(task_system_ev_t event);

task_system_ev_t get_event_task_system(void);

bool any_event_task_system(void);


/* ---------------------------------------------------------
 * Consultas para otras tareas
 * --------------------------------------------------------- */

task_system_st_t task_system_get_state(void);

const GameData *task_system_get_game_data(void);

bool task_system_is_sound_enabled(void);


#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_INTERFACE_H_ */

