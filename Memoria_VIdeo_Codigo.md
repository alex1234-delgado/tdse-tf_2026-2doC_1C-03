<div align="center">

<img width="300" alt="FIUBA" src="https://www.fi.uba.ar/images/logo-fiuba.png" />

*TA134 – Taller de Sistemas Embebidos*

# Memoria del Trabajo Final: Juego de la viborita "Snake"

Videojuego embebido desarrollado sobre una placa NUCLEO-F103RB, con control mediante joystick y visualización en matrices LED.

## Autores

| **Apellido, Nombre** | **Padrón** |
| -------------------- | ---------: |
| Delgado, Alex        | 112250     |
| Paredes, Fabian      | 113724     |
| Laime, Kevin         | 111621     |

*Docente:* [Completar]<br>
*Tutor:* [Completar]<br>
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

El objetivo del proyecto es desarrollar un videojuego embebido basado en Snake, ejecutado en una placa NUCLEO-F103RB con microcontrolador STM32F103RB. El jugador dirige una serpiente mediante un joystick analógico, recolecta comida y aumenta su puntaje. La partida finaliza al colisionar con los límites del tablero o con el cuerpo de la serpiente; también se contempla la victoria al completar el tablero.

El sistema representa el juego en una matriz LED controlada por MAX7219 y utiliza una pantalla LCD 16×2 para presentar el puntaje y el estado. Incluye además pulsadores para pausa/reinicio y sonido, un buzzer, y almacenamiento no volátil de configuración y récords mediante EEPROM. La propuesta incluye también comunicación Bluetooth, aunque esta funcionalidad permanece en desarrollo según el informe de avance.

El firmware está escrito en C, sin RTOS, y organiza el ciclo principal mediante un *super-loop* sincronizado por SysTick y el patrón Escrutar–Procesar–Actuar.

**Alcance efectivamente implementado y aspectos pendientes:** el informe de avance marca como implementados y probados el núcleo del juego, la matriz, la LCD y el sonido. El menú de configuración, la persistencia completa, algunos controles y la comunicación Bluetooth se encuentran parcialmente implementados o pendientes. La memoria final deberá actualizar estos estados luego de completar las pruebas y la integración.

> **Diferencia de dimensiones a resolver:** la propuesta y el informe de avance describen un área de juego de 8×8. El código actual define `GAME_ROWS = 8` y `GAME_COLS = 16`, y controla dos matrices MAX7219 de 8×8 para formar un tablero de 16×8. Las pruebas y la documentación final deben confirmar cuál es la configuración física definitiva.

### 1.2 Alternativas y proyectos comparables

Durante la selección se consideraron tres alternativas: Snake avanzado con STM32 y periféricos adicionales; una versión básica con STM32, joystick y matriz; y una versión básica con Arduino UNO. La propuesta seleccionó la primera por su potencial de integración y por permitir aplicar ADC, SPI, I²C, UART, PWM, SysTick y diseño modular.

La comparación ponderada y sus criterios se encuentran en la [Propuesta del proyecto](Propuesta.md). Completar aquí la comparación final con la solución efectivamente presentada.

### 1.3 Soluciones comerciales y antecedentes

Snake es un videojuego clásico que puede implementarse en distintas plataformas embebidas. Para el prototipo se eligió una representación de LEDs de baja resolución, con controles físicos y una interfaz complementaria en LCD.

[Completar con referencias verificadas a implementaciones comparables o productos comerciales relevantes, y explicar el criterio de selección.]

### 1.4 Comparación con el prototipo

El prototipo integra la lógica del juego con periféricos físicos en una placa STM32. A diferencia de una implementación limitada a la mecánica básica, se incorporaron o se proyectaron indicación sonora, persistencia de récords, visualización del estado en LCD y conectividad Bluetooth. La comparación definitiva debe distinguir las funciones demostradas de las que quedaron pendientes.

## Capítulo 2: Introducción específica

### 2.1 Requisitos del sistema

Las tablas siguientes sintetizan el estado informado el 13/11/2026 en el [Informe de Avance](Informe_de_Avance.md). Los estados describen ese corte de avance y no deben interpretarse automáticamente como validación final.

**Tabla 2.1: Requisitos funcionales principales.**

