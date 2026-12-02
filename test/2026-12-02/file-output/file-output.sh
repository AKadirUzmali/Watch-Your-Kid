#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
COMMON_SCRIPT="$PROJECT_DIR/../../../scripts/build/build_common.sh"

MODULES_DIR="../../../include"
MODULES=(
    "core/crash/crash.cppm"
    "core/system/hardware/os.cppm"
    "core/time/time.cppm"
    "dev/logger/levels.cppm"
    "dev/logger/output.cppm"
    "dev/logger/output/consoleout.cppm"
    "dev/logger/output/fileout.cppm"
    "dev/logger/logger.cppm"
)

MAIN_SRC="file-output.cpp"
TARGET_BASE_NAME="file-output"
BUILD_DIR="build"

# shellcheck source=/dev/null
source "$COMMON_SCRIPT"
run_module_build_cli "${1:-run}"