#!/usr/bin/env python3
"""The DIY build must take the owner's Renesas files from any folder layout and refuse what it cannot use."""

import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts"))

from renesas_zmod4510 import HEADERS, LIBRARIES, SOURCES, RenesasFilesError, find_files

RISCV, ARM = 243, 40
SOFT_FLOAT, SINGLE_FLOAT = 0x1, 0x3


def archive(machine=RISCV, flags=SOFT_FLOAT, tail=b""):
    elf = bytearray(52)
    elf[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<H", elf, 18, machine)
    struct.pack_into("<I", elf, 36, flags)
    body = bytes(elf) + tail
    header = b"%-48s%-10d`\n" % (b"obj.o/", len(body))
    return b"!<arch>\n" + header + body + b"\n" * (len(body) % 2)


class RenesasFiles(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        for name in HEADERS + SOURCES:
            self.put(f"package/src/{name}", name.encode())
        for name in LIBRARIES:
            self.put(f"package/lib/riscv/{name}", archive())

    def put(self, path, data):
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)

    def problem(self):
        with self.assertRaises(RenesasFilesError) as caught:
            find_files(self.root)
        return str(caught.exception)

    def test_nested_package(self):
        self.assertEqual(set(find_files(self.root)), set(HEADERS + SOURCES + LIBRARIES))

    def test_library_for_another_chip_is_skipped(self):
        self.put("package/lib/arm/lib_no2_o3.a", archive(machine=ARM))
        self.put("package/lib/hardfloat/lib_no2_o3.a", archive(flags=SINGLE_FLOAT))
        self.assertIn("riscv", str(find_files(self.root)["lib_no2_o3.a"]))

    def test_only_libraries_for_other_chips(self):
        self.put("package/lib/riscv/lib_no2_o3.a", archive(machine=ARM))
        self.assertIn("none of the 1 files is built for ESP32-C6", self.problem())

    def test_same_file_twice_is_fine(self):
        self.put("package/example/hal.c", b"hal.c")
        find_files(self.root)

    def test_different_files_with_one_name(self):
        self.put("package/example/hal.c", b"another version")
        self.put("package/lib/other/lib_no2_o3.a", archive(tail=b"other build"))
        text = self.problem()
        self.assertIn("hal.c: several different files", text)
        self.assertIn("lib_no2_o3.a: several different files", text)

    def test_every_missing_file_is_named(self):
        for name in ("no2_o3.h", "zmod4xxx.c"):
            (self.root / "package/src" / name).unlink()
        text = self.problem()
        self.assertIn("no2_o3.h is missing", text)
        self.assertIn("zmod4xxx.c is missing", text)

    def test_empty_folder(self):
        with self.assertRaises(RenesasFilesError):
            find_files(self.root / "no such folder")


if __name__ == "__main__":
    unittest.main()
