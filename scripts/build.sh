#!/bin/bash
set -e
PROJECT_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
BUILD_ROOT="${PROJECT_ROOT}/build"

# 颜色辅助
RED='\033[0;31m'; GREEN='\033[0;32m'; NC='\033[0m'

show_help(){ echo "用法: $0 <Debug|Release>"; exit 1; }
check_valid_type(){
    [[ "$1" =~ ^(Debug|Release)$ ]] || { echo "无效类型 '$1'"; show_help; }
}

# ---------- ① 构建 spdlog ----------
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

# ---------- ② 构建 Hundun ----------
build_hundun(){
    local type=$1
    echo -e "${GREEN}===== 构建 Hundun ($type) =====${NC}"
    rm -rf "${BUILD_ROOT}" && mkdir -p "${BUILD_ROOT}" && cd "${BUILD_ROOT}"
    cmake -G "Visual Studio 17 2022" -A x64 \
          -DCMAKE_BUILD_TYPE=$type \
          -DVCPKG_TARGET_TRIPLET=x64-windows \
          -DCMAKE_TOOLCHAIN_FILE="${PROJECT_ROOT}/3rd/vcpkg/scripts/buildsystems/vcpkg.cmake" \
          "${PROJECT_ROOT}"
    cmake --build . --config $type --parallel
}

# ---------- 主入口 ----------
main(){
    [[ $# -eq 1 ]] || show_help
    check_valid_type "$1"
    build_spdlog "$1"
    build_hundun "$1"
    echo -e "${GREEN}全部构建完成！产物在 ${BUILD_ROOT}/bin/$1${NC}"
}
main "$@"