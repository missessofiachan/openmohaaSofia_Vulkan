#!/usr/bin/env bash
# ==============================================================================
# OpenMoHAA — Sofia Edition: Linux Build & GOG Packaging Pipeline
# ==============================================================================
# Features:
#   - Fedora Distrobox containerized build (host stays clean)
#   - GCC (default, -flto=auto) or Clang (--clang, -flto=thin)
#   - mold linker (-fuse-ld=mold) + sccache compiler caching
#   - Static mimalloc v3.7.2 + static zlib-ng (ZLIB_COMPAT=ON)
#   - 2-Pass Profile-Guided Optimization (PGO) on m1l1 (--no-pgo for fast builds)
#   - CTest + ASan/UBSan (--test / --sanitizers), clang-tidy (--tidy), clang-format (--format-check)
#   - Stages binaries into GOG install dir, bundles shared libs into lib/,
#     patches DT_RPATH=$ORIGIN/lib, and runs host-side ldd portability checks.
# ==============================================================================

set -euo pipefail

# ==============================================================================
# Configuration & Defaults
# ==============================================================================
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="${SCRIPT_DIR}"
BUILD_DIR="${REPO_ROOT}/build/sofia-linux-x86_64"
DEPS_DIR="${REPO_ROOT}/.deps"
PGO_DATA_DIR="${DEPS_DIR}/pgo-data"

OPENMOHAA_DISTROBOX="${OPENMOHAA_DISTROBOX:-fedora}"
OPENMOHAA_INSTALL_DIR="${OPENMOHAA_INSTALL_DIR:-/var/mnt/nvme-game-3/gog/Medal of Honor - Allied Assault War Chest}"
PGO_MAP="${PGO_MAP:-m1l1}"
PGO_DURATION="${PGO_DURATION:-60}"

DEPS_MANIFEST="${REPO_ROOT}/deps.versions"
MIMALLOC_REPO="microsoft/mimalloc"
MIMALLOC_VERSION="3.7.3"
MIMALLOC_URL_TMPL="https://github.com/microsoft/mimalloc/archive/refs/tags/v\${VER}.tar.gz"
MIMALLOC_SHA256=""
ZLIBNG_REPO="zlib-ng/zlib-ng"
ZLIBNG_VERSION="2.3.3"
ZLIBNG_URL_TMPL="https://github.com/zlib-ng/zlib-ng/archive/refs/tags/\${VER}.tar.gz"
ZLIBNG_SHA256=""
if [[ -f "$DEPS_MANIFEST" ]]; then
    # shellcheck source=/dev/null
    source "$DEPS_MANIFEST"
fi

MIMALLOC_DIR="${DEPS_DIR}/mimalloc"
MIMALLOC_LIB="${MIMALLOC_DIR}/build/libmimalloc.a"

ZLIBNG_DIR="${DEPS_DIR}/zlib-ng"
ZLIBNG_LIB="${ZLIBNG_DIR}/build/libz.a"

# CLI option flags
USE_PGO=1
USE_CLANG=0
PORTABLE=0
CLEAN_BUILD=0
NO_STAGE=0
RUN_TESTS=0
USE_SANITIZERS=0
GEN_COMPILE_DB=0
RUN_TIDY=0
RUN_FORMAT_CHECK=0
CHECK_DEPS=0
UPDATE_DEPS=0
ALLOW_MAJOR=0
UPDATE_CONTAINER=0
VERBOSE=0
IN_CONTAINER_STEP=""
PGO_PHASE="none"

# ==============================================================================
# TUI / Colors / Formatting
# ==============================================================================
if [[ -t 1 ]] && [[ "${NO_COLOR:-}" != "1" ]]; then
    C_RESET=$'\033[0m'
    C_BOLD=$'\033[1m'
    C_DIM=$'\033[2m'
    C_RED=$'\033[31m'
    C_GREEN=$'\033[32m'
    C_YELLOW=$'\033[33m'
    C_BLUE=$'\033[34m'
    C_MAGENTA=$'\033[35m'
    C_CYAN=$'\033[36m'
    C_WHITE=$'\033[97m'
else
    C_RESET="" C_BOLD="" C_DIM="" C_RED="" C_GREEN="" C_YELLOW="" C_BLUE="" C_MAGENTA="" C_CYAN="" C_WHITE=""
fi

GL_OK="✓"
GL_ERR="✗"
GL_WARN="!"
GL_DOT="•"
GL_ARROW="▸"

STEP_TIMINGS=()

now_ms() {
    date +%s%3N 2>/dev/null || echo $(( $(date +%s) * 1000 ))
}

