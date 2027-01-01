#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${TMPDIR:-/tmp}/altruist-wifi-qr-test"

c++ -std=c++17 -Wall -Wextra -Werror \
	-I "${ROOT}/display/screens" \
	"${ROOT}/tests/wifi_qr/test_wifi_qr.cpp" \
	-o "${OUT}"

"${OUT}"
