#!/bin/bash
set -e
RED='\033[0;31m'; GREEN='\033[0;32m'; NC='\033[0m'

# 默认值
BUILD_TYPE=Debug
BUILD_3RD=false

# 简单参数解析
while [[ $# -gt 0 ]]; do
    case "$1" in
        --config) BUILD_TYPE="$2"; shift 2 ;;
        --3rd) BUILD_3RD="$2"; shift 2 ;;
        *) echo "Unknown option $1"; exit 1 ;;
    esac
done

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
echo "PROJECT_ROOT = \"${PROJECT_ROOT}\""

BUILD_ROOT="${PROJECT_ROOT}/build"

# ---------- 统一 3rd 安装根 ----------
INSTALL_3RD="${PROJECT_ROOT}/3rd/install"

if [[ "$BUILD_3RD" == true ]]; then
    echo -e "${GREEN}>>> 用户要求重新构建 3rd-party，正在清理并编译 <<<${NC}"
    # 1. 先删干净（与 bat 保持一致）
    rm -rf "${INSTALL_3RD}"
    # 2. 显式传参：根目录 + 构建类型
    "$SCRIPT_DIR/build_3rd.sh" --root "$PROJECT_ROOT" --type "$BUILD_TYPE"
else
    echo -e "${GREEN}>>> 未指定 --3rd，跳过 3rd-party 构建 <<<${NC}"
fi

# ---------- 构建主工程 ----------
echo -e "${GREEN}===== 构建 Hundun ($BUILD_TYPE) =====${NC}"
rm -rf "${BUILD_ROOT}" && mkdir -p "${BUILD_ROOT}"

if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
    cmake -G "Visual Studio 17 2022" -A x64 -S "$PROJECT_ROOT" -B "$BUILD_ROOT" \
      -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
      -DCMAKE_PREFIX_PATH="$INSTALL_3RD"

    cmake --build "$BUILD_ROOT" --config "$BUILD_TYPE" --parallel "$JOBS"
    cmake --install "$BUILD_ROOT" --config "$BUILD_TYPE"

else
    cmake -G "Unix Makefiles" -S "$PROJECT_ROOT" -B "$BUILD_ROOT"\
      -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
      -DCMAKE_PREFIX_PATH="$INSTALL_3RD" \

    cmake --build "$BUILD_ROOT" --parallel "$JOBS"
    cmake --install "$BUILD_ROOT"
fi

cmake --build "$BUILD_ROOT" --config "$BUILD_TYPE" --parallel "$JOBS"
cmake --install "$BUILD_ROOT" --config "$BUILD_TYPE"

echo -e "${GREEN}全部构建完成！产物在 ${BUILD_ROOT}/bin${NC}" 
