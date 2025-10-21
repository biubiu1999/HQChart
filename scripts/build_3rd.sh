#!/usr/bin/env bash
set -euo pipefail

RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; NC='\033[0m'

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
echo "ROOT_3RD      = ${ROOT_3RD}"
echo "INSTALL_PREFIX= ${INSTALL_PREFIX}"

COMPILE_ARGS=()
case "${OSTYPE:-}" in
  msys*|cygwin*|win32*)
    COMPILE_ARGS=(-G "Visual Studio 17 2022" -A x64)
    ;;
  *)
    COMPILE_ARGS=(-G "Unix Makefiles")
    ;;
esac

mkdir -p "${INSTALL_PREFIX}"

cmake_build_install () {
  local SRC="$1"; shift
  local BLD="${SRC}/build"
  rm -rf "${BLD}"
  cmake -S "${SRC}" -B "${BLD}" "${COMPILE_ARGS[@]}" "$@"
  cmake --build "${BLD}" --config "${BUILD_TYPE}" --parallel "${JOBS}"
  cmake --install "${BLD}" --config "${BUILD_TYPE}"
}

# 1) spdlog -> spdlog::spdlog
build_spdlog () {
  local SRC="${ROOT_3RD}/spdlog"
  cmake_build_install "${SRC}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/spdlog" \
    -DSPDLOG_BUILD_SHARED=OFF \
    -DSPDLOG_BUILD_EXAMPLE=OFF \
    -DSPDLOG_INSTALL=ON \
    -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_INCLUDEDIR=include
}

# 2) libzmq -> ZeroMQConfig.cmake（导出 libzmq/libzmq-static 及／或 ZeroMQ::libzmq）
build_libzmq () {
  local SRC="${ROOT_3RD}/libzmq"
  cmake_build_install "${SRC}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/libzmq" \
    -DBUILD_SHARED_LIBS=ON \
    -DBUILD_TESTS=OFF -DZMQ_BUILD_TESTS=OFF \
    -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_INCLUDEDIR=include
  echo -e "${YELLOW}[libzmq] Installed files:${NC}"
  find "${INSTALL_PREFIX}/libzmq" -maxdepth 5 -name "ZeroMQConfig.cmake" -print || true
}

# 3) cppzmq (header-only) -> cppzmqConfig.cmake / 目标 cppzmq
build_cppzmq () {
  local SRC="${ROOT_3RD}/cppzmq"
  cmake_build_install "${SRC}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/cppzmq" \
    -DCPPZMQ_BUILD_TESTS=OFF -DCPPZMQ_BUILD_EXAMPLES=OFF \
    -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_INCLUDEDIR=include
  echo -e "${YELLOW}[cppzmq] Installed files:${NC}"
  find "${INSTALL_PREFIX}/cppzmq" -maxdepth 5 -name "cppzmqConfig.cmake" -print || true
}

# 4) c-questdb-client -> 自生成 QuestDBClientConfig.cmake / 目标 QuestDB::client
build_c_questdb_client () {
  local SRC="${ROOT_3RD}/questdb_client"
  local BLD="${SRC}/build"
  rm -rf "${BLD}"
  cmake -S "${SRC}" -B "${BLD}" "${COMPILE_ARGS[@]}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
  cmake --build "${BLD}" --config "${BUILD_TYPE}" --parallel "${JOBS}"

  local PREFIX="${INSTALL_PREFIX}/c-questdb-client"
  mkdir -p "${PREFIX}/include" "${PREFIX}/lib" "${PREFIX}/bin" "${PREFIX}/cmake"

  if [[ -d "${SRC}/include" ]]; then
    rsync -a --delete "${SRC}/include/" "${PREFIX}/include/"
  fi

  shopt -s nullglob
  # Windows
  [[ -f "${BLD}/c_questdb_client.dll" ]] && cp -f "${BLD}/c_questdb_client.dll" "${PREFIX}/bin/"
  [[ -f "${BLD}/c_questdb_client.lib" ]] && cp -f "${BLD}/c_questdb_client.lib" "${PREFIX}/lib/"
  # Linux
  [[ -f "${BLD}/libc_questdb_client.so" ]] && cp -f "${BLD}/libc_questdb_client.so" "${PREFIX}/lib/"
  # macOS
  [[ -f "${BLD}/libc_questdb_client.dylib" ]] && cp -f "${BLD}/libc_questdb_client.dylib" "${PREFIX}/lib/"

  cat > "${PREFIX}/cmake/QuestDBClientConfig.cmake" <<'EOF'
add_library(QuestDB::client SHARED IMPORTED GLOBAL)
if(WIN32)
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_IMPLIB "${CMAKE_CURRENT_LIST_DIR}/../lib/c_questdb_client.lib"
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../bin/c_questdb_client.dll")
else()
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../lib/libc_questdb_client.so")
endif()
target_include_directories(QuestDB::client INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../include")
EOF
  echo -e "${YELLOW}[c-questdb-client] Installed files:${NC}"
  find "${PREFIX}" -maxdepth 5 -name "QuestDBClientConfig.cmake" -print || true
}

# 5) libpqxx (最新) -> pqxx::pqxx
build_libpqxx () {
  local SRC="${ROOT_3RD}/libpqxx"
  local extra=()
  case "${OSTYPE:-}" in
    msys*|cygwin*|win32*)
      [[ -n "${PG_DIR:-}" ]] && extra=(-DPostgreSQL_ROOT="${PG_DIR}")
      ;;
  esac
  cmake_build_install "${SRC}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}/libpqxx" \
    -DSKIP_BUILD_TEST=ON \
    -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_INCLUDEDIR=include \
    "${extra[@]}"
  echo -e "${YELLOW}[libpqxx] Installed files:${NC}"
  find "${INSTALL_PREFIX}/libpqxx" -maxdepth 5 -name "pqxx-config.cmake" -o -name "pqxxConfig.cmake" -print || true
}

build_spdlog
build_libzmq
build_cppzmq
build_c_questdb_client
build_libpqxx

echo -e "${GREEN}===== 3rd-party install finished =====${NC}"
command -v tree >/dev/null 2>&1 && tree -L 3 "${INSTALL_PREFIX}" || ls -R "${INSTALL_PREFIX}"
