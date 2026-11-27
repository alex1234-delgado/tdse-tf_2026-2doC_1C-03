
#ifndef APP_H_
#define APP_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/********************** external data declaration ****************************/

extern uint32_t g_app_cnt;
extern uint32_t g_app_runtime_us;

/********************** external functions declaration ***********************/

void app_init(void);
void app_update(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_H_ */

