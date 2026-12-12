#include "main.h"
#include "eeprom.h"
#include <stddef.h>
#include "game_types.h"
/* ============================================================
 * FORMATO DE DATOS PERSISTENTES
 * ============================================================ */

#define EEPROM_GAME_ADDRESS       0x0000U

#define EEPROM_GAME_MAGIC         0x534E414BU
#define EEPROM_GAME_VERSION       1U

#define EEPROM_GAME_DATA_SIZE     19U

#define EEPROM_MIN_DIFFICULTY     1U
#define EEPROM_MAX_DIFFICULTY     5U

#define EEPROM_MIN_SPEED          50U
#define EEPROM_MAX_SPEED          2000U

#define EEPROM_I2C_TIMEOUT       10U
#define EEPROM_READY_TIMEOUT     5U

#define EEPROM_WRITE_CYCLE_MS    6U

typedef enum
{
    EEPROM_ASYNC_IDLE = 0,
    EEPROM_ASYNC_START_PAGE,
    EEPROM_ASYNC_WAIT_TX,
    EEPROM_ASYNC_WAIT_WRITE

} eeprom_async_state_t;

/* ============================================================
 * DATOS EXTERNOS
 * ============================================================ */

extern I2C_HandleTypeDef hi2c1;

/* ============================================================
 * FUNCIONES INTERNAS
 * ============================================================ */

/*
 * Verifica que la direccion y el tamano solicitados
 * pertenezcan al rango de memoria disponible.
 */
static bool EEPROM_CheckRange(uint16_t address,
                              uint16_t size)
{
    if (size == 0U)
    {
        return false;
    }

    if ((uint32_t)address + (uint32_t)size >
        EEPROM_SIZE_BYTES)
    {
        return false;
    }

    return true;
}


/*
 * Espera la disponibilidad del dispositivo despues
 * de una escritura interna.
 */
static HAL_StatusTypeDef EEPROM_WaitReady(void)
{
    return HAL_I2C_IsDeviceReady(&hi2c1,
                                 EEPROM_I2C_ADDRESS,
                                 1U,
                                 EEPROM_READY_TIMEOUT);
}

/* Estado de escritura asíncrona */
static volatile eeprom_async_state_t eeprom_async_state = EEPROM_ASYNC_IDLE;

static volatile bool eeprom_async_busy = false;

static volatile bool eeprom_async_tx_complete = false;
static volatile bool eeprom_async_error = false;

static HAL_StatusTypeDef eeprom_async_status = HAL_OK;

/* Buffer permanente para la transferencia I2C */
static uint8_t eeprom_async_buffer[EEPROM_GAME_DATA_SIZE];

/* Control de transferencia */
static uint16_t eeprom_async_address;
static uint16_t eeprom_async_offset;
static uint16_t eeprom_async_remaining;
static uint16_t eeprom_async_chunk;

static uint32_t eeprom_async_write_tick;


/* ============================================================
 * FUNCIONES AUXILIARES DE SERIALIZACION
 * ============================================================ */

static void EEPROM_PutUint16(uint8_t *buffer,
                             uint16_t value)
{
    buffer[0] = (uint8_t)(value & 0xFFU);
    buffer[1] = (uint8_t)(value >> 8U);
}


static uint16_t EEPROM_GetUint16(const uint8_t *buffer)
{
    return (uint16_t)buffer[0] |
           ((uint16_t)buffer[1] << 8U);
}


static void EEPROM_PutUint32(uint8_t *buffer,
                             uint32_t value)
{
    buffer[0] = (uint8_t)(value & 0xFFU);
    buffer[1] = (uint8_t)((value >> 8U) & 0xFFU);
    buffer[2] = (uint8_t)((value >> 16U) & 0xFFU);
    buffer[3] = (uint8_t)((value >> 24U) & 0xFFU);
}


static uint32_t EEPROM_GetUint32(const uint8_t *buffer)
{
    return (uint32_t)buffer[0] |
           ((uint32_t)buffer[1] << 8U) |
           ((uint32_t)buffer[2] << 16U) |
           ((uint32_t)buffer[3] << 24U);
}


/*
 * CRC-16/CCITT-FALSE:
 * polinomio 0x1021, valor inicial 0xFFFF.
 */
static uint16_t EEPROM_CalculateCRC(const uint8_t *data,
                                    uint16_t size)
{
    uint16_t crc = 0xFFFFU;
    uint8_t bit;

    for (uint16_t i = 0U; i < size; i++)
    {
        crc ^= (uint16_t)data[i] << 8U;

        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = (uint16_t)((crc << 1U) ^ 0x1021U);
            }
            else
            {
                crc <<= 1U;
            }
        }
    }

    return crc;
}


