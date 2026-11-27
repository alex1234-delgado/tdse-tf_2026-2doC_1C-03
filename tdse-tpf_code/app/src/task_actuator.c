
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

#include "task_system_interface.h"
#include "matrix.h"
#include "game.h"
#include "buzzer.h"
#include "power_control.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------
 * Configuración
 * --------------------------------------------------------- */

#define TASK_ACTUATOR_MATRIX_BRIGHTNESS    3U

/* ---------------------------------------------------------
 * Configuracion del buzzer
 * --------------------------------------------------------- */

#define TASK_ACTUATOR_BUZZER_EAT_FREQ       1200U
#define TASK_ACTUATOR_BUZZER_EAT_DURATION   70U

#define TASK_ACTUATOR_BUZZER_OVER_FREQ      220U
#define TASK_ACTUATOR_BUZZER_OVER_DURATION  500U

#define TASK_ACTUATOR_BUZZER_WIN_FREQ       1800U
#define TASK_ACTUATOR_BUZZER_WIN_DURATION   250U

static bool task_actuator_buzzer_ready = false;
static uint16_t task_actuator_last_score = 0U;

/* ---------------------------------------------------------
 * Variables globales del módulo
 * --------------------------------------------------------- */

task_actuator_dta_t task_actuator_dta;


/* ---------------------------------------------------------
 * Declaración de funciones privadas
 * --------------------------------------------------------- */

static void task_actuator_statechart(task_system_st_t system_state);

static void task_actuator_display_game(const GameData *game);

static void task_actuator_display_blank(void);

static void task_actuator_update_pixel(uint8_t row,
                                       uint8_t col,
                                       uint8_t pixel);

static void task_actuator_sound_update(task_system_st_t system_state);

/* ---------------------------------------------------------
 * Configuracion del LCD
 * --------------------------------------------------------- */

static bool task_actuator_lcd_valid = false;

static task_system_st_t task_actuator_lcd_last_state;

static uint16_t task_actuator_lcd_last_score = 0U;

static void task_actuator_lcd_update(task_system_st_t system_state);

/* ---------------------------------------------------------
 * Inicialización
 * --------------------------------------------------------- */

void task_actuator_init(void)
{
	POWER_CONTROL_Init();

	POWER_CONTROL_Enable();
    uint32_t row;
    uint32_t col;

    /* Inicializar matriz MAX7219 */
    MATRIX_Init();

    MATRIX_SetBrightness(TASK_ACTUATOR_MATRIX_BRIGHTNESS);

    MATRIX_Clear();

    task_actuator_buzzer_ready = BUZZER_Init();
    task_actuator_last_score = 0U;
    /* Inicializar LCD 16x2 */
    LCD_Init();

    task_actuator_lcd_valid = false;
    task_actuator_lcd_last_score = 0U;
    task_actuator_lcd_last_state = TASK_SYSTEM_STATE_MENU;

    /* Inicializar estructura de datos */
    task_actuator_dta.state = ST_ACTUATOR_BLANK;

    task_actuator_dta.last_system_state =
        TASK_SYSTEM_STATE_MENU;

    task_actuator_dta.frame_valid = false;

    task_actuator_dta.sound_enabled =
        task_system_is_sound_enabled();

    /* La matriz se encuentra inicialmente apagada */
    for (row = 0U; row < GAME_ROWS; row++)
    {
        for (col = 0U; col < GAME_COLS; col++)
        {
            task_actuator_dta.last_frame[row][col] = 0U;
        }
    }
}


/* ---------------------------------------------------------
 * Actualización periódica
 *
 * Esta función debe ejecutarse desde el super-loop.
 * --------------------------------------------------------- */

void task_actuator_update(void)
{
    task_system_st_t system_state;

    system_state = task_system_get_state();
    task_actuator_dta.sound_enabled =
        task_system_is_sound_enabled();

    /*
     * Ejecutar la lógica de actualización según
     * el estado de la máquina principal.
     */
    task_actuator_sound_update(system_state);
    task_actuator_lcd_update(system_state);
    task_actuator_statechart(system_state);

    task_actuator_dta.last_system_state = system_state;
    if (task_actuator_buzzer_ready)
        {
            BUZZER_Task();
        }
    LCD_Task();
}


/* ---------------------------------------------------------
 * Máquina de estados de task_actuator
 * --------------------------------------------------------- */