fmt_ms() {
    local ms="$1"
    if (( ms < 1000 )); then
        printf "%dms" "$ms"
    elif (( ms < 60000 )); then
        printf "%.1fs" "$(awk "BEGIN { printf \"%.2f\", $ms / 1000 }")"
    else
        local s=$(( ms / 1000 ))
        printf "%dm %02ds" $(( s / 60 )) $(( s % 60 ))
    fi
}

human_size() {
    local bytes="$1"
    if (( bytes < 1024 )); then
        printf "%d B" "$bytes"
    elif (( bytes < 1048576 )); then
        printf "%.1f KB" "$(awk "BEGIN { printf \"%.1f\", $bytes / 1024 }")"
    else
        printf "%.1f MB" "$(awk "BEGIN { printf \"%.1f\", $bytes / 1048576 }")"
    fi
}

record_timing() {
    local label="$1"
    local ms="$2"
    STEP_TIMINGS+=("${label}|${ms}")
}

step_header() {
    local step="$1"
    local title="$2"
    printf "\n%s[%s]%s %s%s %s%s\n" "${C_CYAN}" "$step" "${C_RESET}" "${C_BOLD}" "${GL_ARROW}" "$title" "${C_RESET}"
}

log_info() { printf "  %s%s%s %s\n" "${C_CYAN}" "${GL_DOT}" "${C_RESET}" "$1"; }
log_ok()   { printf "  %s%s%s %s\n" "${C_GREEN}" "${GL_OK}" "${C_RESET}" "$1"; }
log_warn() { printf "  %s%s%s %s%s%s\n" "${C_YELLOW}" "${GL_WARN}" "${C_RESET}" "${C_YELLOW}" "$1" "${C_RESET}"; }
log_err()  { printf "  %s%s%s %s%s%s\n" "${C_RED}" "${GL_ERR}" "${C_RESET}" "${C_RED}" "$1" "${C_RESET}" >&2; }

LOG_FILE=""
cleanup() {
    if [[ -n "$LOG_FILE" && -f "$LOG_FILE" ]]; then
        rm -f "$LOG_FILE" 2>/dev/null || true
    fi
}
trap cleanup EXIT

on_error() {
    local exit_code=$?
    local line_no=$1
    log_err "Build failed at line ${line_no} (exit code ${exit_code})"
    if [[ -n "$LOG_FILE" && -f "$LOG_FILE" ]]; then
        printf "\n%s--- Last 30 lines of build log ---%s\n" "${C_DIM}" "${C_RESET}" >&2
        tail -n 30 "$LOG_FILE" >&2 || true
    fi
    exit "$exit_code"
}
trap 'on_error $LINENO' ERR

run_logged() {
    local label="$1"
    shift
    local t0 t1
    t0=$(now_ms)
    if (( VERBOSE )); then
        log_info "$label"
        "$@"
    else
        LOG_FILE="$(mktemp)"
        if ! "$@" >"$LOG_FILE" 2>&1; then
            log_err "$label failed"
            tail -n 40 "$LOG_FILE" >&2 || true
            return 1
        fi
        rm -f "$LOG_FILE"
        LOG_FILE=""
    fi
    t1=$(now_ms)
    log_ok "$label  $(printf '%s[%s]%s' "${C_DIM}" "$(fmt_ms $((t1 - t0)))" "${C_RESET}")"
}

print_banner() {
    local mode_str="PGO 2-PASS"
    (( USE_PGO == 0 )) && mode_str="NO-PGO"
    local cc_str="GCC"
    (( USE_CLANG == 1 )) && cc_str="CLANG"
    local arch_str="NATIVE"
    (( PORTABLE == 1 )) && arch_str="x86-64-v3"
    printf "\n%s╭────────────────────────────────────────────────────────────────────────────╮%s\n" "${C_CYAN}" "${C_RESET}"
    printf "%s│%s  %s◆ OpenMoHAA — Sofia Edition  · Linux Build & GOG Pipeline%s                 %s│%s\n" "${C_CYAN}" "${C_RESET}" "${C_BOLD}" "${C_RESET}" "${C_CYAN}" "${C_RESET}"
    printf "%s│%s   %-6s %-6s %-10s %-14s                                  %s│%s\n" "${C_CYAN}" "${C_RESET}" "HOST" "$cc_str" "$arch_str" "$mode_str" "${C_CYAN}" "${C_RESET}"
    printf "%s├────────────────────────────────────────────────────────────────────────────┤%s\n" "${C_CYAN}" "${C_RESET}"
    printf "%s│%s  Container       %-58s%s│%s\n" "${C_CYAN}" "${C_RESET}" "${OPENMOHAA_DISTROBOX}" "${C_CYAN}" "${C_RESET}"
    printf "%s│%s  Toolchain       %-58s%s│%s\n" "${C_CYAN}" "${C_RESET}" "${cc_str} + LTO + mold + sccache" "${C_CYAN}" "${C_RESET}"
    printf "%s│%s  Install dir     %-58s%s│%s\n" "${C_CYAN}" "${C_RESET}" "${OPENMOHAA_INSTALL_DIR:0:58}" "${C_CYAN}" "${C_RESET}"
    printf "%s╰────────────────────────────────────────────────────────────────────────────╯%s\n" "${C_CYAN}" "${C_RESET}"
}

