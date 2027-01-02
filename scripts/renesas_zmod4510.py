"""Find the Renesas ZMOD4510 files that the owner put into vendor/renesas-zmod4510/.

The files are licensed by Renesas and are not part of this repository. Keep them only in a
private copy: a public fork would publish them.

Check a folder by hand: python3 scripts/renesas_zmod4510.py [folder]
"""

import hashlib
import struct
import sys
from pathlib import Path

VENDOR_DIR = "vendor/renesas-zmod4510"

HEADERS = (
    "hal.h",
    "no2_o3.h",
    "zmod4510_config_no2_o3.h",
    "zmod4xxx.h",
    "zmod4xxx_cleaning.h",
    "zmod4xxx_hal.h",
    "zmod4xxx_types.h",
)
SOURCES = ("hal.c", "zmod4xxx.c", "zmod4xxx_hal.c")
LIBRARIES = ("lib_no2_o3.a", "lib_zmod4xxx_cleaning.a")

# The version the sensor code was written for.
TESTED_SHA256 = {
    "hal.c": "6443a691f25bf077ee8b3dc22bf819b250cea3e0e32d2327d43ccb76ec080d5c",
    "hal.h": "5d2910a2c7fb15db34bc814869ca0b24295d41d4834c8a1f24eaae19d55b8086",
    "lib_no2_o3.a": "65cdda3b65962cf45943e780958efc242553c5dc3c5bcc8015688c175f429862",
    "lib_zmod4xxx_cleaning.a": "79db1942af5b3b2f224e2b28cce0fc6075d30f1a994f76d45cbcd72bcebbcd2e",
    "no2_o3.h": "812e46049e0538fd457d092ce7e534faec6178af8675d164109ef5d04226658a",
    "zmod4510_config_no2_o3.h": "24248e6e439d8dfb421045e7a808f53c9f28276d200cb4e59037a70e9869d539",
    "zmod4xxx.c": "3133334d0625e390e0ff015345075cc1ec3f44fa28031a11fc5f0ea6d88115ac",
    "zmod4xxx.h": "15bb94ee3188ccb24510b115c3c6e2457d68092eda8477c579226c6cfc5ecb71",
    "zmod4xxx_cleaning.h": "9ca44b492907789b39f375427c37355b09ae2d6427986b82f3ca9f92a4e82162",
    "zmod4xxx_hal.c": "c8d6c52d930a0a0113092cd8bafd2d1199c89670e72de43f766d46956817a6fd",
    "zmod4xxx_hal.h": "2d4bca5c113924065d1e04343593c86b86d226507771d08581f26556a8d4aacf",
    "zmod4xxx_types.h": "41028fcf81a9776474a66174ce3864cd3186123b6cfe33ab5eaf3062af9336d0",
}


class RenesasFilesError(Exception):
    pass


def _sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def archive_fits_esp32c6(path):
    """The package has one library per chip under the same name. ESP32-C6 needs 32-bit RISC-V, soft-float."""
    data = path.read_bytes()
    if not data.startswith(b"!<arch>\n"):
        return False
    offset, objects = 8, 0
    while offset + 60 <= len(data):
        size = int(data[offset + 48:offset + 58])
        body = data[offset + 60:offset + 60 + size]
        if body.startswith(b"\x7fELF"):
            objects += 1
            bits, order = body[4], body[5]
            machine = struct.unpack_from("<H", body, 18)[0]
            float_abi = struct.unpack_from("<I", body, 36)[0] & 0x6
            if (bits, order, machine, float_abi) != (1, 1, 243, 0):
                return False
        offset += 60 + size + size % 2
    return objects > 0


def _pick(root, name, accept=None):
    candidates = sorted(p for p in root.rglob(name) if p.is_file())
    if not candidates:
        raise RenesasFilesError(f"{name} is missing")
    if accept:
        fitting = [p for p in candidates if accept(p)]
        if not fitting:
            raise RenesasFilesError(
                f"{name}: none of the {len(candidates)} files is built for ESP32-C6 (32-bit RISC-V)"
            )
        candidates = fitting
    if len({_sha256(p) for p in candidates}) > 1:
        listing = "\n".join(f"    {p.relative_to(root)}" for p in candidates)
        raise RenesasFilesError(f"{name}: several different files, keep one:\n{listing}")
    return candidates[0]


def find_files(root):
    """Return {name: path}. Raises RenesasFilesError with every problem at once."""
    root = Path(root)
    found, problems = {}, []
    for name in HEADERS + SOURCES + LIBRARIES:
        try:
            found[name] = _pick(root, name, archive_fits_esp32c6 if name in LIBRARIES else None)
        except RenesasFilesError as error:
            problems.append(str(error))
    if problems:
        raise RenesasFilesError(
            f"Renesas ZMOD4510 files in {root}:\n  " + "\n  ".join(problems)
            + "\nDownload the ZMOD4510 NO2/O3 package from renesas.com (account and licence needed)"
            + f"\nand unpack it into {VENDOR_DIR}/ of your private copy."
        )
    return found


def untested_files(found):
    return [name for name, path in found.items() if _sha256(path) != TESTED_SHA256[name]]


if __name__ == "__main__":
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent.parent / VENDOR_DIR
    try:
        files = find_files(folder)
    except RenesasFilesError as error:
        sys.exit(str(error))
    for file_name, file_path in files.items():
        print(f"{file_name:28} {file_path}")
    different = untested_files(files)
    print("Not the version we tested: " + ", ".join(different) if different else "The version we tested.")
