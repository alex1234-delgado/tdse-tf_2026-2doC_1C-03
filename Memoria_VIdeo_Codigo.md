<div align="center">

<img width="300" alt="FIUBA" src="https://www.fi.uba.ar/images/logo-fiuba.png" />

*TA134 – Taller de Sistemas Embebidos*

# Memoria del Trabajo Final: Juego de la viborita "Snake"

Videojuego embebido desarrollado sobre **NUCLEO-F103RB** (`STM32F103RB`), con joystick analógico, tablero en **dos matrices LED de 8×8 (16×8)**, pantalla **LCD 16×2** por GPIO de 4 bits, buzzer PWM y EEPROM I²C.

## Autores

| **Apellido, Nombre** | **Padrón** |
| -------------------- | ---------: |
| Delgado, Alex        | 112250     |
| Paredes, Fabian      | 113724     |
| Laime, Kevin         | 111621     |

*Docente:* Juan Manuel Cruz · *Curso-Grupo:* 1C-03 · *Fecha:* 2.º cuatrimestre 2026

*Trabajo realizado en la Ciudad Autónoma de Buenos Aires.*

---

</div>

# Índice General

- [Capítulo 1: Introducción general](#capítulo-1-introducción-general)
- [Capítulo 2: Introducción específica](#capítulo-2-introducción-específica)
- [Capítulo 3: Diseño e implementación](#capítulo-3-diseño-e-implementación)
- [Capítulo 4: Ensayos y resultados](#capítulo-4-ensayos-y-resultados)
- [Capítulo 5: Conclusiones](#capítulo-5-conclusiones)
- [Capítulo 6: Uso de herramientas de inteligencia artificial](#capítulo-6-uso-de-herramientas-de-inteligencia-artificial)
- [Capítulo 7: Bibliografía y referencias](#capítulo-7-bibliografía-y-referencias)

---

## Capítulo 1: Introducción general

### 1.1 Necesidad, objetivo y alcance

El proyecto implementa el juego *Snake* sobre una placa **NUCLEO-F103RB** (`STM32F103RBT6`, ARM Cortex-M3 a 64 MHz). El jugador dirige la serpiente con un joystick analógico, recolecta fruta para crecer y sumar puntaje, y finaliza la partida al colisionar con los bordes o con su cuerpo (o al ganar ocupando las 128 celdas del tablero).

El hardware y firmware definitivo integran:
- **Tablero de 16×8:** **dos matrices LED de 8×8** con controladores **MAX7219** en cascada por **SPI1** (`16 columnas × 8 filas`).
- **Interfaz LCD 16×2:** controlador HD44780 en **modo paralelo de 4 bits por GPIO** (pines Arduino `D4`–`D9`, sin I²C).
- **Audio y control:** buzzer piezoeléctrico por **PWM** (`TIM2_CH2`), pulsadores `PAUSE` y `SOUND` con antirrebote por software, y habilitación de fuente externa (`CN_FUENTE`).
- **Persistencia:** memoria **EEPROM AT24C256C** por **I²C1** (`PB8`/`PB9`) con CRC-16 y escritura asíncrona por páginas.

El firmware está escrito en C *bare-metal* (sin RTOS), mediante un *super-loop* sincronizado cada 1 ms por `SysTick` bajo el patrón **Escrutar–Procesar–Actuar**. Permanecen **a completar**: el menú de configuración (`TASK_SYSTEM_STATE_SETUP`), los LEDs indicadores externos (`RF22`), la comunicación Bluetooth con **HM-10** (`RF20–RF21`), el esquemático eléctrico definitivo, el video y las mediciones/ensayos de laboratorio.

### 1.2 Alternativas, antecedentes y evolución respecto a la propuesta

En la [Propuesta del proyecto](Propuesta.md) se evaluaron tres opciones ponderadas: *Snake avanzado con STM32* (378 pts), *Snake básico con STM32* (356 pts) y *Snake básico con Arduino UNO* (343 pts). Se eligió la primera por su integración de periféricos (ADC+DMA, SPI, I²C, PWM, UART y `SysTick`) y arquitectura modular. *Referencias comparables específicas:* **A completar.**

Respecto al diseño preliminar de la propuesta, el sistema definitivo consolidó dos definiciones clave:
1. **Pantalla de 16×8:** la propuesta mencionaba 8×8, pero desde el [Informe de Avance](Informe_de_Avance.md) (RF01) y en el firmware definitivo se emplean **2 matrices de 8×8** (`GAME_ROWS = 8`, `GAME_COLS = 16`).
2. **LCD por GPIO 4 bits (`D4`–`D9`):** en lugar de usar I²C para la LCD, se implementó el controlador paralelo de 4 bits documentado en [conecciones.md](conecciones.md) y [`lcd.c`](tdse-tpf_code/app/src/lcd.c), dedicando el bus **I²C1** exclusivamente a la EEPROM AT24C256C.

---

## Capítulo 2: Introducción específica

### 2.1 Requisitos del sistema

La Tabla 2.1 resume los requisitos funcionales (RF) y no funcionales (RNF), diferenciando el corte del [Informe de Avance](Informe_de_Avance.md) (13/11/2026), el estado real en [`tdse-tpf_code`](tdse-tpf_code) y la validación física (**a completar**).

**Tabla 2.1: Requisitos funcionales y no funcionales.**

| ID | Descripción resumida | Avance (13/11) | Estado en firmware | Validación física |
| :---: | :--- | :---: | :--- | :--- |
| RF01, RF09 | Tablero de 16×8 en 2 matrices LED 8×8 (MAX7219). | 🟢 | Implementado (`game.c`, `matrix.c`). | A completar |
| RF02, RF11 | Dirección en 4 sentidos mediante joystick analógico. | 🟢 / 🟡 | Implementado (`joystick.c` ADC1+DMA). | A completar |
| RF03–RF08 | Avance periódico, crecimiento, comida, colisiones, victoria y reinicio. | 🟢 | Implementado (`game.c`, `task_system.c`). | A completar |
| RF10 | Mostrar puntaje y estado en LCD 16×2 (GPIO 4 bits `D4`–`D9`). | 🟢 | Implementado (`lcd.c`, `task_actuator.c`). | A completar |
| RF12 | Rechazar giros inmediatos de 180°. | 🟡 | Implementado (`GAME_IsOppositeDirection`). | A completar |
| RF13 | Pausar, reanudar y reiniciar con pulsador `PAUSE` (`PB13`). | 🟡 | Implementado (`task_sensor.c`, `task_system.c`). | A completar |
| RF14 | Seleccionar dificultad/velocidad desde menú `SETUP`. | 🟡 | **A completar** (`SETUP` reservado). | A completar |
| RF15 | Habilitar/deshabilitar sonido con pulsador `SOUND` (`PB12`). | 🔴 | Implementado (`task_system_toggle_sound`). | A completar |
| RF16–RF18 | Guardar, leer y actualizar récord y estadísticas en EEPROM. | 🟡 | Implementado (`eeprom.c` con CRC-16). | A completar |
| RF19 | Tonos de buzzer PWM al comer, perder o ganar. | 🟢 | Implementado (`buzzer.c` `TIM2_CH2`). | A completar |
| RF20–RF21 | Telemetría y comandos por Bluetooth (HM-10). | 🟡 / 🔴 | **A completar** (`USART2` inicializado en `main.c`). | A completar |
| RF22 | Señalizar estados mediante LEDs indicadores externos. | 🟡 | **A completar** (no asignados en firmware). | A completar |
| RNF01–07, 09 | Firmware modular en C sin RTOS, *super-loop* 1 ms, no bloqueante, antirrebote 50 ms y arranque seguro. | 🟢 | Implementado (`app.c`, `task_*.c`). | A completar |
| RNF08 | Montaje final sobre placa rígida con conexiones fijadas. | 🟡 | N/A (requisito físico). | Montado sobre placa perforada soldada (Sec. 3.3); verificación integral **a completar** |
| RNF10 | Cumplimiento eléctrico y protocolar (SPI, I²C, 3,3 V / 5 V). | 🟡 | Configurado en drivers y CubeMX. | A completar |

### 2.2 Casos de uso

**Tabla 2.2: Casos de uso del sistema.**

| Caso de uso | Disparador | Comportamiento implementado / esperado | Estado |
| :--- | :--- | :--- | :--- |
| **CU1: Iniciar y jugar** | Pulsador `PAUSE` en `MENU` | Inicia serpiente (largo 3, tablero 16×8) en `PLAYING`; joystick controla dirección (sin giro 180°); cada 250 ms avanza, suma puntaje al comer y emite tono (`1200 Hz`, 70 ms). | En firmware; ensayo físico **a completar** |
| **CU2: Pausar y reanudar** | Pulsador `PAUSE` en `PLAYING` / `PAUSED` | Congela avance y muestra `"ESTADO: PAUSADO"` en LCD manteniendo tablero visible; segunda pulsación reanuda. | En firmware; ensayo físico **a completar** |
| **CU3: Fin y reinicio** | Colisión, victoria (128 celdas) o `PAUSE` en `GAME_OVER` | Pasa a `GAME_OVER`, actualiza `high_score`, `last_score` y `games_played` en EEPROM, emite tono (`220 Hz` derrota / `1800 Hz` victoria) y permite reiniciar con `PAUSE`. | En firmware; ensayo físico **a completar** |
| **CU4: Alternar sonido** | Pulsador `SOUND` (`PB12`) | Invierte `sound_enabled` en cualquier estado activo, detiene el buzzer si se apaga y solicita guardado asíncrono en EEPROM. | En firmware; ensayo físico **a completar** |
| **CU5: Configurar dificultad** | Ingreso a `SETUP` | Selección de dificultad/velocidad desde LCD y guardado en EEPROM. | **A completar** |

### 2.3 Módulos y tecnologías

- **NUCLEO-F103RB (`STM32F103RBT6`):** 128 KiB Flash, 20 KiB SRAM. Reloj configurado por HSI/2 × PLL 16 a **64 MHz** (`SYSCLK`, `HCLK`, `APB2`), `APB1` a **32 MHz** (64 MHz en timers) y `ADC` a **10,67 MHz** ([`main.c`](tdse-tpf_code/Core/Src/main.c)).
- **Joystick analógico (3,3 V):** conectado a `PB0` (`ADC1_IN8`, eje X) y `PB1` (`ADC1_IN9`, eje Y) con `ADC1` en modo *Scan* continuo y **DMA1 Channel 1** circular. [`joystick.c`](tdse-tpf_code/app/src/joystick.c) aplica calibración, filtro IIR (`/4`), umbrales `< 1200` / `> 2800` sobre centro nominal `2048`, histéresis (`< 1500` / `> 2500`) y validación temporal de **30 ms** cada 10 ms. *Calibración empírica del centro:* **a completar**.
- **2× Matrices LED 8×8 (`MAX7219`):** conforman un tablero de **16×8** usando módulos de matriz `NH1088AS` controlados por **SPI1** a **2,0 Mbit/s** (`PA5` SCK, `PA7` MOSI, `PA4` `selection_sc`/CS), transmitiendo 4 bytes por fila (módulo lejano columnas `0–7`, cercano `8–15`) con intensidad `3/15`. Aunque en [conecciones.md](conecciones.md) se preveía un `74HCT125`, en la placa soldada se montó un buffer cuádruple **`HD74HC125P`** en zócalo DIP-14 para el acondicionamiento de señales SPI.
- **Pantalla LCD 16×2 (HD44780):** interfaz **paralela de 4 bits por GPIO** en `D4`–`D9` (`PB5`, `PB4`, `PB10`, `PA8`, `RS=PA9`, `EN=PC7`), sin bus I²C. [`lcd.c`](tdse-tpf_code/app/src/lcd.c) ejecuta inicialización y refresco diferencial carácter a carácter de forma no bloqueante. *Modelo exacto y ajuste de contraste:* **a completar**.
- **Pulsadores y control de fuente:** `SOUND` (`PB12`) y `PAUSE` (`PB13`) con *pull-up* interno y antirrebote de **50 ms**. `PA0` (`CN_FUENTE`, lógica activa en baja) comanda mediante transistor la habilitación (`ON/OFF`) de un regulador DC-DC *step-down* **LM2596**: inicia apagado en nivel alto (`POWER_CONTROL_Init()`) y se habilita en nivel bajo al iniciar `task_actuator_init()`, aguardando 80 ms no bloqueantes antes de inicializar los MAX7219.
- **Buzzer PWM:** `PA1` (`TIM2_CH2`) con frecuencia variable entre 100 Hz y 5000 Hz (50 % *duty cycle*) y temporización no bloqueante en [`buzzer.c`](tdse-tpf_code/app/src/buzzer.c).
- **EEPROM AT24C256C:** 32 KiB en **I²C1** (`PB8` SCL, `PB9` SDA, 100 kHz, dirección `0x50`) con interrupciones y espera de ciclo interno de 6 ms sin bloqueo (`EEPROM_Task()`). Si no responde, opera con valores por defecto en RAM.
- **Bluetooth HM-10 y LEDs indicadores:** `USART2` (`PA2`/`PA3`, 115200 bps) está inicializado en `main.c`, pero tanto el protocolo HM-10 como los LEDs indicadores externos quedan **a completar**.

---

## Capítulo 3: Diseño e implementación

### 3.1 Arquitectura de hardware

La Figura 3.1 representa la arquitectura de hardware del sistema alrededor de la placa NUCLEO-F103RB, incorporando las dos matrices LED 8×8 (16×8), la LCD en paralelo de 4 bits (`D4`–`D9`), la EEPROM dedicada por I²C1 y el control de fuente `CN_FUENTE`.

<div align="center">
<img width="850" alt="Arquitectura de hardware de Snake" src="sistema.png" />
<p><em>Figura 3.1: Diagrama en bloques de la arquitectura de hardware del sistema Snake.</em></p>
</div>

### 3.2 Diseño del firmware

#### 3.2.1 Arquitectura de ejecución y organización modular

[`main.c`](tdse-tpf_code/Core/Src/main.c) inicializa los periféricos HAL, llama a `app_init()` y ejecuta `app_update()` en el bucle principal. [`app_it.c`](tdse-tpf_code/app/src/app_it.c) incrementa `g_app_tick_cnt` cada 1 ms en `HAL_SYSTICK_Callback()`, y [`app.c`](tdse-tpf_code/app/src/app.c) despacha las tareas bajo sección crítica en orden **Escrutar–Procesar–Actuar** (`task_sensor_update` → `task_system_update` → `task_actuator_update`), midiendo `NOE`, `LET`, `BCET` y `WCET` mediante **DWT** (`dwt.h`). En el arranque (`task_init_cfg_list[]`), `SYSTEM` se inicializa antes que `SENSOR` y `ACTUATOR` para recuperar primero la configuración de la EEPROM.

**Tabla 3.1: Módulos de aplicación en `tdse-tpf_code/app/`.**

| Módulos | Rol | Función principal |
| :--- | :--- | :--- |
| `app.*`, `app_it.*`, `dwt.h`, `logger.*`, `board.h` | Planificador y diagnóstico | Base temporal de 1 ms, *super-loop*, conteo DWT y trazas. |
| `task_sensor.*`, `joystick.*`, `buttons.*` | Escrutar | Antirrebote de pulsadores (50 ms) y lectura ADC/DMA + filtro IIR del joystick (10 ms). |
| `task_system.*`, `game.*`, `game_types.h` | Procesar | Cola circular de 16 eventos, FSM principal y reglas del tablero `8×16` (`Xorshift32`). |
| `task_actuator.*`, `matrix.*`, `lcd.*`, `buzzer.*`, `power_control.*` | Actuar | Framebuffer `8×16` diferencial, LCD 4 bits no bloqueante, PWM y `CN_FUENTE`. |
| `eeprom.*` | Almacenamiento | Serialización de 19 bytes con CRC-16 y escritura asíncrona por páginas en `I2C1`. |

#### 3.2.2 Máquina de estados principal

```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> PLAYING: EV_SYS_PAUSE_PRESSED / iniciar partida
    PLAYING --> PAUSED: EV_SYS_PAUSE_PRESSED
    PAUSED --> PLAYING: EV_SYS_PAUSE_PRESSED
    PLAYING --> GAME_OVER: GAME_RESULT_COLLISION o GAME_RESULT_WON / update_records()
    GAME_OVER --> PLAYING: EV_SYS_PAUSE_PRESSED / nueva partida
    PLAYING --> PLAYING: EV_SYS_JOYSTICK_* / GAME_SetDirection()
    MENU --> MENU: EV_SYS_SOUND_PRESSED / toggle_sound()
    PLAYING --> PLAYING: EV_SYS_SOUND_PRESSED / toggle_sound()
    PAUSED --> PAUSED: EV_SYS_SOUND_PRESSED / toggle_sound()
    GAME_OVER --> GAME_OVER: EV_SYS_SOUND_PRESSED / toggle_sound()
```

*Figura 3.2: FSM implementada en `task_system_statechart()`. El estado `TASK_SYSTEM_STATE_SETUP` permanece reservado (**a completar**).*

`task_actuator_statechart()` parte en `ST_ACTUATOR_WAIT_POWER` (espera de estabilización de 5 V), mantiene las matrices apagadas (`ST_ACTUATOR_BLANK`) en `MENU` y `SETUP`, y las actualiza (`ST_ACTUATOR_DISPLAY`) en `PLAYING`, `PAUSED` y `GAME_OVER`, diferenciando el tono de victoria (`1800 Hz`, 250 ms) del de derrota (`220 Hz`, 500 ms).

#### 3.2.3 Lógica del juego, joystick y antirrebote

- **Lógica Snake ([`game.c`](tdse-tpf_code/app/src/game.c)):** tablero de `8×16` (`GAME_MAX_LENGTH = 128`), longitud inicial `3` en fila `4` (columnas `8, 7, 6`) hacia la derecha. `GAME_SetDirection()` bloquea giros de 180°. `GAME_Tick()` verifica límites y autocolisión (liberando la cola si no come), suma puntaje al comer y ubica la fruta en una celda libre con `Xorshift32` (semilla variada en cada partida con `0x9E3779B9U`).
- **Joystick y botones:** el joystick se filtra con $y[n] = y[n-1] + (x[n] - y[n-1])/4$, histéresis y 30 ms de estabilidad; los pulsadores usan una FSM de 4 estados (`ST_BTN_UP` / `FALLING` / `DOWN` / `RISING`) con ventana de 50 ms y publican eventos en la cola circular de `task_system` (capacidad `16`).

#### 3.2.4 Persistencia, presentación y pendientes

[`eeprom.c`](tdse-tpf_code/app/src/eeprom.c) almacena un bloque de **19 bytes** en `0x0000` (Tabla 3.2) mediante `HAL_I2C_Mem_Write_IT()` respetando páginas de 64 bytes y el ciclo interno de 6 ms, con respaldo por defecto en RAM (`difficulty = 1`, `speed_ms = 250 ms`, `sound_enabled = true`) si la memoria no responde.

**Tabla 3.2: Formato de datos persistentes en EEPROM (`0x0000`).**

| Offset | Tamaño | Campo | Detalle |
| :---: | :---: | :--- | :--- |
| `0x00` | 4 B | `magic` | `0x534E414B` (`"SNAK"`). |
| `0x04` | 1 B | `version` | Versión `1`. |
| `0x05` | 1 B | `difficulty` | Dificultad (`1` a `5`). |
| `0x06` | 2 B | `speed_ms` | Período de juego (`50` a `2000` ms). |
| `0x08` | 1 B | `sound_enabled` | Audio (`0` o `1`). |
| `0x09` | 2 B | `high_score` | Récord histórico. |
| `0x0B` | 2 B | `last_score` | Último puntaje. |
| `0x0D` | 4 B | `games_played` | Partidas finalizadas. |
| `0x11` | 2 B | `crc` | `CRC-16/CCITT-FALSE` (polinomio `0x1021`). |

En visualización, `task_actuator` transmite por SPI1 solo cuando cambia `last_frame`, y refresca el LCD solo al variar estado o puntaje (`SNAKE / PULSE PAUSA`, `SCORE:%03u / ESTADO: JUGANDO`, `ESTADO: PAUSADO`, `SCORE:%03u / GAME OVER`). **A completar:** protocolo UART para Bluetooth HM-10 y navegación de configuración en `TASK_SYSTEM_STATE_SETUP`.

### 3.3 Esquema eléctrico y cableado

**Tabla 3.3: Asignación verificada de pines del STM32F103RB (NUCLEO-F103RB).**

| Módulo / Señal | Pin STM32 | Conector | Interfaz | Notas |
| :--- | :--- | :--- | :--- | :--- |
| EEPROM `SCL` / `SDA` | `PB8` / `PB9` | D15 / D14 | `I2C1` (100 kHz) | AT24C256C (dir. `0x50`) |
| Buzzer | `PA1` | A1 | `TIM2_CH2` (PWM) | 100–5000 Hz, 50 % duty |
| Control de fuente (`CN_FUENTE`) | `PA0` | A0 | GPIO Output | Activo en baja; comanda pin `ON/OFF` del buck `LM2596` vía transistor |
| Matrices 16×8 (`SCK`, `MOSI`, `CS`) | `PA5`, `PA7`, `PA4` | D13, D11, A2 | `SPI1` (2 Mbit/s) | Buffer cuádruple `HD74HC125P` en zócalo DIP-14 |
| `SPI1_MISO` | `PA6` | D12 | `SPI1_MISO` | Reservado por CubeMX (sin uso) |
| Joystick X / Y | `PB0` / `PB1` | A3 / CN10-24 | `ADC1_IN8` / `IN9` | Alimentar a **3,3 V** |
| Botones `SOUND` / `PAUSE` | `PB12` / `PB13` | CN10-16 / CN10-30 | GPIO Input (Pull-Up) | Activos en bajo |
| LCD `D4`–`D7` | `PB5`, `PB4`, `PB10`, `PA8` | D4–D7 | GPIO Output | Bus paralelo de 4 bits |
| LCD `RS` (`D8`) / `EN` (`D9`) | `PA9` / `PC7` | D8 / D9 | GPIO Output | Control HD44780 |
| UART (`USART2`) | `PA2` / `PA3` | ST-Link VCP | `USART2` (115200 bps) | HM-10 **a completar** |
| Botón `B1` / SWD | `PC13` / `PA13, PA14, PB3` | Nucleo / ST-Link | `EXTI13` / SWD | `B1` sin uso en app; SWD depuración |

#### Montaje físico sobre placa perforada rígida

Los periféricos y etapas de interfaz se implementaron soldados sobre una placa experimental perforada rígida (sin *protoboard* ni módulos sueltos), integrando el joystick analógico, la pantalla LCD 16×2, las dos matrices LED 8×8 (`NH1088AS` + `MAX7219`), el módulo regulador *step-down* `LM2596` controlado por `CN_FUENTE`, el buffer `HD74HC125P` en zócalo DIP-14, el módulo EEPROM `AT24C256`, el buzzer piezoeléctrico y los dos pulsadores de control.

<div align="center">

| Vista general de la placa soldada | LCD 16×2 y matrices 8×8 (MAX7219) |
| :---: | :---: |
| <img width="380" alt="Vista general de la placa perforada soldada" src="img/placa_general.jpg" /> | <img width="380" alt="Detalle de LCD 16x2 y matrices MAX7219" src="img/placa_lcd_matrices.jpg" /> |
| **Regulador DC-DC LM2596 (`CN_FUENTE`)** | **Buffer `HD74HC125P`, EEPROM I²C y pulsadores** |
| <img width="380" alt="Detalle de fuente buck LM2596" src="img/placa_fuente_buck.jpg" /> | <img width="380" alt="Detalle de HD74HC125P, EEPROM y pulsadores" src="img/placa_buffer_eeprom_botones.jpg" /> |

<p><em>Figura 3.3: Registro fotográfico del montaje físico soldado sobre placa perforada rígida (detalle adicional del display <code>NH1088AS</code> y buzzer en <a href="img/placa_matriz_buzzer.jpg">placa_matriz_buzzer.jpg</a>).</em></p>
</div>

**Esquemático eléctrico definitivo:** **A completar.**

### 3.4 Video y demostración

**Video de demostración:** **A completar** (enlace al video mostrando arranque, control 16×8, puntaje en LCD, pausa/reinicio, colisión, sonido y persistencia EEPROM).

---

## Capítulo 4: Ensayos y resultados

### 4.1 Pruebas funcionales

**Tabla 4.1: Plan de ensayos funcionales.**

| ID | Ensayo | Criterio de aceptación | Estado firmware | Resultado físico |
| :---: | :--- | :--- | :--- | :--- |
| PF01 | Joystick y 4 direcciones | Respuesta estable sin falsos disparos alrededor del centro. | Implementado | A completar |
| PF02 | Rechazo giro 180° | Conserva dirección actual ante inversión inmediata. | Implementado | A completar |
| PF03–PF06 | Avance, comida, colisión y victoria | Crecimiento, puntaje, `GAME_OVER` y victoria al llenar 128 celdas. | Implementado | A completar |
| PF07 | Pulsadores `PAUSE` y `SOUND` | Transiciones sin rebote y silencio inmediato. | Implementado | A completar |
| PF08–PF09 | Matrices 16×8 y LCD 16×2 (`D4`–`D9`) | Mapeo correcto en ambas matrices 8×8 e inicialización/texto limpio en LCD. | Implementado | A completar |
| PF10 | Buzzer PWM | Tonos diferenciados (`1200 Hz`, `220 Hz`, `1800 Hz`) no bloqueantes. | Implementado | A completar |
| PF11 | Persistencia EEPROM | Recuperación de `high_score`, `last_score`, `games_played` y `sound_enabled` tras reinicio. | Implementado | A completar |
| PF12 | Adaptación `HD74HC125P` y `CN_FUENTE` (`LM2596`) | Medir niveles lógicos en MAX7219, 3,3 V en joystick y conmutación de 5 V. | Implementado | A completar |
| PF13 | `SETUP`, LEDs externos y Bluetooth | Flujo completo de configuración, señalización y enlace UART. | **A completar** | A completar |

### 4.2 Pruebas de integración

**A completar:** registrar las pruebas con todos los módulos operando en conjunto, incidencias detectadas y evidencia multimedia.

### 4.3 Análisis de recursos y tiempos

El proyecto cuenta con contadores **DWT** en `app.c` (`task_dta_list[0..2]` y `g_app_runtime_us`) listos para perfilar en depuración.

**Tabla 4.2: Tiempos de ejecución medidos (período base = 1000 µs).**

| Tarea | Función | BCET (µs) | LET (µs) | WCET (µs) | NOE |
| :--- | :--- | :---: | :---: | :---: | :---: |
| `task_dta_list[0]` | `task_sensor_update()` | A completar | A completar | A completar | A completar |
| `task_dta_list[1]` | `task_system_update()` | A completar | A completar | A completar | A completar |
| `task_dta_list[2]` | `task_actuator_update()` | A completar | A completar | A completar | A completar |
| `g_app_runtime_us` | Ciclo completo | — | A completar | A completar | — |

**Tabla 4.3: Uso de memoria Flash y RAM (`arm-none-eabi-size` sobre `.elf` final).**

| Recurso | Secciones | Uso medido (bytes) | Capacidad (`STM32F103RB`) | Ocupación (%) |
| :--- | :--- | :---: | :---: | :---: |
| Flash | `.text + .data` | A completar | 128 KiB (131 072 B) | A completar |
| RAM | `.data + .bss` | A completar | 20 KiB (20 480 B) | A completar |

### 4.4 Cumplimiento de requisitos

**A completar:** cerrar la validación definitiva de la Tabla 2.1 tras completar los ensayos de las secciones 4.1 a 4.3.

---

## Capítulo 5: Conclusiones

**A completar:** sintetizar al finalizar las pruebas físicas y mediciones (objetivos cumplidos, desempeño temporal, limitaciones y mejoras futuras).

---

## Capítulo 6: Uso de herramientas de inteligencia artificial

**A completar:** declarar herramientas empleadas, tareas asistidas y metodología de validación aplicada por el equipo.

---

## Capítulo 7: Bibliografía y referencias

[1] FIUBA. *TA134 – Taller de Sistemas Embebidos*. Material de cátedra.  
[2] STMicroelectronics. *STM32F103x8 / STM32F103xB Datasheet*. **A completar (URL).**  
[3] STMicroelectronics. *UM1724: STM32 Nucleo-64 boards (MB1136)*. **A completar (URL).**  
[4] STMicroelectronics. *UM1850: STM32F1 HAL and low-layer drivers*. **A completar (URL).**  
[5] Maxim Integrated / Analog Devices. *MAX7219/MAX7221 Datasheet*. **A completar (URL).**  
[6] Microchip Technology. *AT24C256C I²C Serial EEPROM Datasheet*. **A completar (URL).**  
[7] Hitachi. *HD44780U LCD Controller/Driver Datasheet*. **A completar (URL).**  
[8] Texas Instruments / Hitachi. *74HC125 / HD74HC125P Quadruple Bus Buffer Gate with 3-State Outputs*. **A completar (URL).**  
[9] Texas Instruments. *LM2596 SIMPLE SWITCHER Power Converter 150-kHz 3-A Step-Down Voltage Regulator*. **A completar (URL).**  
[10] Hojas de datos del módulo joystick y del módulo Bluetooth HM-10. **A completar.**