| ID | Requisito | Estado informado |
| :---: | :--- | :---: |
| RF01 | Representar serpiente y fruta en el área de juego. | 🟢 |
| RF02 | Controlar la dirección mediante joystick analógico. | 🟢 |
| RF03 | Avanzar automáticamente según la velocidad del juego. | 🟢 |
| RF04–RF05 | Aumentar longitud y puntaje al comer; generar nueva comida. | 🟢 |
| RF06–RF08 | Detectar colisiones, finalizar y permitir reiniciar la partida. | 🟢 |
| RF09 | Mostrar el juego en la matriz LED. | 🟢 |
| RF10 | Mostrar puntaje, velocidad, menú y estados en LCD 16×2. | 🟢 |
| RF11–RF12 | Interpretar las cuatro direcciones y rechazar giros de 180°. | 🟡 |
| RF13 | Pausar, reanudar o reiniciar mediante pulsadores. | 🟡 |
| RF14–RF15 | Configurar dificultad y habilitar/deshabilitar sonido. | 🟡 / 🔴 |
| RF16–RF18 | Guardar, consultar y actualizar el récord en memoria no volátil. | 🟡 |
| RF19 | Indicar eventos del juego mediante buzzer. | 🟢 |
| RF20–RF21 | Transmitir estado y recibir comandos por Bluetooth. | 🟡 / 🔴 |
| RF22 | Señalizar estados principales mediante LEDs indicadores. | 🟢 |

**Tabla 2.2: Requisitos no funcionales.**

| ID | Requisito | Estado informado |
| :---: | :--- | :---: |
| RNF01 | Firmware en C para STM32F103RB, sin RTOS. | 🟢 |
| RNF02–RNF04 | Arquitectura Escrutar–Procesar–Actuar, FSM y *super-loop* con SysTick. | 🟢 |
| RNF05 | Evitar retardos bloqueantes para temporizar el juego. | 🟢 |
| RNF06 | Antirrebote por software para los pulsadores. | 🟢 |
| RNF07 | Arranque en un estado seguro. | 🟢 |
| RNF08 | Montaje final sobre placa rígida con conexiones fijadas. | 🟡 |
| RNF09 | Firmware modular, con nombres claros. | 🟢 |
| RNF10 | Respetar protocolos eléctricos y temporales de los periféricos. | 🟡 |

**Tabla 2.3: Integración de hardware según el informe de avance.**

| Componente | Función | Estado informado |
| :--- | :--- | :---: |
| NUCLEO-F103RB | Procesamiento y control del sistema. | 🟢 |
| Joystick analógico | Selección de dirección mediante ADC. | 🟢 |
| Dos matrices 8×8 con MAX7219 | Representación del tablero. | 🟢 |
| LCD 16×2 | Puntaje, menús y mensajes. | 🟡 |
| Pulsadores | Pausa, reanudación y reinicio. | 🟡 |
| LEDs indicadores | Señalización de estados. | 🟡 |
| Buzzer | Efectos sonoros mediante PWM. | 🟡 |
| HM-10 | Comunicación Bluetooth por UART. | 🟡 |
| EEPROM | Configuración y récord. | 🟡 |

**Leyenda:** 🟢 implementado; 🟡 en proceso o parcialmente integrado; 🔴 no implementado. En la versión final se debe agregar evidencia de prueba y actualizar cada estado.

### 2.2 Casos de uso

#### Caso de uso 1: iniciar y jugar una partida

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el pulsador de pausa/inicio desde el menú. |
| Precondiciones | El sistema está inicializado y la matriz está disponible. |
| Flujo principal | El sistema inicia la serpiente y la comida; el joystick determina la dirección; la serpiente avanza periódicamente y la matriz actualiza la representación. Al comer, aumenta el puntaje y se genera otra posición para la comida. |
| Alternativas | Una colisión contra el borde o el cuerpo finaliza la partida. Si se completa el tablero, se declara la victoria. |

#### Caso de uso 2: pausar y reanudar

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el botón de pausa durante una partida. |
| Flujo principal | El sistema pasa de JUGANDO a PAUSADO, mantiene visible el tablero y detiene el avance. Una nueva pulsación reanuda el juego. |
| Estado | La transición está implementada en la FSM; verificar y documentar el comportamiento en el montaje final. |

#### Caso de uso 3: finalizar y comenzar otra partida

| Elemento | Definición |
| :--- | :--- |
| Disparador | La serpiente colisiona, completa el tablero o el usuario solicita reiniciar desde el menú o GAME OVER. |
| Flujo principal | Se presenta el resultado en LCD, se conserva la última imagen en la matriz y se actualizan las estadísticas persistentes cuando la EEPROM está disponible. El usuario puede iniciar otra partida. |
| Estado | La lógica de colisión, victoria y reinicio está presente en el firmware; completar con resultados de ensayos. |

#### Caso de uso 4: cambiar el sonido

