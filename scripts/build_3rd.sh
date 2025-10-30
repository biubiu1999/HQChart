#!/usr/bin/env bash
set -euo pipefail

# 颜色定义
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; NC='\033[0m'

# 参数解析
PROJECT_ROOT=""
BUILD_TYPE="Debug"
while [[ $# -gt 0 ]]; do
  case "$1" in
    --root) PROJECT_ROOT="$2"; shift 2 ;;
    --type) BUILD_TYPE="$2"; shift 2 ;;
    *) echo -e "${RED}Unknown option: $1${NC}"; exit 1 ;;
  esac
done
[[ -z "$PROJECT_ROOT" ]] && { echo -e "${RED}缺少 --root <项目根>${NC}"; exit 1; }

ROOT_3RD="${PROJECT_ROOT}/3rd"
INSTALL_PREFIX="${ROOT_3RD}/install"
JOBS=${JOBS:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}

echo -e "${GREEN}===== Build 3rd-party deps (${BUILD_TYPE}) =====${NC}"

COMPILE_ARGS=()
case "${OSTYPE:-}" in
  msys*|cygwin*|win32*)
    COMPILE_ARGS=(-G "Visual Studio 17 2022" -A x64) ;;
  *)
    COMPILE_ARGS=(-G "Unix Makefiles") ;;
esac

cmake_build_install () {
  echo -e "${GREEN}===== Clean 3rd submodule install dir =====${NC}"
  local SRC="$1"; shift
  local BLD="${SRC}/build"
  rm -rf "${BLD}"
  cmake -S "${SRC}" -B "${BLD}" "${COMPILE_ARGS[@]}" "$@"
  cmake --build "${BLD}" --config "${BUILD_TYPE}" --parallel "${JOBS}"
  cmake --install "${BLD}" --config "${BUILD_TYPE}"
}

clean_build () {
    echo -e "${GREEN}===== Clean 3rd submodule build dir =====${NC}"
    local SPDLOG_BLD="${ROOT_3RD}/spdlog/build"
    local ZMQ_BLD="${ROOT_3RD}/libzmq/build"
    local CPPZMQ_BLD="${ROOT_3RD}/cppzmq/build"
    local PQXX_BLD="${ROOT_3RD}/libpqxx/build"
    local QDB_BLD="${ROOT_3RD}/questdb_client/build"

    rm -rf "${SPDLOG_BLD}"
    rm -rf "${ZMQ_BLD}"
    rm -rf "${CPPZMQ_BLD}"
    rm -rf "${PQXX_BLD}"
    rm -rf "${QDB_BLD}"
}

# 1) spdlog
build_spdlog () {
  cmake_build_install "${ROOT_3RD}/spdlog" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/spdlog" \
    -DSPDLOG_BUILD_SHARED=OFF \
    -DSPDLOG_BUILD_EXAMPLE=OFF \
    -DSPDLOG_INSTALL=ON \
    -DCMAKE_INSTALL_LIBDIR=lib
}

# 2) libzmq
build_libzmq () {
  cmake_build_install "${ROOT_3RD}/libzmq" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/libzmq" \
    -DBUILD_SHARED_LIBS=ON \
    -DBUILD_TESTS=OFF -DZMQ_BUILD_TESTS=OFF \
    -DCMAKE_INSTALL_LIBDIR=lib
}

# 3) 拷贝 cppzmq 头文件到本工程 include/ 目录
copy_cppzmq_headers () {
  echo -e "${GREEN}===== Copy cppzmq headers =====${NC}"
  local SRC="${ROOT_3RD}/cppzmq"
  local DST="${PROJECT_ROOT}/3rd/install/libzmq/include"
  mkdir -p "${DST}"
  cp -f "${SRC}/zmq.hpp"      "${DST}/"
  cp -f "${SRC}/zmq_addon.hpp" "${DST}/"
  echo -e "${GREEN}cppzmq headers copied to ${DST}${NC}"
}

