# Управление двигателями трактора Т43

Рабочая ветка `dev` содержит аппаратный слой для трёх каналов L298N на STM32F401RCT6. Сразу после включения все выходы остаются выключенными. Двигатели запускаются только после команды, переданной через `Tractor_OnUartCommand()`; приём UART-пакетов и декодер пока не подключены.

## Распиновка двигателей

| Узел схемы | PWM STM32 | Входы направления L298N | Команды |
| --- | --- | --- | --- |
| Мотор хода M1 | PA0 / TIM2_CH1 | IN1=PA1, IN2=PA2 | DRIVE_FORWARD, DRIVE_REVERSE, DRIVE_STOP |
| Моторы подъёма M2 и M3 (вместе) | PA8 / TIM1_CH1 | IN3=PA3, IN4=PA4 | BOOM_UP, BOOM_DOWN, BOOM_STOP |
| Мотор ковша M4 | PA6 / TIM3_CH1 | IN1=PA5, IN2=PA7 на втором L298N | BUCKET_UP, BUCKET_DOWN, BUCKET_STOP |

M2 и M3 подключаются к одному каналу OUT3/OUT4 первого L298N и управляются одновременно, как показано на схеме. Три канала PWM запускаются независимо. Для каждого направления сначала сбрасывается PWM, затем выставляются входы направления и включается PWM. `STOP_ALL` отключает PWM всех трёх каналов и сбрасывает входы направления.

Скорость в текущем драйвере фиксированная: compare=700 при периоде 999 (70 % заполнения). Пока источник команд не подключён, программа безопасно ждёт; автоматического тестового цикла и датчика Холла в `dev` нет. Ограничители подъёма и ковша пока также не подключены.

## CubeMX для STM32F401RCT6

Настроить выводы в том же `.ioc` проекта:

| Вывод | Режим |
| --- | --- |
| PA0 | TIM2_CH1, PWM Generation CH1 |
| PA8 | TIM1_CH1, PWM Generation CH1 |
| PA6 | TIM3_CH1, PWM Generation CH1 |
| PA1, PA2, PA3, PA4, PA5, PA7 | GPIO Output Push-Pull, без подтяжки |
| PA9, PA10 | оставить свободными для USART1 и будущего HC-05 |

Включить TIM1, TIM2 и TIM3. Для каждого PWM задан `Prescaler=7`, `Counter Period=999`, Pulse=0; при текущем HSI 16 МГц это даёт частоту PWM 2 кГц. После генерации CubeMX должен включить тактирование таймеров и настроить alternate function для PA0, PA8 и PA6 в `HAL_TIM_MspPostInit`. PA13/PA14 оставить для SWD.

Документ также приводит PA2/PA3 как USART2 для стендового соединения с КПА. В выбранной распиновке эти выводы заняты входами направления моторов; USART2 одновременно использовать нельзя. Для будущего Bluetooth в изделии документация указывает USART1 на PA9/PA10.

На каждом L298N подключить PWM к ENA/ENB, а два GPIO направления — к соответствующим IN. Если на EN-входе стоит перемычка, снять её, чтобы PWM управлял скоростью. Соединить общий GND STM32 и драйверов. Моторы и их силовое питание подключать только к выходам и силовым клеммам драйверов, не к выводам STM32.

## Передача команд

В бесконечном цикле `main()` постоянно вызывается `Tractor_Process()`. Будущий декодер UART должен преобразовывать принятые пакеты в значения `TractorCommand` и вызывать `Tractor_OnUartCommand(command)`. Команды направления и остановки уже маршрутизируются к PWM/GPIO. Команды рулевого сервопривода не входят в текущую проверку двигателей.

## Компьютерные C-тесты

Тесты используют имитацию STM32 HAL и проверяют логику драйверов, а не электрические сигналы платы. При установленном GCC из PowerShell:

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
