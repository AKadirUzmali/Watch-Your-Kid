#!/usr/bin/env bash
set -euo pipefail

detect_os() {
    local uname_s
    uname_s="$(uname -s)"

    case "$uname_s" in
        Linux*)
            echo "linux"
            ;;
        FreeBSD*)
            echo "freebsd"
            ;;
        MINGW*|MSYS*|CYGWIN*)
            echo "windows"
            ;;
        *)
            echo "unknown"
            ;;
    esac
}

os_to_folder() {
    local os_type="$1"

    case "$os_type" in
        windows)
            echo "windows"
            ;;
        linux)
            echo "linux"
            ;;
        freebsd)
            echo "bsd"
            ;;
        *)
            echo "unknown"
            ;;
    esac
}

normalize_arch() {
    local raw_arch="${1:-64}"

    case "$raw_arch" in
        32|32bit|x86|i386|i686)
            echo "32"
            ;;
        64|64bit|x64|x86_64|amd64)
            echo "64"
            ;;
        *)
            printf "[ERROR] Unsupported ARCH value: '%s' (use 32/x86 or 64/x64)\n" "$raw_arch" >&2
            return 1
            ;;
    esac
}

is_cmd_arg() {
    case "${1:-}" in
        build|run|clean|rebuild)
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

resolve_cxx_for_arch() {
    local os_type="$1"
    local arch="$2"
    local configured_cxx="${CXX:-}"

    # Kullanıcı açıkça CXX verdiyse onu koru
    if [[ -n "$configured_cxx" ]]; then
        echo "$configured_cxx"
        return 0
    fi

    if [[ "$os_type" == "windows" && "$arch" == "32" ]]; then
        if command -v i686-w64-mingw32-g++ >/dev/null 2>&1; then
            echo "i686-w64-mingw32-g++"
            return 0
        fi
        if [[ -x "/mingw32/bin/g++.exe" ]]; then
            echo "/mingw32/bin/g++.exe"
            return 0
        fi
        if [[ -x "/mingw32/bin/g++" ]]; then
            echo "/mingw32/bin/g++"
            return 0
        fi
    fi

    echo "g++"
}

