#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${TMPDIR:-/tmp}/altruist-proto-refusal-pause-test"

c++ -std=c++17 -Wall -Wextra -Werror \
	-I "${ROOT}/apis/helpers" \
	"${ROOT}/tests/proto_refusal_pause/test_pause.cpp" \
	-o "${OUT}"

"${OUT}"