static bool EEPROM_ValidateGameData(
    const eeprom_game_data_t *game_data)
{
    if (game_data == NULL)
    {
        return false;
    }

    if ((game_data->settings.difficulty < EEPROM_MIN_DIFFICULTY) ||
        (game_data->settings.difficulty > EEPROM_MAX_DIFFICULTY))
    {
        return false;
    }

    if ((game_data->settings.speed_ms < EEPROM_MIN_SPEED) ||
        (game_data->settings.speed_ms > EEPROM_MAX_SPEED))
    {
        return false;
    }

    return true;
}

static void EEPROM_SerializeGameData(
    const eeprom_game_data_t *game_data,
    uint8_t *buffer)
{
    uint16_t crc;

    /* Identificador */
    EEPROM_PutUint32(&buffer[0], EEPROM_GAME_MAGIC);

    /* Version */
    buffer[4] = EEPROM_GAME_VERSION;

    /* Configuracion */
    buffer[5] = game_data->settings.difficulty;

    EEPROM_PutUint16(
        &buffer[6],
        game_data->settings.speed_ms
    );

    buffer[8] =
        game_data->settings.sound_enabled ? 1U : 0U;

    /* Estadisticas */
    EEPROM_PutUint16(
        &buffer[9],
        game_data->records.high_score
    );

    EEPROM_PutUint16(
        &buffer[11],
        game_data->records.last_score
    );

    EEPROM_PutUint32(
        &buffer[13],
        game_data->records.games_played
    );

    /* CRC */
    crc = EEPROM_CalculateCRC(buffer, 17U);

    EEPROM_PutUint16(&buffer[17], crc);
}
/* ============================================================
 * FUNCIONES PUBLICAS
 * ============================================================ */

/*
 * Inicializacion:
 * comprueba que la EEPROM responda en el bus I2C.
 */
HAL_StatusTypeDef EEPROM_Init(void)
{
    HAL_StatusTypeDef status;

    if (eeprom_async_busy)
    {
        return HAL_BUSY;
    }

    status = EEPROM_WaitReady();

    /*
     * Si el periférico I2C1 del STM32F103 quedó con el flag BUSY retenido
     * tras un reset en caliente, reiniciar el periférico una vez y reintentar.
     */
    if (status == HAL_BUSY)
    {
        (void)HAL_I2C_DeInit(&hi2c1);
        if (HAL_I2C_Init(&hi2c1) == HAL_OK)
        {
            status = EEPROM_WaitReady();
        }
    }

    if (status == HAL_OK)
    {
        eeprom_async_state = EEPROM_ASYNC_IDLE;

        eeprom_async_tx_complete = false;
        eeprom_async_error = false;

        eeprom_async_status = HAL_OK;
    }

    return status;
}

/*
 * Consulta si la EEPROM responde en el bus.
 */
bool EEPROM_IsReady(void)
{
	if (eeprom_async_busy){
	        return false;
	}

    return (EEPROM_WaitReady() == HAL_OK);
}


/*
 * Lectura de uno o varios bytes.
 *
 * La lectura puede atravesar paginas porque la limitacion
 * de pagina afecta a las escrituras, no a las lecturas.
 */
HAL_StatusTypeDef EEPROM_Read(uint16_t address,
                              uint8_t *data,
                              uint16_t size)
{
    HAL_StatusTypeDef status;
    if (eeprom_async_busy)
    {
        return HAL_BUSY;
    }

    if (data == NULL)
    {
        return HAL_ERROR;
    }

    if (!EEPROM_CheckRange(address, size))
    {
        return HAL_ERROR;
    }

    status = EEPROM_WaitReady();

    if (status != HAL_OK)
    {
        return status;
    }

    status = HAL_I2C_Mem_Read(&hi2c1,
                              EEPROM_I2C_ADDRESS,
                              address,
                              I2C_MEMADD_SIZE_16BIT,
                              data,
                              size,
                              EEPROM_I2C_TIMEOUT);

    return status;
}


/*
 * Escritura de uno o varios bytes.
 *
 * La escritura se divide automaticamente para no
 * atravesar los limites de pagina de 64 bytes.
 */