| Elemento | Definición |
| :--- | :--- |
| Disparador | El usuario presiona el botón SOUND. |
| Flujo principal | El sistema alterna la habilitación del buzzer y marca la configuración para guardarla en EEPROM. |
| Estado | La lógica está presente en el firmware. La persistencia y el comportamiento ante EEPROM no disponible deben verificarse. |

### 2.3 Módulos y tecnologías

#### 2.3.1 NUCLEO-F103RB

Placa de desarrollo basada en el STM32F103RB, que ejecuta la lógica de juego y coordina los periféricos. El proyecto utiliza STM32CubeIDE y la biblioteca HAL.

#### 2.3.2 Joystick analógico

El joystick se conecta a dos canales ADC: PB0/ADC1_IN8 para X y PB1/ADC1_IN9 para Y. La adquisición se realiza por DMA circular; el firmware aplica un filtro IIR, umbrales con histéresis y validación temporal de dirección.

#### 2.3.3 Matriz LED y MAX7219

Dos controladores MAX7219 manejan dos módulos 8×8 mediante SPI1. El código compone un framebuffer de 8×16 y actualiza los píxeles modificados. Se requiere adaptar niveles lógicos de 3,3 V a 5 V según las notas de conexionado; confirmar el circuito de adaptación usado en el montaje final.

#### 2.3.4 Pantalla LCD 16×2

La LCD muestra el puntaje y el estado de la aplicación (menú, juego, pausa y fin de partida). Según el archivo de conexiones, utiliza los pines D4 a D9; completar con el modelo del módulo, el modo de interfaz y la asignación exacta de señales.

#### 2.3.5 Pulsadores

Los botones PAUSE (PB13) y SOUND (PB12) se leen como entradas digitales. El firmware implementa antirrebote por software con una ventana de 50 ms.

#### 2.3.6 Buzzer

El buzzer se controla con PWM en TIM2_CH2, pin PA1. El firmware define tonos diferenciados para comida, fin de partida y victoria, con duración no bloqueante.

#### 2.3.7 EEPROM

El firmware contempla una EEPROM AT24C256C por I²C, con SCL en PB8 y SDA en PB9. Se guardan ajustes de dificultad/velocidad/sonido y estadísticas de récord, última puntuación y partidas jugadas. El formato incluye identificador, versión y CRC-16; las escrituras asíncronas se avanzan desde una tarea periódica. Confirmar modelo físico, capacidad y ensayos de persistencia.

#### 2.3.8 Bluetooth HM-10

La propuesta contempla un módulo HM-10 conectado por UART para comunicar estadísticas y recibir comandos. El informe de avance lo registra como parcialmente implementado; no se debe describir como funcional hasta completar y probar el protocolo.

## Capítulo 3: Diseño e implementación

### 3.1 Arquitectura de hardware

El sistema se organiza alrededor de la placa NUCLEO-F103RB. Las entradas incluyen joystick y pulsadores; las salidas incluyen dos matrices MAX7219, LCD y buzzer. La EEPROM se conecta por I²C. La Figura 3.1 presenta un diagrama funcional preliminar.

<div align="center">
<img width="900" alt="Arquitectura de hardware de Snake" src="sistema.png" />
<p><em>Figura 3.1: Diagrama funcional de hardware (revisar las interfaces indicadas para que coincidan con el conexionado implementado).</em></p>
</div>

La Figura 3.1 es conceptual: la asignación real debe validarse con [conecciones.md](conecciones.md) y el archivo de configuración del proyecto. En particular, el documento de conexiones indica EEPROM por I²C, mientras que el gráfico representa la LCD como I²C; confirmar si comparten bus y si la LCD dispone de adaptador.

### 3.2 Diseño del firmware

#### 3.2.1 Arquitectura de ejecución

El programa principal ejecuta tareas periódicas cada 1 ms, sincronizadas mediante SysTick, en un *super-loop* sin RTOS. `app.c` coordina las tareas en el orden:

1. `task_sensor_update`: escruta botones y actualiza el joystick cada 10 ms.
2. `task_system_update`: procesa eventos, actualiza la máquina de estados y avanza la lógica del juego.
3. `task_actuator_update`: actualiza matriz, LCD y buzzer.

La tarea de sistema procesa eventos desde una cola circular de tamaño fijo. El movimiento del juego se realiza cada 250 ms por defecto; si se carga una configuración válida desde EEPROM, se utiliza la velocidad almacenada.

#### 3.2.2 Máquina de estados

La FSM principal contiene los estados MENU, PLAYING, PAUSED, GAME_OVER y SETUP. El flujo implementado para el juego principal es:

