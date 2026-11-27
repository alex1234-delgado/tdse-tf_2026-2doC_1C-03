################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../app/src/app.c \
../app/src/app_it.c \
../app/src/buttons.c \
../app/src/buzzer.c \
../app/src/eeprom.c \
../app/src/game.c \
../app/src/joystick.c \
../app/src/lcd.c \
../app/src/logger.c \
../app/src/matrix.c \
../app/src/power_control.c \
../app/src/task_actuator.c \
../app/src/task_sensor.c \
../app/src/task_system.c 

OBJS += \
./app/src/app.o \
./app/src/app_it.o \
./app/src/buttons.o \
./app/src/buzzer.o \
./app/src/eeprom.o \
./app/src/game.o \
./app/src/joystick.o \
./app/src/lcd.o \
./app/src/logger.o \
./app/src/matrix.o \
./app/src/power_control.o \
./app/src/task_actuator.o \
./app/src/task_sensor.o \
./app/src/task_system.o 

C_DEPS += \
./app/src/app.d \
./app/src/app_it.d \
./app/src/buttons.d \
./app/src/buzzer.d \
./app/src/eeprom.d \
./app/src/game.d \
./app/src/joystick.d \
./app/src/lcd.d \
./app/src/logger.d \
./app/src/matrix.d \
./app/src/power_control.d \
./app/src/task_actuator.d \
./app/src/task_sensor.d \
./app/src/task_system.d 


# Each subdirectory must supply rules for building sources it contributes
app/src/%.o app/src/%.su app/src/%.cyclo: ../app/src/%.c app/src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../app/inc -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-app-2f-src

clean-app-2f-src:
	-$(RM) ./app/src/app.cyclo ./app/src/app.d ./app/src/app.o ./app/src/app.su ./app/src/app_it.cyclo ./app/src/app_it.d ./app/src/app_it.o ./app/src/app_it.su ./app/src/buttons.cyclo ./app/src/buttons.d ./app/src/buttons.o ./app/src/buttons.su ./app/src/buzzer.cyclo ./app/src/buzzer.d ./app/src/buzzer.o ./app/src/buzzer.su ./app/src/eeprom.cyclo ./app/src/eeprom.d ./app/src/eeprom.o ./app/src/eeprom.su ./app/src/game.cyclo ./app/src/game.d ./app/src/game.o ./app/src/game.su ./app/src/joystick.cyclo ./app/src/joystick.d ./app/src/joystick.o ./app/src/joystick.su ./app/src/lcd.cyclo ./app/src/lcd.d ./app/src/lcd.o ./app/src/lcd.su ./app/src/logger.cyclo ./app/src/logger.d ./app/src/logger.o ./app/src/logger.su ./app/src/matrix.cyclo ./app/src/matrix.d ./app/src/matrix.o ./app/src/matrix.su ./app/src/power_control.cyclo ./app/src/power_control.d ./app/src/power_control.o ./app/src/power_control.su ./app/src/task_actuator.cyclo ./app/src/task_actuator.d ./app/src/task_actuator.o ./app/src/task_actuator.su ./app/src/task_sensor.cyclo ./app/src/task_sensor.d ./app/src/task_sensor.o ./app/src/task_sensor.su ./app/src/task_system.cyclo ./app/src/task_system.d ./app/src/task_system.o ./app/src/task_system.su

.PHONY: clean-app-2f-src

