# Стенд управления двумя моторами

Текущий стендовый вариант управляет двумя двигателями по PWM:

| Мотор | Вывод STM32 | Таймерный канал | Команда |
| --- | --- | --- | --- |
| Ход | PA0 | TIM2_CH1 | DRIVE_FORWARD / DRIVE_REVERSE / DRIVE_STOP |
| Подъём рычагов ковша | PA8 | TIM1_CH1 | BOOM_UP / BOOM_DOWN / BOOM_STOP |

Оба PWM канала настроены с периодом 999 и фиксированным заполнением 700. Остановка задаёт заполнение 0. Для этого стенда наклон ковша и серво руля не подключены. Программная функция направления моторов остаётся заглушкой: PWM задаёт мощность, а для настоящего изменения направления нужны GPIO сигналы драйверу.

## Настройка платы в CubeMX

Выбрать STM32F401RCT6, назначить PA0 как TIM2_CH1 PWM и PA8 как TIM1_CH1 PWM. CubeMX должен сгенерировать GPIO alternate-function для обоих выводов и включение тактирования TIM1/TIM2. Настройки каналов в проекте должны совпадать с `src/main.c`.

PA13/PA14 оставить для SWD отладчика. Для стенда соединить GND платы и GND драйвера; мотор и его питание остаются на силовых клеммах драйвера. PWM вывод STM32 подключается только к входу PWM/EN драйвера, если такой вход предусмотрен. Точное подключение направления зависит от модели драйвера.

## Сборка проекта

Добавить в STM32CubeIDE исходники `src/main.c`, `src/tractor_top.c`, `src/tractor_pwm.c`; заголовки `src/tractor_top.h` и `src/tractor_pwm.h` должны быть доступны через include path. Нужны также сгенерированные CubeMX файлы HAL, startup и GPIO MSP. Папка `tests/` в прошивку не входит.

UART приёмник пока не реализован: команды нужно передавать в `Tractor_OnUartCommand()` из декодера. Физические выводы, двигатель и направление на плате следует проверить отдельно.

## Компьютерные тесты

Тесты используют имитацию HAL и проверяют обработку команд, оба PWM канала и остановку. Они не подтверждают электрический сигнал или работу мотора.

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
