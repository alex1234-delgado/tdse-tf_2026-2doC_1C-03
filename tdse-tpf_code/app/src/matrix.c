#include "matrix.h"
#include "main.h"
#include <stddef.h>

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
     * Espera breve en microsegundos usando DWT (sin reiniciar CYCCNT)
     * para garantizar tiempos de setup/hold de CS/LOAD a traves del 74HCT125.
     */
    static void MATRIX_DelayUs(uint32_t us)
    {
        uint32_t cycles = (SystemCoreClock / 1000000U) * us;

        if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) != 0U)
        {
            uint32_t start = DWT->CYCCNT;
            while ((uint32_t)(DWT->CYCCNT - start) < cycles)
            {
            }
        }
        else
        {
            for (volatile uint32_t i = 0U; i < (cycles / 4U); i++)
            {
            }
        }
    }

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
        MATRIX_DelayUs(1U);

        HAL_StatusTypeDef status =
            HAL_SPI_Transmit(&hspi1,
                             tx_data,
                             4,
                             MATRIX_SPI_TIMEOUT);

        MATRIX_DelayUs(1U);
        HAL_GPIO_WritePin(selection_sc_GPIO_Port,
                          selection_sc_Pin,
                          GPIO_PIN_SET);
        MATRIX_DelayUs(1U);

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

    }


    /*
     * Limpia los ocho registros de filas de ambos MAX7219.
     */
    static void MATRIX_ClearDevices(void)
    {
        for (size_t row = 0; row < MATRIX_ROWS; row++)
        {
            MATRIX_SendCommand(MAX7219_REG_DIGIT0 + row, 0x00);
        }
    }


    /*==========================================================
     * FUNCIONES PUBLICAS
     *==========================================================*/

    /*
     * Coloca la linea CS/LOAD en estado inactivo ALTO.
     */
    void MATRIX_BusIdle(void)
    {
        HAL_GPIO_WritePin(selection_sc_GPIO_Port,
                          selection_sc_Pin,
                          GPIO_PIN_SET);
    }

    /*
     * Inicializa los dos controladores MAX7219.
     */
    void MATRIX_Init(void)
    {
        /* Asegurar CS/LOAD en estado inactivo ALTO antes de transmitir */
        HAL_GPIO_WritePin(selection_sc_GPIO_Port,
                          selection_sc_Pin,
                          GPIO_PIN_SET);
        MATRIX_DelayUs(2U);

        /* Inicializar buffer logico */
        for (size_t row = 0; row < MATRIX_ROWS; row++)
        {
            for (size_t col = 0; col < MATRIX_COLS; col++)
            {
                matrix_buffer[row][col] = 0;
            }
        }

        /* Vaciar posibles bits espurios de encendido en los 32 bits en cascada */
        MATRIX_SendCommand(MAX7219_REG_NOOP, 0x00);
        MATRIX_SendCommand(MAX7219_REG_NOOP, 0x00);

        /* Configurar ambos MAX7219 (doble pasada para garantizar sincronismo) */
        MATRIX_ConfigureDevices();
        MATRIX_ConfigureDevices();

        /* Limpiar registros fisicos */
        MATRIX_ClearDevices();

        MATRIX_SendCommand(MAX7219_REG_SHUTDOWN, 0x01);
    }

    /*
     * Limpia el buffer logico y la matriz fisica.
     */
    void MATRIX_Clear(void)
    {
        for (size_t row = 0; row < MATRIX_ROWS; row++)
        {
            for (size_t col = 0; col < MATRIX_COLS; col++)
            {
                matrix_buffer[row][col] = 0;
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
        uint8_t far_data;
        uint8_t near_data;

        for (size_t row = 0; row < MATRIX_ROWS; row++)
        {
            far_data = 0U;
            near_data = 0U;

            for (size_t col = 0; col < 8U; col++)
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

    /*
     * Reasegura los registros de operacion normal de ambos MAX7219
     * sin borrar el buffer de imagen.
     */
    void MATRIX_RefreshConfig(uint8_t intensity)
    {
        if (intensity > 15U)
        {
            intensity = 15U;
        }

        MATRIX_SendCommand(MAX7219_REG_DISPLAY_TEST, 0x00);
        MATRIX_SendCommand(MAX7219_REG_DECODE_MODE, 0x00);
        MATRIX_SendCommand(MAX7219_REG_SCAN_LIMIT, 0x07);
        MATRIX_SendCommand(MAX7219_REG_INTENSITY, intensity);
        MATRIX_SendCommand(MAX7219_REG_SHUTDOWN, 0x01);
    }