build_talib()
{    
  :: 4. TA-Lib（C核心，零Python）
  set "TALIB_SRC=%ROOT%/3rd/ta-lib"
  if not exist "%TALIB_SRC%" (
      echo [ERROR] TA-Lib source not found at %TALIB_SRC%
      exit /b 1
  )

  echo ====== 4. TA-Lib ======
  :: 官方 NMake（零 VS 工程）
  cd /d "%TALIB_SRC%\make\cdr\win32\msvc"
  nmake
  if %errorlevel% neq 0 exit /b %errorlevel%

  :: 手工 install（官方不带 install）
  set "OUT_INC=%ROOT%/3rd/install/ta-lib/include"
  set "OUT_LIB=%ROOT%/3rd/install/ta-lib/lib"
  rd /s /q "%OUT_INC%" 2>nul
  rd /s /q "%OUT_LIB%" 2>nul
  mkdir "%OUT_INC%" "%OUT_LIB%"

  :: 安装到目录
  xcopy /Y "%TALIB_SRC%/include/*.h"  "%OUT_INC%/"
  copy /Y "%TALIB_SRC%/lib/ta_libc_cdr.lib" "%OUT_LIB%/"
  copy /Y "%TALIB_SRC%/lib/ta_libc_cdr.dll" "%OUT_LIB%/" 2>nul
  cd /d "%ROOT%"
}

# 4) c-questdb-client
build_c_questdb_client () {
  local SRC="${ROOT_3RD}/questdb_client"
  local BLD="${SRC}/build"
  rm -rf "${BLD}"
  cmake -S "${SRC}" -B "${BLD}" "${COMPILE_ARGS[@]}" -DBUILD_SHARED_LIBS=ON
  cmake --build "${BLD}" --config "${BUILD_TYPE}" --parallel "${JOBS}"

  local PREFIX="${INSTALL_PREFIX}/questdb_client"
  mkdir -p "${PREFIX}/include" "${PREFIX}/lib" "${PREFIX}/bin" "${PREFIX}/cmake"
  echo -e "${GREEN}===== questdb client build finish =====${NC}"

  [[ -d "${SRC}/include" ]] && cp -r "${SRC}/include/." "${PREFIX}/include/"
  case "${OSTYPE:-}" in
  msys*|cygwin*|win32*)
    ls -l "${BLD}"/questdb_client.*
    [[ -f "${BLD}/questdb_client.lib" ]] && cp -f "${BLD}/questdb_client.lib" "${PREFIX}/lib/"
    cp -f "${PROJECT_ROOT}/scripts/QuestDBClientConfig.cmake" "${PREFIX}/cmake/"
    ;;
  *)
    ls -l "${BLD}"/libquestdb_client.*
    [[ -f "${BLD}/libquestdb_client.so" ]] && cp -f "${BLD}/libquestdb_client.so" "${PREFIX}/lib/"
    ;;
  esac
}

# 5) libpqxx
build_libpqxx () {
  local extra=()
  case "${OSTYPE:-}" in
    msys*|cygwin*|win32*)
      [[ -n "${PG_DIR:-}" ]] && extra=(-DPostgreSQL_ROOT="${PG_DIR}")
      # 屏蔽 STL4038：强制 C++20
      extra+=(-DCMAKE_CXX_STANDARD=20 -DCMAKE_CXX_STANDARD_REQUIRED=ON)
      ;;
  esac
  cmake_build_install "${ROOT_3RD}/libpqxx" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/libpqxx" \
    -DSKIP_BUILD_TEST=ON \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DPostgreSQL_ROOT="D:/Program Files/PostgreSQL" \
    "${extra[@]}"
}


clean_build
# 按序执行
build_spdlog
build_libzmq
copy_cppzmq_headers
build_c_questdb_client
build_libpqxx


echo -e "${GREEN}===== 3rd-party install & header copy finished =====${NC}"