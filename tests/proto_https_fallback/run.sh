#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${TMPDIR:-/tmp}/altruist-proto-https-fallback-test"

c++ -std=c++17 -Wall -Wextra -Werror \
	-I "${ROOT}/apis/helpers" \
	"${ROOT}/tests/proto_https_fallback/test_fallback.cpp" \
	-o "${OUT}"

"${OUT}"
