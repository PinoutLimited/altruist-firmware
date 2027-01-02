"""PlatformIO script of the *_diy environments: compile and link the owner's Renesas files."""

Import("env")

import sys
from pathlib import Path

project = Path(env.subst("$PROJECT_DIR"))
sys.path.insert(0, str(project / "scripts"))

from renesas_zmod4510 import (  # noqa: E402
    HEADERS,
    LIBRARIES,
    SOURCES,
    VENDOR_DIR,
    RenesasFilesError,
    find_files,
    untested_files,
)

try:
    files = find_files(project / VENDOR_DIR)
except RenesasFilesError as error:
    sys.stderr.write(f"{error}\n")
    env.Exit(1)

different = untested_files(files)
if different:
    print("ZMOD4510: not the Renesas version we tested: " + ", ".join(different))

env.Append(
    CPPPATH=[str(project / "sensors/drivers/zmod4510/hal")]
    + sorted({str(files[name].parent) for name in HEADERS}),
    LIBS=[env.File(str(files[name])) for name in LIBRARIES],
)
for name in SOURCES:
    env.BuildSources(f"$BUILD_DIR/renesas/{name}", str(files[name].parent), f"+<{name}>")
