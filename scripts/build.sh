#!/bin/bash
set -e
PROJECT_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
BUILD_ROOT="${PROJECT_ROOT}/build"

RED='\033[0;31m'; GREEN='\033[0;32m'; NC='\033[0m'

# 默认值
BUILD_TYPE=Debug
BUILD_SPDLOG=false

# 参数解析
if [[ $# -ge 1 ]]; then
    case "$1" in
        Debug|Release) BUILD_TYPE=$1 ;;
        *) echo "无效构建类型 '$1'"; exit 1 ;;
    esac
fi
if [[ $# -ge 2 ]]; then
    [[ "$2" == "--spdlog" ]] && BUILD_SPDLOG=true || { echo "第二个参数只能是 --spdlog"; exit 1; }
fi

build_spdlog(){
    local type=$1
    echo -e "${GREEN}===== 构建 spdlog ($type) =====${NC}"
    local B="${PROJECT_ROOT}/3rd/spdlog/build"
    rm -rf "$B" && mkdir -p "$B" && cd "$B"
    if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
        cmake -G "Visual Studio 17 2022" -A x64 \
              -DCMAKE_BUILD_TYPE=$type \
              -DSPDLOG_BUILD_SHARED=OFF \
              -DSPDLOG_BUILD_EXAMPLE=OFF \
              "${PROJECT_ROOT}/3rd/spdlog"
        cmake --build . --config $type --parallel
    else
        cmake -G "Unix Makefiles" \
              -DCMAKE_BUILD_TYPE=$type \
              -DSPDLOG_BUILD_SHARED=OFF \
              -DSPDLOG_BUILD_EXAMPLE=OFF \
              "${PROJECT_ROOT}/3rd/spdlog"
        cmake --build . --parallel
    fi
}

build_hundun(){
    local type=$1
    echo -e "${GREEN}===== 构建 Hundun ($type) =====${NC}"
    rm -rf "${BUILD_ROOT}" && mkdir -p "${BUILD_ROOT}"
    cmake -G "Visual Studio 17 2022" -A x64 \
          -DCMAKE_BUILD_TYPE=$type \
          -DVCPKG_TARGET_TRIPLET=x64-windows \
          -DCMAKE_TOOLCHAIN_FILE="${PROJECT_ROOT}/3rd/vcpkg/scripts/buildsystems/vcpkg.cmake" \
          -S "${PROJECT_ROOT}" \
          -B "${BUILD_ROOT}"
    cmake --build "${BUILD_ROOT}" --config $type --parallel
}

# 主入口
if [[ "$BUILD_SPDLOG" == true ]]; then
    build_spdlog "$BUILD_TYPE"
else
    echo -e "${GREEN}跳过 spdlog 构建${NC}"
fi
build_hundun "$BUILD_TYPE"
echo -e "${GREEN}全部构建完成！产物在 ${BUILD_ROOT}/bin/$BUILD_TYPE${NC}"