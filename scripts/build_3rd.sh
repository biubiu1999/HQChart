#!/bin/bash
set -e
# 颜色
RED='\033[0;31m'; GREEN='\033[0;32m'; NC='\033[0m'

PROJECT_ROOT=""
BUILD_TYPE="Debug"
# 简单参数解析
while [[ $# -gt 0 ]]; do
    case "$1" in
        --root) PROJECT_ROOT="$2"; shift 2 ;;
        --type) BUILD_TYPE="$2"; shift 2 ;;
        *) echo "Unknown option $1"; exit 1 ;;
    esac
done

# 校验必填
[[ -z "$PROJECT_ROOT" ]] && { echo "缺少 --root <项目根>"; exit 1; }
[[ -z "$BUILD_TYPE" ]] && { echo "缺少 --type <编译类型>"; exit 1; }

# 取脚本所在目录的上一级（等价 bat 的 %~dp0..）
ROOT_3RD="${PROJECT_ROOT}/3rd"                      # 3rd 文件夹
echo "ROOT_3RD = ${ROOT_3RD}"

INSTALL_PREFIX="${ROOT_3RD}/install"                # 统一安装根
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 4)}        # 并行核数

echo -e "${GREEN}===== 3rd-party deps ($BUILD_TYPE) =====${NC}"

COMPILE_ARGS=()
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
    COMPILE_ARGS=(-G "Visual Studio 17 2022" -A x64)
else
    COMPILE_ARGS=(-G "Unix Makefiles")
fi

# ---------- 1. spdlog ----------
build_spdlog() {
    SPDLOG_SRC="${ROOT_3RD}/spdlog"
    SPDLOG_BLD="${SPDLOG_SRC}/build"
    [[ -d "$SPDLOG_BLD" ]] && rm -rf "$SPDLOG_BLD"
    mkdir -p "$SPDLOG_BLD" && cd "$SPDLOG_BLD"
    cmake "${COMPILE_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=$BUILD_TYPE \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX/spdlog" \
        -DSPDLOG_BUILD_SHARED=OFF \
        -DSPDLOG_BUILD_EXAMPLE=OFF \
        -S "$SPDLOG_SRC" \
        -B "$SPDLOG_BLD" 
    cmake --build . --config "$BUILD_TYPE" --parallel "$JOBS"
    cmake --install . --config "$BUILD_TYPE"
}

# ---------- 2. libzmq ----------
build_libzmp(){
    ZMQ_SRC="${ROOT_3RD}/libzmq"
    ZMQ_BLD="${ZMQ_SRC}/build"
    [[ -d "$ZMQ_BLD" ]] && rm -rf "$ZMQ_BLD"
    mkdir -p "$ZMQ_BLD" && cd "$ZMQ_BLD"

    cmake "${COMPILE_ARGS[@]}" \
        -S "$ZMQ_SRC" \
        -B "$ZMQ_BLD" \
        -DCMAKE_BUILD_TYPE=$BUILD_TYPE \
        -DBUILD_SHARED_LIBS=ON \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX/libzmq" \
        -DBUILD_TESTS=OFF \
        -DZMQ_BUILD_TESTS=OFF \
        -DWITH_TLS="" \
        -Wno-dev

    cmake --build . --config "$BUILD_TYPE" --parallel "$JOBS"
    cmake --install . --config "$BUILD_TYPE"
}

# ---------- 3. cppzmq ----------
build_cppzmq() {
    CPPZMQ_SRC="${ROOT_3RD}/cppzmq"
    cp -f "${CPPZMQ_SRC}/zmq.hpp" "${INSTALL_PREFIX}/libzmq/include"
    cp -f "${CPPZMQ_SRC}/zmq_addon.hpp" "${INSTALL_PREFIX}/libzmq/include"
}

# ---------- 4. questdb_client ----------
build_questdb() {
    QDB_SRC="${ROOT_3RD}/questdb_client"
    QDB_BLD="${QDB_SRC}/build"
    PG_DIR="D:/Program Files/PostgreSQL"
    [[ -d "$QDB_BLD" ]] && rm -rf "$QDB_BLD"
    mkdir -p "$QDB_BLD" && cd "$QDB_BLD"

    cmake "${COMPILE_ARGS[@]}" \
        -S "$QDB_SRC" \
        -B "$QDB_BLD" \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX/questdb_client" \

    cmake --build . --config "$BUILD_TYPE" --parallel "$JOBS"

    # questdb 没有install 需要手动拷贝
    echo -e "\n🔁 开始拷贝 QuestDB Client 文件到安装目录：${QUESTDB_INSTALL_DIR}"
    mkdir -p "${INSTALL_PREFIX}/questdb_client"
    mkdir -p "${INSTALL_PREFIX}/questdb_client/include"
    mkdir -p "${INSTALL_PREFIX}/questdb_client/lib"
    mkdir -p "${INSTALL_PREFIX}/questdb_client/bin"

    # 头文件（仓库里现成的 include 目录）
    cp -r "${QDB_SRC}/include/questdb/ingress/"* "${INSTALL_PREFIX}/questdb_client/include"

    # 库文件（根据实际产物名）
    cp -r "${QDB_SRC}/build/questdb_client.lib" "${INSTALL_PREFIX}/questdb_client/lib"
    cp -r "${QDB_SRC}/build/questdb_client.dll" "${INSTALL_PREFIX}/questdb_client/bin"
    cp -r "${QDB_SRC}/build/questdb_client.pdb" "${INSTALL_PREFIX}/questdb_client/bin"
}

# ---------- 5. libpqxx ----------
build_libpqxx() {
    PQ_SRC="${ROOT_3RD}/libpqxx"
    PQ_BLD="${PQ_SRC}/build"
    [[ -d "$PQ_BLD" ]] && rm -rf "$PQ_BLD"
    mkdir -p "$PQ_BLD" && cd "$PQ_BLD"
    cmake "${COMPILE_ARGS[@]}" \
        -S "$PQ_SRC" \
        -B "$PQ_BLD" \
        -DCMAKE_BUILD_TYPE=$BUILD_TYPE \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX/libpqxx" \
        -DSKIP_BUILD_TEST=ON \
        -DPostgreSQL_ROOT="${PG_DIR}"

    cmake --build . --config "$BUILD_TYPE" --parallel "$JOBS"
    cmake --install . --config "$BUILD_TYPE"
}


build_spdlog
build_libzmp
build_cppzmq
build_questdb
build_libpqxx


echo -e "${GREEN}===== 3rd-party install finished =====${NC}"
echo "Install tree:"
ls -lh "$INSTALL_PREFIX"