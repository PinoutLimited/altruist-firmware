"""Which files a DIY release holds and where they are flashed. Run: python3 tests/diy_zmod4510/test_release.py"""

import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parents[2] / "scripts"))

from diy_release import first_app_offset, flash_files, notes  # noqa: E402


def entry(kind, subtype, offset):
    return struct.pack("<HBBII16sI", 0x50AA, kind, subtype, offset, 0x1000, b"", 0)


NVS, OTADATA, APP0, APP1 = entry(1, 2, 0x9000), entry(1, 0, 0xE000), entry(0, 0x10, 0x20000), entry(0, 0x11, 0x380000)


class DiyRelease(unittest.TestCase):
    def test_firmware_goes_to_the_first_slot_of_the_built_table(self):
        self.assertEqual(first_app_offset(NVS + OTADATA + APP1 + APP0), 0x20000)

    def test_a_table_without_the_slot_stops_the_release(self):
        with self.assertRaises(SystemExit):
            first_app_offset(NVS + OTADATA + b"\xff" * 64)

    def test_every_file_is_in_the_command_by_address(self):
        with tempfile.TemporaryDirectory() as folder:
            table = Path(folder, "partitions.bin")
            table.write_bytes(NVS + OTADATA + APP0)
            images = [("0xe000", "/core/boot_app0.bin"), ("0x8000", str(table)), ("0x0000", "/b/bootloader.bin")]
            metadata = {"x": {"prog_path": "/b/firmware.elf", "extra": {"flash_images": [{"offset": o, "path": p} for o, p in images]}}}
            text = notes(flash_files(metadata, "x"), "v1")
        self.assertIn("write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x20000 firmware.bin\n", text)


if __name__ == "__main__":
    unittest.main()
