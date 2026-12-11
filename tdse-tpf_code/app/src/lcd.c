
#include "lcd.h"
#include "main.h"
#include <stddef.h>

/*=========================================================
 * CONFIGURACION
 *=========================================================*/

#define LCD_INIT_POWER_DELAY_MS      100U
#define LCD_INIT_DELAY_1_MS            6U
#define LCD_INIT_DELAY_2_MS            2U
#define LCD_COMMAND_DELAY_MS           2U
#define LCD_CLEAR_DELAY_MS             4U

#define LCD_RS_INSTRUCTION             GPIO_PIN_RESET
#define LCD_RS_DATA                    GPIO_PIN_SET

#define LCD_ENABLE_LOW                 GPIO_PIN_RESET
#define LCD_ENABLE_HIGH                GPIO_PIN_SET

/* Direcciones DDRAM para LCD 16x2 */
#define LCD_LINE0_ADDRESS              0x00U
#define LCD_LINE1_ADDRESS              0x40U

/*=========================================================
 * VARIABLES INTERNAS
 *=========================================================*/

/*
 * Buffer solicitado por la aplicacion.
 */
static char lcd_buffer[LCD_ROWS][LCD_COLUMNS];

/*
 * Ultimo contenido enviado al LCD.
 * Se inicializa con 0xFF para forzar la primera
 * actualizacion de las dos filas.
 */
static uint8_t lcd_displayed[LCD_ROWS][LCD_COLUMNS];

/* Maquina de estados de inicializacion */
typedef enum
{
    LCD_INIT_WAIT_POWER = 0,
    LCD_INIT_FUNCTION_1,
    LCD_INIT_FUNCTION_2,
    LCD_INIT_FUNCTION_3,
    LCD_INIT_SET_4BIT,
    LCD_INIT_FUNCTION_SET,
    LCD_INIT_DISPLAY_OFF,
    LCD_INIT_CLEAR,
    LCD_INIT_ENTRY_MODE,
    LCD_INIT_DISPLAY_ON,
    LCD_INIT_FINISHED

} LCD_InitState;

static LCD_InitState lcd_init_state;

static uint32_t lcd_next_tick;

static bool lcd_initialized;

/* Maquina de estados de escritura */
static bool lcd_writing;

static uint8_t lcd_write_row;
static uint8_t lcd_write_column;

static uint32_t lcd_write_next_tick;

/*=========================================================
 * FUNCIONES PRIVADAS
 *=========================================================*/

static bool LCD_TimeExpired(uint32_t current,
                            uint32_t target);

static void LCD_WriteNibble(uint8_t nibble);

static void LCD_WriteByte(uint8_t data,
                          GPIO_PinState rs);

static void LCD_SendCommand(uint8_t command);

static void LCD_SendData(uint8_t data);

static void LCD_SetCursor(uint8_t row,
                          uint8_t column);

static void LCD_CopyLine(uint8_t row,
                         const char *text);

static bool LCD_FindDirtyLine(uint8_t *row,
                              uint8_t *column);

/*=========================================================
 * CONTROL DE TIEMPO
 *=========================================================*/

static bool LCD_TimeExpired(uint32_t current,
                            uint32_t target)
{
    return ((int32_t)(current - target) >= 0);
}

/*
 * Retardo corto en microsegundos usando DWT (sin reiniciar CYCCNT)
 * para cumplir los tiempos de pulso Enable (PW_EH >= 450 ns, t_cycE >= 1 us)
 * del controlador HD44780 a 64 MHz.
 */
static void LCD_DelayUs(uint32_t us)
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

/*=========================================================
 * ESCRITURA DE NIBBLE
 *=========================================================*/

static void LCD_WriteNibble(uint8_t nibble)
{
    /*
     * Se transmiten los cuatro bits superiores
     * del nibble utilizando D4-D7.
     */

    HAL_GPIO_WritePin(D4_GPIO_Port,
                      D4_Pin,
                      (nibble & 0x01U) ?
                      GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D5_GPIO_Port,
                      D5_Pin,
                      (nibble & 0x02U) ?
                      GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D6_GPIO_Port,
                      D6_Pin,
                      (nibble & 0x04U) ?
                      GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D7_GPIO_Port,
                      D7_Pin,
                      (nibble & 0x08U) ?
                      GPIO_PIN_SET : GPIO_PIN_RESET);

    LCD_DelayUs(1U);

    /*
     * Pulso de habilitacion (>= 450 ns requerido por HD44780).
     */
    HAL_GPIO_WritePin(D9_GPIO_Port,
                      D9_Pin,
                      LCD_ENABLE_HIGH);

    LCD_DelayUs(2U);

    HAL_GPIO_WritePin(D9_GPIO_Port,
                      D9_Pin,
                      LCD_ENABLE_LOW);

    LCD_DelayUs(2U);
}

