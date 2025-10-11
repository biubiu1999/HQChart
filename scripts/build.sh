#!/bin/bash

# 工程根目录（脚本位于scripts目录，根目录为上级目录）
PROJECT_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
BUILD_ROOT="${PROJECT_ROOT}/build"

# 显示帮助信息
show_help() {
    echo "用法: $0 <构建类型>"
    echo "  构建类型: 必须是 Debug 或 Release"
    echo "  示例: $0 Debug    # 构建Debug版本"
    echo "       $0 Release  # 构建Release版本"
    exit 1
}

# 检查参数合法性
check_valid_type() {
    local type=$1
    if [[ "$type" != "Debug" && "$type" != "Release" ]]; then
        echo "错误: 无效的构建类型 '$type'，必须是 Debug 或 Release"
        show_help
    fi
}

# 检查Visual Studio环境
check_vs_environment() {
    if [[ -z "$VSINSTALLDIR" ]]; then
        echo "错误: 未检测到Visual Studio环境"
        echo "请在Visual Studio命令提示符中运行，或执行vcvarsall.bat初始化环境"
        exit 1
    fi
    
    # 检查CMake是否可用
    if ! command -v cmake &> /dev/null; then
        echo "错误: 未找到CMake，请确保CMake已安装并添加到系统PATH"
        exit 1
    fi
}

build_spdlog() {
    local build_type=$1                # Debug 或 Release
    local spdlog_dir="${PROJECT_ROOT}/3rd/spdlog"
    local spdlog_build="${spdlog_dir}/build"

    echo -e "\n===== 开始构建 spdlog（${build_type}）===== [$(uname -s)]"

    # 1. 清理旧产物
    rm -rf "${spdlog_build}"
    mkdir -p "${spdlog_build}"
    cd "${spdlog_build}" || exit 1

    # 2. 自动选生成器
    if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
        # Windows (Git Bash / CMD)
        cmake -G "Visual Studio 17 2022" -A x64 \
              -DCMAKE_BUILD_TYPE="${build_type}" \
              -DSPDLOG_BUILD_SHARED=OFF \
              -DSPDLOG_BUILD_EXAMPLE=OFF \
              "${spdlog_dir}"
        cmake --build . --config "${build_type}" --parallel
    else
        # Linux / WSL / macOS
        cmake -G "Unix Makefiles" \
              -DCMAKE_BUILD_TYPE="${build_type}" \
              -DSPDLOG_BUILD_SHARED=OFF \
              -DSPDLOG_BUILD_EXAMPLE=OFF \
              "${spdlog_dir}"
        cmake --build . --parallel
    fi

    echo "===== spdlog ${build_type} 构建完成 ====="
}

# 构建函数
build() {
    local build_type=$1
    local build_dir="${BUILD_ROOT}/${build_type}"
    
    echo -e "\n===== 开始构建 Hundun ${build_type} 版本 ====="
    
    # 清理并重建构建目录
    echo "正在清理旧构建目录..."
    rm -rf "${BUILD_ROOT}" || { echo "删除build目录失败"; exit 1; }
    mkdir -p "${build_dir}" || { echo "创建目录失败"; exit 1; }
    cd "${build_dir}" || { echo "进入目录失败"; exit 1; }
    
    # 生成Visual Studio项目（指定x64平台）
    cmake -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE="${build_type}" "${PROJECT_ROOT}"
    
    # 执行构建（使用VS生成器的--config参数）
    cmake --build . --config "${build_type}" --parallel
    
    if [ $? -eq 0 ]; then
        echo "===== ${build_type} 版本构建完成 ====="
    else
        echo "===== ${build_type} 版本构建失败 ====="
        exit 1
    fi
}

# 主逻辑
main() {
    # 检查VS环境
    # check_vs_environment
    
    # 处理输入参数
    if [ $# -ne 1 ]; then
        echo "错误: 必须指定一个构建类型参数"
        show_help
    fi
    
    # 检查参数并构建
    check_valid_type "$1"
    build_spdlog "$1"
    build "$1"
    
    echo -e "\n构建操作完成！产物位于 ${BUILD_ROOT}/${1} 目录下"
}

# 启动主逻辑
main "$@"