usage() {
    cat <<EOF
Usage: ./build.sh [OPTIONS]

Options:
  --no-pgo         Skip 2-pass PGO (fast incremental build)
  --pgo            Force 2-pass PGO (default)
  --clang          Use Clang + ThinLTO instead of GCC + LTO
  --portable       Build with -march=x86-64-v3 instead of -march=native
  --clean          Clean build directory before building
  --no-stage       Build only; do not stage into OPENMOHAA_INSTALL_DIR
  --test           Run CTest + standalone tests/test_sofia_*.c unit tests
  --sanitizers     Enable ASan + UBSan (forces --no-pgo)
  --compile-db     Export compile_commands.json
  --tidy           Run clang-tidy on modified/Sofia sources
  --format-check   Run clang-format --dry-run -Werror
  --check-deps     Check .deps/ & container packages against latest upstream
  --update-deps    Fetch latest stable .deps/ tarballs & update deps.versions
  --allow-major    Allow major version bumps with --update-deps
  --update-container Upgrade packages inside Fedora Distrobox container
  -v, --verbose    Show full compiler output
  -h, --help       Show this help
EOF
}

# ==============================================================================
# CLI Argument Parsing
# ==============================================================================
ORIG_ARGS=("$@")
while [[ $# -gt 0 ]]; do
    case "$1" in
        --no-pgo)       USE_PGO=0 ;;
        --pgo)          USE_PGO=1 ;;
        --clang)        USE_CLANG=1 ;;
        --portable)     PORTABLE=1 ;;
        --clean)        CLEAN_BUILD=1 ;;
        --no-stage)     NO_STAGE=1 ;;
        --test)         RUN_TESTS=1 ;;
        --sanitizers)   USE_SANITIZERS=1; USE_PGO=0 ;;
        --compile-db)   GEN_COMPILE_DB=1 ;;
        --tidy)         RUN_TIDY=1 ;;
        --format-check) RUN_FORMAT_CHECK=1 ;;
        --check-deps)   CHECK_DEPS=1 ;;
        --update-deps)  UPDATE_DEPS=1 ;;
        --allow-major)  ALLOW_MAJOR=1 ;;
        --update-container) UPDATE_CONTAINER=1 ;;
        -v|--verbose)   VERBOSE=1 ;;
        --_container-step)
            shift
            IN_CONTAINER_STEP="$1"
            ;;
        --_pgo-phase)
            shift
            PGO_PHASE="$1"
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            log_err "Unknown option: $1"
            usage
            exit 1
            ;;
    esac
    shift
done

in_container() {
    [[ -f /run/.containerenv ]] || [[ -f /.dockerenv ]]
}