/*=========================================================
 * ESCRITURA DE BYTE
 *=========================================================*/

static void LCD_WriteByte(uint8_t data,
                          GPIO_PinState rs)
{
    HAL_GPIO_WritePin(D8_GPIO_Port, D8_Pin, rs);
    LCD_DelayUs(1U);
    /*
     * Primero se envia el nibble alto.
     */
    LCD_WriteNibble((data >> 4U) & 0x0FU);

    /*
     * Luego se envia el nibble bajo.
     */
    LCD_WriteNibble(data & 0x0FU);
}

/*=========================================================
 * COMANDOS Y DATOS
 *=========================================================*/

static void LCD_SendCommand(uint8_t command)
{
    LCD_WriteByte(command, LCD_RS_INSTRUCTION);
}

static void LCD_SendData(uint8_t data)
{
    LCD_WriteByte(data, LCD_RS_DATA);
}

/*=========================================================
 * POSICIONAMIENTO DEL CURSOR
 *=========================================================*/

static void LCD_SetCursor(uint8_t row,
                          uint8_t column)
{
    uint8_t address;

    if (row == 0U)
    {
        address = LCD_LINE0_ADDRESS;
    }
    else
    {
        address = LCD_LINE1_ADDRESS;
    }

    address += column;

    LCD_SendCommand(0x80U | address);
}

/*=========================================================
 * COPIA DE LINEAS
 *=========================================================*/

static void LCD_CopyLine(uint8_t row,
                         const char *text)
{
    uint8_t column = 0;

    if (row >= LCD_ROWS)
    {
        return;
    }

    while ((column < LCD_COLUMNS) &&
           (text != NULL) &&
           (text[column] != '\0'))
    {
        lcd_buffer[row][column] = text[column];

        column++;
    }

    /*
     * Completa el resto de la fila con espacios.
     */
    while (column < LCD_COLUMNS)
    {
        lcd_buffer[row][column] = ' ';

        column++;
    }
}

/*=========================================================
 * BUSQUEDA DE CARACTERES PENDIENTES
 *=========================================================*/

static bool LCD_FindDirtyLine(uint8_t *row,
                              uint8_t *column)
{
    uint8_t r;
    uint8_t c;

    for (r = 0U; r < LCD_ROWS; r++)
    {
        for (c = 0U; c < LCD_COLUMNS; c++)
        {
            if (lcd_buffer[r][c] != lcd_displayed[r][c])
            {
                *row = r;
                *column = c;

                return true;
            }
        }
    }

    return false;
}

/*=========================================================
 * INICIALIZACION
 *=========================================================*/

void LCD_Init(void)
{
    /*
     * Estados iniciales de las senales.
     */
    HAL_GPIO_WritePin(D8_GPIO_Port,
                      D8_Pin,
                      GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D9_GPIO_Port,
                      D9_Pin,
                      GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D4_GPIO_Port,
                      D4_Pin,
                      GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D5_GPIO_Port,
                      D5_Pin,
                      GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D6_GPIO_Port,
                      D6_Pin,
                      GPIO_PIN_RESET);

    HAL_GPIO_WritePin(D7_GPIO_Port,
                      D7_Pin,
                      GPIO_PIN_RESET);

    /*
     * Inicializa los buffers.
     */
    for (size_t row = 0; row < LCD_ROWS; row++)
    {
        for (size_t column = 0; column < LCD_COLUMNS; column++)
        {
            lcd_buffer[row][column] = ' ';

            lcd_displayed[row][column] = 0xFFU;
        }
    }

    lcd_initialized = false;

    lcd_writing = false;

    lcd_init_state = LCD_INIT_WAIT_POWER;

    lcd_next_tick = HAL_GetTick() +
                    LCD_INIT_POWER_DELAY_MS;
}

/*=========================================================
 * ACTUALIZACION DE LA PANTALLA SOLICITADA
 *=========================================================*/

void LCD_SetLine(uint8_t row,
                 const char *text)
{
    LCD_CopyLine(row, text);
}

void LCD_SetScreen(const char *line0,
                   const char *line1)
{
    LCD_CopyLine(0U, line0);

    LCD_CopyLine(1U, line1);
}

