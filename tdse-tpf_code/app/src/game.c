
#include "game.h"
#include <stddef.h>

/* Longitud inicial de la serpiente */
#define GAME_INITIAL_LENGTH    3U

/* Semilla por defecto del generador pseudoaleatorio */
#define GAME_DEFAULT_SEED      0xA341316CU

/* ---------------------------------------------------------
 * Funciones privadas
 * --------------------------------------------------------- */

static uint32_t GAME_Random(GameData *game);

static bool GAME_IsOppositeDirection(GameDirection current,
                                     GameDirection requested);

static bool GAME_IsInsideBoard(int16_t row, int16_t col);

static bool GAME_IsSnakePosition(const GameData *game,
                                 uint8_t row,
                                 uint8_t col,
                                 uint16_t segments_to_check);

static bool GAME_GenerateFood(GameData *game);


/* ---------------------------------------------------------
 * Inicialización
 * --------------------------------------------------------- */

void GAME_Init(GameData *game, uint32_t seed)
{
    if (game == NULL)
    {
        return;
    }

    game->length = GAME_INITIAL_LENGTH;
    game->score = 0U;

    game->direction = GAME_DIR_RIGHT;
    game->status = GAME_STATUS_READY;

    game->random_seed = (seed == 0U) ?
                        GAME_DEFAULT_SEED : seed;

    /* Ubicación inicial: centro del tablero */
    game->snake[0].row = 4U;
    game->snake[0].col = 8U;

    game->snake[1].row = 4U;
    game->snake[1].col = 7U;

    game->snake[2].row = 4U;
    game->snake[2].col = 6U;

    GAME_GenerateFood(game);
}


/* ---------------------------------------------------------
 * Inicio de partida
 * --------------------------------------------------------- */

void GAME_Start(GameData *game)
{
    if (game == NULL)
    {
        return;
    }

    if (game->status == GAME_STATUS_READY)
    {
        game->status = GAME_STATUS_RUNNING;
    }
}


/* ---------------------------------------------------------
 * Cambio de dirección
 * --------------------------------------------------------- */

bool GAME_IsOppositeDirection(GameDirection current,
                              GameDirection requested)
{
    if ((current == GAME_DIR_UP &&
         requested == GAME_DIR_DOWN) ||
        (current == GAME_DIR_DOWN &&
         requested == GAME_DIR_UP) ||
        (current == GAME_DIR_LEFT &&
         requested == GAME_DIR_RIGHT) ||
        (current == GAME_DIR_RIGHT &&
         requested == GAME_DIR_LEFT))
    {
        return true;
    }

    return false;
}


bool GAME_SetDirection(GameData *game, GameDirection direction)
{
    if (game == NULL)
    {
        return false;
    }

    if (game->status != GAME_STATUS_RUNNING)
    {
        return false;
    }

    if (direction > GAME_DIR_RIGHT)
    {
        return false;
    }

    if (GAME_IsOppositeDirection(game->direction, direction))
    {
        return false;
    }

    game->direction = direction;

    return true;
}


/* ---------------------------------------------------------
 * Generador pseudoaleatorio Xorshift32
 * --------------------------------------------------------- */

static uint32_t GAME_Random(GameData *game)
{
    uint32_t value = game->random_seed;

    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;

    game->random_seed = value;

    return value;
}


/* ---------------------------------------------------------
 * Verificación de límites
 * --------------------------------------------------------- */

static bool GAME_IsInsideBoard(int16_t row, int16_t col)
{
    return ((row >= 0) &&
            (row < (int16_t)GAME_ROWS) &&
            (col >= 0) &&
            (col < (int16_t)GAME_COLS));
}


/* ---------------------------------------------------------
 * Verificación de posición de la serpiente
 * --------------------------------------------------------- */

static bool GAME_IsSnakePosition(const GameData *game,
                                 uint8_t row,
                                 uint8_t col,
                                 uint16_t segments_to_check)
{
    uint16_t i;

    for (i = 0U; i < segments_to_check; i++)
    {
        if ((game->snake[i].row == row) &&
            (game->snake[i].col == col))
        {
            return true;
        }
    }

    return false;
}


/* ---------------------------------------------------------
 * Generación de comida
 * --------------------------------------------------------- */

