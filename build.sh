#!/usr/bin/env bash
set -euo pipefail

export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_TYPE="${1:-Debug}"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "[Info] Starting ${BUILD_TYPE} build for Gym_Vip_mannage_sys..."

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" --parallel

echo "[Success] Build successful! Executable is at ${BUILD_DIR}/main"
