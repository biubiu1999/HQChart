cmake_minimum_required(VERSION 3.21)
project(Hundun
  VERSION 1.0.0
  DESCRIPTION "C++20 app with spdlog/ZeroMQ/cppzmq-header-only/libpqxx/c-questdb-client + local CTP"
  LANGUAGES CXX)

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
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
add_executable(${PROJECT_NAME} ${SRC_FILES} ${ALL_HEADER_FILES})
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/include PREFIX "include"
        FILES ${ALL_HEADER_FILES})
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/src     PREFIX "src"
        FILES ${SRC_FILES})

# CMAKE_PREFIX_PATH
list(APPEND CMAKE_PREFIX_PATH
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/spdlog"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libpqxx"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/c-questdb-client"
)

# ---------------- 依赖（仅 CONFIG 模式） ----------------
find_package(spdlog CONFIG REQUIRED)
find_package(ZeroMQ CONFIG REQUIRED)   # 仅 CONFIG，无兜底
find_package(PostgreSQL REQUIRED)
find_package(pqxx CONFIG REQUIRED)
find_package(QuestDBClient CONFIG REQUIRED)

# CTP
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

# ---------------- 链接 ----------------
target_link_libraries(${PROJECT_NAME}
  PRIVATE
    spdlog::spdlog
    ZeroMQ::libzmq   # 仅 CONFIG 模式
    pqxx::pqxx
    PostgreSQL::PostgreSQL
    QuestDB::client
    CTP::headers
)
if(TARGET CTP::libgroup)
  target_link_libraries(${PROJECT_NAME} PRIVATE CTP::libgroup)
endif()

# cppzmq header-only
target_include_directories(${PROJECT_NAME}
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Windows 自动复制运行时 DLL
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