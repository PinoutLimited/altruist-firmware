"""Collect what a DIY build flashes, for the release of the owner's private copy (diy-build.yml).

python3 scripts/diy_release.py <metadata.json of `pio project metadata`> <environment> <version> <out folder>

The firmware file alone is not enough: after an automatic update the device starts from the second slot, and only
boot_app0.bin switches it back to the slot we write. So the release holds every file PlatformIO itself flashes.
"""

import hashlib
import json
import shutil
import struct
import sys
from pathlib import Path


def first_app_offset(partitions):
    """Address of the slot ota_0 in a built partition table: 32-byte entries, magic AA 50, type 0, subtype 0x10."""
    for start in range(0, len(partitions), 32):
        magic, kind, subtype, offset = struct.unpack_from("<HBBI", partitions, start)
        if (magic, kind, subtype) == (0x50AA, 0, 0x10):
            return offset
    raise SystemExit("no ota_0 slot in partitions.bin")


def flash_files(metadata, environment):
    """[(address, path)] in the order of addresses."""
    data = metadata[environment]
    images = {Path(image["path"]).name: (int(image["offset"], 16), Path(image["path"])) for image in data["extra"]["flash_images"]}
    app = first_app_offset(images["partitions.bin"][1].read_bytes())
    return sorted([*images.values(), (app, Path(data["prog_path"]).with_suffix(".bin"))])


def notes(files, version):
    # write_flash, not write-flash: esptool 4, which an older Python gets, knows only the underscore; 5 takes both.
    command = " ".join(f"{offset:#x} {path.name}" for offset, path in files)
    return f"""Altruist {version} for an Urban with ESP32-C6 and your own ZMOD4510.

**Keep this repository private.** These files contain the Renesas library, and its licence does not allow publishing them.

To flash: download the `.bin` files into one folder, connect the device by USB and run there

```
pip install esptool
python3 -m esptool --chip esp32c6 write_flash {command}
```

Do not erase the flash: the settings and the key of the device stay as they are only without erasing.
"""


if __name__ == "__main__":
    metadata_path, environment, version, out = sys.argv[1:]
    files = flash_files(json.loads(Path(metadata_path).read_text()), environment)
    out = Path(out)
    out.mkdir(parents=True)
    for _, path in files:
        shutil.copy(path, out)
    (out / "SHA256SUMS").write_text("".join(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.name}\n" for _, path in files))
    (out / "notes.md").write_text(notes(files, version))
    print(notes(files, version))
