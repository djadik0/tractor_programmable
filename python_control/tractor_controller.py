#!/usr/bin/env python3
"""Interactive serial controller for the motor commands supported by T43 dev2."""

from __future__ import annotations

import argparse
import sys
from typing import Iterable

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    serial = None
    list_ports = None


SYNC = bytes((0xAC, 0x53))
T43_ADDRESS = 0x63
BAUD_RATE = 19200

CMD_DRIVE = 0x01
CMD_BOOM = 0x05
CMD_BUCKET = 0x06
CMD_STOP_ALL = 0x08
CMD_BOOM_BUCKET = 0x09

MOTION = {
    "forward": 127,
    "reverse": -127,
    "stop": 0,
    "up": 127,
    "down": -127,
    "curl": 127,
    "dump": -127,
}


def crc8_maxim(data: Iterable[int]) -> int:
    """CRC-8/MAXIM-DOW, reflected polynomial 0x8C, initial value 0."""
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0x8C if crc & 1 else 0)
    return crc


def encode_frame(sequence: int, code: int, parameters: Iterable[int] = ()) -> bytes:
    params = bytes((value & 0xFF) for value in parameters)
    body = bytes((sequence & 0xFF, T43_ADDRESS, code)) + params
    length = len(body) + 1  # SQN + ADDR + CODE + parameters + CRC
    crc_input = bytes((length,)) + body
    return SYNC + crc_input + bytes((crc8_maxim(crc_input),))


class Controller:
    def __init__(self, port: str, baud: int = BAUD_RATE) -> None:
        if serial is None:
            raise RuntimeError("pyserial отсутствует. Установите зависимости из requirements.txt")
        self.connection = serial.Serial(port=port, baudrate=baud, timeout=0.2, write_timeout=1)
        self.sequence = 0

    def send(self, code: int, *parameters: int) -> None:
        frame = encode_frame(self.sequence, code, parameters)
        self.connection.write(frame)
        self.connection.flush()
        self.sequence = (self.sequence + 1) & 0xFF
        print("TX:", frame.hex(" ").upper())

    def stop(self) -> None:
        self.send(CMD_STOP_ALL)

    def close(self) -> None:
        self.connection.close()


def parse_motion(value: str, allowed: set[str]) -> int:
    motion = value.lower()
    if motion not in allowed:
        raise ValueError(f"Допустимые значения: {', '.join(sorted(allowed))}")
    return MOTION[motion]


def show_help() -> None:
    print(
        "Команды:\n"
        "  drive forward|reverse|stop\n"
        "  boom up|down|stop\n"
        "  bucket curl|dump|stop\n"
        "  bb up|down|stop curl|dump|stop\n"
        "  stop-all\n"
        "  help\n"
        "  quit\n"
        "\n"
        "Направления отправляются как +127, -127 или 0. Прошивка сейчас использует "
        "только знак скорости; движение идёт с фиксированным PWM 70%."
    )


def execute(controller: Controller, parts: list[str]) -> bool:
    if not parts:
        return True
    command = parts[0].lower()

    if command in {"quit", "exit", "q"}:
        return False
    if command in {"help", "h", "?"}:
        show_help()
    elif command == "stop-all" and len(parts) == 1:
        controller.stop()
    elif command == "drive" and len(parts) == 2:
        controller.send(CMD_DRIVE, parse_motion(parts[1], {"forward", "reverse", "stop"}))
    elif command == "boom" and len(parts) == 2:
        controller.send(CMD_BOOM, parse_motion(parts[1], {"up", "down", "stop"}))
    elif command == "bucket" and len(parts) == 2:
        controller.send(CMD_BUCKET, parse_motion(parts[1], {"curl", "dump", "stop"}))
    elif command == "bb" and len(parts) == 3:
        boom = parse_motion(parts[1], {"up", "down", "stop"})
        bucket = parse_motion(parts[2], {"curl", "dump", "stop"})
        controller.send(CMD_BOOM_BUCKET, boom, bucket)
    else:
        print("Неизвестная команда или неверные аргументы. Введите help.")
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description="Управление моторами Т43 через USART1")
    parser.add_argument("--port", help="COM-порт адаптера, например COM5")
    parser.add_argument("--baud", type=int, default=BAUD_RATE, help="скорость UART (по умолчанию 19200)")
    parser.add_argument("--list", action="store_true", help="показать доступные COM-порты")
    args = parser.parse_args()

    if args.list:
        if list_ports is None:
            print("Сначала установите pyserial: python -m pip install -r requirements.txt")
            return 1
        ports = list(list_ports.comports())
        if not ports:
            print("COM-порты не найдены")
        for port in ports:
            print(f"{port.device}: {port.description}")
        return 0

    if not args.port:
        parser.error("укажите --port COMx или запустите с --list")

    try:
        controller = Controller(args.port, args.baud)
    except (OSError, RuntimeError) as error:
        print(f"Не удалось открыть UART: {error}", file=sys.stderr)
        return 1

    print(f"Открыт {args.port} на {args.baud} бит/с. Введите help для списка команд.")
    print("При обычном выходе отправляется общий STOP.")
    try:
        while True:
            try:
                parts = input("T43> ").strip().split()
            except EOFError:
                break
            try:
                if not execute(controller, parts):
                    break
            except ValueError as error:
                print(error)
    except KeyboardInterrupt:
        print()
    finally:
        try:
            controller.stop()
        except (OSError, serial.SerialException):
            pass
        controller.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