static bool GAME_GenerateFood(GameData *game)
{
    uint16_t free_cells = 0U;
    uint16_t selected_cell;
    uint16_t index = 0U;
    uint8_t row;
    uint8_t col;

    /* Contar las celdas libres */
    for (row = 0U; row < GAME_ROWS; row++)
    {
        for (col = 0U; col < GAME_COLS; col++)
        {
            if (!GAME_IsSnakePosition(game, row, col,
                                      game->length))
            {
                free_cells++;
            }
        }
    }

    if (free_cells == 0U)
    {
        return false;
    }

    /* Seleccionar una celda libre */
    selected_cell = (uint16_t)(GAME_Random(game) % free_cells);

    for (row = 0U; row < GAME_ROWS; row++)
    {
        for (col = 0U; col < GAME_COLS; col++)
        {
            if (!GAME_IsSnakePosition(game, row, col,
                                      game->length))
            {
                if (index == selected_cell)
                {
                    game->food.row = row;
                    game->food.col = col;

                    return true;
                }

                index++;
            }
        }
    }

    return false;
}


/* ---------------------------------------------------------
 * Actualización del juego
 * --------------------------------------------------------- */

GameResult GAME_Tick(GameData *game)
{
    int16_t next_row;
    int16_t next_col;

    uint16_t i;
    bool ate_food;

    if ((game == NULL) ||
        (game->status != GAME_STATUS_RUNNING))
    {
        return GAME_RESULT_MOVED;
    }

    /* Calcular próxima posición de la cabeza */
    next_row = game->snake[0].row;
    next_col = game->snake[0].col;

    switch (game->direction)
    {
        case GAME_DIR_UP:
            next_row--;
            break;

        case GAME_DIR_DOWN:
            next_row++;
            break;

        case GAME_DIR_LEFT:
            next_col--;
            break;

        case GAME_DIR_RIGHT:
            next_col++;
            break;

        default:
            return GAME_RESULT_MOVED;
    }

    /* Comprobar colisión contra los bordes */
    if (!GAME_IsInsideBoard(next_row, next_col))
    {
        game->status = GAME_STATUS_OVER;
        return GAME_RESULT_COLLISION;
    }

    /* Comprobar si la nueva posición contiene comida */
    ate_food = ((next_row == game->food.row) &&
                (next_col == game->food.col));

    /*
     * Si no come, la cola se mueve y deja libre su posición.
     * Por eso no se comprueba el último segmento.
     */
    if (GAME_IsSnakePosition(game,
                             (uint8_t)next_row,
                             (uint8_t)next_col,
                             ate_food ? game->length :
                             (game->length - 1U)))
    {
        game->status = GAME_STATUS_OVER;
        return GAME_RESULT_COLLISION;
    }

    /* Comprobar si la serpiente ocupa todo el tablero */
    if (ate_food && (game->length >= GAME_MAX_LENGTH))
    {
        game->status = GAME_STATUS_WON;
        return GAME_RESULT_WON;
    }

    /* Desplazar el cuerpo */
    if (ate_food)
    {
        for (i = game->length; i > 0U; i--)
        {
            game->snake[i] = game->snake[i - 1U];
        }

        game->length++;
        game->score++;

    }
    else
    {
        for (i = game->length - 1U; i > 0U; i--)
        {
            game->snake[i] = game->snake[i - 1U];
        }
    }

    /* Actualizar cabeza */
    game->snake[0].row = (uint8_t)next_row;
    game->snake[0].col = (uint8_t)next_col;

    /* Generar nueva comida */
    if (ate_food)
    {
        if (!GAME_GenerateFood(game))
        {
            game->status = GAME_STATUS_WON;
            return GAME_RESULT_WON;
        }

        return GAME_RESULT_ATE;
    }

    return GAME_RESULT_MOVED;
}


/* ---------------------------------------------------------
 * Consulta del tablero
 * --------------------------------------------------------- */

GameCell GAME_GetCell(const GameData *game,
                      uint8_t row,
                      uint8_t col)
{
    if ((game == NULL) ||
        (row >= GAME_ROWS) ||
        (col >= GAME_COLS))
    {
        return GAME_CELL_EMPTY;
    }

    if ((game->food.row == row) &&
        (game->food.col == col) &&
        (game->status != GAME_STATUS_WON))
    {
        return GAME_CELL_FOOD;
    }

    if (GAME_IsSnakePosition(game, row, col, game->length))
    {
        return GAME_CELL_SNAKE;
    }

    return GAME_CELL_EMPTY;
}

