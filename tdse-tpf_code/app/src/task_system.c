
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "eeprom.h"
#include "game.h"

/* ---------------------------------------------------------
 * Configuración
 * --------------------------------------------------------- */

#define TASK_SYSTEM_QUEUE_LENGTH          16U
#define TASK_SYSTEM_MAX_EVENTS_PER_UPDATE 16U

#define TASK_SYSTEM_GAME_PERIOD_MS        250U
#define TASK_SYSTEM_INITIAL_SEED           0x12345678U


/* ---------------------------------------------------------
 * Variables privadas
 * --------------------------------------------------------- */

/* Cola circular de eventos */
typedef struct
{
    uint32_t head;
    uint32_t tail;
    uint32_t count;

    task_system_ev_t queue[TASK_SYSTEM_QUEUE_LENGTH];

} task_system_event_queue_t;


/* Cola de eventos */
static task_system_event_queue_t event_task_system_queue;

/* Contador de eventos descartados por cola llena */
static uint32_t event_queue_overflow_count;

/* Datos de la tarea */
static task_system_dta_t task_system_dta;

/* Datos del juego */
static GameData game;

/* Semilla para nuevas partidas */
static uint32_t game_seed;


/* ---------------------------------------------------------
 * Declaraciones de funciones privadas
 * --------------------------------------------------------- */

static void task_system_process_events(void);

static void task_system_statechart(task_system_ev_t event);

static void task_system_process_joystick(task_system_ev_t event);

static void task_system_start_game(void);

static void task_system_game_update(void);

static void task_system_update_records(void);

static void task_system_storage_update(void);
/* ---------------------------------------------------------
 * Datos persistentes del juego
 * --------------------------------------------------------- */

static eeprom_game_data_t persistent_data;

static bool eeprom_available;
static bool storage_update_pending;
static bool storage_write_in_progress;

static void task_system_load_persistent_data(void);
static void task_system_set_default_data(void);
static void task_system_toggle_sound(void);


static void task_system_storage_update(void)
{
    HAL_StatusTypeDef status;

    /* Avanzar la máquina de estados de la EEPROM */
    EEPROM_Task();

    /*
     * Comprobar si una escritura finalizó.
     */
    if (storage_write_in_progress && !EEPROM_IsBusy())
    {
        status = EEPROM_GetAsyncStatus();

        storage_write_in_progress = false;

        /* Si falló, conservar la actualización pendiente */
        if (status != HAL_OK)
        {
            storage_update_pending = true;
        }
    }

    /*
     * No intentar escribir si la EEPROM no está disponible.
     */
    if (!eeprom_available)
    {
        return;
    }

    /* No hay datos pendientes */
    if (!storage_update_pending)
    {
        return;
    }

    /* No iniciar otra escritura si hay una en curso */
    if (storage_write_in_progress || EEPROM_IsBusy())
    {
        return;
    }

    /*
     * Iniciar escritura asíncrona.
     */
    status = EEPROM_SaveGameDataAsync(&persistent_data);

    if (status == HAL_OK)
    {
        storage_update_pending = false;
        storage_write_in_progress = true;
    }
}

/* ---------------------------------------------------------
 * Inicialización de la cola de eventos
 * --------------------------------------------------------- */

void init_event_task_system(void)
{
    event_task_system_queue.head = 0U;
    event_task_system_queue.tail = 0U;
    event_task_system_queue.count = 0U;

    event_queue_overflow_count = 0U;
}


/* ---------------------------------------------------------
 * Insertar evento en la cola
 * --------------------------------------------------------- */

void put_event_task_system(task_system_ev_t event)
{
    /* No insertar eventos vacíos */
    if (event == EV_SYS_NONE)
    {
        return;
    }

    /* Verificar disponibilidad de espacio */
    if (event_task_system_queue.count >= TASK_SYSTEM_QUEUE_LENGTH)
    {
        event_queue_overflow_count++;
        return;
    }

    event_task_system_queue.queue[event_task_system_queue.head] = event;

    event_task_system_queue.head++;

    if (event_task_system_queue.head >= TASK_SYSTEM_QUEUE_LENGTH)
    {
        event_task_system_queue.head = 0U;
    }

    event_task_system_queue.count++;
}


/* ---------------------------------------------------------
 * Extraer evento de la cola
 * --------------------------------------------------------- */

task_system_ev_t get_event_task_system(void)
{
    task_system_ev_t event;

    if (event_task_system_queue.count == 0U)
    {
        return EV_SYS_NONE;
    }

    event = event_task_system_queue.queue[event_task_system_queue.tail];

    event_task_system_queue.tail++;

    if (event_task_system_queue.tail >= TASK_SYSTEM_QUEUE_LENGTH)
    {
        event_task_system_queue.tail = 0U;
    }

    event_task_system_queue.count--;

    return event;
}