HAL_StatusTypeDef EEPROM_Write(uint16_t address,
                               const uint8_t *data,
                               uint16_t size)
{
    HAL_StatusTypeDef status;

    uint16_t bytes_to_write;
    uint16_t page_remaining;
    uint16_t remaining;

    if (eeprom_async_busy)
    {
        return HAL_BUSY;
    }

    if (data == NULL)
    {
        return HAL_ERROR;
    }

    if (!EEPROM_CheckRange(address, size))
    {
        return HAL_ERROR;
    }

    remaining = size;

    while (remaining > 0U)
    {
        /*
         * Bytes restantes hasta el final de la pagina.
         */
        page_remaining = EEPROM_PAGE_SIZE -
                         (address % EEPROM_PAGE_SIZE);

        bytes_to_write = (remaining < page_remaining) ?
                         remaining : page_remaining;

        /*
         * Esperar a que termine la escritura anterior.
         */
        status = EEPROM_WaitReady();

        if (status != HAL_OK)
        {
            return status;
        }

        /*
         * Escritura de la pagina o fragmento actual.
         */
        status = HAL_I2C_Mem_Write(&hi2c1,
                                   EEPROM_I2C_ADDRESS,
                                   address,
                                   I2C_MEMADD_SIZE_16BIT,
                                   (uint8_t *)data,
                                   bytes_to_write,
                                   EEPROM_I2C_TIMEOUT);

        if (status != HAL_OK)
        {
            return status;
        }

        /*
         * Avanzar al siguiente fragmento.
         */
        address += bytes_to_write;
        data += bytes_to_write;
        remaining -= bytes_to_write;
    }

    /*
     * Esperar a que finalice la ultima escritura interna.
     */
    status = EEPROM_WaitReady();

    return status;
}

/* ============================================================
 * GUARDAR DATOS DEL JUEGO
 * ============================================================ */

HAL_StatusTypeDef EEPROM_SaveGameData(
    const eeprom_game_data_t *game_data)
{
    uint8_t buffer[EEPROM_GAME_DATA_SIZE];

    if (!EEPROM_ValidateGameData(game_data))
    {
        return HAL_ERROR;
    }

    EEPROM_SerializeGameData(game_data, buffer);

    return EEPROM_Write(
        EEPROM_GAME_ADDRESS,
        buffer,
        EEPROM_GAME_DATA_SIZE
    );
}

/* ============================================================
 * RECUPERAR DATOS DEL JUEGO
 * ============================================================ */

