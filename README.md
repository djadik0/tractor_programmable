# Стендовая проверка мотора хода

Для проверки используются выводы:

| Сигнал | Вывод STM32 | Назначение |
| --- | --- | --- |
| PWM | PA0 / TIM2_CH1 | Скорость мотора |
| IN1 | PA1 / GPIO output | Вперёд: высокий уровень |
| IN2 | PA2 / GPIO output | Назад: высокий уровень |
| Второй PWM | PA8 / TIM1_CH1 | PWM второго мотора, без автоматического цикла |
| LED | PC13 | Мигание для индикации работающей программы |
| Датчик Холла KY-003 | PB5 / GPIO input | Пауза цикла, пока датчик видит магнит |

После каждого включения программа автоматически повторяет цикл: вперёд 1 с, стоп 0,5 с, назад 1 с, стоп 0,5 с. Для мотора хода при движении задаётся PWM 700 при периоде 999. Перед сменой направления PWM выключается. Вперёд: IN1=1, IN2=0; назад: IN1=0, IN2=1; стоп: оба входа и PWM равны 0.

Когда датчик на PB5 срабатывает, команда мотора немедленно переключается на стоп, а длительность текущей фазы цикла замораживается. Пока магнит у датчика, мотор остаётся выключенным. После снятия магнита та же фаза продолжается с оставшимся временем. Светодиод PC13 продолжает мигать, показывая, что программа работает.

Схема изделия указывает модуль KY-003, питание датчиков B1–B4 от +5 В и сигнальные GPIO PA15, PB3–PB5. Для теста одного датчика выбран PB5. На модуле подключить `+` к +5 В, `-` к общему GND, `S` к PB5. Код считает активным LOW. STM32F401RCT6 допускает 5 В на цифровом входе PB5; GPIO настраивается как цифровой вход. Не подключать выход S к выводу питания 3,3 В или к линиям PA13/PA14 SWD.

Ветка предназначена только для стендового теста: мотор будет циклически запускаться сразу после старта. Не используйте её как рабочую прошивку трактора. Входы драйвера должны соответствовать указанной таблице истинности.

## Настройка CubeMX

Выбрать STM32F401RCT6 и назначить PA0 как TIM2_CH1 PWM, PA8 как TIM1_CH1 PWM, PA1 и PA2 как GPIO Output Push-Pull, PB5 как GPIO_Input. CubeMX должен включить GPIOA/GPIOB и тактирование TIM1/TIM2, а также сгенерировать alternate-function для PA0/PA8. PA13/PA14 оставить под SWD.

Соединить GND платы и GND драйвера. PA0 подключить к PWM/EN входу драйвера, PA1/PA2 — к IN1/IN2. Мотор и его питание оставить на силовых клеммах драйвера. Логические входы драйвера должны принимать сигнал 3,3 В. Не соединять выводы мотора или моторное питание с GPIO STM32.

## Сборка проекта

В STM32CubeIDE должны быть исходники `src/main.c`, `src/tractor_top.c`, `src/tractor_pwm.c`, `src/tractor_hall.c`, заголовки из `src/`, а также HAL, startup и GPIO MSP, созданные CubeMX. UART декодер в этом репозитории пока не подключён.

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
gcc -std=c11 -Wall -Wextra -Werror -DTEST_FULL_MAIN -I tests -I src src/tractor_top.c src/tractor_pwm.c src/tractor_hall.c tests/test_main.c build-test/main.o -o build-test/test_main.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка сборки test_main' }
./build-test/test_main.exe
if ($LASTEXITCODE -ne 0) { throw 'Ошибка test_main' }
```