```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> PLAYING: PAUSE / iniciar partida
    PLAYING --> PAUSED: PAUSE
    PAUSED --> PLAYING: PAUSE
    PLAYING --> GAME_OVER: colisión o victoria
    GAME_OVER --> PLAYING: PAUSE / nueva partida
    PLAYING --> PLAYING: dirección válida del joystick
    MENU --> MENU: SOUND / alternar sonido
    PLAYING --> PLAYING: SOUND / alternar sonido
    PAUSED --> PAUSED: SOUND / alternar sonido
    GAME_OVER --> GAME_OVER: SOUND / alternar sonido
```

El estado SETUP está reservado en el código y todavía no cuenta con flujo de configuración implementado. Los giros de 180° se rechazan en la lógica de juego. Completar el diagrama con las transiciones finales y capturas o referencias a los módulos correspondientes.

#### 3.2.3 Lógica del juego

La lógica principal está en `app/src/game.c`. La estructura `GameData` contiene las posiciones de la serpiente, su longitud, puntaje, comida, dirección, estado y semilla pseudoaleatoria. `GAME_Tick()` calcula el siguiente movimiento, verifica límites y autocolisión, desplaza el cuerpo y genera nueva comida en una celda libre. La longitud máxima se define como el total de celdas del tablero configurado.

#### 3.2.4 Adquisición y filtrado del joystick

El módulo `app/src/joystick.c` inicia la calibración del ADC y la lectura por DMA. Cada tarea del joystick aplica un filtro IIR con divisor 4, detecta la dirección usando umbrales e histéresis, y exige estabilidad temporal antes de aceptar un cambio. La tarea de sensores consulta el módulo cada 10 ms y publica eventos cuando cambia la dirección.

#### 3.2.5 Antirrebote y eventos

Los pulsadores se procesan con máquinas de estado y una ventana de 50 ms. Al confirmar una pulsación o liberación se genera el evento correspondiente, que se coloca en la cola de eventos de la tarea de sistema.

#### 3.2.6 Persistencia

La EEPROM guarda la configuración de sonido y velocidad/dificultad, junto con récord, último puntaje y cantidad de partidas. El firmware valida el identificador, la versión, el rango de parámetros y el CRC. Las escrituras del juego se gestionan de forma asíncrona; si la EEPROM no responde, se conserva el funcionamiento del juego con datos por defecto en RAM.

#### 3.2.7 Presentación y sonido

La tarea de actuadores traduce el estado del juego a un framebuffer para las matrices, refresca la LCD cuando cambia el estado o el puntaje y produce tonos de duración finita en eventos relevantes. El buzzer se controla sin retardos bloqueantes.

#### 3.2.8 Comunicación Bluetooth

Completar esta subsección cuando se encuentre implementado y probado el intercambio UART: periférico utilizado, formato de mensajes, comandos admitidos, temporización y manejo de errores. Hasta entonces, mantenerlo como funcionalidad pendiente.

### 3.3 Esquema eléctrico y cableado

El conexionado preliminar se documenta en [conecciones.md](conecciones.md). La Tabla 3.1 resume las conexiones conocidas.

**Tabla 3.1: Asignación preliminar de pines.**

| Módulo/señal | Pin STM32 | Interfaz |
| :--- | :--- | :--- |
| EEPROM SCL | PB8 (D15) | I²C |
| EEPROM SDA | PB9 (D14) | I²C |
| Buzzer | PA1 (A1) | TIM2_CH2 / PWM |
| Habilitación de fuente | PA0 (A0) | GPIO |
| MAX7219 SCK | PA5 (D13) | SPI1_SCK |
| MAX7219 MOSI | PA7 (D11) | SPI1_MOSI |
| Selección de matriz | PA4 (A2) | GPIO |
| Joystick X | PB0 | ADC1_IN8 |
| Joystick Y | PB1 | ADC1_IN9 |
| Botón SOUND | PB12 | GPIO |
| Botón PAUSE | PB13 | GPIO |
| LCD | D4–D9 | Por confirmar |

**Figura 3.2: [Agregar fotografía o diagrama exportado del conexionado final].**

El conexionado textual preliminar está disponible en [conecciones.md](conecciones.md). Para la entrega, agregar una fotografía o un diagrama exportado como figura.

### 3.4 Video y demostración

**Video de demostración:** [Agregar enlace al video final].

La demostración debería mostrar el arranque, control de dirección, recolección de comida, actualización del puntaje, pausa/reanudación, colisión, reinicio y efectos sonoros. Incluir la persistencia y Bluetooth únicamente si se verifican en el hardware final.

## Capítulo 4: Ensayos y resultados

