    #include "matrix.h"
    #include "main.h"

    /*==========================================================
     * CONFIGURACION
     *==========================================================*/

    #define MATRIX_SPI_TIMEOUT       10U
    #define MATRIX_DEFAULT_BRIGHTNESS 8U

    /* Registros internos del MAX7219 */
    #define MAX7219_REG_NOOP          0x00
    #define MAX7219_REG_DECODE_MODE   0x09
    #define MAX7219_REG_INTENSITY     0x0A
    #define MAX7219_REG_SCAN_LIMIT    0x0B
    #define MAX7219_REG_SHUTDOWN      0x0C
    #define MAX7219_REG_DISPLAY_TEST  0x0F

    #define MAX7219_REG_DIGIT0        0x01

    /*==========================================================
     * VARIABLES PRIVADAS
     *==========================================================*/

    /* Manejador SPI generado por STM32CubeIDE */
    extern SPI_HandleTypeDef hspi1;

    /* Buffer logico del tablero */
    static uint8_t matrix_buffer[MATRIX_ROWS][MATRIX_COLS];

    /*==========================================================
     * FUNCIONES PRIVADAS
     *==========================================================*/

    /*
     * Transmite dos palabras de 16 bits a los MAX7219.
     *
     * La primera palabra llega al dispositivo mas alejado.
     * La segunda palabra llega al dispositivo mas cercano.
     */
    static HAL_StatusTypeDef MATRIX_Transmit(uint8_t far_reg,
                                             uint8_t far_data,
                                             uint8_t near_reg,
                                             uint8_t near_data)
    {
        uint8_t tx_data[4];

        tx_data[0] = far_reg;
        tx_data[1] = far_data;
        tx_data[2] = near_reg;
        tx_data[3] = near_data;

        HAL_GPIO_WritePin(selection_sc_GPIO_Port,
                          selection_sc_Pin,
                          GPIO_PIN_RESET);

        HAL_StatusTypeDef status =
            HAL_SPI_Transmit(&hspi1,
                             tx_data,
                             4,
                             MATRIX_SPI_TIMEOUT);

        HAL_GPIO_WritePin(selection_sc_GPIO_Port,
                          selection_sc_Pin,
                          GPIO_PIN_SET);

        return status;
    }


    /*
     * Envia el mismo comando a ambos MAX7219.
     */
    static void MATRIX_SendCommand(uint8_t reg, uint8_t data)
    {
        MATRIX_Transmit(reg, data, reg, data);
    }


    /*
     * Inicializa un registro comun a ambos controladores.
     */
    static void MATRIX_ConfigureDevices(void)
    {
        MATRIX_SendCommand(MAX7219_REG_SHUTDOWN, 0x00);

        MATRIX_SendCommand(MAX7219_REG_DISPLAY_TEST, 0x00);

        MATRIX_SendCommand(MAX7219_REG_DECODE_MODE, 0x00);

        MATRIX_SendCommand(MAX7219_REG_SCAN_LIMIT, 0x07);

        MATRIX_SendCommand(MAX7219_REG_INTENSITY,
                           MATRIX_DEFAULT_BRIGHTNESS);

        MATRIX_SendCommand(MAX7219_REG_SHUTDOWN, 0x01);
    }


    /*
     * Limpia los ocho registros de filas de ambos MAX7219.
     */
    static void MATRIX_ClearDevices(void)
    {
        uint8_t row;

        for (row = 0; row < MATRIX_ROWS; row++)
        {
            MATRIX_SendCommand(MAX7219_REG_DIGIT0 + row, 0x00);
        }
    }


    /*==========================================================
     * FUNCIONES PUBLICAS
     *==========================================================*/

    /*
     * Inicializa los dos controladores MAX7219.
     */
    void MATRIX_Init(void)
    {
        uint8_t row;
        uint8_t col;

        /* Inicializar buffer logico */
        for (row = 0U; row < MATRIX_ROWS; row++)
        {
            for (col = 0U; col < MATRIX_COLS; col++)
            {
                matrix_buffer[row][col] = 0U;
            }
        }

        /* Configurar ambos MAX7219 */
        MATRIX_ConfigureDevices();

        /* Limpiar registros fisicos */
        MATRIX_ClearDevices();
    }

    /*
     * Limpia el buffer logico y la matriz fisica.
     */
    void MATRIX_Clear(void)
    {
        uint8_t row;
        uint8_t col;

        for (row = 0U; row < MATRIX_ROWS; row++)
        {
            for (col = 0U; col < MATRIX_COLS; col++)
            {
                matrix_buffer[row][col] = 0U;
            }
        }

        MATRIX_ClearDevices();
    }

    /*
     * Modifica el estado de un pixel.
     */
    void MATRIX_SetPixel(uint8_t row,
                         uint8_t col,
                         MATRIX_LED_STATE state)
    {
        if ((row >= MATRIX_ROWS) || (col >= MATRIX_COLS))
        {
            return;
        }

        matrix_buffer[row][col] =
            (state == MATRIX_LED_ON) ? 1U : 0U;
    }

    /*
     * Consulta el estado de un pixel.
     */
    bool MATRIX_GetPixel(uint8_t row, uint8_t col)
    {
        if ((row >= MATRIX_ROWS) || (col >= MATRIX_COLS))
        {
            return false;
        }

        return (matrix_buffer[row][col] != 0U);
    }

    /*
     * Actualiza fisicamente los dos MAX7219.
     *
     * Columnas 0-7: dispositivo lejano.
     * Columnas 8-15: dispositivo cercano.
     *
     * Esta asignacion supone que el dispositivo lejano
     * representa la mitad izquierda del tablero.
     */
    void MATRIX_Update(void)
    {
        uint8_t row;
        uint8_t col;
        uint8_t far_data;
        uint8_t near_data;

        for (row = 0U; row < MATRIX_ROWS; row++)
        {
            far_data = 0U;
            near_data = 0U;

            for (col = 0U; col < 8U; col++)
            {
                if (matrix_buffer[row][col] != 0U)
                {
                    far_data |= (uint8_t)(1U << (7U - col));
                }

                if (matrix_buffer[row][col + 8U] != 0U)
                {
                    near_data |= (uint8_t)(1U << (7U - col));
                }
            }

            (void)MATRIX_Transmit(
                MAX7219_REG_DIGIT0 + row,
                far_data,
                MAX7219_REG_DIGIT0 + row,
                near_data
            );
        }
    }

    /*
     * Ajusta el brillo de ambos controladores.
     * Rango valido: 0 a 15.
     */
    void MATRIX_SetBrightness(uint8_t intensity)
    {
        if (intensity > 15U)
        {
            intensity = 15U;
        }

        MATRIX_SendCommand(MAX7219_REG_INTENSITY, intensity);
    }