/*=========================================================
 * ESTADO DE INICIALIZACION
 *=========================================================*/

bool LCD_IsReady(void)
{
    return lcd_initialized;
}

/*=========================================================
 * TAREA PERIODICA DEL LCD
 *=========================================================*/

void LCD_Task(void)
{
    uint32_t current_tick;

    current_tick = HAL_GetTick();

    /*
     * Primero se ejecuta la inicializacion.
     */
    if (lcd_initialized == false)
    {
        if (!LCD_TimeExpired(current_tick,
                             lcd_next_tick))
        {
            return;
        }

        switch (lcd_init_state)
        {
            case LCD_INIT_WAIT_POWER:

                LCD_WriteNibble(0x03U);

                lcd_next_tick = current_tick +
                                LCD_INIT_DELAY_1_MS;

                lcd_init_state = LCD_INIT_FUNCTION_1;

                break;

            case LCD_INIT_FUNCTION_1:

                LCD_WriteNibble(0x03U);

                lcd_next_tick = current_tick +
                                LCD_INIT_DELAY_2_MS;

                lcd_init_state = LCD_INIT_FUNCTION_2;

                break;

            case LCD_INIT_FUNCTION_2:

                LCD_WriteNibble(0x03U);

                lcd_next_tick = current_tick +
                                LCD_INIT_DELAY_2_MS;

                lcd_init_state = LCD_INIT_FUNCTION_3;

                break;

            case LCD_INIT_FUNCTION_3:

                LCD_WriteNibble(0x02U);

                lcd_next_tick = current_tick +
                                LCD_INIT_DELAY_2_MS;

                lcd_init_state = LCD_INIT_SET_4BIT;

                break;

            case LCD_INIT_SET_4BIT:

                LCD_SendCommand(0x28U);

                lcd_next_tick = current_tick +
                                LCD_COMMAND_DELAY_MS;

                lcd_init_state = LCD_INIT_FUNCTION_SET;

                break;

            case LCD_INIT_FUNCTION_SET:

                LCD_SendCommand(0x08U);

                lcd_next_tick = current_tick +
                                LCD_COMMAND_DELAY_MS;

                lcd_init_state = LCD_INIT_DISPLAY_OFF;

                break;

            case LCD_INIT_DISPLAY_OFF:

                LCD_SendCommand(0x01U);

                lcd_next_tick = current_tick +
                                LCD_CLEAR_DELAY_MS;

                lcd_init_state = LCD_INIT_CLEAR;

                break;

            case LCD_INIT_CLEAR:

                LCD_SendCommand(0x06U);

                lcd_next_tick = current_tick +
                                LCD_COMMAND_DELAY_MS;

                lcd_init_state = LCD_INIT_ENTRY_MODE;

                break;

            case LCD_INIT_ENTRY_MODE:

                LCD_SendCommand(0x0CU);

                lcd_next_tick = current_tick +
                                LCD_COMMAND_DELAY_MS;

                lcd_init_state = LCD_INIT_DISPLAY_ON;

                break;

            case LCD_INIT_DISPLAY_ON:

                lcd_initialized = true;

                lcd_init_state = LCD_INIT_FINISHED;

                lcd_writing = false;

                break;

            case LCD_INIT_FINISHED:

            default:

                lcd_initialized = true;

                break;
        }

        return;
    }

    /*
     * Una vez inicializado, se actualiza el
     * contenido de la pantalla.
     */

    if (lcd_writing == true)
    {
        if (!LCD_TimeExpired(current_tick,
                             lcd_write_next_tick))
        {
            return;
        }

        /*
         * Escribe un caracter por ejecucion.
         */
        LCD_SendData((uint8_t)lcd_buffer[lcd_write_row]
                                        [lcd_write_column]);

        lcd_displayed[lcd_write_row][lcd_write_column] =
            (uint8_t)lcd_buffer[lcd_write_row][lcd_write_column];

        lcd_write_column++;

        if (lcd_write_column >= LCD_COLUMNS)
        {
            lcd_writing = false;
        }
        else
        {
            lcd_write_next_tick = current_tick +
                                  LCD_COMMAND_DELAY_MS;
        }

        return;
    }

    /*
     * Busca si existe alguna posicion que
     * necesite actualizarse.
     */
    if (LCD_FindDirtyLine(&lcd_write_row,
                          &lcd_write_column))
    {
        LCD_SetCursor(lcd_write_row,
                      lcd_write_column);

        lcd_writing = true;

        lcd_write_next_tick = current_tick +
                              LCD_COMMAND_DELAY_MS;
    }
}

