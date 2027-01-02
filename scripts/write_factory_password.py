#!/usr/bin/env python3
"""Give a device its label password over USB and print what goes on the label.

    pip install pyserial
    python3 scripts/write_factory_password.py /dev/ttyACM0
    python3 scripts/write_factory_password.py /dev/ttyACM0 --password k4mw8qz2hp   # write a known one again

The password is random and is not derived from the MAC address or the serial number.
The device stores it, answers with the stored value and restarts. The script then sends the same
command again: the answer after the restart is the proof that the password is in the device.

Protocol: Improv Serial, RPC command 0x81, one string. Firmware without it answers "unknown command".
"""
import argparse
import json
import re
import secrets
import time

import serial
from serial.tools import list_ports

# Without characters that look alike on a label or on the Insight screen: 0 o, 1 7 i l.
ALPHABET = "abcdefghjkmnpqrstuvwxyz2345689"
LENGTH = 10

HEADER = b"IMPROV\x01"
TYPE_ERROR, TYPE_RPC, TYPE_RESPONSE = 2, 3, 4
COMMAND_DEVICE_INFO, COMMAND_PASSWORD = 0x03, 0x81
ERRORS = {
    1: "the device refused the password: use 8-63 Latin letters and digits",
    2: "this firmware does not know the command, update it first",
    255: "the device could not store the password",
}


def build_frame(kind, data):
    body = HEADER + bytes([kind, len(data)]) + data
    return body + bytes([sum(body) & 0xFF])


def read_frames(buffer):
    """Yields (type, data) for every complete frame; log lines around them are skipped."""
    start = buffer.find(HEADER)
    while start >= 0 and len(buffer) >= start + 10:
        end = start + 9 + buffer[start + 8]
        if len(buffer) <= end:
            return
        if sum(buffer[start:end]) & 0xFF == buffer[end]:
            yield buffer[start + 7], buffer[start + 9:end]
        start = buffer.find(HEADER, start + 1)


def read_strings(data):
    strings, pos = [], 2
    while pos < len(data):
        strings.append(data[pos + 1:pos + 1 + data[pos]].decode())
        pos += 1 + data[pos]
    return strings


def ask(port, command, data, timeout):
    """Repeats the command until the device answers: right after power-on it may not listen yet."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with serial.Serial(port, 115200, timeout=0.2) as link:
                link.write(build_frame(TYPE_RPC, bytes([command, len(data)]) + data))
                buffer, until = b"", time.monotonic() + 3
                while time.monotonic() < until:
                    buffer += link.read(256)
                    for kind, answer in read_frames(buffer):
                        if kind == TYPE_RESPONSE and answer[0] == command:
                            return read_strings(answer)
                        if kind == TYPE_ERROR and answer[0]:
                            raise SystemExit(ERRORS.get(answer[0], f"device error {answer[0]}"))
        except (OSError, serial.SerialException):
            time.sleep(0.5)  # the port disappears while the device restarts
    raise SystemExit("no answer from the device")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("port")
    parser.add_argument("--password", help="write this one instead of a random one")
    parser.add_argument("--mac", help="MAC address of the device, if the USB port does not report it")
    args = parser.parse_args()

    password = args.password or "".join(secrets.choice(ALPHABET) for _ in range(LENGTH))
    payload = bytes([len(password)]) + password.encode("ascii")

    # The built-in USB of ESP32-C3 and C6 reports the MAC address as its serial number; a USB-UART chip does not.
    mac = args.mac or next((p.serial_number for p in list_ports.comports() if p.device == args.port), None) or ""
    mac = mac.replace(":", "").upper()
    if not re.fullmatch("[0-9A-F]{12}", mac):
        raise SystemExit("no MAC address on this port, nothing was written: pass it with --mac")
    model = ask(args.port, COMMAND_DEVICE_INFO, b"", 20)[1]

    for step in ("write", "check after restart"):
        if ask(args.port, COMMAND_PASSWORD, payload, 40) != [password]:
            raise SystemExit(f"{step}: the device answered with another password")
        time.sleep(3)

    hotspot = f"{model[0]}{model[1:].lower()}-{mac}"
    print(json.dumps({
        "mac": mac,
        "hotspot": hotspot,
        "password": password,
        "qr": f"WIFI:S:{hotspot};T:WPA2;P:{password};;",
    }, indent=2))


if __name__ == "__main__":
    main()
