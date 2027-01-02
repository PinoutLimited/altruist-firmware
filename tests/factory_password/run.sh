#!/usr/bin/env bash
# Builds the real factory_password.cpp and improv_serial.cpp against stubs of the hardware.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
HERE="${ROOT}/tests/factory_password"
OUT="$(mktemp -d)"
trap 'rm -rf "${OUT}"' EXIT

mkdir "${OUT}/improv" "${OUT}/config_manager"
cp "${HERE}"/stubs/{defines,utils,wifi_manager}.h "${OUT}/"
cp "${HERE}/stubs/config_defaults.h" "${ROOT}"/config_manager/factory_password.{h,cpp} "${OUT}/config_manager/"
cp "${ROOT}"/improv/improv_serial.{h,cpp} "${OUT}/improv/"

# The macros that the stub repeats must match the firmware.
grep -qF '#define FS_PWD "123456789"' "${ROOT}/defines.h"
grep -qE '^#define SETUP_PASSWORD_MIN_LEN 8$' "${ROOT}/defines.h"
grep -qE '^#define SETUP_AP_PASSWORD_MAX_LEN 63$' "${ROOT}/defines.h"

${CXX:-c++} -std=c++17 -Wall -Wextra -Wno-constant-conversion -Wno-unused-const-variable -fsanitize=address,undefined -I "${HERE}/stubs" -I "${OUT}" \
	"${HERE}/${1:-test_factory_password.cpp}" \
	"${OUT}/improv/improv_serial.cpp" "${OUT}/config_manager/factory_password.cpp" \
	-o "${2:-${OUT}/test}"

[ -n "${2:-}" ] || "${OUT}/test"
