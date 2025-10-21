cmake_minimum_required(VERSION 3.21)

project(Hundun
  VERSION 1.0.0
  DESCRIPTION "C++20 app with spdlog/ZeroMQ/cppzmq/c-questdb-client/libpqxx + local CTP"
  LANGUAGES CXX)

# 关键：优先使用 CONFIG 包，避免误用 MODULE（Find*.cmake）
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)

# 基本设置
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/$<CONFIG>")

if(UNIX AND NOT APPLE)
  set(CMAKE_BUILD_RPATH "\$ORIGIN")
  set(CMAKE_INSTALL_RPATH "\$ORIGIN")
elseif(APPLE)
  set(CMAKE_BUILD_RPATH "@loader_path")
  set(CMAKE_INSTALL_RPATH "@loader_path")
endif()

# 源码
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
add_executable(${PROJECT_NAME} ${SRC_FILES} ${ALL_HEADER_FILES})
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/include PREFIX "include" FILES ${ALL_HEADER_FILES})
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/src     PREFIX "src"     FILES ${SRC_FILES})

# CMAKE_PREFIX_PATH 指向本地安装树
list(APPEND CMAKE_PREFIX_PATH
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/spdlog"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/cppzmq"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libpqxx"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/c-questdb-client"
)

# 依赖（CONFIG 优先）
find_package(spdlog CONFIG REQUIRED)
find_package(cppzmq CONFIG REQUIRED)
find_package(PostgreSQL REQUIRED)
find_package(pqxx CONFIG REQUIRED)         # 只支持新版
if(NOT TARGET pqxx::pqxx)
  message(FATAL_ERROR "Expect latest libpqxx exporting target pqxx::pqxx, but target not found.")
endif()
find_package(QuestDBClient CONFIG REQUIRED) # QuestDB::client

# ===== ZeroMQ 健壮查找：优先 CONFIG，其次 pkg-config 兜底 =====
# 尝试几种常见导出目标名
set(ZMQ_IMPORTED_TARGET "")
# 如果 ZeroMQConfig.cmake 被找到，通常下列其一会存在：
if(TARGET ZeroMQ::libzmq)
  set(ZMQ_IMPORTED_TARGET ZeroMQ::libzmq)
elseif(TARGET libzmq) # 官方有时导出非命名空间目标
  set(ZMQ_IMPORTED_TARGET libzmq)
elseif(TARGET libzmq-static)
  set(ZMQ_IMPORTED_TARGET libzmq-static)
endif()

# 如果还没找到，尝试 pkg-config 兜底（不会污染已成功的情况）
if(NOT ZMQ_IMPORTED_TARGET)
  find_package(PkgConfig QUIET)
  if(PKG_CONFIG_FOUND)
    pkg_check_modules(PC_ZeroMQ QUIET IMPORTED_TARGET libzmq)
    if(PC_ZeroMQ_FOUND)
      add_library(ZeroMQ::libzmq INTERFACE IMPORTED)
      target_link_libraries(ZeroMQ::libzmq INTERFACE PkgConfig::PC_ZeroMQ)
      set(ZMQ_IMPORTED_TARGET ZeroMQ::libzmq)
    endif()
  endif()
endif()

# 仍未找到则报错并给出诊断提示
if(NOT ZMQ_IMPORTED_TARGET)
  message(FATAL_ERROR
    "ZeroMQ not found.\n"
    "诊断：\n"
    "  1) 请确认已运行 build_3rd.sh 并安装 libzmq；\n"
    "  2) 确认存在文件：3rd/install/libzmq/lib/cmake/ZeroMQ/ZeroMQConfig.cmake；\n"
    "  3) 确认 CMAKE_PREFIX_PATH 包含 3rd/install/libzmq；\n"
    "  4) 如你手头工程曾加入了自带的 'libzmq-pkg-config/FindZeroMQ.cmake'，\n"
    "     请勿把其路径加入 CMAKE_MODULE_PATH（或删除该自定义 Find 模块），\n"
    "     以免覆盖 CONFIG 模式；\n"
    "  5) 也可安装 pkg-config，并确保 'pkg-config --exists libzmq' 能通过。")
endif()

# ===== 集成你原有的 CTP 目录（不丢弃） =====
set(CTP_ROOT "${CMAKE_CURRENT_LIST_DIR}/3rd/ctp")
set(CTP_INCLUDE_DIR "${CTP_ROOT}/include")
set(CTP_LIB_DIR_DEFAULT "${CTP_ROOT}/lib")
set(CTP_LIB_DIR "${CTP_LIB_DIR_DEFAULT}" CACHE PATH "Directory containing CTP libraries")

add_library(CTP::headers INTERFACE)
target_include_directories(CTP::headers INTERFACE "${CTP_INCLUDE_DIR}")

set(_ctp_libs)
if(WIN32)
  file(GLOB _ctp_lib_files "${CTP_LIB_DIR}/*.lib")
elseif(APPLE)
  file(GLOB _ctp_lib_files "${CTP_LIB_DIR}/*.dylib")
else()
  file(GLOB _ctp_lib_files "${CTP_LIB_DIR}/*.so")
endif()

if(_ctp_lib_files)
  add_library(CTP::libgroup INTERFACE)
  target_link_libraries(CTP::libgroup INTERFACE ${_ctp_lib_files})
else()
  message(WARNING "未在 ${CTP_LIB_DIR} 找到 CTP 库文件（*.lib/*.so/*.dylib）。如需指定，请设置 -DCTP_LIB_DIR=<path>")
endif()

# 目标链接
target_link_libraries(${PROJECT_NAME}
  PRIVATE
    spdlog::spdlog
    ${ZMQ_IMPORTED_TARGET}
    cppzmq
    pqxx::pqxx
    PostgreSQL::PostgreSQL
    QuestDB::client
    CTP::headers
)
if(TARGET CTP::libgroup)
  target_link_libraries(${PROJECT_NAME} PRIVATE CTP::libgroup)
endif()

# Windows: 自动复制运行期 DLL
if(WIN32)
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_RUNTIME_DLLS:${PROJECT_NAME}>
      $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMAND_EXPAND_LISTS
    COMMENT "复制第三方运行时 DLL 到目标输出目录")
endif()

# 可选：复制 config 目录
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/config")
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_LIST_DIR}/config"
      "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
    COMMENT "复制 config 目录")
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
