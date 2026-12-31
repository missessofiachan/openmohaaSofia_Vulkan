#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BOX="${OPENMOHAA_DISTROBOX:-fedora}"
BUILD_DIR="${SOFIA_WINDOWS_BUILD_DIR:-$ROOT/build/windows-portable-x64}"
OUTPUT_DIR="${SOFIA_WINDOWS_OUTPUT_DIR:-$ROOT/dist}"
BLOOD_PK3="${SOFIA_BLOOD_PK3:-$HOME/.openmohaa/main/zzzz_sofia_blood.pk3}"
SYSROOT="${MINGW64_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"

if [[ "${1:-}" != "--inside-distrobox" ]]; then
    command -v distrobox >/dev/null || { echo "Install Distrobox first." >&2; exit 1; }
    exec distrobox enter "$BOX" -- env \
        SOFIA_WINDOWS_BUILD_DIR="$BUILD_DIR" SOFIA_WINDOWS_OUTPUT_DIR="$OUTPUT_DIR" \
        SOFIA_WINDOWS_JOBS="${SOFIA_WINDOWS_JOBS:-8}" SOFIA_BLOOD_PK3="$BLOOD_PK3" \
        MINGW64_SYSROOT="$SYSROOT" \
        bash "$ROOT/build-windows.sh" --inside-distrobox
fi

for cmd in cmake ninja x86_64-w64-mingw32-gcc x86_64-w64-mingw32-g++ \
           x86_64-w64-mingw32-windres glslc python3 zip unzip; do
    command -v "$cmd" >/dev/null || { echo "Missing required tool: $cmd" >&2; exit 1; }
done
[[ -f "$BLOOD_PK3" ]] || { echo "Missing Sofia blood PK3: $BLOOD_PK3 (set SOFIA_BLOOD_PK3)" >&2; exit 1; }
unzip -tq "$BLOOD_PK3" >/dev/null
for dll in SDL3.dll OpenAL32.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
    [[ -f "$SYSROOT/bin/$dll" ]] || { echo "Missing Windows runtime: $SYSROOT/bin/$dll" >&2; exit 1; }
done

mkdir -p "$BUILD_DIR" "$OUTPUT_DIR"
BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
archive="$OUTPUT_DIR/OpenMoHAA-Sofia-Windows-x64.zip"
[[ ! -e "$archive" ]] || { echo "Refusing to overwrite $archive" >&2; exit 1; }

cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
    -DCMAKE_FIND_ROOT_PATH="$SYSROOT" -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_GAME_QVMS=OFF -DUSE_INTERNAL_SDL=OFF \
    -DCMAKE_C_FLAGS=-DSOFIA_WINDOWS_PORTABLE=1 \
    -DCMAKE_CXX_FLAGS=-DSOFIA_WINDOWS_PORTABLE=1
cmake --build "$BUILD_DIR" --parallel "${SOFIA_WINDOWS_JOBS:-8}"

stage="$(mktemp -d "$BUILD_DIR/package.XXXXXXXX")"
mkdir -p "$stage/main" "$stage/licenses"
for binary in openmohaa.exe omohaaded.exe cgame.dll game.dll renderer_opengl1.dll renderer_vulkan.dll; do
    cp "$BUILD_DIR/Release/$binary" "$stage/"
done
for launcher in launch_openmohaa_base.exe launch_openmohaa_spearhead.exe launch_openmohaa_breakthrough.exe; do
    cp "$BUILD_DIR/$launcher" "$stage/"
done
for dll in SDL3.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
    cp "$SYSROOT/bin/$dll" "$stage/"
done
cp "$SYSROOT/bin/OpenAL32.dll" "$stage/OpenAL64.dll"
cp "$BLOOD_PK3" "$stage/main/zzzz_sofia_blood.pk3"
cp "$ROOT/COPYING.txt" "$stage/licenses/OpenMoHAA-GPL.txt"
cp /usr/share/licenses/mingw64-SDL3/LICENSE.txt "$stage/licenses/SDL3.txt"
cp /usr/share/licenses/mingw64-openal-soft/COPYING "$stage/licenses/OpenAL-Soft.txt"
cp /usr/share/licenses/mingw64-libgcc/COPYING.RUNTIME "$stage/licenses/GCC-Runtime.txt"
cp /usr/share/licenses/mingw64-winpthreads/COPYING "$stage/licenses/winpthreads.txt"
cat > "$stage/PORTABLE.txt" <<'EOF'
OpenMoHAA Sofia Edition: Windows x64 portable build

Extract into a writable game directory containing your legally obtained
Allied Assault game data. Original game PK3s are not included. The Sofia
blood PK3 is included in main/. Launch the executable or an expansion
launcher from this directory. Sofia and game configuration files, saves,
and downloaded PK3s are written inside this directory (normally main/,
mainta/, or maintt/), not Documents or AppData. Configuration files are
created by the game when needed.
EOF
(cd "$stage" && zip -qr "$archive" .)
unzip -tq "$archive" >/dev/null
echo "Portable ZIP: $archive"
echo "Packaging files retained in $stage"