HAL_StatusTypeDef EEPROM_LoadGameData(
    eeprom_game_data_t *game_data)
{
    uint8_t buffer[EEPROM_GAME_DATA_SIZE];

    uint32_t magic;
    uint16_t stored_crc;
    uint16_t calculated_crc;

    HAL_StatusTypeDef status;

    if (game_data == NULL)
    {
        return HAL_ERROR;
    }

    status = EEPROM_Read(EEPROM_GAME_ADDRESS,
                         buffer,
                         EEPROM_GAME_DATA_SIZE);

    if (status != HAL_OK)
    {
        return status;
    }

    /* Comprobar identificador */
    magic = EEPROM_GetUint32(&buffer[0]);

    if (magic != EEPROM_GAME_MAGIC)
    {
        return HAL_ERROR;
    }

    /* Comprobar version */
    if (buffer[4] != EEPROM_GAME_VERSION)
    {
        return HAL_ERROR;
    }

    /* Comprobar CRC */
    stored_crc = EEPROM_GetUint16(&buffer[17]);

    calculated_crc = EEPROM_CalculateCRC(buffer, 17U);

    if (stored_crc != calculated_crc)
    {
        return HAL_ERROR;
    }

    /* Recuperar configuracion */
    game_data->settings.difficulty = buffer[5];

    game_data->settings.speed_ms =
        EEPROM_GetUint16(&buffer[6]);

    if (buffer[8] > 1U)
    {
        return HAL_ERROR;
    }

    game_data->settings.sound_enabled =
        (buffer[8] != 0U);

    /* Recuperar estadisticas */
    game_data->records.high_score =
        EEPROM_GetUint16(&buffer[9]);

    game_data->records.last_score =
        EEPROM_GetUint16(&buffer[11]);

    game_data->records.games_played =
        EEPROM_GetUint32(&buffer[13]);

    if (!EEPROM_ValidateGameData(game_data))
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

HAL_StatusTypeDef EEPROM_SaveGameDataAsync(
    const eeprom_game_data_t *game_data)
{
    if (!EEPROM_ValidateGameData(game_data))
    {
        return HAL_ERROR;
    }

    if (eeprom_async_busy)
    {
        return HAL_BUSY;
    }

    /* Copiar y serializar los datos al buffer permanente */
    EEPROM_SerializeGameData(
        game_data,
        eeprom_async_buffer
    );

    /* Inicializar la transferencia */
    eeprom_async_address = EEPROM_GAME_ADDRESS;
    eeprom_async_offset = 0U;
    eeprom_async_remaining = EEPROM_GAME_DATA_SIZE;
    eeprom_async_chunk = 0U;

    eeprom_async_tx_complete = false;
    eeprom_async_error = false;

    eeprom_async_status = HAL_BUSY;

    eeprom_async_busy = true;
    eeprom_async_state = EEPROM_ASYNC_START_PAGE;

    return HAL_OK;
}

void EEPROM_Task(void)
{
    HAL_StatusTypeDef status;
    uint16_t page_remaining;

    if (!eeprom_async_busy)
    {
        return;
    }

    switch (eeprom_async_state)
    {
    case EEPROM_ASYNC_START_PAGE:

        /* Calcular espacio restante de la pagina */
        page_remaining =
            EEPROM_PAGE_SIZE -
            (eeprom_async_address % EEPROM_PAGE_SIZE);

        /* Calcular cantidad de bytes de esta escritura */
        eeprom_async_chunk =
            (eeprom_async_remaining < page_remaining) ?
            eeprom_async_remaining : page_remaining;

        eeprom_async_tx_complete = false;
        eeprom_async_error = false;

        /*
         * Preparar el estado antes de iniciar I2C.
         * La interrupcion puede ejecutarse durante la transferencia.
         */
        eeprom_async_state = EEPROM_ASYNC_WAIT_TX;

        status = HAL_I2C_Mem_Write_IT(
            &hi2c1,
            EEPROM_I2C_ADDRESS,
            eeprom_async_address,
            I2C_MEMADD_SIZE_16BIT,
            &eeprom_async_buffer[eeprom_async_offset],
            eeprom_async_chunk
        );

        if (status != HAL_OK)
        {
            if (status == HAL_BUSY)
            {
                /* Reintentar en la siguiente actualizacion */
                eeprom_async_state = EEPROM_ASYNC_START_PAGE;
            }
            else
            {
                eeprom_async_status = status;
                eeprom_async_busy = false;
                eeprom_async_state = EEPROM_ASYNC_IDLE;
            }
        }

        break;


        case EEPROM_ASYNC_WAIT_TX:

            if (eeprom_async_error)
            {
                eeprom_async_status = HAL_ERROR;
                eeprom_async_busy = false;
                eeprom_async_state = EEPROM_ASYNC_IDLE;
            }
            else if (eeprom_async_tx_complete)
            {
                /* Comienza el ciclo interno de escritura */
                eeprom_async_write_tick = HAL_GetTick();

                eeprom_async_state = EEPROM_ASYNC_WAIT_WRITE;
            }

            break;


        case EEPROM_ASYNC_WAIT_WRITE:

            /*
             * Esperar sin bloquear el procesador.
             * Se utiliza un margen sobre los 5 ms maximos.
             */
            if ((uint32_t)(HAL_GetTick() -
                           eeprom_async_write_tick) >=
                EEPROM_WRITE_CYCLE_MS)
            {
                /* Actualizar posicion */
                eeprom_async_address += eeprom_async_chunk;
                eeprom_async_offset += eeprom_async_chunk;
                eeprom_async_remaining -= eeprom_async_chunk;

                if (eeprom_async_remaining > 0U)
                {
                    /* Quedan datos por escribir */
                    eeprom_async_state = EEPROM_ASYNC_START_PAGE;
                }
                else
                {
                    /* Escritura completada */
                    eeprom_async_status = HAL_OK;
                    eeprom_async_busy = false;
                    eeprom_async_state = EEPROM_ASYNC_IDLE;
                }
            }

            break;


        case EEPROM_ASYNC_IDLE:
        default:

            eeprom_async_status = HAL_ERROR;
            eeprom_async_busy = false;
            eeprom_async_state = EEPROM_ASYNC_IDLE;

            break;
    }
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if ((hi2c == &hi2c1) &&
        eeprom_async_busy &&
        (eeprom_async_state == EEPROM_ASYNC_WAIT_TX))
    {
        eeprom_async_tx_complete = true;
    }
}


void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if ((hi2c == &hi2c1) &&
        eeprom_async_busy &&
        (eeprom_async_state == EEPROM_ASYNC_WAIT_TX))
    {
        eeprom_async_error = true;
    }
}

bool EEPROM_IsBusy(void)
{
    return eeprom_async_busy;
}


HAL_StatusTypeDef EEPROM_GetAsyncStatus(void)
{
    return eeprom_async_status;
}
