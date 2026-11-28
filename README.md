# Стенд управления двумя моторами

Для проверки используются два PWM выходa:

| Функция | Вывод STM32 | Назначение |
| --- | --- | --- |
| PWM хода | PA0 / TIM2_CH1 | Скорость мотора хода |
| Направление хода IN1 | PA1 / GPIO output | Вперёд: высокий уровень |
| Направление хода IN2 | PA2 / GPIO output | Назад: высокий уровень |
| PWM подъёма рычагов ковша | PA8 / TIM1_CH1 | Скорость второго мотора |

Для мотора хода код сначала ставит PWM в 0, меняет IN1/IN2, затем включает PWM 700 (период таймера 999). Вперёд: IN1=1, IN2=0; назад: IN1=0, IN2=1; стоп: оба входа 0 и PWM=0. Это предполагает обычный входной мост IN1/IN2; проверьте таблицу истинности конкретного драйвера.

Второй мотор получает PWM на PA8, но его направление пока не подключено. Наклон ковша и сервопривод руля в стендовый вариант не входят. Папка `tests/` имитирует HAL; компьютерные тесты проверяют оба PWM канала и уровни IN1/IN2, но не электрические сигналы на плате.

## Настройка CubeMX

Выбрать STM32F401RCT6, назначить PA0 как TIM2_CH1 PWM, PA8 как TIM1_CH1 PWM, PA1 и PA2 как GPIO Output Push-Pull. CubeMX должен включить GPIOA и тактирование TIM1/TIM2, а также сгенерировать alternate-function для PA0/PA8. PA13/PA14 оставить под SWD.

Соединить GND платы и GND драйвера. PA0 подключить к PWM/EN входу драйвера; PA1/PA2 — к IN1/IN2; мотор и его питание оставить на силовых клеммах драйвера. Уровни логики драйвера должны принимать 3,3 В STM32. Не соединять выводы мотора или моторное питание с GPIO.

## Сборка проекта

В STM32CubeIDE должны быть исходники `src/main.c`, `src/tractor_top.c`, `src/tractor_pwm.c` и доступны заголовки из `src/`. Также нужны созданные CubeMX файлы HAL, startup и GPIO MSP. UART приёмник пока не реализован: команды передаются в `Tractor_OnUartCommand()` из декодера.

Компьютерные тесты из PowerShell при установленном GCC:

```powershell
New-Item -ItemType Directory -Force build-test | Out-Null
gcc -std=c11 -Wall -Wextra -Werror -I tests -I src src/tractor_top.c src/tractor_pwm.c tests/test_pwm.c -o build-test/test_pwm.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка сборки test_pwm' }
./build-test/test_pwm.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка test_pwm' }
gcc -std=c11 -Wall -Wextra -Werror -DTEST_FULL_MAIN -Dmain=firmware_main -DTractor_Process=Test_Process -I tests -I src -c src/main.c -o build-test/main.o
if ($LASTEXITCODE -ne 0) { throw 'Ошибка сборки main.c' }
gcc -std=c11 -Wall -Wextra -Werror -DTEST_FULL_MAIN -I tests -I src src/tractor_top.c src/tractor_pwm.c tests/test_main.c build-test/main.o -o build-test/test_main.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка сборки test_main' }
./build-test/test_main.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка test_main' }
```
