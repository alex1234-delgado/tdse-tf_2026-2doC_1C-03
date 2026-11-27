
#ifndef LCD_H_
#define LCD_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define LCD_ROWS       2U
#define LCD_COLUMNS    16U

/*
 * Inicializa el driver e inicia la secuencia
 * de inicializacion del LCD.
 *
 * No utiliza esperas bloqueantes.
 */
void LCD_Init(void);

/*
 * Ejecuta un paso de la maquina de estados
 * del LCD. Debe llamarse periodicamente.
 */
void LCD_Task(void);

/*
 * Actualiza el contenido deseado de una fila.
 *
 * row: 0 o 1.
 * text: cadena terminada en '\0'.
 *
 * El texto se completa con espacios hasta
 * alcanzar las 16 columnas.
 */
void LCD_SetLine(uint8_t row, const char *text);

/*
 * Actualiza ambas filas.
 */
void LCD_SetScreen(const char *line0,
                   const char *line1);

/*
 * Indica si la inicializacion finalizo.
 */
bool LCD_IsReady(void);

#ifdef __cplusplus
}
#endif

#endif /* LCD_H_ */

