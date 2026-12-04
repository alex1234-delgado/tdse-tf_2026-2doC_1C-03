#ifndef EEPROM_H_
#define EEPROM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* Configuracion de la EEPROM AT24C256C */

#define EEPROM_SIZE_BYTES       32768U
#define EEPROM_PAGE_SIZE        64U

#define EEPROM_I2C_ADDRESS      (0x50U << 1)

/* Inicializacion y deteccion */
HAL_StatusTypeDef EEPROM_Init(void);

/* Lectura de memoria */
HAL_StatusTypeDef EEPROM_Read(uint16_t address,
                              uint8_t *data,
                              uint16_t size);

/* Escritura de memoria */
HAL_StatusTypeDef EEPROM_Write(uint16_t address,
                               const uint8_t *data,
                               uint16_t size);

/* Comprobacion de disponibilidad */
bool EEPROM_IsReady(void);

/* ============================================================
 * DATOS PERSISTENTES DEL JUEGO
 * ============================================================ */

typedef struct
{
    uint8_t difficulty;
    uint16_t speed_ms;
    bool sound_enabled;

} game_settings_t;


typedef struct
{
    uint16_t high_score;
    uint16_t last_score;
    uint32_t games_played;

} game_records_t;


typedef struct
{
    game_settings_t settings;
    game_records_t records;

} eeprom_game_data_t;


/* ============================================================
 * ALMACENAMIENTO DE DATOS DEL JUEGO
 * ============================================================ */

HAL_StatusTypeDef EEPROM_SaveGameData(
    const eeprom_game_data_t *game_data);

HAL_StatusTypeDef EEPROM_LoadGameData(
    eeprom_game_data_t *game_data);

/* Escritura asíncrona de datos del juego */
HAL_StatusTypeDef EEPROM_SaveGameDataAsync(
    const eeprom_game_data_t *game_data);

/* Servicio periódico de la máquina de estados */
void EEPROM_Task(void);

/* Consulta del estado de escritura */
bool EEPROM_IsBusy(void);

HAL_StatusTypeDef EEPROM_GetAsyncStatus(void);

#ifdef __cplusplus
}
#endif

#endif /* EEPROM_H_ */
