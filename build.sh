#!/usr/bin/env bash
# リポジトリ直下の CMakeLists.txt（記事で解説しているプロジェクト）をビルドする（macOS / Linux）
#
#   ./build.sh            # Debug でビルドする
#   ./build.sh Release    # Release でビルドする
#
# 生成先: build/NewProject_artefacts/<構成>/
# macOS では Xcode プロジェクトを生成する（Xcode が無い場合は CMake の既定ジェネレータを使う）
# ジェネレータを変えたい場合は環境変数で指定する（例: CMAKE_GENERATOR=Ninja ./build.sh）

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build"
CONFIG="${1:-Debug}"

if [[ ! -f "${ROOT}/External/JUCE/CMakeLists.txt" ]]; then
    echo "External/JUCE が見つかりません。git submodule update --init --recursive を実行してください" >&2
    exit 1
fi

GENERATOR_ARGS=()
if [[ -z "${CMAKE_GENERATOR:-}" && ! -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
    if [[ "$(uname)" == "Darwin" ]] && command -v xcodebuild >/dev/null 2>&1 && xcodebuild -version >/dev/null 2>&1; then
        GENERATOR_ARGS=(-G Xcode)
    fi
fi

echo "== configure (${CONFIG})"
cmake -S "${ROOT}" -B "${BUILD_DIR}" "${GENERATOR_ARGS[@]+"${GENERATOR_ARGS[@]}"}" -DCMAKE_BUILD_TYPE="${CONFIG}"

echo "== build (${CONFIG})"
cmake --build "${BUILD_DIR}" --config "${CONFIG}" --target NewProject --parallel

echo
echo "ビルドに成功しました"
echo "生成先: ${BUILD_DIR}/NewProject_artefacts/"