run_in_distrobox() {
    local extra_args=("$@")
    local cmd_args=""
    if ! command -v distrobox >/dev/null 2>&1; then
        log_err "distrobox not found on host"
        exit 1
    fi
    if (( ${#ORIG_ARGS[@]} > 0 )); then
        cmd_args+="$(printf '%q ' "${ORIG_ARGS[@]}")"
    fi
    if (( ${#extra_args[@]} > 0 )); then
        cmd_args+="$(printf '%q ' "${extra_args[@]}")"
    fi
    distrobox enter "$OPENMOHAA_DISTROBOX" -- bash -lc "cd $(printf '%q' "$REPO_ROOT") && ./build.sh ${cmd_args}"
}

# ==============================================================================
# Container Build Steps
# ==============================================================================
ensure_container_deps() {
    step_header "1/6" "Container Build Dependencies"
    local required_cmds=(cmake ninja mold sccache patchelf flex bison gcc g++)
    local missing=()
    for cmd in "${required_cmds[@]}"; do
        command -v "$cmd" >/dev/null 2>&1 || missing+=("$cmd")
    done
    if (( ${#missing[@]} > 0 )); then
        log_warn "Missing tools in container (${missing[*]}), attempting dnf install..."
        sudo dnf install -y cmake ninja-build mold sccache patchelf flex bison gcc gcc-c++ \
            openal-soft-devel SDL3-devel glslc vulkan-headers libcurl-devel libjpeg-turbo-devel \
            libogg-devel libvorbis-devel opus-devel opusfile-devel libmad-devel freetype-devel
    fi
    log_ok "Toolchain ready ($(cmake --version | head -n1), $(ninja --version), mold)"
}

_fetch_and_extract_dep() {
    local name="$1" ver="$2" url_tmpl="$3" sha="$4" dest_dir="$5"
    local url tarball
    url="${url_tmpl//\$\{VER\}/$ver}"
    tarball="${DEPS_DIR}/tarballs/${name}-${ver}.tar.gz"
    mkdir -p "${DEPS_DIR}/tarballs"

    if [[ ! -f "$tarball" ]]; then
        run_logged "Downloading ${name} ${ver}" \
            curl -fsSL --retry 3 --max-time 60 -o "${tarball}.tmp" "$url"
        mv "${tarball}.tmp" "$tarball"
    fi

    if [[ -n "$sha" ]]; then
        echo "${sha}  ${tarball}" | sha256sum -c --status || {
            log_err "SHA-256 mismatch for ${tarball}! Removing corrupt tarball."
            rm -f "$tarball"
            exit 1
        }
    fi

    rm -rf "$dest_dir"
    mkdir -p "$dest_dir"
    tar -xzf "$tarball" -C "$dest_dir" --strip-components=1
}

build_static_deps() {
    step_header "2/6" "Static Allocator & Compression (mimalloc v${MIMALLOC_VERSION} + zlib-ng ${ZLIBNG_VERSION})"
    mkdir -p "$DEPS_DIR"

    if [[ ! -f "$MIMALLOC_LIB" ]] || [[ "$(cat "${MIMALLOC_DIR}/.built_version" 2>/dev/null || true)" != "$MIMALLOC_VERSION" ]]; then
        _fetch_and_extract_dep "mimalloc" "$MIMALLOC_VERSION" "$MIMALLOC_URL_TMPL" "$MIMALLOC_SHA256" "$MIMALLOC_DIR"
        run_logged "Building static libmimalloc.a (v${MIMALLOC_VERSION})" \
            bash -c "cmake -S '$MIMALLOC_DIR' -B '$MIMALLOC_DIR/build' -G Ninja -DCMAKE_BUILD_TYPE=Release -DMI_BUILD_SHARED=OFF -DMI_BUILD_TESTS=OFF -DMI_BUILD_OBJECT=OFF && cmake --build '$MIMALLOC_DIR/build' -j\$(nproc)"
        printf '%s\n' "$MIMALLOC_VERSION" > "${MIMALLOC_DIR}/.built_version"
    else
        log_ok "Using cached ${MIMALLOC_LIB#${REPO_ROOT}/} v${MIMALLOC_VERSION} ($(human_size "$(stat -c%s "$MIMALLOC_LIB")"))"
    fi

    if [[ ! -f "$ZLIBNG_LIB" ]] || [[ "$(cat "${ZLIBNG_DIR}/.built_version" 2>/dev/null || true)" != "$ZLIBNG_VERSION" ]]; then
        _fetch_and_extract_dep "zlib-ng" "$ZLIBNG_VERSION" "$ZLIBNG_URL_TMPL" "$ZLIBNG_SHA256" "$ZLIBNG_DIR"
        run_logged "Building static zlib-ng ${ZLIBNG_VERSION} (ZLIB_COMPAT=ON)" \
            bash -c "cmake -S '$ZLIBNG_DIR' -B '$ZLIBNG_DIR/build' -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DZLIB_COMPAT=ON -DZLIB_ENABLE_TESTS=OFF && cmake --build '$ZLIBNG_DIR/build' -j\$(nproc)"
        printf '%s\n' "$ZLIBNG_VERSION" > "${ZLIBNG_DIR}/.built_version"
    else
        log_ok "Using cached ${ZLIBNG_LIB#${REPO_ROOT}/} ${ZLIBNG_VERSION} ($(human_size "$(stat -c%s "$ZLIBNG_LIB")"))"
    fi
}

compile_openmohaa() {
    step_header "3/6" "Compiling OpenMoHAA (CMake + Ninja + mold + mimalloc)"

    if (( CLEAN_BUILD )); then
        rm -rf "$BUILD_DIR"
        log_ok "Cleaned ${BUILD_DIR#${REPO_ROOT}/}"
    fi

    local cc_bin="gcc" cxx_bin="g++"
    local lto_flag="-flto=auto"
    if (( USE_CLANG )); then
        cc_bin="clang"
        cxx_bin="clang++"
        lto_flag="-flto=thin"
    fi

    local arch_flag="-march=native -mtune=native"
    (( PORTABLE )) && arch_flag="-march=x86-64-v3 -mtune=generic"

    local pgo_flags=""
    if [[ "$PGO_PHASE" == "gen" ]]; then
        mkdir -p "$PGO_DATA_DIR"
        rm -rf "${PGO_DATA_DIR:?}"/*
        pgo_flags="-fprofile-generate=${PGO_DATA_DIR}"
    elif [[ "$PGO_PHASE" == "use" ]]; then
        if (( USE_CLANG )); then
            pgo_flags="-fprofile-use=${PGO_DATA_DIR}/default.profdata"
        else
            pgo_flags="-fprofile-use=${PGO_DATA_DIR} -fprofile-correction"
        fi
    fi

    local san_flags=""
    if (( USE_SANITIZERS )); then
        san_flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
        lto_flag=""
    fi

    local c_flags="${arch_flag} ${lto_flag} ${pgo_flags} ${san_flags}"
    local exe_link_flags="-fuse-ld=mold -Wl,--whole-archive ${MIMALLOC_LIB} -Wl,--no-whole-archive ${lto_flag} ${pgo_flags} ${san_flags}"
    local shared_link_flags="-fuse-ld=mold ${lto_flag} ${pgo_flags} ${san_flags}"

    local cmake_args=(
        -S "$REPO_ROOT"
        -B "$BUILD_DIR"
        -G Ninja
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_C_COMPILER="$cc_bin"
        -DCMAKE_CXX_COMPILER="$cxx_bin"
        -DCMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG ${c_flags}"
        -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG ${c_flags}"
        -DCMAKE_EXE_LINKER_FLAGS_RELEASE="${exe_link_flags}"
        -DCMAKE_SHARED_LINKER_FLAGS_RELEASE="${shared_link_flags}"
        -DCMAKE_MODULE_LINKER_FLAGS_RELEASE="${shared_link_flags}"
        -DUSE_INTERNAL_ZLIB=OFF
        -DZLIB_LIBRARY="$ZLIBNG_LIB"
        -DZLIB_INCLUDE_DIR="${ZLIBNG_DIR}/build"
        -DBUILD_GAME_QVMS=OFF
        -DUSE_RENDERER_DLOPEN=ON
    )

    if [[ "$PGO_PHASE" == "none" ]] && (( ! USE_SANITIZERS )) && command -v sccache >/dev/null 2>&1; then
        cmake_args+=(
            -DCMAKE_C_COMPILER_LAUNCHER=sccache
            -DCMAKE_CXX_COMPILER_LAUNCHER=sccache
        )
    fi

    if (( GEN_COMPILE_DB )); then
        cmake_args+=(-DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
    fi

    run_logged "Configuring CMake (${cc_bin}, PGO=${PGO_PHASE})" cmake "${cmake_args[@]}"
    run_logged "Building targets with Ninja" cmake --build "$BUILD_DIR" -j"$(nproc)"

    if (( GEN_COMPILE_DB )) && [[ -f "${BUILD_DIR}/compile_commands.json" ]]; then
        cp -f "${BUILD_DIR}/compile_commands.json" "${REPO_ROOT}/compile_commands.json"
        log_ok "Exported compile_commands.json"
    fi
}

run_unit_tests() {
    step_header "4/6" "Unit Tests (CTest + Standalone Sofia Tests)"
    if (( ! RUN_TESTS )); then
        log_info "Skipped (pass --test to run CTest and standalone tests)"
        return 0
    fi
    run_logged "Running CTest" ctest --test-dir "$BUILD_DIR" --output-on-failure
    if compgen -G "${REPO_ROOT}/tests/test_sofia_*.c" >/dev/null 2>&1; then
        for t in "${REPO_ROOT}"/tests/test_sofia_*.c; do
            local out="${BUILD_DIR}/$(basename "${t%.c}")"
            if [[ "$(basename "$t")" == "test_sofia_openal_context.c" ]]; then
                run_logged "Test $(basename "$t")" bash -c "gcc -O2 -Wall -DUSE_OPENAL -ffunction-sections -fdata-sections -I'${REPO_ROOT}/code' -I'${REPO_ROOT}/code/client' '$t' '${REPO_ROOT}/code/sofia/client/snd_sofia_occlusion.c' '${REPO_ROOT}/code/sofia/client/snd_sofia_acoustics.c' -Wl,--gc-sections -lopenal -lm -o '$out' && ALSOFT_DRIVERS=null '$out'"
            else
                run_logged "Test $(basename "$t")" bash -c "gcc -O2 -Wall -pthread -I'${REPO_ROOT}/code' '$t' -lm -o '$out' && '$out'"
            fi
        done
    fi
    if compgen -G "${REPO_ROOT}/tests/test_sofia_ai_*.cpp" >/dev/null 2>&1; then
        local cxx_bin="g++"
        (( USE_CLANG )) && cxx_bin="clang++"
        local san_flags=""
        (( USE_SANITIZERS )) && san_flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
        for t in "${REPO_ROOT}"/tests/test_sofia_ai_*.cpp; do
            local base impl out
            base="$(basename "${t%.cpp}")"
            impl="${REPO_ROOT}/code/sofia/ai/${base#test_}.cpp"
            out="${BUILD_DIR}/${base}"
            if [[ -f "$impl" ]]; then
                run_logged "Test ${base}.cpp" bash -c \
                    "$cxx_bin -std=c++11 -O2 -Wall -Wextra -Werror $san_flags -I\"$REPO_ROOT/code\" -I\"$REPO_ROOT/code/sofia/ai\" \"$impl\" \"$t\" -lm -o \"$out\" && \"$out\""
            else
                run_logged "Test ${base}.cpp" bash -c \
                    "$cxx_bin -std=c++11 -O2 -Wall -Wextra -Werror $san_flags -I\"$REPO_ROOT/code\" -I\"$REPO_ROOT/code/sofia/ai\" \"$t\" -lm -o \"$out\" && \"$out\""
            fi
        done
    fi
}

stage_binaries() {
    step_header "5/6" "Staging Binaries to GOG Directory"
    if (( NO_STAGE )); then
        log_info "Skipped (--no-stage)"
        return 0
    fi
    mkdir -p "$OPENMOHAA_INSTALL_DIR"
    find "$OPENMOHAA_INSTALL_DIR" -maxdepth 1 -type f \( -name "openmohaa" -o -name "omohaaded" -o -name "launch_openmohaa_*" -o -name "renderer_*.so" -o -name "cgame.so" -o -name "game.so" \) -delete
    local staged=0
    local bin_dir="${BUILD_DIR}/bin"
    [[ ! -d "$bin_dir" ]] && bin_dir="$BUILD_DIR"

    while IFS= read -r -d '' f; do
        cp -f "$f" "$OPENMOHAA_INSTALL_DIR/"
        staged=$((staged + 1))
    done < <(find "$BUILD_DIR" -maxdepth 4 -type f \( -name "openmohaa" -o -name "omohaaded" -o -name "launch_openmohaa_*" -o -name "renderer_*.so" -o -name "cgame.so" -o -name "game.so" \) -print0)

    log_ok "Staged ${staged} binaries/modules into ${OPENMOHAA_INSTALL_DIR}"
}

bundle_shared_libs() {
    step_header "6/6" "Bundling Shared Libraries & Patching DT_RPATH (\$ORIGIN/lib)"
    if (( NO_STAGE )); then
        log_info "Skipped (--no-stage)"
        return 0
    fi

    local lib_dir="${OPENMOHAA_INSTALL_DIR}/lib"
    rm -rf "$lib_dir"
    mkdir -p "$lib_dir"

    local targets=()
    while IFS= read -r -d '' f; do
        targets+=("$f")
    done < <(find "$OPENMOHAA_INSTALL_DIR" -maxdepth 1 -type f \( -name "openmohaa" -o -name "omohaaded" -o -name "launch_openmohaa_*" -o -name "renderer_*.so" -o -name "cgame.so" -o -name "game.so" \) -print0)

    local bundled=0
    for bin in "${targets[@]}"; do
        while IFS= read -r dep_path; do
            [[ -z "$dep_path" || ! -f "$dep_path" ]] && continue
            local base
            base="$(basename "$dep_path")"
            case "$base" in
                linux-vdso.so*|ld-linux*|libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|libresolv.so*|libGL*.so*|libEGL*.so*|libX11*.so*|libxcb*.so*|libwayland-*.so*|libvulkan*.so*|libdrm*.so*|libstdc++.so*|libgcc_s.so*)
                    continue
                    ;;
            esac
            if [[ ! -f "${lib_dir}/${base}" ]]; then
                cp -L "$dep_path" "${lib_dir}/${base}"
                bundled=$((bundled + 1))
            fi
        done < <(ldd "$bin" 2>/dev/null | awk '/=> \// { print $3 }')
    done

    # Explicitly bundle dlopen'd libopenal.so.1 if present
    local openal_path
    openal_path="$(ldconfig -p 2>/dev/null | awk '/libopenal\.so\.1 .*x86-64/ { print $NF; exit }')"
    if [[ -n "$openal_path" && -f "$openal_path" && ! -f "${lib_dir}/libopenal.so.1" ]]; then
        cp -L "$openal_path" "${lib_dir}/libopenal.so.1"
        bundled=$((bundled + 1))
        log_ok "Explicitly bundled dlopen library: libopenal.so.1"
    fi

    for bin in "${targets[@]}"; do
        patchelf --force-rpath --set-rpath '$ORIGIN/lib' "$bin" 2>/dev/null || true
    done
    for lib in "${lib_dir}"/*.so*; do
        [[ -f "$lib" ]] && patchelf --force-rpath --set-rpath '$ORIGIN' "$lib" 2>/dev/null || true
    done

    log_ok "Bundled ${bundled} new libraries into lib/ and patched DT_RPATH=\$ORIGIN/lib"
}

host_ldd_check() {
    if (( NO_STAGE )); then
        return 0
    fi
    step_header "HOST" "Host-Side Portability Check (ldd)"
    local failed=0
    while IFS= read -r -d '' f; do
        if ldd "$f" 2>&1 | grep -q "not found"; then
            log_err "FAIL  $(basename "$f") (missing dependencies)"
            ldd "$f" | grep "not found" >&2 || true
            failed=1
        else
            log_ok "PASS  $(basename "$f")"
        fi
    done < <(find "$OPENMOHAA_INSTALL_DIR" -maxdepth 1 -type f \( -name "openmohaa" -o -name "omohaaded" -o -name "renderer_*.so" -o -name "cgame.so" -o -name "game.so" \) -print0)
    (( failed == 0 ))
}

run_pgo_training() {
    step_header "PGO" "Training Run (${PGO_MAP} · ${PGO_DURATION}s)"
    local exe="${OPENMOHAA_INSTALL_DIR}/openmohaa"
    if [[ ! -x "$exe" ]]; then
        log_err "Missing ${exe} for PGO training"
        return 1
    fi
    log_info "Launching openmohaa on ${PGO_MAP} for ${PGO_DURATION}s..."
    timeout --signal=TERM "${PGO_DURATION}s" "$exe" \
        +set fs_basepath "$OPENMOHAA_INSTALL_DIR" \
        +set sofia_profiler 0 \
        +devmap "$PGO_MAP" >/dev/null 2>&1 || true

    if (( USE_CLANG )) && command -v llvm-profdata >/dev/null 2>&1; then
        llvm-profdata merge -output="${PGO_DATA_DIR}/default.profdata" "${PGO_DATA_DIR}"/*.profraw
    fi
    log_ok "PGO profile data collected"
}

# ==============================================================================
# Main Execution Flow
# ==============================================================================
if in_container; then
    case "$IN_CONTAINER_STEP" in
        build)
            ensure_container_deps
            build_static_deps
            compile_openmohaa
            run_unit_tests
            stage_binaries
            bundle_shared_libs
            ;;
        *)
            ensure_container_deps
            build_static_deps
            compile_openmohaa
            run_unit_tests
            stage_binaries
            bundle_shared_libs
            ;;
    esac
    exit 0
fi

_github_latest_tag() {
    local repo="$1"
    curl -fsSL --retry 3 --max-time 15 "https://api.github.com/repos/${repo}/releases/latest" \
        | python3 -c 'import sys, json; d=json.load(sys.stdin); print(d.get("tag_name","").lstrip("v"))'
}

check_deps() {
    step_header "DEPS" "Checking Static & Container Dependencies"
    local mi_lat zl_lat
    mi_lat="$(_github_latest_tag "$MIMALLOC_REPO" || echo "unknown")"
    zl_lat="$(_github_latest_tag "$ZLIBNG_REPO" || echo "unknown")"
    printf "  %-14s %-12s -> %-12s\n" "mimalloc" "$MIMALLOC_VERSION" "$mi_lat"
    printf "  %-14s %-12s -> %-12s\n" "zlib-ng"  "$ZLIBNG_VERSION"  "$zl_lat"
    echo "  Checking Fedora container updates (dnf check-update)..."
    distrobox enter "$OPENMOHAA_DISTROBOX" -- dnf check-update -q \
        mold sccache cmake glslc openal-soft-devel libcurl-devel vulkan-headers SDL3-devel || true
}

update_deps() {
    step_header "DEPS" "Updating Static Dependencies (deps.versions)"
    mkdir -p "${DEPS_DIR}/tarballs"
    local mi_lat zl_lat
    mi_lat="$(_github_latest_tag "$MIMALLOC_REPO")"
    zl_lat="$(_github_latest_tag "$ZLIBNG_REPO")"

    if (( ! ALLOW_MAJOR )); then
        if [[ "${mi_lat%%.*}" != "${MIMALLOC_VERSION%%.*}" ]]; then
            log_warn "Skipping mimalloc major bump ${MIMALLOC_VERSION} -> ${mi_lat} (pass --allow-major to accept)"
            mi_lat="$MIMALLOC_VERSION"
        fi
        if [[ "${zl_lat%%.*}" != "${ZLIBNG_VERSION%%.*}" ]]; then
            log_warn "Skipping zlib-ng major bump ${ZLIBNG_VERSION} -> ${zl_lat} (pass --allow-major to accept)"
            zl_lat="$ZLIBNG_VERSION"
        fi
    fi

    local mi_url="${MIMALLOC_URL_TMPL//\$\{VER\}/$mi_lat}"
    local zl_url="${ZLIBNG_URL_TMPL//\$\{VER\}/$zl_lat}"
    local mi_tb="${DEPS_DIR}/tarballs/mimalloc-${mi_lat}.tar.gz"
    local zl_tb="${DEPS_DIR}/tarballs/zlib-ng-${zl_lat}.tar.gz"

    if [[ ! -f "$mi_tb" ]]; then
        run_logged "Downloading mimalloc ${mi_lat}" curl -fsSL --retry 3 --max-time 60 -o "${mi_tb}.tmp" "$mi_url"
        mv "${mi_tb}.tmp" "$mi_tb"
    fi
    if [[ ! -f "$zl_tb" ]]; then
        run_logged "Downloading zlib-ng ${zl_lat}" curl -fsSL --retry 3 --max-time 60 -o "${zl_tb}.tmp" "$zl_url"
        mv "${zl_tb}.tmp" "$zl_tb"
    fi

    local mi_sha zl_sha
    mi_sha="$(sha256sum "$mi_tb" | awk '{print $1}')"
    zl_sha="$(sha256sum "$zl_tb" | awk '{print $1}')"

    cat > "${DEPS_MANIFEST}.tmp" <<EOF
# OpenMoHAA Sofia Edition — Pinned Static Dependency Manifest
# Managed by ./build.sh --check-deps and ./build.sh --update-deps

MIMALLOC_REPO="${MIMALLOC_REPO}"
MIMALLOC_VERSION="${mi_lat}"
MIMALLOC_URL_TMPL='${MIMALLOC_URL_TMPL}'
MIMALLOC_SHA256="${mi_sha}"

ZLIBNG_REPO="${ZLIBNG_REPO}"
ZLIBNG_VERSION="${zl_lat}"
ZLIBNG_URL_TMPL='${ZLIBNG_URL_TMPL}'
ZLIBNG_SHA256="${zl_sha}"
EOF
    mv "${DEPS_MANIFEST}.tmp" "$DEPS_MANIFEST"
    log_ok "Updated deps.versions: mimalloc=${mi_lat}, zlib-ng=${zl_lat}"
}

update_container() {
    step_header "CONTAINER" "Upgrading Fedora Distrobox Packages"
    distrobox enter "$OPENMOHAA_DISTROBOX" -- sudo dnf upgrade -y --refresh
}

# Host entry point
print_banner

if (( UPDATE_CONTAINER )); then
    update_container
fi
if (( CHECK_DEPS )); then
    check_deps
    exit 0
fi
if (( UPDATE_DEPS )); then
    update_deps
    exit 0
fi

if (( RUN_FORMAT_CHECK )); then
    run_logged "Checking clang-format" bash -c "find '${REPO_ROOT}/code/sofia' -type f \( -name '*.c' -o -name '*.cpp' -o -name '*.h' \) -exec clang-format --dry-run -Werror {} + && clang-format --dry-run -Werror '${REPO_ROOT}'/tests/test_sofia_*.c '${REPO_ROOT}'/tests/test_sofia_*.cpp"
fi

if (( RUN_TIDY )); then
    if [[ ! -f "${REPO_ROOT}/compile_commands.json" ]]; then
        GEN_COMPILE_DB=1
    fi
fi

if (( USE_PGO )); then
    step_header "1/4" "PGO Pass 1/2: Instrumented Build"
    run_in_distrobox --_container-step build --_pgo-phase gen

    step_header "2/4" "PGO Training Run"
    run_pgo_training

    step_header "3/4" "PGO Pass 2/2: Profile-Guided Rebuild"
    run_in_distrobox --_container-step build --_pgo-phase use

    step_header "4/4" "Host Verification"
    host_ldd_check
else
    run_in_distrobox --_container-step build --_pgo-phase none
    host_ldd_check
fi

printf "\n%s✓ BUILD & STAGING COMPLETE%s\n" "${C_GREEN}${C_BOLD}" "${C_RESET}"
printf "  Launch: cd %q && ./openmohaa\n" "$OPENMOHAA_INSTALL_DIR"