static void task_actuator_statechart(task_system_st_t system_state)
{
    const GameData *game;

    switch (system_state)
    {
        case TASK_SYSTEM_STATE_MENU:

            task_actuator_dta.state = ST_ACTUATOR_BLANK;

            task_actuator_display_blank();

            break;


        case TASK_SYSTEM_STATE_PLAYING:

            task_actuator_dta.state = ST_ACTUATOR_DISPLAY;

            game = task_system_get_game_data();

            task_actuator_display_game(game);

            break;


        case TASK_SYSTEM_STATE_PAUSED:

            /*
             * Se mantiene el tablero visible.
             * El movimiento se encuentra detenido por task_system.
             */
            task_actuator_dta.state = ST_ACTUATOR_DISPLAY;

            game = task_system_get_game_data();

            task_actuator_display_game(game);

            break;


        case TASK_SYSTEM_STATE_GAME_OVER:

            /*
             * Se conserva la última posición de la serpiente.
             */
            task_actuator_dta.state = ST_ACTUATOR_DISPLAY;

            game = task_system_get_game_data();

            task_actuator_display_game(game);

            break;


        case TASK_SYSTEM_STATE_SETUP:

            /*
             * Por ahora se apaga la matriz durante SETUP.
             * Más adelante se puede utilizar para mostrar
             * opciones del menú de configuración.
             */
            task_actuator_dta.state = ST_ACTUATOR_BLANK;

            task_actuator_display_blank();

            break;


        default:

            task_actuator_dta.state = ST_ACTUATOR_BLANK;

            task_actuator_display_blank();

            break;
    }
}


/* ---------------------------------------------------------
 * Representación del juego en la matriz
 * --------------------------------------------------------- */

static void task_actuator_display_game(const GameData *game)
{
    uint8_t row;
    uint8_t col;

    GameCell cell;
    uint8_t pixel;

    bool frame_changed = false;

    if (game == NULL)
    {
        task_actuator_display_blank();
        return;
    }

    for (row = 0U; row < GAME_ROWS; row++)
    {
        for (col = 0U; col < GAME_COLS; col++)
        {
            cell = GAME_GetCell(game, row, col);

            /*
             * La matriz es monocromática:
             * tanto la serpiente como la comida se encienden.
             */
            if ((cell == GAME_CELL_SNAKE) ||
                (cell == GAME_CELL_FOOD))
            {
                pixel = 1U;
            }
            else
            {
                pixel = 0U;
            }

            if ((!task_actuator_dta.frame_valid) ||
                (task_actuator_dta.last_frame[row][col] != pixel))
            {
                task_actuator_update_pixel(row, col, pixel);

                task_actuator_dta.last_frame[row][col] = pixel;

                frame_changed = true;
            }
        }
    }

    /*
     * Enviar los cambios al hardware una sola vez.
     */
    if (frame_changed)
    {
        MATRIX_Update();
    }

    task_actuator_dta.frame_valid = true;
}


/* ---------------------------------------------------------
 * Apagar todos los píxeles
 * --------------------------------------------------------- */

static void task_actuator_display_blank(void)
{
    uint8_t row;
    uint8_t col;

    bool frame_changed = false;

    for (row = 0U; row < GAME_ROWS; row++)
    {
        for (col = 0U; col < GAME_COLS; col++)
        {
            if ((!task_actuator_dta.frame_valid) ||
                (task_actuator_dta.last_frame[row][col] != 0U))
            {
                task_actuator_update_pixel(row, col, 0U);

                task_actuator_dta.last_frame[row][col] = 0U;

                frame_changed = true;
            }
        }
    }

    if (frame_changed)
    {
        MATRIX_Update();
    }

    task_actuator_dta.frame_valid = true;
}


/* ---------------------------------------------------------
 * Actualización individual de un píxel
 * --------------------------------------------------------- */

static void task_actuator_update_pixel(uint8_t row,
                                       uint8_t col,
                                       uint8_t pixel)
{
    if (pixel != 0U)
    {
        MATRIX_SetPixel(row, col, MATRIX_LED_ON);
    }
    else
    {
        MATRIX_SetPixel(row, col, MATRIX_LED_OFF);
    }
}


