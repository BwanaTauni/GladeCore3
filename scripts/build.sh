#!/usr/bin/env bash
# build.sh — сборка GladeCore: linux (corecli + game без raylib) и windows (PE32+ zig cc).
# Использование: bash scripts/build.sh linux | windows | all | test
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT" || exit 1
CXX="${CXX:-g++}"
if [ -z "${ZIG:-}" ]; then
  ZIG="$(python3 scripts/find_zig.py 2>/dev/null)"
fi
OUT_LINUX="build/linux"
OUT_WIN="build/win"

core_srcs() {
  ls src/core/*.cpp
}

build_corecli() {
  mkdir -p "$OUT_LINUX"
  "$CXX" -std=c++17 -O2 -Isrc/core -Itools -o "$OUT_LINUX/corecli" \
    tools/corecli.cpp tools/corecli_ops.cpp tools/corecli_ops2.cpp \
    tools/corecli_ops3.cpp src/core/*.cpp
}

build_game_linux() {
  mkdir -p "$OUT_LINUX"
  "$CXX" -std=c++17 -O2 -Isrc/core -Isrc/physics -Isrc/render -Isrc/audio -Isrc \
    -o "$OUT_LINUX/game" src/main.cpp src/app_*.cpp \
    src/render/canvas.cpp src/render/png_io.cpp src/render/gfx_soft.cpp \
    src/render/gfx_window.cpp src/render/font.cpp src/render/proc_shapes.cpp \
    src/render/sky.cpp src/render/camera.cpp src/render/world_ground.cpp \
    src/render/world_objects.cpp src/render/world_actors.cpp \
    src/render/actor_*.cpp \
    src/render/world_scene.cpp src/render/ui_panel.cpp src/render/ui_draw.cpp \
    src/render/ui_inv.cpp src/render/ui_craft.cpp src/render/ui_drag.cpp \
    src/render/ui_frame.cpp src/physics/*.cpp src/audio/audio_out.cpp \
    src/audio/synth.cpp src/core/*.cpp
}

rl_dir() {
  if [ -f third_party/raylib/src/rcore.c ]; then
    echo third_party/raylib/src
  elif [ -f third_party/raylib/rcore.c ]; then
    echo third_party/raylib
  else
    echo ""
  fi
}

build_windows() {
  if [ -z "$ZIG" ] || [ ! -x "$ZIG" ]; then
    echo "zig не найден: pip install --user ziglang"; return 1
  fi
  local rl
  rl="$(rl_dir)"
  if [ -z "$rl" ]; then
    echo "нет исходников raylib в third_party/raylib"; return 1
  fi
  mkdir -p "$OUT_WIN/obj"
  if [ ! -f "$OUT_WIN/obj/rcore.o" ]; then
    for f in rglfw.c rcore.c rshapes.c rtextures.c rtext.c rmodels.c \
             raudio.c utils.c; do
      "$ZIG" cc -target x86_64-windows-gnu -O2 -c "$rl/$f" \
        -o "$OUT_WIN/obj/${f%.c}.o" -I"$rl" -I"$rl/external/glfw/include" \
        -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 -DSUPPORT_DEFAULT_FONT \
        -D_GLFW_WIN32 || return 1
    done
  fi
  "$ZIG" c++ -target x86_64-windows-gnu -O2 -std=c++17 -DGLADE_WITH_RAYLIB \
    -DGLADE_AUDIO_RAYLIB -I"$rl" -Isrc/core -Isrc/physics -Isrc/render \
    -Isrc/audio -Isrc src/main.cpp src/app_*.cpp src/render/*.cpp \
    src/physics/*.cpp src/audio/audio_out.cpp src/audio/synth.cpp \
    src/core/*.cpp "$OUT_WIN"/obj/*.o -o "$OUT_WIN/GladeCore.exe" \
    -lwinmm -lgdi32 -lopengl32 -luser32 -lshell32 -static -lm || return 1
  echo "собрано: $OUT_WIN/GladeCore.exe"
  package_windows
}

package_windows() {
  local dwin="dist/windows"
  rm -rf "$dwin"
  mkdir -p "$dwin/data/fixtures"
  cp "$OUT_WIN/GladeCore.exe" "$dwin/GladeCore.exe"
  cp data/*.json "$dwin/data/"
  cp data/fixtures/*.json "$dwin/data/fixtures/"
  cp dist_readme.txt "$dwin/README.txt"
  echo "упаковано: $dwin (exe + data + README.txt)"
}

case "${1:-all}" in
  linux) build_corecli && build_game_linux && echo "собрано: $OUT_LINUX/corecli, $OUT_LINUX/game" ;;
  windows) build_windows ;;
  all) build_corecli && build_game_linux && build_windows ;;
  test) python3 -m pytest -q tests ;;
  *) echo "использование: build.sh linux|windows|all|test"; exit 1 ;;
esac
