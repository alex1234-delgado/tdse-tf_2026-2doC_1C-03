SNAKE_STM32/
│
├── Core/
│   ├── Inc/
│   └── Src/
│
├── Sensors/
│   ├── joystick/
│   │   ├── joystick.h
│   │   └── joystick.c
│   │
│   └── buttons/
│       ├── buttons.h
│       └── buttons.c
│
├── Actuators/
│   ├── matrix/
│   │   ├── matrix.h
│   │   └── matrix.c
│   │
│   ├── lcd/
│   │   ├── lcd.h
│   │   └── lcd.c
│   │
│   ├── buzzer/
│   │   ├── buzzer.h
│   │   └── buzzer.c
│   │
│   └── power_control/
│       ├── power_control.h
│       └── power_control.c
│
├── Storage/
│   └── eeprom/
│
└── System/
    ├── task_sensor/
    │   ├── task_sensor.c
    │   ├── task_sensor_attribute.h
    │   └── task_sensor_interface.h
    │
    ├── task_system/
    │   ├── task_system.c
    │   ├── task_system_attribute.h
    │   └── task_system_interface.h
    │
    ├── task_actuator/
    │   ├── task_actuator.c
    │   ├── task_actuator_attribute.h
    │   └── task_actuator_interface.h
    │
    ├── game/
    │   ├── game_types.h
    │   ├── game.h
    │   └── game.c
    │
    └── scheduler/
        ├── app.c
        └── app.h
