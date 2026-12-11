<div align="center">

<img width="300" alt="FIUBA" src="https://www.fi.uba.ar/images/logo-fiuba.png" />

*TA134 – Taller de Sistemas Embebidos*

# Memoria del Trabajo Final: Juego de la viborita "Snake"

Videojuego embebido desarrollado sobre una placa NUCLEO-F103RB, con control mediante joystick analógico, tablero en dos matrices LED de 8×8 (16×8) y pantalla LCD 16×2.

## Autores

| **Apellido, Nombre** | **Padrón** |
| -------------------- | ---------: |
| Delgado, Alex        | 112250     |
| Paredes, Fabian      | 113724     |
| Laime, Kevin         | 111621     |

*Docente:* A completar<br>
*Tutor:* A completar<br>
*Fecha:* 2.º cuatrimestre 2026<br>
*Curso-Grupo:* 1C-03

*Trabajo realizado en la Ciudad Autónoma de Buenos Aires.*

---

</div>

# Índice General

- [Capítulo 1: Introducción general](#capítulo-1-introducción-general)
  - [1.1 Necesidad, objetivo y alcance](#11-necesidad-objetivo-y-alcance)
  - [1.2 Alternativas y proyectos comparables](#12-alternativas-y-proyectos-comparables)
  - [1.3 Soluciones comerciales y antecedentes](#13-soluciones-comerciales-y-antecedentes)
  - [1.4 Comparación con el prototipo](#14-comparación-con-el-prototipo)
- [Capítulo 2: Introducción específica](#capítulo-2-introducción-específica)
  - [2.1 Requisitos del sistema](#21-requisitos-del-sistema)
  - [2.2 Casos de uso](#22-casos-de-uso)
  - [2.3 Módulos y tecnologías](#23-módulos-y-tecnologías)
- [Capítulo 3: Diseño e implementación](#capítulo-3-diseño-e-implementación)
  - [3.1 Arquitectura de hardware](#31-arquitectura-de-hardware)
  - [3.2 Diseño del firmware](#32-diseño-del-firmware)
  - [3.3 Esquema eléctrico y cableado](#33-esquema-eléctrico-y-cableado)
  - [3.4 Video y demostración](#34-video-y-demostración)
- [Capítulo 4: Ensayos y resultados](#capítulo-4-ensayos-y-resultados)
  - [4.1 Pruebas funcionales](#41-pruebas-funcionales)
  - [4.2 Pruebas de integración](#42-pruebas-de-integración)
  - [4.3 Análisis de recursos y tiempos](#43-análisis-de-recursos-y-tiempos)
  - [4.4 Cumplimiento de requisitos](#44-cumplimiento-de-requisitos)
- [Capítulo 5: Conclusiones](#capítulo-5-conclusiones)
- [Capítulo 6: Uso de herramientas de inteligencia artificial](#capítulo-6-uso-de-herramientas-de-inteligencia-artificial)
- [Capítulo 7: Bibliografía y referencias](#capítulo-7-bibliografía-y-referencias)

---

## Capítulo 1: Introducción general

### 1.1 Necesidad, objetivo y alcance

El objetivo del proyecto es diseñar e implementar un videojuego embebido basado en el clásico *Snake* ("la viborita"), ejecutado sobre una placa de desarrollo **NUCLEO-F103RB** con microcontrolador **STM32F103RB** (ARM Cortex-M3 a 64 MHz). El jugador controla el desplazamiento de la serpiente mediante un joystick analógico, recolecta comida para aumentar su longitud y su puntaje, y puede pausar/reanudar la partida o habilitar/deshabilitar los efectos sonoros mediante pulsadores dedicados. La partida finaliza al colisionar contra los límites del tablero o contra el propio cuerpo de la serpiente, contemplándose también la condición de victoria si se ocupa la totalidad del tablero.

El sistema representa el área de juego mediante **dos matrices LED de 8×8** controladas por sendos integrados **MAX7219** conectados en cascada por **SPI1**, conformando una pantalla unificada de **16×8** (16 columnas × 8 filas, 128 celdas en total). Complementariamente, utiliza una **pantalla LCD 16×2** en interfaz **paralela de 4 bits por GPIO** (pines Arduino `D4` a `D9`) para mostrar el puntaje y el estado del sistema, un **buzzer** accionado por **PWM** para señalización sonora, control de habilitación de fuente externa por GPIO (`CN_FUENTE`), y una memoria **EEPROM AT24C256C** por **I²C1** para almacenar configuración y estadísticas de juego.

El firmware está desarrollado íntegramente en lenguaje C, sin sistema operativo de tiempo real (sin RTOS), organizado mediante un *super-loop* con base de tiempo de 1 ms generada por `SysTick` y estructurado bajo el patrón **Escrutar–Procesar–Actuar** (`task_sensor` → `task_system` → `task_actuator`).

**Estado actual del alcance (firmware implementado vs. tareas pendientes):**

- **Implementado en firmware ([`tdse-tpf_code`](tdse-tpf_code)):** lógica completa del juego sobre tablero de 16×8 (`game.c`), adquisición ADC con DMA circular, filtrado IIR, histéresis y validación temporal del joystick (`joystick.c`), lectura de pulsadores `PAUSE` y `SOUND` con antirrebote de 50 ms (`task_sensor.c`), máquina de estados principal (`task_system.c`), driver SPI1 para dos MAX7219 (`matrix.c`), driver HD44780 no bloqueante en modo paralelo de 4 bits sobre `D4`–`D9` (`lcd.c`), driver PWM no bloqueante para buzzer (`buzzer.c`), control de alimentación `CN_FUENTE` (`power_control.c`) y persistencia en EEPROM I²C con verificación CRC-16 y escritura asíncrona por páginas (`eeprom.c`).
- **Pendiente de implementación/integración y verificación física (a completar):** flujo de configuración en el estado `SETUP` (selección de dificultad/velocidad), LEDs indicadores externos (`RF22`), comunicación Bluetooth mediante módulo HM-10 (`RF20–RF21`), montaje definitivo sobre placa rígida, pruebas de banco y mediciones de tiempos y memoria.

### 1.2 Alternativas y proyectos comparables

Durante la etapa de definición se evaluaron tres alternativas de implementación utilizando un criterio de selección ponderado (escala de 1 a 10 por criterio):

1. **Snake avanzado con STM32 (378 puntos ponderados):** tablero LED con MAX7219, joystick analógico, LCD 16×2, buzzer PWM, memoria no volátil, pulsadores, señalización y Bluetooth.
2. **Snake básico con STM32 (356 puntos ponderados):** placa STM32, joystick y matriz LED, sin LCD, sin memoria no volátil ni periféricos auxiliares.
3. **Snake básico con Arduino UNO (343 puntos ponderados):** implementación mínima sobre plataforma Arduino con menor exposición a periféricos de bajo nivel.

El análisis completo de criterios y pesos se encuentra en la [Propuesta del proyecto](Propuesta.md). Se seleccionó la primera alternativa por ofrecer mayor valor académico y permitir integrar ADC + DMA, SPI, I²C, PWM, temporización por `SysTick` y diseño modular con máquinas de estados. En relación con esa alternativa seleccionada, la solución implementada en código ya materializa el núcleo de juego ampliado a 16×8, el control analógico y digital, la pantalla LCD en paralelo de 4 bits, el audio PWM y la EEPROM I²C, quedando **a completar** el módulo Bluetooth, el menú `SETUP`, los LEDs indicadores externos y la validación física integral.

### 1.3 Soluciones comerciales y antecedentes

Existen múltiples implementaciones educativas y recreativas de *Snake* sobre microcontroladores (AVR/Arduino, PIC y ARM Cortex-M) con matrices LED de 8×8 o múltiples módulos MAX7219 encadenados, así como consolas retro portátiles y kits didácticos comerciales. A diferencia de implementaciones basadas en bibliotecas bloqueantes de alto nivel o retardos activos, este desarrollo prioriza la ejecución determinística y no bloqueante sobre STM32F103RB mediante *super-loop*, DMA y máquinas de estados finitos.

*Referencias específicas a proyectos comparables y productos comerciales relevantes:* **A completar.**

### 1.4 Comparación con el prototipo

Respecto de la planificación inicial documentada en la [Propuesta](Propuesta.md), el diseño evolucionó en las siguientes definiciones concretas para el prototipo definitivo:

- **Resolución del tablero:** la propuesta original planteaba una matriz de 8×8; a partir del [Informe de Avance](Informe_de_Avance.md) (RF01) y en el firmware definitivo se adoptó una pantalla de **16×8** formada por **2 matrices de 8×8** con controladores MAX7219 en cascada.
- **Interfaz de la pantalla LCD 16×2:** la propuesta contemplaba tanto adaptador I²C como interfaz paralela de 4 bits (y el diagrama preliminar [sistema.png](sistema.png) mostraba la LCD bajo I²C). En el cableado documentado en [conecciones.md](conecciones.md) y en el firmware actual ([`lcd.c`](tdse-tpf_code/app/src/lcd.c), [`main.h`](tdse-tpf_code/Core/Inc/main.h)), la interfaz adoptada es **paralela de 4 bits por GPIO en los pines `D4`–`D9`**, quedando el bus **I²C1 (`PB8`/`PB9`)** reservado exclusivamente para la memoria EEPROM AT24C256C.
- **Funcionalidades de ampliación:** el control de sonido (`PB12`), el buzzer PWM, la LCD 16×2 y la persistencia en EEPROM ya cuentan con implementación en firmware, mientras que el menú `SETUP`, los LEDs indicadores externos, la comunicación Bluetooth HM-10 y el montaje final sobre placa rígida permanecen **a completar**.

---

## Capítulo 2: Introducción específica

### 2.1 Requisitos del sistema

Las tablas siguientes consolidan los requisitos definidos para el proyecto, distinguiendo el corte histórico del [Informe de Avance](Informe_de_Avance.md) (13/11/2026), el estado verificado en el firmware actual ([`tdse-tpf_code`](tdse-tpf_code)) y la validación física sobre hardware definitivo (**a completar**).

**Tabla 2.1: Requisitos funcionales del sistema.**

| ID | Requisito | Estado al avance (13/11/2026) | Estado en firmware actual | Validación física |
| :---: | :--- | :---: | :--- | :--- |
| RF01 | Representar serpiente y fruta en un tablero de 16×8 posiciones (2 matrices de 8×8). | 🟢 | Implementado (`GAME_ROWS=8`, `GAME_COLS=16`). | A completar |
| RF02 | Controlar la dirección mediante joystick analógico. | 🟢 | Implementado (`ADC1` + DMA circular en `joystick.c`). | A completar |
| RF03 | Avanzar automáticamente según la velocidad configurada. | 🟢 | Implementado (`game_period = 250 ms` por defecto o desde EEPROM). | A completar |
| RF04–RF05 | Aumentar longitud y puntaje al comer y generar nueva comida en celda libre. | 🟢 | Implementado (`GAME_Tick` + `GAME_GenerateFood`). | A completar |
| RF06–RF08 | Detectar colisiones (bordes y cuerpo), victoria (128 celdas), finalizar y reiniciar partida. | 🟢 | Implementado (`GAME_Tick`, `task_system_start_game`). | A completar |
| RF09 | Mostrar el juego en las 2 matrices LED de 8×8 (16×8 total). | 🟢 | Implementado (`matrix.c` + `task_actuator.c`). | A completar |
| RF10 | Mostrar puntaje y mensajes de estado en LCD 16×2 por interfaz paralela de 4 bits (`D4`–`D9`). | 🟢 | Implementado (`lcd.c` + `task_actuator_lcd_update`). | A completar |
| RF11–RF12 | Interpretar las cuatro direcciones y rechazar giros inmediatos de 180°. | 🟡 | Implementado (`joystick.c` + `GAME_IsOppositeDirection`). | A completar |
| RF13 | Pausar, reanudar o reiniciar mediante pulsador `PAUSE`. | 🟡 | Implementado (`PB13` en `task_sensor.c` y `task_system.c`). | A completar |
| RF14 | Seleccionar nivel de dificultad o velocidad inicial desde menú `SETUP`. | 🟡 | Pendiente (`TASK_SYSTEM_STATE_SETUP` reservado): **a completar**. | A completar |
| RF15 | Habilitar o deshabilitar los efectos de sonido mediante pulsador `SOUND`. | 🔴 | Implementado (`PB12` alterna `sound_enabled` y solicita guardado). | A completar |
| RF16–RF18 | Guardar, consultar y actualizar récord y estadísticas en EEPROM no volátil. | 🟡 | Implementado (`eeprom.c` con CRC-16 y escritura asíncrona). | A completar |
| RF19 | Emitir efectos sonoros mediante buzzer PWM al comer, perder o ganar. | 🟢 | Implementado (`buzzer.c` en `TIM2_CH2`). | A completar |
| RF20–RF21 | Transmitir estado/puntaje y recibir comandos por Bluetooth (HM-10). | 🟡 / 🔴 | Pendiente (`USART2` inicializado en `main.c`, protocolo **a completar**). | A completar |
| RF22 | Señalizar estados principales mediante LEDs indicadores externos. | 🟡 | Pendiente (no asignados en `main.h` ni `task_actuator.c`): **a completar**. | A completar |

**Tabla 2.2: Requisitos no funcionales del sistema.**

| ID | Requisito | Estado al avance (13/11/2026) | Estado en firmware actual | Validación física |
| :---: | :--- | :---: | :--- | :--- |
| RNF01 | Firmware en lenguaje C para STM32F103RB, sin RTOS. | 🟢 | Implementado. | A completar |
| RNF02–RNF04 | Arquitectura Escrutar–Procesar–Actuar, FSM y *super-loop* sincronizado por `SysTick` (1 ms). | 🟢 | Implementado (`app.c`, `app_it.c`). | A completar |
| RNF05 | Evitar retardos bloqueantes (`HAL_Delay` / esperas activas) para temporizar el juego y periféricos. | 🟢 | Implementado (máquinas de estados y ticks en `LCD_Task`, `BUZZER_Task`, `EEPROM_Task`). | A completar |
| RNF06 | Antirrebote por software en pulsadores. | 🟢 | Implementado (FSM de 4 estados, ventana de 50 ms en `task_sensor.c`). | A completar |
| RNF07 | Arranque en estado seguro con salidas conocidas. | 🟢 | Implementado (`MENU`, matriz apagada, `BUZZER` 0 % duty, `CN_FUENTE` inicia en LOW antes de habilitar). | A completar |
| RNF08 | Montaje final sobre placa rígida con conexiones fijadas (sin protoboard ni Dupont sueltos). | 🟡 | N/A (requisito físico). | A completar |
| RNF09 | Firmware modular con separación clara de responsabilidades y nombres descriptivos. | 🟢 | Implementado en `tdse-tpf_code/app/`. | N/A |
| RNF10 | Respetar protocolos eléctricos y temporales de los periféricos (SPI, I²C, niveles 3,3 V / 5 V). | 🟡 | Implementado en configuración de drivers y CubeMX. | A completar |

**Tabla 2.3: Integración de componentes de hardware.**

| Componente | Función | Interfaz / Pines | Estado en firmware | Integración física |
| :--- | :--- | :--- | :--- | :--- |
| NUCLEO-F103RB | Procesamiento y control principal (STM32F103RB a 64 MHz). | Placa base | Configurado (`tdse-tpf_code.ioc`) | A completar |
| Joystick analógico | Selección de dirección (ejes X e Y). | `ADC1_IN8` (`PB0`), `ADC1_IN9` (`PB1`) + DMA | Implementado (`joystick.c`) | A completar |
| 2× Matriz LED 8×8 (MAX7219) | Tablero de juego unificado de 16×8. | `SPI1` (`PA5` SCK, `PA7` MOSI, `PA4` CS) + 74HCT125 | Implementado (`matrix.c`) | A completar |
| LCD 16×2 (HD44780) | Puntaje y estado del sistema. | GPIO paralelo 4 bits (`D4`–`D9`) | Implementado (`lcd.c`) | A completar |
| Pulsadores `PAUSE` y `SOUND` | Inicio/pausa/reinicio y silencio de audio. | `PB13`, `PB12` (Pull-Up, activo en bajo) | Implementado (`task_sensor.c`) | A completar |
| Buzzer piezoeléctrico | Tonos de eventos (comer, perder, ganar). | `TIM2_CH2` PWM (`PA1`) | Implementado (`buzzer.c`) | A completar |
| Control de fuente (`CN_FUENTE`) | Habilitación de alimentación externa. | GPIO (`PA0`) | Implementado (`power_control.c`) | A completar |
| EEPROM AT24C256C | Almacenamiento de ajustes y récords. | `I2C1` (`PB8` SCL, `PB9` SDA) | Implementado (`eeprom.c`) | A completar |
| Módulo Bluetooth HM-10 | Telemetría y comandos remotos. | UART (`USART2` `PA2`/`PA3` inicializado) | **A completar** | A completar |
| LEDs indicadores externos | Señalización visual de estados (`RF22`). | GPIO | **A completar** | A completar |

### 2.2 Casos de uso

#### Caso de uso 1: iniciar y jugar una partida

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el pulsador `PAUSE` (`PB13`) desde el estado `MENU`. |
| Precondiciones | El sistema está inicializado en estado `MENU` y las matrices LED muestran la pantalla apagada mientras el LCD indica `"SNAKE"` / `"PULSE PAUSA"`. |
| Flujo principal | 1. `task_system` inicializa la partida en un tablero de 16×8 (serpiente de longitud 3 en el centro, mirando a la derecha) y pasa a `PLAYING`.<br>2. El joystick indica direcciones (arriba, abajo, izquierda, derecha); los giros de 180° se rechazan.<br>3. Cada `game_period` (250 ms por defecto o valor recuperado de EEPROM), `GAME_Tick()` avanza la serpiente y `task_actuator` actualiza la matriz 16×8 cuando cambia el framebuffer.<br>4. Al comer una fruta, aumentan el puntaje y la longitud en 1, el buzzer emite un tono de 1200 Hz (70 ms) si el sonido está habilitado, el LCD actualiza `"SCORE:XXX"` y se genera una nueva comida en una celda libre. |
| Alternativas | Si la cabeza colisiona contra un borde o el cuerpo, o si la serpiente completa las 128 celdas (victoria), se actualizan las estadísticas persistentes y la FSM pasa a `GAME_OVER`. |
| Estado | Lógica y drivers implementados en firmware; evidencia de ensayo físico **a completar**. |

#### Caso de uso 2: pausar y reanudar

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el pulsador `PAUSE` (`PB13`) durante `PLAYING` o `PAUSED`. |
| Flujo principal | Desde `PLAYING`, `task_system` pasa a `PAUSED`, detiene el avance de `GAME_Tick()`, mantiene visible el tablero en las matrices LED y muestra `"ESTADO: PAUSADO"` en la LCD. Una nueva pulsación de `PAUSE` retorna a `PLAYING` y reinicia el contador de período de avance. |
| Estado | Implementado en firmware; verificación en hardware final **a completar**. |

#### Caso de uso 3: finalizar y comenzar otra partida

| Elemento | Definición |
| :--- | :--- |
| Disparador | La serpiente colisiona (`GAME_RESULT_COLLISION`), completa el tablero (`GAME_RESULT_WON`) o el usuario presiona `PAUSE` en `GAME_OVER`. |
| Flujo principal | Al finalizar la partida, `task_system_update_records()` actualiza `last_score`, `high_score` (si corresponde) y `games_played`, y solicita el guardado asíncrono en EEPROM. La matriz conserva la última escena, el LCD muestra `"SCORE:XXX"` / `"GAME OVER"`, y el buzzer emite el tono correspondiente (220 Hz / 500 ms en derrota; 1800 Hz / 250 ms en victoria). Al presionar `PAUSE`, se reinicia la semilla (`game_seed += 0x9E3779B9U`) y comienza una nueva partida. |
| Estado | Implementado en firmware; resultados de ensayos físicos **a completar**. |

#### Caso de uso 4: habilitar o deshabilitar el sonido

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el pulsador `SOUND` (`PB12`) en cualquiera de los estados activos (`MENU`, `PLAYING`, `PAUSED` o `GAME_OVER`). |
| Flujo principal | `task_system_toggle_sound()` invierte `sound_enabled`, actualiza `persistent_data.settings.sound_enabled` y marca `storage_update_pending = true` para persistir el ajuste en EEPROM. Si queda deshabilitado, `task_actuator` detiene inmediatamente el buzzer. |
| Estado | Implementado en firmware; pruebas de persistencia física con EEPROM **a completar**. |

#### Caso de uso 5: configurar dificultad en modo `SETUP`

| Elemento | Definición |
| :--- | :--- |
| Disparador | Entrada al estado `TASK_SYSTEM_STATE_SETUP`. |
| Flujo principal | Navegar y seleccionar nivel de dificultad/velocidad desde el LCD y persistir en EEPROM. |
| Estado | **A completar** (el estado `TASK_SYSTEM_STATE_SETUP` y la pantalla `"SNAKE SETUP" / "CONFIGURACION"` están reservados en código, sin transiciones de entrada/navegación implementadas). |

### 2.3 Módulos y tecnologías

#### 2.3.1 NUCLEO-F103RB

Placa de desarrollo basada en el microcontrolador **STM32F103RBT6** (ARM Cortex-M3, 128 KiB de memoria Flash y 20 KiB de SRAM, encapsulado LQFP64). Según la configuración de `SystemClock_Config()` en [`main.c`](tdse-tpf_code/Core/Src/main.c) y [`tdse-tpf_code.ioc`](tdse-tpf_code/tdse-tpf_code.ioc), el oscilador interno HSI (8 MHz) dividido por 2 alimenta el PLL con multiplicador ×16, obteniendo **64 MHz** en `SYSCLK`, `HCLK` y `APB2`, **32 MHz** en `APB1` (64 MHz en relojes de temporizadores APB1) y **10,67 MHz** en el reloj del ADC (`APB2/6`). El proyecto se desarrolla en STM32CubeIDE utilizando la biblioteca HAL de STMicroelectronics.

#### 2.3.2 Joystick analógico

El joystick de dos ejes se alimenta a **3,3 V** (de acuerdo con [conecciones.md](conecciones.md), nunca a 5 V para respetar el rango de entrada del STM32) y se conecta a dos canales del `ADC1`: `PB0` (`ADC1_IN8`, pin A3) para el eje X y `PB1` (`ADC1_IN9`, pin CN10-24) para el eje Y. El `ADC1` opera en modo *Scan* continuo con muestreo de 55,5 ciclos y transferencia continua por **DMA1 Channel 1** en modo circular hacia `adc_buffer[2]`. En [`joystick.c`](tdse-tpf_code/app/src/joystick.c) se aplica calibración inicial (`HAL_ADCEx_Calibration_Start`), un filtro digital IIR con divisor 4, detección por eje dominante con umbrales de activación (`< 1200` y `> 2800` sobre 0–4095 con centro nominal `2048`), histéresis de liberación (`< 1500` y `> 2500`) y validación temporal de **30 ms** (muestreado cada 10 ms por `task_sensor`). *Calibración empírica del punto central físico del módulo utilizado:* **a completar**.

#### 2.3.3 Matrices LED 16×8 y controladores MAX7219

La visualización principal del tablero emplea **dos módulos de matriz LED de 8×8** con controladores **MAX7219** conectados en cascada (*daisy-chain*), conformando una pantalla total de **16 columnas × 8 filas (16×8)** (`MATRIX_ROWS = 8`, `MATRIX_COLS = 16`, `MATRIX_DEVICES = 2`). La comunicación se realiza mediante **SPI1** en modo maestro de 8 bits MSB primero, a **2,0 Mbit/s** (`SPI_BAUDRATEPRESCALER_32`, CPOL=0, CPHA=1Edge, NSS por software):

- `PA5` (D13): `SPI1_SCK`
- `PA7` (D11): `SPI1_MOSI`
- `PA4` (A2): `selection_sc` (CS/LOAD)
- (`PA6` queda asignado como `SPI1_MISO` en CubeMX aunque el MAX7219 no transmite datos de retorno).

En cada actualización de fila (`MATRIX_Update()`), se transmiten 4 bytes por fila: primero registro y dato para el controlador más alejado (columnas `0` a `7`) y luego registro y dato para el controlador cercano (columnas `8` a `15`). En `task_actuator_init()` se fija la intensidad en `3/15`. De acuerdo con [conecciones.md](conecciones.md), entre las salidas de 3,3 V del STM32 y las entradas de 5 V de los MAX7219 se contempla el buffer adaptador de niveles lógicos **74HCT125**. *Verificación eléctrica del adaptador y montaje físico de las dos matrices:* **a completar**.

#### 2.3.4 Pantalla LCD 16×2

La pantalla LCD alfanumérica de 16×2 (controlador compatible HD44780) presenta el puntaje (`SCORE:XXX`) y el estado actual del sistema (`MENU`, `JUGANDO`, `PAUSADO`, `GAME OVER` o `SETUP`). Conforme a [conecciones.md](conecciones.md), [`main.h`](tdse-tpf_code/Core/Inc/main.h) y [`lcd.c`](tdse-tpf_code/app/src/lcd.c), se conecta mediante **interfaz paralela de 4 bits por GPIO** utilizando los pines Arduino **D4 a D9** (**sin comunicación I²C**):

- `D4` (`PB5`), `D5` (`PB4`), `D6` (`PB10`), `D7` (`PA8`): bus de datos de 4 bits.
- `D8` (`PA9`): señal `RS` (selección de registro instrucción/dato).
- `D9` (`PC7`): señal `EN` (habilitación).

El driver `lcd.c` implementa una máquina de estados no bloqueante para la secuencia de arranque en 4 bits y un mecanismo de refresco incremental (`LCD_FindDirtyLine`) que envía únicamente los caracteres modificados (un carácter por invocación de `LCD_Task()` respetando tiempos mínimos mediante `HAL_GetTick()`). *Modelo físico exacto del módulo LCD y ajuste de contraste (potenciómetro):* **a completar**.

#### 2.3.5 Pulsadores

Se utilizan dos pulsadores externos conectados a `GPIOB` con resistencia *pull-up* interna habilitada en `MX_GPIO_Init()` (reposo en nivel alto, pulsación en nivel bajo `GPIO_PIN_RESET`):

- `SOUND` en `PB12`: alterna la habilitación del audio.
- `PAUSE` en `PB13`: inicia la partida, pausa/reanuda durante el juego y reinicia desde `GAME_OVER`.

El módulo `task_sensor.c` ejecuta una máquina de estados de antirrebote por software con ventana de **50 ms** (`TASK_SENSOR_BUTTON_DEBOUNCE_MS = 50U`). El pulsador azul integrado en la placa Nucleo (`B1` en `PC13`, EXTI13) se encuentra inicializado en CubeMX pero no es utilizado por la lógica de la aplicación.

#### 2.3.6 Buzzer

El buzzer piezoeléctrico se controla mediante señal PWM en el canal 2 del temporizador `TIM2` (`TIM2_CH2`), pin `PA1` (A1). El módulo [`buzzer.c`](tdse-tpf_code/app/src/buzzer.c) calcula dinámicamente el registro de autorrecarga (`ARR`) y comparación (`CCR2`) para generar una onda cuadrada con ciclo de trabajo del 50 % en el rango de **100 Hz a 5000 Hz** (con prescaler 71 y reloj de `TIM2` de 64 MHz, resultando en una frecuencia base de contador de ~888,89 kHz). `task_actuator.c` dispara tonos no bloqueantes para fruta comida (`1200 Hz`, `70 ms`), colisión (`220 Hz`, `500 ms`) y victoria (`1800 Hz`, `250 ms`), detenidos automáticamente por `BUZZER_Task()` mediante comparación temporal con `HAL_GetTick()`.

#### 2.3.7 Control de alimentación externa (`CN_FUENTE`)

El pin `PA0` (`CN_FUENTE`, A0) configurado como salida digital controla la habilitación de la etapa de alimentación externa mediante [`power_control.c`](tdse-tpf_code/app/src/power_control.c). Tanto `MX_GPIO_Init()` como `POWER_CONTROL_Init()` fijan el pin inicialmente en nivel bajo (`GPIO_PIN_RESET`) para asegurar un arranque controlado, y `task_actuator_init()` invoca `POWER_CONTROL_Enable()` (`GPIO_PIN_SET`) al inicializar los actuadores. *Esquema físico de conmutación de potencia asociado a `CN_FUENTE`:* **a completar**.

#### 2.3.8 Memoria EEPROM

El almacenamiento persistente emplea una memoria **AT24C256C** (256 Kbit / 32 KiB, páginas de 64 bytes, dirección I²C de 7 bits `0x50`) conectada al periférico **I²C1** a **100 kHz** en los pines `PB8` (`I2C1_SCL`, D15) y `PB9` (`I2C1_SDA`, D14), con interrupciones `I2C1_EV_IRQn` y `I2C1_ER_IRQn` habilitadas.

En [`eeprom.c`](tdse-tpf_code/app/src/eeprom.c) se define un bloque estructurado de **19 bytes** a partir de la dirección `0x0000` con identificador mágico (`0x534E414B`, `"SNAK"`), versión (`1`), configuración (`difficulty` 1–5, `speed_ms` 50–2000, `sound_enabled`), estadísticas (`high_score`, `last_score`, `games_played`) y suma de verificación **CRC-16/CCITT-FALSE** (polinomio `0x1021`, valor inicial `0xFFFF`). Las lecturas al inicio son síncronas y, si la EEPROM no responde o el contenido es inválido, el sistema opera normalmente con valores por defecto en RAM (`difficulty = 1`, `speed_ms = 250 ms`, `sound_enabled = true`). Las escrituras durante el juego se realizan de forma asíncrona sin bloquear la CPU mediante `HAL_I2C_Mem_Write_IT()` y división automática por páginas con espera no bloqueante de 6 ms en `EEPROM_Task()`. *Verificación física de lectura/escritura sobre la placa:* **a completar**.

#### 2.3.9 Bluetooth HM-10 y módulos pendientes

El periférico `USART2` (`PA2` TX, `PA3` RX, 115200 bps, 8N1) está inicializado en `main.c`, pero la integración de hardware y protocolo UART para el módulo Bluetooth **HM-10** (`RF20–RF21`), al igual que el menú de configuración (`RF14`) y los LEDs indicadores externos (`RF22`), se encuentran pendientes (**a completar**).

---

## Capítulo 3: Diseño e implementación

### 3.1 Arquitectura de hardware

El sistema se organiza alrededor de la placa **NUCLEO-F103RB**. La Figura 3.1 muestra el diagrama conceptual elaborado en la etapa de propuesta, mientras que la Figura 3.2 refleja la arquitectura de hardware **efectivamente implementada en el firmware actual** (corrigiendo la representación preliminar de la pantalla de juego a **dos matrices 8×8 = 16×8**, la interfaz de la **LCD 16×2 a GPIO paralelo de 4 bits en `D4`–`D9`**, el uso exclusivo de **I²C1 para la EEPROM**, la inclusión del control de alimentación `CN_FUENTE`, y distinguiendo los bloques pendientes).

<div align="center">
<img width="850" alt="Diagrama preliminar de propuesta" src="sistema.png" />
<p><em>Figura 3.1: Diagrama funcional preliminar elaborado en la etapa de Propuesta (referencia histórica: mostraba matriz 8×8, LCD en I²C, dip switches y LEDs indicadores).</em></p>
</div>

```mermaid
flowchart LR
    subgraph Entradas ["Entradas"]
        JOY["Joystick analógico (3,3 V)<br/>Eje X: PB0 (ADC1_IN8)<br/>Eje Y: PB1 (ADC1_IN9)"]
        BTN["Pulsadores (Pull-Up)<br/>SOUND: PB12<br/>PAUSE: PB13"]
    end

    subgraph MCU ["NUCLEO-F103RB (STM32F103RB @ 64 MHz)"]
        CORE["Super-Loop 1 ms (SysTick)<br/>Escrutar → Procesar → Actuar<br/>FSM + Lógica Snake 16×8"]
    end

    subgraph Salidas ["Salidas y Almacenamiento"]
        MAT["2× Matriz LED 8×8 (16×8)<br/>MAX7219 en cascada + 74HCT125<br/>SPI1 (PA5, PA7) + CS (PA4)"]
        LCD["LCD 16×2 (HD44780)<br/>GPIO paralelo 4 bits<br/>D4–D7 (PB5, PB4, PB10, PA8)<br/>RS=D8 (PA9), EN=D9 (PC7)"]
        BUZ["Buzzer piezoeléctrico<br/>TIM2_CH2 PWM (PA1)"]
        PWR["Control de fuente<br/>CN_FUENTE GPIO (PA0)"]
        EEP["EEPROM AT24C256C<br/>I²C1 @ 100 kHz<br/>SCL: PB8, SDA: PB9"]
    end

    subgraph Pendiente ["Pendiente en firmware / montaje (A completar)"]
        BT["Bluetooth HM-10 (UART)"]
        LEDS["LEDs indicadores externos"]
    end

    JOY -- "ADC1 + DMA1" --> CORE
    BTN -- "GPIO Input" --> CORE
    CORE -- "SPI1 (2 Mbit/s)" --> MAT
    CORE -- "GPIO 4 bits" --> LCD
    CORE -- "PWM" --> BUZ
    CORE -- "GPIO Output" --> PWR
    CORE <-- "I²C1" --> EEP
    CORE -. "A completar" .-> BT
    CORE -. "A completar" .-> LEDS
```

*Figura 3.2: Arquitectura de hardware implementada en el proyecto y bloques pendientes.*

### 3.2 Diseño del firmware

#### 3.2.1 Arquitectura de ejecución y organización modular

El punto de entrada en [`main.c`](tdse-tpf_code/Core/Src/main.c) inicializa la HAL, configura el reloj del sistema a 64 MHz, inicializa los periféricos (`GPIO`, `DMA`, `USART2`, `I2C1`, `SPI1`, `ADC1`, `TIM2`), ejecuta `app_init()` y entra en el bucle infinito invocando `app_update()`.

En [`app_it.c`](tdse-tpf_code/app/src/app_it.c), la interrupción `HAL_SYSTICK_Callback()` incrementa cada 1 ms el contador `g_app_tick_cnt`. Dentro de `app_update()` ([`app.c`](tdse-tpf_code/app/src/app.c)), el planificador verifica dicho contador bajo sección crítica (`CPSID i` / `CPSIE i`) y ejecuta las tareas periódicas en orden estricto **Escrutar–Procesar–Actuar**:

1. `task_sensor_update`: actualiza cada 1 ms las máquinas de estados de antirrebote de botones y cada 10 ms consulta el joystick.
2. `task_system_update`: procesa eventos de la cola circular, ejecuta la máquina de estados principal, avanza el juego en `PLAYING` y gestiona `task_system_storage_update()`.
3. `task_actuator_update`: actualiza la lógica sonora (`BUZZER_Task`), la pantalla LCD (`LCD_Task`) y el framebuffer de las matrices 16×8 (`MATRIX_Update`).

Para garantizar un arranque coherente, la tabla `task_init_cfg_list[]` inicializa en orden `SYSTEM` (carga configuración desde EEPROM) → `SENSOR` → `ACTUATOR` (habilita `CN_FUENTE`, inicializa matrices, buzzer y LCD). Asimismo, `app.c` incluye instrumentación basada en el contador de ciclos **DWT** (`dwt.h`) que registra para cada tarea las métricas `NOE`, `LET`, `BCET` y `WCET`, además del tiempo total de ciclo `g_app_runtime_us`.

**Tabla 3.1: Organización de módulos de aplicación en `tdse-tpf_code/app/`.**

| Archivo | Capa / Rol | Responsabilidad |
| :--- | :--- | :--- |
| `app.c`, `app.h`, `app_it.c`, `app_it.h` | Planificador | Base de tiempo `SysTick` (1 ms), *super-loop* y perfilado DWT. |
| `task_sensor.c`, `task_sensor_*.h` | Escrutar | Antirrebote de botones (50 ms) y muestreo periódico del joystick (10 ms). |
| `task_system.c`, `task_system_*.h` | Procesar | Cola circular de eventos (16 lugares), FSM principal, control de partida y persistencia. |
| `task_actuator.c`, `task_actuator_*.h` | Actuar | Traducción del estado a framebuffer 16×8, mensajes LCD y tonos del buzzer. |
| `game.c`, `game.h`, `game_types.h` | Lógica de juego | Estado del tablero `8×16`, movimiento, colisiones, victoria, puntaje y PRNG `Xorshift32`. |
| `joystick.c`, `joystick.h` | Driver sensor | `ADC1` + `DMA1` circular, filtro IIR (/4), histéresis y validación temporal (30 ms). |
| `buttons.c`, `buttons.h` | Driver sensor | Lectura directa de pines GPIO de `PAUSE` y `SOUND`. |
| `matrix.c`, `matrix.h` | Driver actuador | Control de 2× MAX7219 en cascada por `SPI1` (tablero `8×16`). |
| `lcd.c`, `lcd.h` | Driver actuador | Controlador HD44780 no bloqueante en modo paralelo de 4 bits (`D4`–`D9`). |
| `buzzer.c`, `buzzer.h` | Driver actuador | Generación de tonos PWM en `TIM2_CH2` sin esperas bloqueantes. |
| `power_control.c`, `power_control.h` | Driver actuador | Habilitación/deshabilitación segura de alimentación externa (`CN_FUENTE`). |
| `eeprom.c`, `eeprom.h` | Almacenamiento | Serialización con CRC-16, lectura síncrona y escritura asíncrona por páginas en `I2C1`. |
| `dwt.h`, `logger.c`, `logger.h`, `board.h` | Soporte / Diagnóstico | Conteo de ciclos DWT, trazas de depuración y definiciones de placa. |

#### 3.2.2 Máquina de estados principal

La FSM de `task_system.c` define cinco estados (`TASK_SYSTEM_STATE_MENU`, `PLAYING`, `PAUSED`, `GAME_OVER` y `SETUP`). Tanto la derrota por colisión como la victoria al completar el tablero transicionan a `TASK_SYSTEM_STATE_GAME_OVER` tras registrar el récord; `task_actuator` distingue ambos casos mediante `game->status == GAME_STATUS_WON` para emitir el tono de victoria.

```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> PLAYING: EV_SYS_PAUSE_PRESSED / task_system_start_game()
    PLAYING --> PAUSED: EV_SYS_PAUSE_PRESSED
    PAUSED --> PLAYING: EV_SYS_PAUSE_PRESSED
    PLAYING --> GAME_OVER: GAME_RESULT_COLLISION o GAME_RESULT_WON / update_records()
    GAME_OVER --> PLAYING: EV_SYS_PAUSE_PRESSED / task_system_start_game()

    PLAYING --> PLAYING: EV_SYS_JOYSTICK_* / GAME_SetDirection()
    MENU --> MENU: EV_SYS_SOUND_PRESSED / toggle_sound()
    PLAYING --> PLAYING: EV_SYS_SOUND_PRESSED / toggle_sound()
    PAUSED --> PAUSED: EV_SYS_SOUND_PRESSED / toggle_sound()
    GAME_OVER --> GAME_OVER: EV_SYS_SOUND_PRESSED / toggle_sound()
```

*Figura 3.3: Máquina de estados finitos implementada en `task_system_statechart()`. El estado `TASK_SYSTEM_STATE_SETUP` permanece reservado en código (**a completar**).*

Por su parte, `task_actuator_statechart()` alterna entre `ST_ACTUATOR_BLANK` (en `MENU` y `SETUP`) y `ST_ACTUATOR_DISPLAY` (en `PLAYING`, `PAUSED` y `GAME_OVER`).

#### 3.2.3 Lógica del juego

El módulo [`game.c`](tdse-tpf_code/app/src/game.c) opera sobre un tablero definido en [`game_types.h`](tdse-tpf_code/app/inc/game_types.h) con `GAME_ROWS = 8`, `GAME_COLS = 16` y `GAME_MAX_LENGTH = 128`. Al iniciar una partida (`GAME_Init()`), la serpiente comienza con longitud `3` en la fila `4`, columnas `8`, `7` y `6`, orientada hacia la derecha (`GAME_DIR_RIGHT`), y se genera la primera fruta mediante `GAME_GenerateFood()`.

`GAME_SetDirection()` valida que el juego esté en ejecución y rechaza cambios de dirección opuestos de 180° (`GAME_IsOppositeDirection()`). Cada período de avance, `GAME_Tick()` calcula la siguiente posición de la cabeza, verifica colisión con los bordes y con los segmentos del cuerpo (excluyendo el último segmento cuando no come porque la cola avanza simultáneamente), actualiza puntaje y longitud al comer, y selecciona una nueva celda libre de forma uniforme entre las celdas disponibles usando el generador pseudoaleatorio **Xorshift32** (`GAME_Random()`). Al iniciar cada partida desde `task_system_start_game()`, la semilla se perturba sumando `0x9E3779B9U`.

#### 3.2.4 Adquisición y filtrado del joystick

En [`joystick.c`](tdse-tpf_code/app/src/joystick.c), la lectura de `ADC1_IN8` (X) y `ADC1_IN9` (Y) corre continuamente por DMA circular. Cada 10 ms, `JOYSTICK_Task()` aplica el filtro IIR sobre cada eje:

$$y[n] = y[n-1] + \frac{x[n] - y[n-1]}{4}$$

Luego `JOYSTICK_DetectDirection()` determina el eje de mayor deflexión respecto de `2048` (`magnitude_x` vs. `magnitude_y`), aplica los umbrales de ingreso (`< 1200` izquierda/arriba, `> 2800` derecha/abajo) y mantiene la dirección previa dentro de la banda de histéresis (`< 1500` o `> 2500`). Finalmente, `JOYSTICK_UpdateDirection()` exige **30 ms** de estabilidad consecutiva antes de confirmar un cambio de dirección, y `task_sensor_joystick_update()` solo publica el evento `EV_SYS_JOYSTICK_*` cuando la dirección validada cambia respecto de la anterior.

#### 3.2.5 Antirrebote y eventos

Los pulsadores `PAUSE` (`PB13`) y `SOUND` (`PB12`) se escrutan cada 1 ms mediante la máquina de estados `ST_BTN_UP` → `ST_BTN_FALLING` → `ST_BTN_DOWN` → `ST_BTN_RISING` con `tick_max = 50` (50 ms). Los eventos `EV_SYS_PAUSE_PRESSED/RELEASED` y `EV_SYS_SOUND_PRESSED/RELEASED` se insertan en la cola circular de `task_system` (capacidad de 16 eventos, con contador `event_queue_overflow_count` para diagnóstico).

#### 3.2.6 Persistencia

El módulo [`eeprom.c`](tdse-tpf_code/app/src/eeprom.c) serializa un registro de 19 bytes a partir de `0x0000` en formato *little-endian* (Tabla 3.2):

**Tabla 3.2: Formato de datos persistentes en EEPROM (`0x0000`).**

| Desplazamiento | Tamaño | Campo | Descripción / Validación |
| :---: | :---: | :--- | :--- |
| `0x00` | 4 B | `magic` | Identificador `0x534E414B` (`"SNAK"`). |
| `0x04` | 1 B | `version` | Versión de formato (`1`). |
| `0x05` | 1 B | `difficulty` | Nivel de dificultad (`1` a `5`). |
| `0x06` | 2 B | `speed_ms` | Período de juego en ms (`50` a `2000`). |
| `0x08` | 1 B | `sound_enabled` | Estado del audio (`0` o `1`). |
| `0x09` | 2 B | `high_score` | Puntaje máximo histórico. |
| `0x0B` | 2 B | `last_score` | Último puntaje obtenido. |
| `0x0D` | 4 B | `games_played` | Contador de partidas finalizadas. |
| `0x11` | 2 B | `crc` | `CRC-16/CCITT-FALSE` sobre los 17 bytes previos. |

Las escrituras iniciadas al finalizar una partida o al conmutar `SOUND` se ejecutan de manera asíncrona (`HAL_I2C_Mem_Write_IT()`) respetando límites de página de 64 bytes y el tiempo interno de escritura de 6 ms (`EEPROM_WRITE_CYCLE_MS`). Si la EEPROM no responde en el inicio, el sistema continúa funcionando normalmente con valores por defecto en RAM.

#### 3.2.7 Presentación y sonido

`task_actuator_display_game()` compone un *framebuffer* de `8×16`, lo compara celda por celda contra `last_frame` y únicamente llama a `MATRIX_Update()` cuando existe al menos un píxel modificado. Por su parte, `task_actuator_lcd_update()` evita escrituras redundantes en el LCD enviando un nuevo texto solo cuando cambia el estado del sistema o el puntaje (`SNAKE / PULSE PAUSA`, `SCORE:%03u / ESTADO: JUGANDO`, `ESTADO: PAUSADO`, `SCORE:%03u / GAME OVER`, `SNAKE SETUP / CONFIGURACION`), delegando en `LCD_Task()` el volcado carácter a carácter sin bloquear el *super-loop*. El audio se gestiona de forma análoga mediante `BUZZER_PlayTone()` y `BUZZER_Task()`.

#### 3.2.8 Comunicación Bluetooth y configuración `SETUP`

**A completar:** implementar el driver y protocolo UART sobre `USART2` (o la instancia asignada al HM-10) para envío de puntaje/estado y recepción de comandos remotos, así como la lógica de navegación y edición de dificultad/velocidad dentro del estado `TASK_SYSTEM_STATE_SETUP`.

---

### 3.3 Esquema eléctrico y cableado

La Tabla 3.3 consolida la asignación exacta de pines verificada entre [conecciones.md](conecciones.md), [`main.h`](tdse-tpf_code/Core/Inc/main.h), [`main.c`](tdse-tpf_code/Core/Src/main.c) y [`tdse-tpf_code.ioc`](tdse-tpf_code/tdse-tpf_code.ioc).

**Tabla 3.3: Asignación completa de pines del STM32F103RB (NUCLEO-F103RB).**

| Módulo / Señal | Pin STM32 | Conector Nucleo | Interfaz / Configuración | Notas |
| :--- | :--- | :--- | :--- | :--- |
| EEPROM `SCL` | `PB8` | D15 | `I2C1_SCL` (100 kHz) | AT24C256C (dir. `0x50`) |
| EEPROM `SDA` | `PB9` | D14 | `I2C1_SDA` (100 kHz) | AT24C256C |
| Buzzer | `PA1` | A1 | `TIM2_CH2` (PWM) | Tonos 100–5000 Hz, 50 % duty |
| Control de fuente (`CN_FUENTE`) | `PA0` | A0 | GPIO Output (PP) | Inicia en LOW; habilita en `task_actuator_init` |
| Matrices 16×8 `SCK` | `PA5` | D13 | `SPI1_SCK` (2 Mbit/s) | Adaptar 3,3 V → 5 V (74HCT125) |
| Matrices 16×8 `MOSI` | `PA7` | D11 | `SPI1_MOSI` | Adaptar 3,3 V → 5 V (74HCT125) |
| Matrices 16×8 `CS` (`selection_sc`) | `PA4` | A2 | GPIO Output (PP) | Adaptar 3,3 V → 5 V (74HCT125) |
| `SPI1_MISO` | `PA6` | D12 | `SPI1_MISO` | Reservado por CubeMX (sin conexión a MAX7219) |
| Joystick eje X | `PB0` | A3 | `ADC1_IN8` + DMA1 | Alimentar joystick con 3,3 V |
| Joystick eje Y | `PB1` | CN10-24 | `ADC1_IN9` + DMA1 | Alimentar joystick con 3,3 V |
| Botón `SOUND` | `PB12` | CN10-16 | GPIO Input (Pull-Up) | Activo en bajo (`GPIO_PIN_RESET`) |
| Botón `PAUSE` | `PB13` | CN10-30 | GPIO Input (Pull-Up) | Activo en bajo (`GPIO_PIN_RESET`) |
| LCD dato `D4` | `PB5` | D4 | GPIO Output (Pull-Up) | Interfaz paralela 4 bits |
| LCD dato `D5` | `PB4` | D5 | GPIO Output (Pull-Up) | Interfaz paralela 4 bits |
| LCD dato `D6` | `PB10` | D6 | GPIO Output (Pull-Up) | Interfaz paralela 4 bits |
| LCD dato `D7` | `PA8` | D7 | GPIO Output (Pull-Up) | Interfaz paralela 4 bits |
| LCD `RS` (`D8`) | `PA9` | D8 | GPIO Output (Pull-Up) | Selección instrucción/dato |
| LCD `EN` (`D9`) | `PC7` | D9 | GPIO Output (Pull-Up) | Pulso de habilitación |
| UART `USART_TX` / `USART_RX` | `PA2` / `PA3` | ST-Link VCP | `USART2` (115200 bps) | Inicializado en `main.c`; HM-10 **a completar** |
| Botón usuario Nucleo (`B1`) | `PC13` | Placa Nucleo | `EXTI13` | Configurado por CubeMX, sin uso en app |
| SWD Debug (`TMS`, `TCK`, `SWO`) | `PA13`, `PA14`, `PB3` | ST-Link | Serial Wire | Depuración y DWT |

**Figura 3.4: Esquema eléctrico definitivo y fotografía del montaje sobre placa rígida.**

**A completar:** incorporar el esquemático eléctrico definitivo (incluyendo resistencias *pull-up* del bus I²C si no las provee el módulo EEPROM, adaptación de niveles 74HCT125 para las dos matrices MAX7219, circuito de `CN_FUENTE`, alimentación de 3,3 V del joystick y contraste del LCD) junto con fotografías del montaje final soldado sobre placa rígida.

### 3.4 Video y demostración

**Video de demostración:** **A completar** (agregar enlace al video final).

El video deberá demostrar en hardware real:
1. Arranque seguro en `MENU` (`LCD` mostrando `"SNAKE"` / `"PULSE PAUSA"` y matrices apagadas).
2. Inicio de partida con `PAUSE` y desplazamiento en las cuatro direcciones sobre la pantalla de **16×8** mediante el joystick (incluyendo rechazo de giro de 180°).
3. Recolección de comida, crecimiento de la serpiente, incremento de puntaje en el LCD y tono de buzzer.
4. Pausa y reanudación manteniendo el estado del tablero.
5. Fin de partida por colisión (o victoria), tono correspondiente y reinicio de una nueva partida.
6. Alternado de sonido con `SOUND` y recuperación de récord/configuración tras reinicio eléctrico desde la EEPROM.
7. Operación de Bluetooth / `SETUP` / LEDs indicadores únicamente si se completan e integran en la versión final.

---

## Capítulo 4: Ensayos y resultados

### 4.1 Pruebas funcionales

La Tabla 4.1 define el plan de pruebas funcionales derivado de la implementación actual del firmware. Todos los resultados observados sobre el hardware definitivo quedan **a completar** tras ejecutar los ensayos de laboratorio.

**Tabla 4.1: Matriz de pruebas funcionales del sistema.**

| ID | Ensayo | Procedimiento / Resultado esperado | Estado en firmware | Resultado observado y fecha |
| :---: | :--- | :--- | :--- | :--- |
| PF01 | Joystick y detección de 4 direcciones | Mover el joystick en los 4 sentidos; verificar estabilidad sin falsos disparos alrededor del centro. | Implementado (`joystick.c`) | A completar |
| PF02 | Rechazo de giro de 180° | Durante el avance, accionar dirección opuesta inmediata; la serpiente debe conservar su rumbo actual. | Implementado (`game.c`) | A completar |
| PF03 | Movimiento periódico | Verificar avance automático cada `250 ms` (o período almacenado en EEPROM). | Implementado (`task_system.c`) | A completar |
| PF04 | Recolección de comida y crecimiento | Dirigir la cabeza hacia la comida; verificar incremento de longitud, `score + 1` y aparición en celda libre. | Implementado (`game.c`) | A completar |
| PF05 | Colisión con bordes y cuerpo | Impactar contra límite de `16×8` o cuerpo propio; transición a `GAME_OVER` y tono de derrota. | Implementado (`game.c`, `task_system.c`) | A completar |
| PF06 | Victoria al completar el tablero | Llenar las 128 celdas (`GAME_MAX_LENGTH`); transición a `GAME_OVER` con `GAME_STATUS_WON` y tono de victoria (`1800 Hz`). | Implementado (`game.c`, `task_actuator.c`) | A completar |
| PF07 | Pausa, reanudación y reinicio | Accionar `PAUSE` (`PB13`) en `MENU`, `PLAYING`, `PAUSED` y `GAME_OVER`; verificar transiciones sin rebote. | Implementado (`task_sensor.c`, `task_system.c`) | A completar |
| PF08 | Visualización en 2× MAX7219 (16×8) | Verificar correspondencia física de filas `0..7` y columnas `0..15` (módulo lejano `0..7` y cercano `8..15`). | Implementado (`matrix.c`) | A completar |
| PF09 | Visualización en LCD 16×2 (`D4`–`D9`) | Verificar inicialización en 4 bits y actualización sin parpadeos de `SCORE` y mensajes de estado. | Implementado (`lcd.c`, `task_actuator.c`) | A completar |
| PF10 | Control de audio y buzzer PWM | Verificar tonos de comida (`1200 Hz`), derrota (`220 Hz`) y victoria (`1800 Hz`), y silencio inmediato con `SOUND` (`PB12`). | Implementado (`buzzer.c`, `task_system.c`) | A completar |
| PF11 | Persistencia en EEPROM AT24C256C | Completar partida, alternar sonido, reiniciar alimentación y comprobar recuperación de `high_score`, `last_score`, `games_played` y `sound_enabled` (y fallback en RAM si se desconecta). | Implementado (`eeprom.c`) | A completar |
| PF12 | Adaptación de niveles y etapa de potencia | Medir niveles lógicos en entradas del MAX7219 (74HCT125), alimentación 3,3 V del joystick y conmutación de `CN_FUENTE`. | Implementado (`power_control.c`) | A completar |
| PF13 | Menú `SETUP`, LEDs indicadores y Bluetooth | Verificar flujo de configuración, señalización LED y enlace UART con HM-10. | **A completar** en firmware | A completar |

### 4.2 Pruebas de integración

**A completar:** documentar los ensayos de integración completos con todos los periféricos conectados simultáneamente sobre la placa rígida definitiva, registrando configuración de prueba, secuencia de pasos, anomalías detectadas, soluciones aplicadas y evidencia multimedia (fotografías, capturas de osciloscopio/analizador lógico si aplica, y enlace al video).

**Evidencia multimedia disponible:** **A completar.**

### 4.3 Análisis de recursos y tiempos

El firmware incluye instrumentación de tiempos mediante el contador **DWT** (`dwt.h`) en `app.c`, que mide por cada tarea el último tiempo de ejecución (`LET`), el mejor caso (`BCET`), el peor caso (`WCET`), el número de ejecuciones (`NOE`) y el tiempo total del ciclo de 1 ms (`g_app_runtime_us`).

**Tabla 4.2: Medición de tiempos de ejecución por tarea (base de tiempo = 1000 µs).**

| Estructura / Tarea | Función medida | Período | BCET (µs) | LET (µs) | WCET (µs) | NOE |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| `task_dta_list[0]` | `task_sensor_update()` | 1 ms (joystick cada 10 ms) | A completar | A completar | A completar | A completar |
| `task_dta_list[1]` | `task_system_update()` | 1 ms | A completar | A completar | A completar | A completar |
| `task_dta_list[2]` | `task_actuator_update()` | 1 ms | A completar | A completar | A completar | A completar |
| `g_app_runtime_us` | Ciclo completo *Escrutar–Procesar–Actuar* | 1 ms | — | A completar | A completar | — |

**Uso de memoria (STM32F103RB):** ejecutar `arm-none-eabi-size` sobre el archivo `.elf` de la compilación definitiva para completar `.text`, `.data`, `.bss` y porcentajes de ocupación.

**Tabla 4.3: Ocupación de memoria Flash y RAM.**

| Recurso | Secciones consideradas | Uso medido (bytes) | Capacidad disponible | Ocupación (%) |
| :--- | :--- | :---: | :---: | :---: |
| Flash | `.text + .data` | A completar | 128 KiB (131 072 B) | A completar |
| RAM | `.data + .bss` | A completar | 20 KiB (20 480 B) | A completar |

### 4.4 Cumplimiento de requisitos

El resumen de cumplimiento preliminar por módulo figura en las Tablas 2.1 y 2.2. La declaración definitiva de cumplimiento total o parcial de cada requisito queda **a completar** una vez ejecutados los ensayos físicos de las secciones 4.1 a 4.3 y definidas las funcionalidades pendientes (`SETUP`, LEDs indicadores externos y Bluetooth HM-10).

---

## Capítulo 5: Conclusiones

**A completar:** redactar al finalizar la integración física y las mediciones de laboratorio, resumiendo los objetivos alcanzados, las decisiones de arquitectura (tablero 16×8 con dos matrices MAX7219, LCD 16×2 en paralelo de 4 bits, EEPROM I²C asíncrona y *super-loop* no bloqueante), los resultados medidos de tiempos y memoria, las limitaciones observadas y las líneas de mejora futura.

---

## Capítulo 6: Uso de herramientas de inteligencia artificial

**A completar:** detallar qué herramientas de inteligencia artificial fueron empleadas durante el desarrollo del código o la documentación, para qué tareas específicas se utilizaron y qué criterios de verificación, prueba y adaptación aplicó el equipo sobre los resultados obtenidos.

---

## Capítulo 7: Bibliografía y referencias

[1] Facultad de Ingeniería, Universidad de Buenos Aires. *TA134 – Taller de Sistemas Embebidos*. Material de cátedra.

[2] STMicroelectronics. *STM32F103x8 / STM32F103xB Medium-density performance line ARM-based 32-bit MCU Datasheet*. **A completar (URL consultada).**

[3] STMicroelectronics. *UM1724: STM32 Nucleo-64 boards (MB1136) User Manual*. **A completar (URL consultada).**

[4] STMicroelectronics. *UM1850: Description of STM32F1 HAL and low-layer drivers*. **A completar (URL consultada).**

[5] Maxim Integrated / Analog Devices. *MAX7219/MAX7221 Serially Interfaced, 8-Digit LED Display Drivers*. **A completar (URL consultada).**

[6] Microchip Technology. *AT24C256C 256-Kbit I²C Serial EEPROM Datasheet*. **A completar (URL consultada).**

[7] Hitachi / Compatibles. *HD44780U Dot Matrix Liquid Crystal Display Controller/Driver Datasheet*. **A completar (URL consultada).**

[8] Texas Instruments / Nexperia. *74HCT125 Quadruple Bus Buffer Gate with 3-State Outputs* (adaptación de niveles 3,3 V a 5 V). **A completar (URL consultada).**

[9] Documentación del módulo joystick analógico y del módulo Bluetooth HM-10 (si se integra en la versión final). **A completar.**
