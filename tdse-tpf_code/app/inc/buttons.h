
#ifndef BUTTONS_H_
#define BUTTONS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/*
 * Inicializacion del modulo.
 * Los GPIO se configuran desde MX_GPIO_Init().
 */
void BUTTONS_Init(void);

/* Devuelve true si el boton esta pulsado. */
bool BUTTONS_IsPausePressed(void);
bool BUTTONS_IsSoundPressed(void);

#ifdef __cplusplus
}
#endif

#endif /* BUTTONS_H_ */

