#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$PROJECT_DIR/../../.." && pwd)"

COMMON_SCRIPT="$PROJECT_ROOT/scripts/build/build_common.sh"
MODULES_DIR="$PROJECT_ROOT/include"

MODULES=(
    "core/crash/crash.cppm"
    "core/system/hardware/os.cppm"
    "core/time/time.cppm"
    "core/charset/utf.cppm"
    "core/cipher/cipher.cppm"
    "core/cipher/xor/xor.cppm"
    "dev/logger/levels.cppm"
    "dev/logger/output.cppm"
    "dev/logger/color.cppm"
    "dev/logger/output/consoleout.cppm"
    "dev/logger/output/fileout.cppm"
    "dev/logger/logger.cppm"
)

MAIN_SRC="cipher-xor.cpp"
TARGET_BASE_NAME="cipher-xor"
BUILD_DIR="build"

# shellcheck source=/dev/null
source "$COMMON_SCRIPT"
run_module_build_cli "$@"