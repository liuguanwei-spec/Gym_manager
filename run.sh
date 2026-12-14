#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXECUTABLE="${SCRIPT_DIR}/build/main"

if [[ ! -x "${EXECUTABLE}" ]]; then
    echo "[Error] Executable not found at ${EXECUTABLE}. Please run ./build.sh first."
    exit 1
fi

cd "${SCRIPT_DIR}"
exec "${EXECUTABLE}" "$@"
