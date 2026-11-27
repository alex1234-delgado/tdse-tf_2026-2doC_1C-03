
#ifndef GAME_TYPES_H_
#define GAME_TYPES_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define GAME_ROWS          8U
#define GAME_COLS          16U
#define GAME_MAX_LENGTH    (GAME_ROWS * GAME_COLS)

/* Direcciones posibles de movimiento */
typedef enum
{
    GAME_DIR_UP = 0,
    GAME_DIR_DOWN,
    GAME_DIR_LEFT,
    GAME_DIR_RIGHT
} GameDirection;

/* Estado interno de la partida */
typedef enum
{
    GAME_STATUS_READY = 0,
    GAME_STATUS_RUNNING,
    GAME_STATUS_OVER,
    GAME_STATUS_WON
} GameStatus;

/* Resultado de cada actualización del juego */
typedef enum
{
    GAME_RESULT_MOVED = 0,
    GAME_RESULT_ATE,
    GAME_RESULT_COLLISION,
    GAME_RESULT_WON
} GameResult;

/* Contenido de una celda del tablero */
typedef enum
{
    GAME_CELL_EMPTY = 0,
    GAME_CELL_SNAKE,
    GAME_CELL_FOOD
} GameCell;

/* Coordenada de una celda */
typedef struct
{
    uint8_t row;
    uint8_t col;
} GamePoint;

/* Información completa de una partida */
typedef struct
{
    GamePoint snake[GAME_MAX_LENGTH];

    uint16_t length;
    uint16_t score;

    GamePoint food;

    GameDirection direction;
    GameStatus status;

    uint32_t random_seed;

} GameData;

#ifdef __cplusplus
}
#endif

#endif /* GAME_TYPES_H_ */