static void task_actuator_sound_update(task_system_st_t system_state)
{
    const GameData *game;

    if (!task_actuator_buzzer_ready)
    {
        return;
    }

    game = task_system_get_game_data();

    if (game == NULL)
    {
        return;
    }

    /* El sonido esta deshabilitado */
    if (!task_actuator_dta.sound_enabled)
    {
        BUZZER_Stop();

        /* Mantener actualizada la puntuacion */
        task_actuator_last_score = game->score;

        return;
    }

    /* Detectar inicio de una nueva partida */
    if ((system_state == TASK_SYSTEM_STATE_PLAYING) &&
        (task_actuator_dta.last_system_state != TASK_SYSTEM_STATE_PLAYING))
    {
        task_actuator_last_score = game->score;
    }

    /* Detectar fruta consumida */
    if (system_state == TASK_SYSTEM_STATE_PLAYING)
    {
        if (game->score > task_actuator_last_score)
        {
            (void)BUZZER_PlayTone(
                TASK_ACTUATOR_BUZZER_EAT_FREQ,
                TASK_ACTUATOR_BUZZER_EAT_DURATION
            );
        }

        task_actuator_last_score = game->score;
    }

    /* Detectar final de partida */
    if ((system_state == TASK_SYSTEM_STATE_GAME_OVER) &&
        (task_actuator_dta.last_system_state != TASK_SYSTEM_STATE_GAME_OVER))
    {
        if (game->status == GAME_STATUS_WON)
        {
            (void)BUZZER_PlayTone(
                TASK_ACTUATOR_BUZZER_WIN_FREQ,
                TASK_ACTUATOR_BUZZER_WIN_DURATION
            );
        }
        else
        {
            (void)BUZZER_PlayTone(
                TASK_ACTUATOR_BUZZER_OVER_FREQ,
                TASK_ACTUATOR_BUZZER_OVER_DURATION
            );
        }
    }
}


static void task_actuator_lcd_update(task_system_st_t system_state)
{
    const GameData *game;

    char line0[LCD_COLUMNS + 1U];
    char line1[LCD_COLUMNS + 1U];

    uint16_t current_score = 0U;

    game = task_system_get_game_data();

    if (game != NULL)
    {
        current_score = game->score;
    }

    /*
     * Evitar actualizar el LCD si no hubo cambios.
     */
    if (task_actuator_lcd_valid)
    {
        if ((system_state == task_actuator_lcd_last_state) &&
            (current_score == task_actuator_lcd_last_score))
        {
            return;
        }
    }

    /*
     * Preparar el contenido segun el estado del sistema.
     */
    switch (system_state)
    {
        case TASK_SYSTEM_STATE_MENU:

            (void)snprintf(line0, sizeof(line0), "SNAKE");
            (void)snprintf(line1, sizeof(line1), "PULSE PAUSA");

            break;

        case TASK_SYSTEM_STATE_PLAYING:

            (void)snprintf(line0,
                           sizeof(line0),
                           "SCORE:%03u",
                           (unsigned int)current_score);

            (void)snprintf(line1,
                           sizeof(line1),
                           "ESTADO: JUGANDO");

            break;

        case TASK_SYSTEM_STATE_PAUSED:

            (void)snprintf(line0,
                           sizeof(line0),
                           "SCORE:%03u",
                           (unsigned int)current_score);

            (void)snprintf(line1,
                           sizeof(line1),
                           "ESTADO: PAUSADO");

            break;

        case TASK_SYSTEM_STATE_GAME_OVER:

            (void)snprintf(line0,
                           sizeof(line0),
                           "SCORE:%03u",
                           (unsigned int)current_score);

            (void)snprintf(line1,
                           sizeof(line1),
                           "GAME OVER");

            break;

        case TASK_SYSTEM_STATE_SETUP:

            (void)snprintf(line0, sizeof(line0), "SNAKE SETUP");
            (void)snprintf(line1, sizeof(line1), "CONFIGURACION");

            break;

        default:

            (void)snprintf(line0, sizeof(line0), "SNAKE");
            (void)snprintf(line1, sizeof(line1), "ESTADO DESCON");

            break;
    }

    /*
     * Solicitar actualizacion de ambas filas.
     * El driver LCD se encarga de transmitir
     * solamente los caracteres modificados.
     */
    LCD_SetScreen(line0, line1);

    /*
     * Guardar el ultimo contenido solicitado.
     */
    task_actuator_lcd_last_state = system_state;
    task_actuator_lcd_last_score = current_score;

    task_actuator_lcd_valid = true;
}