/* ---------------------------------------------------------
 * Consultar si existen eventos pendientes
 * --------------------------------------------------------- */

bool any_event_task_system(void)
{
    return (event_task_system_queue.count > 0U);
}


/* ---------------------------------------------------------
 * Inicialización de task_system
 * --------------------------------------------------------- */

void task_system_init(void)
{
    init_event_task_system();

    task_system_dta.state = TASK_SYSTEM_STATE_MENU;
    task_system_dta.game_tick = 0U;
    task_system_dta.game_period = TASK_SYSTEM_GAME_PERIOD_MS;
    task_system_dta.sound_enabled = true;

    game_seed = TASK_SYSTEM_INITIAL_SEED;

    /* Recuperar configuración y estadísticas */
    task_system_load_persistent_data();

    /* Inicializar el juego */
    GAME_Init(&game, game_seed);
}


/* ---------------------------------------------------------
 * Actualización periódica
 *
 * Esta función debe ejecutarse cada 1 ms.
 * --------------------------------------------------------- */

void task_system_update(void)
{
    /* Procesar eventos pendientes */
    task_system_process_events();

    /* Actualizar el juego únicamente durante PLAYING */
    if (task_system_dta.state == TASK_SYSTEM_STATE_PLAYING)
    {
        task_system_game_update();
    }
    task_system_storage_update();
}


/* ---------------------------------------------------------
 * Procesamiento de eventos
 * --------------------------------------------------------- */

static void task_system_process_events(void)
{
    task_system_ev_t event;
    uint32_t processed_events = 0U;

    while ((any_event_task_system()) &&
           (processed_events < TASK_SYSTEM_MAX_EVENTS_PER_UPDATE))
    {
        event = get_event_task_system();

        if (event != EV_SYS_NONE)
        {
            task_system_statechart(event);
        }

        processed_events++;
    }
}

static void task_system_toggle_sound(void)
{
    task_system_dta.sound_enabled =
        !task_system_dta.sound_enabled;

    persistent_data.settings.sound_enabled =
        task_system_dta.sound_enabled;

    storage_update_pending = true;
}
/* ---------------------------------------------------------
 * Máquina de estados principal
 * --------------------------------------------------------- */

static void task_system_statechart(task_system_ev_t event)
{
    switch (task_system_dta.state)
    {
        /* -----------------------------------------------
         * MENU
         * ----------------------------------------------- */

        case TASK_SYSTEM_STATE_MENU:

            if (event == EV_SYS_PAUSE_PRESSED)
            {
                task_system_start_game();
            }
            else if (event == EV_SYS_SOUND_PRESSED)
            {
            	task_system_toggle_sound();
            }

            break;


        /* -----------------------------------------------
         * PLAYING
         * ----------------------------------------------- */

        case TASK_SYSTEM_STATE_PLAYING:

            if (event == EV_SYS_PAUSE_PRESSED)
            {
                task_system_dta.state = TASK_SYSTEM_STATE_PAUSED;
                task_system_dta.game_tick = 0U;
            }
            else if (event == EV_SYS_SOUND_PRESSED)
            {
            	task_system_toggle_sound();
            }
            else
            {
                task_system_process_joystick(event);
            }

            break;


        /* -----------------------------------------------
         * PAUSED
         * ----------------------------------------------- */

        case TASK_SYSTEM_STATE_PAUSED:

            if (event == EV_SYS_PAUSE_PRESSED)
            {
                task_system_dta.state = TASK_SYSTEM_STATE_PLAYING;
                task_system_dta.game_tick = 0U;
            }
            else if (event == EV_SYS_SOUND_PRESSED)
            {
            	task_system_toggle_sound();
            }

            break;


        /* -----------------------------------------------
         * GAME OVER
         * ----------------------------------------------- */

        case TASK_SYSTEM_STATE_GAME_OVER:

            if (event == EV_SYS_PAUSE_PRESSED)
            {
                task_system_start_game();
            }
            else if (event == EV_SYS_SOUND_PRESSED)
            {
            	task_system_toggle_sound();
            }

            break;


        /* -----------------------------------------------
         * SETUP
         * ----------------------------------------------- */

        case TASK_SYSTEM_STATE_SETUP:

            /*
             * Estado reservado para configuración.
             * Se implementará posteriormente.
             */

            break;


        default:

            task_system_dta.state = TASK_SYSTEM_STATE_MENU;
            task_system_dta.game_tick = 0U;

            break;
    }
}


