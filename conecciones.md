**MEMORIA_EEPROM**

PB8(D15) -> SCL
PB9(D14) -> SDA

**buzzer**
PA1(A1) ->  TIM2_CH2

**controlador_fuente**

PA0(A0) -> CN_FUENTE

**TABLERO_DE_JUEGO**

(observacion, tenemos que conseguir el integrado 74HCT125 para adaptar los niveles de 3,3 V de la placa a 5 V que son con los que trabaja el micro de la matriz -- se consigue en: Av. Rivadavia 2458)

PA5(D13) -> SPI1_SCK
PA7(D11) -> SPI1_MOSI
PA4(A2) -> selection_sc

**JOYSTICK**

(obs: siempre alimentado con 3,3 V, no con 5 V)

PB0(A03) -> ADC1_IN8
PB1(cn10-24) -> ADC1_IN9

**PANTALLA_LCD**

D4 al D9 (configuracion en tp_3)

**BOTONES**

*sound*
PB12 -> SOUND

*pause*
PB13 -> PAUSE














