#ifndef BUZZER_H_
#define BUZZER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* Inicializacion del buzzer */
bool BUZZER_Init(void);

/* Reproduccion de un tono */
bool BUZZER_PlayTone(uint32_t frequency_hz,
                     uint32_t duration_ms);

/* Detener el sonido */
void BUZZER_Stop(void);

/* Tarea periodica: ejecutar cada 1 ms */
void BUZZER_Task(void);

/* Consulta de estado */
bool BUZZER_IsBusy(void);

#ifdef __cplusplus
}
#endif

#endif /* BUZZER_H_ */
