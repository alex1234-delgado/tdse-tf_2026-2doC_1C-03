
#ifndef GAME_H_
#define GAME_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "game_types.h"

/* Inicialización de una nueva partida */
void GAME_Init(GameData *game, uint32_t seed);

/* Comienza la partida */
void GAME_Start(GameData *game);

/* Solicita un cambio de dirección */
bool GAME_SetDirection(GameData *game, GameDirection direction);

/* Actualiza la posición de la serpiente */
GameResult GAME_Tick(GameData *game);

/* Consulta el contenido de una celda */
GameCell GAME_GetCell(const GameData *game,
                      uint8_t row,
                      uint8_t col);

#ifdef __cplusplus
}
#endif

#endif /* GAME_H_ */

