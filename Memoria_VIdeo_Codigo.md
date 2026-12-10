<img width="762" height="292" alt="image" src="https://github.com/user-attachments/assets/f4169b6a-832d-42a4-a46d-fa6cc8cc8f36" />

# **Sistema de Riego Automático con Gestión de Viento (SRAGV) - INFORME FINAL**

**Autores:** Alex Delgado, Fabian Paredes, Kevin Laime. 
**Padrones:** 112250, 113724, 111621  
**Fecha:** 2do cuatrimestre 2026

---

Sí, siguiendo el estilo de tu ejemplo, podría quedar algo así:

## 0.1 Objetivo del Trabajo

El objetivo de este trabajo es diseñar e implementar un sistema embebido capaz de ejecutar el clásico videojuego Snake, permitiendo la interacción del usuario
mediante un joystick para controlar el desplazamiento de la serpiente en tiempo real.

La idea central consiste en desarrollar una aplicación que represente gráficamente el juego utilizando dos matrices LED de 8×8 conectadas para formar una única 
pantalla de 16×8 píxeles, mientras que una pantalla LCD se emplea para mostrar información adicional al usuario, como el nivel actual y la puntuación obtenida durante la partida.


El sistema deberá gestionar la lógica completa del juego, incluyendo la generación de manzanas en posiciones válidas, 
la detección de su consumo por parte de la serpiente y la actualización automática del estado de la partida. Cada vez que 
la serpiente consuma una manzana, su longitud aumentará en una unidad y la puntuación del jugador se incrementará en consecuencia.
Asimismo, el juego implementará un mecanismo de dificultad progresiva mediante el aumento gradual de la velocidad de desplazamiento de 
la serpiente a medida que el jugador avance de nivel, incrementando así la exigencia y el desafío de la partida.


El sistema contempla los siguientes estados de finalización del juego:

*  **Colisión con los bordes del tablero**: la serpiente abandona el área válida de juego.
*  **Autocolisión**: la cabeza de la serpiente entra en contacto con alguna parte de su propio cuerpo.
*  **Victoria**: la serpiente alcanza la longitud máxima posible dentro del área de juego disponible.

Como resultado esperado se obtiene un prototipo funcional que demuestra la integración de periféricos de entrada y salida en un sistema embebido, incluyendo lectura de 
joystick, manejo de matrices LED y pantalla LCD, implementación de lógica de videojuegos en tiempo real, gestión de niveles de dificultad y actualización dinámica de 
variables de estado como posición, longitud y puntuación.