### 4.1 Pruebas funcionales

La siguiente matriz parte del estado declarado en el informe de avance. En la memoria final, reemplazar los estados de avance por evidencia reproducible (procedimiento, resultado observado y fecha).

**Tabla 4.1: Ensayos funcionales por completar o documentar.**

| Ensayo | Resultado esperado | Estado al informe de avance |
| :--- | :--- | :---: |
| Lectura de joystick y detección de cuatro direcciones | Generar la dirección correspondiente sin inestabilidad. | 🟢 / 🟡 |
| Rechazo de giro de 180° | Mantener el rumbo ante una dirección opuesta inmediata. | 🟡 |
| Movimiento periódico de serpiente | Actualizar el tablero según el intervalo configurado. | 🟢 |
| Recolección de comida | Aumentar longitud y puntaje y ubicar nueva comida libre. | 🟢 |
| Colisión con bordes y cuerpo | Terminar la partida y mostrar GAME OVER. | 🟢 |
| Victoria al completar el tablero | Finalizar la partida con estado de victoria. | [Completar] |
| Pausa, reanudación y reinicio | Cambiar de estado sin perder la partida pausada; iniciar nueva partida al reiniciar. | 🟡 |
| LCD y matriz LED | Mostrar el estado y la partida correctamente. | 🟢 (matriz); 🟡 (LCD) |
| Sonidos de juego y fin de partida | Emitir tonos configurados sin bloquear la ejecución. | 🟢 |
| Guardado y recuperación EEPROM | Recuperar velocidad, sonido y récord tras reinicio. | 🟡 |
| Bluetooth | Transmitir datos y aceptar comandos definidos. | 🟡 / 🔴 |
| Montaje y adaptación de niveles lógicos | Operar de manera estable y eléctricamente compatible. | 🟡 |

### 4.2 Pruebas de integración

Documentar las pruebas realizadas con todos los módulos conectados. Para cada ensayo registrar configuración, pasos, resultado, incidencias y evidencia (fotografía, captura o video).

**Evidencia disponible:** [Agregar enlace al video y fotografías del prototipo final].

### 4.3 Análisis de recursos y tiempos

El proyecto incluye instrumentación de tiempo de ejecución con el contador DWT en `app.c`. Para completar esta sección, medir el tiempo de ejecución de cada tarea, el WCET y el tiempo total de ciclo con el sistema integrado. No se incluyen valores numéricos hasta obtener mediciones reproducibles.

**Uso de memoria:** ejecutar el reporte de tamaño sobre el ELF de la versión final y documentar `.text`, `.data` y `.bss`, junto con la capacidad de Flash y RAM del STM32F103RB.

| Recurso | Uso medido | Capacidad | Ocupación |
| :--- | ---: | ---: | ---: |
| Flash | [Medir] | 128 KiB | [Calcular] |
| RAM | [Medir] | 20 KiB | [Calcular] |

### 4.4 Cumplimiento de requisitos

La Tabla 2.1 y la Tabla 2.2 resumen el estado al informe de avance. La tabla final de cumplimiento debe actualizarse con las pruebas de las secciones 4.1 a 4.3, identificando explícitamente requisitos no implementados o parcialmente cumplidos.

## Capítulo 5: Conclusiones

[Completar al finalizar la integración. Resumir los objetivos alcanzados, las decisiones de diseño, los resultados de las pruebas, las limitaciones —incluidas las diferencias de dimensiones y funciones pendientes— y posibles mejoras futuras.]

## Capítulo 6: Uso de herramientas de inteligencia artificial

[Declarar las herramientas de IA utilizadas, para qué tareas se emplearon y cómo el equipo verificó, adaptó o descartó sus resultados. Si no se utilizaron, indicarlo explícitamente.]

## Capítulo 7: Bibliografía y referencias

[1] Facultad de Ingeniería, Universidad de Buenos Aires. *Taller de Sistemas Embebidos*. Material de la asignatura.

[2] STMicroelectronics. *STM32F103xB Datasheet*. [Agregar URL consultada].

[3] STMicroelectronics. *STM32 Nucleo-64 boards (MB1136) User Manual*. [Agregar URL consultada].

[4] Maxim Integrated / Analog Devices. *MAX7219/MAX7221 Serially Interfaced, 8-Digit LED Display Drivers*. [Agregar URL consultada].

[5] Microchip Technology. *AT24C256C 256-Kbit I²C Serial EEPROM Datasheet*. [Agregar URL consultada].
[6] [Agregar documentación consultada para el joystick, LCD, módulo HM-10 y bibliotecas de firmware].