run_module_build_cli() {
    : "${PROJECT_DIR:?PROJECT_DIR is required}"
    : "${MODULES_DIR:?MODULES_DIR is required}"
    : "${MAIN_SRC:?MAIN_SRC is required}"
    : "${TARGET_BASE_NAME:?TARGET_BASE_NAME is required}"

    (
        cd "$PROJECT_DIR"

        local cmd=""
        local arg_arch=""
        local parsed_arch=""
        local arg

        for arg in "$@"; do
            [[ -z "$arg" ]] && continue

            if is_cmd_arg "$arg"; then
                if [[ -n "$cmd" ]]; then
                    printf "[ERROR] Multiple commands provided: '%s' and '%s'\n" "$cmd" "$arg" >&2
                    exit 1
                fi
                cmd="$arg"
            elif parsed_arch="$(normalize_arch "$arg" 2>/dev/null)"; then
                if [[ -n "$arg_arch" ]]; then
                    printf "[ERROR] Multiple architectures provided: '%s' and '%s'\n" "$arg_arch" "$parsed_arch" >&2
                    exit 1
                fi
                arg_arch="$parsed_arch"
            else
                printf "[ERROR] Unknown argument: '%s'\n" "$arg" >&2
                printf "[SHELL] Usage: %s [build|run|clean|rebuild] [32|64|x86|x64]\n" "$0" >&2
                exit 1
            fi
        done

        cmd="${cmd:-run}"

        local os_type
        os_type="$(detect_os)"

        local os_folder
        os_folder="$(os_to_folder "$os_type")"

        local arch
        arch="$(normalize_arch "${arg_arch:-${ARCH:-64}}")"

        local cxx
        cxx="$(resolve_cxx_for_arch "$os_type" "$arch")"

        if ! command -v "$cxx" >/dev/null 2>&1 && [[ ! -x "$cxx" ]]; then
            printf "[ERROR] Compiler not found for %s-bit (%s): %s\n" "$arch" "$os_type" "$cxx" >&2
            exit 1
        fi

        local build_root="${BUILD_DIR:-build}"
        local target_build_dir="$build_root/${os_folder}-${arch}"
        local exe_ext=""

        if [[ ! -d "$MODULES_DIR" ]]; then
            printf "[ERROR] MODULES_DIR not found: %s\n" "$MODULES_DIR" >&2
            exit 1
        fi

        local abs_modules_dir
        abs_modules_dir="$(cd "$MODULES_DIR" && pwd)"

        local abs_main_src
        if [[ "$MAIN_SRC" = /* ]]; then
            abs_main_src="$MAIN_SRC"
        else
            abs_main_src="$PROJECT_DIR/$MAIN_SRC"
        fi

        if [[ ! -f "$abs_main_src" ]]; then
            printf "[ERROR] MAIN_SRC not found: %s\n" "$abs_main_src" >&2
            exit 1
        fi

        local cxxflags=(
            -std=c++20
            -fmodules
            -Wall
            -Wextra
            -I"$abs_modules_dir"
        )

        local ldflags=()

        if [[ "$arch" == "32" ]]; then
            cxxflags+=(-m32)
            ldflags+=(-m32)
        elif [[ "$arch" == "64" ]]; then
            cxxflags+=(-m64)
            ldflags+=(-m64)
        fi

        if [[ "$os_type" == "windows" ]]; then
            exe_ext=".exe"
            # MSYS2 MinGW + GCC 15 modüllerinde std::format iç sembol çakışmaları için bağlayıcı bayrağı
            ldflags+=(-Wl,--allow-multiple-definition)
        fi

        local target_rel="${TARGET_BASE_NAME}${exe_ext}"
        local target_abs="$target_build_dir/$target_rel"

        if [[ -n "${EXTRA_CXXFLAGS:-}" ]]; then
            # shellcheck disable=SC2206
            cxxflags+=($EXTRA_CXXFLAGS)
        fi

        if [[ -n "${EXTRA_LDFLAGS:-}" ]]; then
            # shellcheck disable=SC2206
            ldflags+=($EXTRA_LDFLAGS)
        fi

        clean_target_build() {
            rm -rf "$target_build_dir"
        }

        compile_target() {
            mkdir -p "$target_build_dir"

            local objs=()
            local mod
            local mod_path
            local rel_no_ext
            local obj_name

            # Her OS + mimari çifti kendi gcm.cache ve .o dosyalarını izole dizinde tutar
            (
                cd "$target_build_dir"

                for mod in "${MODULES[@]}"; do
                    mod_path="$abs_modules_dir/$mod"
                    rel_no_ext="${mod%.*}"
                    obj_name="${rel_no_ext//\//_}.o"

                    if [[ ! -f "$mod_path" ]]; then
                        printf "[ERROR] Module file not found: %s\n" "$mod_path" >&2
                        exit 1
                    fi

                    "$cxx" "${cxxflags[@]}" -x c++ -c "$mod_path" -o "$obj_name"
                    objs+=("$obj_name")
                done

                "$cxx" "${cxxflags[@]}" "$abs_main_src" "${objs[@]}" "${ldflags[@]}" -o "$target_rel"
            )
        }

        case "$cmd" in
            build)
                compile_target
                printf "[SHELL] Built (%s %s-bit -> %s): %s\n" "$os_type" "$arch" "$os_folder" "$target_abs"
                ;;
            run)
                compile_target
                printf "[SHELL] Running (%s %s-bit -> %s): %s\n\n" "$os_type" "$arch" "$os_folder" "$target_abs"
                "$target_abs"
                ;;
            clean)
                clean_target_build
                printf "[SHELL] Cleaned build directory for '%s' (%s-bit): %s\n" "$os_folder" "$arch" "$target_build_dir"
                ;;
            rebuild)
                clean_target_build
                compile_target
                printf "[SHELL] Rebuilt (%s %s-bit -> %s): %s\n\n" "$os_type" "$arch" "$os_folder" "$target_abs"
                "$target_abs"
                ;;
        esac
    )
}