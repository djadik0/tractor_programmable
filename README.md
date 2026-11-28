# Стендовая проверка мотора хода

Для проверки используются выводы:

| Сигнал | Вывод STM32 | Назначение |
| --- | --- | --- |
| PWM | PA0 / TIM2_CH1 | Скорость мотора |
| IN1 | PA1 / GPIO output | Вперёд: высокий уровень |
| IN2 | PA2 / GPIO output | Назад: высокий уровень |
| Второй PWM | PA8 / TIM1_CH1 | PWM второго мотора, без автоматического цикла |
| LED | PC13 | Мигание для индикации работающей программы |

После каждого включения программа автоматически повторяет цикл: вперёд 1 с, стоп 0,5 с, назад 1 с, стоп 0,5 с. Для мотора хода при движении задаётся PWM 700 при периоде 999. Перед сменой направления PWM выключается. Вперёд: IN1=1, IN2=0; назад: IN1=0, IN2=1; стоп: оба входа и PWM равны 0.

Ветка предназначена только для стендового теста: мотор будет циклически запускаться сразу после старта. Не используйте её как рабочую прошивку трактора. Входы драйвера должны соответствовать указанной таблице истинности.

## Настройка CubeMX

В `src/main.c` вручную настроены GPIOA и GPIOC, PA0 как TIM2_CH1 (AF1), PA8 как TIM1_CH1 (AF1), PA1/PA2 как выходы и PC13 как выход LED. Там же включаются тактирование TIM1/TIM2. Перегенерировать GPIO-настройки CubeMX для этих выводов не требуется. PA13/PA14 оставить под SWD.

Соединить GND платы и GND драйвера. PA0 подключить к PWM/EN входу драйвера, PA1/PA2 — к IN1/IN2. Мотор и его питание оставить на силовых клеммах драйвера. Логические входы драйвера должны принимать сигнал 3,3 В. Не соединять выводы мотора или моторное питание с GPIO STM32.

## Сборка проекта

В STM32CubeIDE должны быть исходники `src/main.c`, `src/tractor_top.c`, `src/tractor_pwm.c`, заголовки из `src/`, а также HAL, startup и GPIO MSP, созданные CubeMX. UART декодер в этом репозитории пока не подключён.

## Компьютерная проверка

Для проверки логики цикла на компьютере используется имитация HAL и таймера. Тестовая сборка запускает автоматический цикл из `main.c`:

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

