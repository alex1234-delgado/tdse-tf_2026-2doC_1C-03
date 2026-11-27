#ifndef POWER_CONTROL_H_
#define POWER_CONTROL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/* Inicializacion del control de alimentacion */
void POWER_CONTROL_Init(void);

/* Habilitar alimentacion externa */
void POWER_CONTROL_Enable(void);

/* Deshabilitar alimentacion externa */
void POWER_CONTROL_Disable(void);

/* Consultar estado de alimentacion */
bool POWER_CONTROL_IsEnabled(void);

#ifdef __cplusplus
}
#endif

#endif /* POWER_CONTROL_H_ */
