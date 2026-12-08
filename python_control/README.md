# Python-контроллер Т43

Скрипт отправляет по USART1 команды, которые принимает прошивка `dev2`. Он формирует пакет Т43 `AC 53 LEN SQN ADDR CODE PARAM... CRC`, использует адрес `0x63` и CRC-8/MAXIM-DOW.

## Установка и запуск

```powershell
cd python_control
python -m pip install -r requirements.txt
python tractor_controller.py --list
python tractor_controller.py --port COM5
```

Замените `COM5` на порт USB-UART адаптера или Bluetooth-модуля. Скорость по умолчанию 19200 8N1.

## Команды

В интерактивном приглашении `T43>`:

```text
drive forward
drive reverse
drive stop
boom up
boom down
bucket curl
bucket dump
bb up curl
stop-all
quit
```

`bb` принимает направление подъёма и ковша в одной команде. `quit`, Ctrl+C и Ctrl+D отправляют общий STOP перед закрытием порта.

Программа отправляет только направления: `+127`, `-127` или `0`. Текущая прошивка использует знак скорости, а PWM остаётся фиксированным на 70%. Ответы/ACK от платы не реализованы, поэтому успешная запись пакета в COM-порт не подтверждает, что кадр принят прошивкой.

Подключение UART: TX адаптера к PA10 (RX STM32), RX адаптера к PA9 (TX STM32), GND общий. Логические уровни должны соответствовать STM32; не подключайте RS-232 уровни напрямую.
