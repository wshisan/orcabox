#!/usr/bin/env bash
# autobuild.sh - 一键编译脚本
# 使用 cmake + gcc/g++ 构建工程。
# 用法: ./autobuild.sh [Debug|Release|clean]
set -e

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT_DIR/build"

BUILD_TYPE="${1:-Debug}"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

# 工具链探测
: "${CC:=gcc}"
: "${CXX:=g++}"
CC_EXE="$(command -v "$CC" || true)"
CXX_EXE="$(command -v "$CXX" || true)"
CMAKE_EXE="$(command -v cmake || true)"

if [ -z "$CC_EXE" ] || [ -z "$CXX_EXE" ]; then
    echo "[autobuild] 未找到编译器: CC=$CC ($CC_EXE), CXX=$CXX ($CXX_EXE)"
    exit 1
fi
if [ -z "$CMAKE_EXE" ]; then
    echo "[autobuild] 未找到 cmake"
    exit 1
fi

echo "============================================"
echo " CC      : $CC_EXE  ($("$CC" --version | head -n1))"
echo " CXX     : $CXX_EXE  ($("$CXX" --version | head -n1))"
echo " CMAKE   : $CMAKE_EXE  ($("$CMAKE_EXE" --version | head -n1))"
echo " BUILD   : $BUILD_TYPE  (jobs=$JOBS)"
echo "============================================"

if [ "$BUILD_TYPE" = "clean" ]; then
    echo "[autobuild] 清理构建目录: $BUILD_DIR"
    rm -rf "$BUILD_DIR"
    exit 0
fi

mkdir -p "$BUILD_DIR"

"$CMAKE_EXE" -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_C_COMPILER="$CC" \
    -DCMAKE_CXX_COMPILER="$CXX"

"$CMAKE_EXE" --build "$BUILD_DIR" -j "$JOBS"

echo "[autobuild] 构建完成 ✔"

# 定位可执行文件并提示手动执行
MAIN_EXE="$(find "$BUILD_DIR" -maxdepth 1 -type f -name 'orcabox*' | head -n1)"
if [ -n "$MAIN_EXE" ]; then
    echo "[autobuild] 可执行文件: $MAIN_EXE"
    echo "[autobuild] 手动执行:   \"$MAIN_EXE\""
else
    echo "[autobuild] 警告: 未找到 orcabox 可执行文件"
fi

echo "[autobuild] 产物库:"
find "$BUILD_DIR" -maxdepth 2 -type f -name '*.a' -printf '  %p\n'

# ---- 安装到 public 发布目录 ----
PUBLIC_DIR="$ROOT_DIR/public"
echo "[autobuild] 安装到发布目录: $PUBLIC_DIR"
"$CMAKE_EXE" --install "$BUILD_DIR" --prefix "$PUBLIC_DIR" >/dev/null
echo "[autobuild] 发布目录内容:"
find "$PUBLIC_DIR" -maxdepth 2 -type f -printf '  %p\n' | sed "s|$ROOT_DIR/||"