/* ---------------------------------------------------------
 * Procesamiento de dirección del joystick
 * --------------------------------------------------------- */

static void task_system_process_joystick(task_system_ev_t event)
{
    switch (event)
    {
        case EV_SYS_JOYSTICK_UP:

            GAME_SetDirection(&game, GAME_DIR_UP);

            break;


        case EV_SYS_JOYSTICK_DOWN:

            GAME_SetDirection(&game, GAME_DIR_DOWN);

            break;


        case EV_SYS_JOYSTICK_LEFT:

            GAME_SetDirection(&game, GAME_DIR_LEFT);

            break;


        case EV_SYS_JOYSTICK_RIGHT:

            GAME_SetDirection(&game, GAME_DIR_RIGHT);

            break;


        default:

            break;
    }
}


/* ---------------------------------------------------------
 * Inicializar una nueva partida
 * --------------------------------------------------------- */

static void task_system_start_game(void)
{
    game_seed += 0x9E3779B9U;

    GAME_Init(&game, game_seed);

    GAME_Start(&game);

    task_system_dta.game_tick = 0U;

    task_system_dta.state = TASK_SYSTEM_STATE_PLAYING;
}


/* ---------------------------------------------------------
 * Actualización periódica del juego
 * --------------------------------------------------------- */

static void task_system_game_update(void)
{
    GameResult result;

    /*
     * Evitar una división temporal inválida
     * si el período todavía no fue configurado.
     */
    if (task_system_dta.game_period == 0U)
    {
        return;
    }

    task_system_dta.game_tick++;

    if (task_system_dta.game_tick < task_system_dta.game_period)
    {
        return;
    }

    task_system_dta.game_tick = 0U;

    result = GAME_Tick(&game);

    switch (result)
    {
        case GAME_RESULT_MOVED:

            /* Movimiento normal */
            break;


        case GAME_RESULT_ATE:

            /*
             * GAME_Tick ya actualizó el puntaje
             * y generó una nueva posición para la comida.
             */
            break;


        case GAME_RESULT_COLLISION:
            task_system_update_records();

            task_system_dta.state = TASK_SYSTEM_STATE_GAME_OVER;

            break;

        case GAME_RESULT_WON:
        	  task_system_update_records();

        	  task_system_dta.state = TASK_SYSTEM_STATE_GAME_OVER;

        	  break;

        default:

            break;
    }
}


/* ---------------------------------------------------------
 * Consultas públicas
 * --------------------------------------------------------- */

task_system_st_t task_system_get_state(void)
{
    return task_system_dta.state;
}


const GameData *task_system_get_game_data(void)
{
    return &game;
}


bool task_system_is_sound_enabled(void)
{
    return task_system_dta.sound_enabled;
}

static void task_system_set_default_data(void)
{
    persistent_data.settings.difficulty = 1U;
    persistent_data.settings.speed_ms = TASK_SYSTEM_GAME_PERIOD_MS;
    persistent_data.settings.sound_enabled = true;

    persistent_data.records.high_score = 0U;
    persistent_data.records.last_score = 0U;
    persistent_data.records.games_played = 0U;
}

static void task_system_load_persistent_data(void)
{
    eeprom_available = false;
    storage_update_pending = false;
    storage_write_in_progress = false;

    /* Comprobar si la EEPROM responde */
    if (EEPROM_Init() != HAL_OK)
    {
        task_system_set_default_data();
        return;
    }

    eeprom_available = true;

    /* Intentar recuperar los datos almacenados */
    if (EEPROM_LoadGameData(&persistent_data) != HAL_OK)
    {
        task_system_set_default_data();

        /* Será necesario guardar los valores iniciales */
        storage_update_pending = true;
        return;
    }

    /* Aplicar configuración recuperada */
    task_system_dta.game_period =
        persistent_data.settings.speed_ms;

    task_system_dta.sound_enabled =
        persistent_data.settings.sound_enabled;
}

static void task_system_update_records(void)
{
    uint16_t current_score;

    current_score = game.score;

    /* Actualizar último puntaje */
    persistent_data.records.last_score = current_score;

    /* Comprobar si se obtuvo un nuevo récord */
    if (current_score > persistent_data.records.high_score)
    {
        persistent_data.records.high_score = current_score;
    }

    /* Incrementar partidas finalizadas */
    if (persistent_data.records.games_played < UINT32_MAX)
    {
        persistent_data.records.games_played++;
    }

    /* Marcar datos pendientes de almacenamiento */
    storage_update_pending = true;
}
