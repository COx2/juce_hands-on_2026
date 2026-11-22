#!/usr/bin/env bash
# Completed/Step1 〜 Step5 の完成形をまとめてビルドする（macOS / Linux）
#
#   ./build_completed.sh                 # Debug で全ステップをビルドする
#   ./build_completed.sh Release         # Release でビルドする
#   ./build_completed.sh Debug Step3 Step5   # 指定したステップだけをビルドする
#
# 生成先: build-completed/<ステップ名>_artefacts/<構成>/
# ジェネレータを変えたい場合は環境変数で指定する（例: CMAKE_GENERATOR=Xcode ./build_completed.sh）

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build-completed"
CONFIG="${1:-Debug}"
shift || true

if [[ $# -gt 0 ]]; then
    STEPS="$(IFS=';'; echo "$*")"
else
    STEPS="Step1;Step2;Step3;Step4;Step5"
fi

if [[ ! -f "${ROOT}/External/JUCE/CMakeLists.txt" ]]; then
    echo "External/JUCE が見つかりません。git submodule update --init --recursive を実行してください" >&2
    exit 1
fi

# 並列ビルドのジョブ数（CPUのコア数）
if command -v sysctl >/dev/null 2>&1 && sysctl -n hw.ncpu >/dev/null 2>&1; then
    JOBS="$(sysctl -n hw.ncpu)"
else
    JOBS="$(nproc 2>/dev/null || echo 4)"
fi

echo "== configure (${CONFIG}: ${STEPS})"
cmake -S "${ROOT}/Completed" -B "${BUILD_DIR}" \
      -DCMAKE_BUILD_TYPE="${CONFIG}" \
      -DHANDSON_STEPS="${STEPS}"

IFS=';' read -r -a STEP_LIST <<< "${STEPS}"
FAILED=()

for step in "${STEP_LIST[@]}"; do
    echo "== build ${step}"
    if ! cmake --build "${BUILD_DIR}" --config "${CONFIG}" --target "${step}" --parallel "${JOBS}"; then
        FAILED+=("${step}")
    fi
done

echo
if [[ ${#FAILED[@]} -eq 0 ]]; then
    echo "すべてのステップのビルドに成功しました: ${STEP_LIST[*]}"
    echo "生成先: ${BUILD_DIR}/<ステップ名>_artefacts/${CONFIG}/"
else
    echo "ビルドに失敗したステップ: ${FAILED[*]}" >&2
    exit 1
fi
