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

add_compile_definitions(SPDLOG_SOURCE_LOCATION)

if(UNIX AND NOT APPLE)
  set(CMAKE_BUILD_RPATH "\$ORIGIN")
  set(CMAKE_INSTALL_RPATH "\$ORIGIN")
endif()

# 源码
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
add_executable(${PROJECT_NAME} ${SRC_FILES} ${ALL_HEADER_FILES})


# ---------- 2. 自动收集头文件目录 ----------
set(INCLUDE_DIRS "")
foreach(header ${ALL_HEADER_FILES})
    get_filename_component(dir "${header}" DIRECTORY)
    list(APPEND INCLUDE_DIRS "${dir}")
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)
message(STATUS "INCLUDE_DIR ${INCLUDE_DIRS}")

# ---------- 3. 头文件搜索路径 ----------
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${INCLUDE_DIRS}
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ta-lib/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/libpqxx/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/questdb_client/include
)

# ---------- VS 目录结构映射（保持不变） ----------
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/include
             PREFIX "include"
             FILES ${ALL_HEADER_FILES})
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/src
             PREFIX "src"
             FILES ${SRC_FILES})


# CMAKE_PREFIX_PATH
list(APPEND CMAKE_PREFIX_PATH
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/spdlog"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libpqxx"
  "${CMAKE_CURRENT_LIST_DIR}/3rd/install/questdb_client"
)

if(WIN32 AND NOT PostgreSQL_ROOT)
  set(PostgreSQL_ROOT "D:/Program Files/PostgreSQL"
      CACHE PATH "PostgreSQL installation root")
endif()

# ---------------- 依赖（仅 CONFIG 模式） ----------------
find_package(spdlog CONFIG REQUIRED)
find_package(ZeroMQ CONFIG REQUIRED)   # 仅 CONFIG，无兜底
find_package(PostgreSQL REQUIRED)
find_package(libpqxx CONFIG REQUIRED)
find_package(QuestDBClient CONFIG REQUIRED)

# CTP
set(CTP_ROOT "${CMAKE_CURRENT_LIST_DIR}/3rd/ctp")
set(CTP_INCLUDE_DIR "${CTP_ROOT}/include")
set(CTP_LIB_DIR "${CTP_ROOT}/lib" CACHE PATH "Directory containing CTP libraries")

add_library(CTP_headers INTERFACE)
target_include_directories(CTP_headers INTERFACE "${CTP_INCLUDE_DIR}")

# TA-Lib
set(TALIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/3rd/ta-lib")
set(TALIB_INCLUDE_DIR "${TALIB_ROOT}/include")
set(TALIB_LIB_DIR "${TALIB_ROOT}/static_lib" CACHE PATH "Directory containing TALib libraries")

add_library(TALib_headers INTERFACE)
target_include_directories(TALib_headers INTERFACE "${TALIB_INCLUDE_DIR}")

set(_ctp_libs)
set(_talib_libs)
if(WIN32)
    file(GLOB _ctp_lib_files "${CTP_LIB_DIR}/*.lib")
    file(GLOB _talib_lib_files "${TALIB_LIB_DIR}/*.lib")
else()
    file(GLOB _ctp_lib_files "${CTP_LIB_DIR}/*.so")
    file(GLOB _talib_lib_files "${TALIB_LIB_DIR}/*.so")
endif()


if(_ctp_lib_files)
    add_library(CTP_libgroup INTERFACE)
    target_link_libraries(CTP_libgroup INTERFACE ${_ctp_lib_files})
else()
  message(WARNING "未在 ${CTP_LIB_DIR} 找到 CTP 库文件（*.lib/*.so/*.dylib）。如需指定，请设置 -DCTP_LIB_DIR=<path>")
endif()

if(_talib_lib_files)
    add_library(TALib_libgroup INTERFACE)
    target_link_libraries(TALib_libgroup INTERFACE ${_talib_lib_files})
else()
    message(WARNING "未在 ${TALIB_LIB_DIR} 找到 TALib 库文件（*.lib/*.so/*.dylib）。如需指定，请设置 -DTALIB_LIB_DIR=<path>")
endif()

# ---------------- 链接 ----------------
target_link_libraries(${PROJECT_NAME}
  PRIVATE
    spdlog::spdlog
    libzmq
    libpqxx::pqxx
    PostgreSQL::PostgreSQL
    QuestDB::client
    CTP_headers
    CTP_libgroup
    TALib_headers
    TALib_libgroup
    UserEnv          # GetUserProfileDirectoryW
    Ntdll            # Nt*/Zw* 系列（MSVC 自带 ntdll.lib）
    Advapi32         # 其他可能用到的系统库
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

# ---------- VS 启动项目 & 调试目录（确保调试目录为当前配置的 bin 目录） ----------
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>"  # 调试目录与运行时目录一致，避免找不到DLL
)
message(STATUS "当前编译配置：${CMAKE_BUILD_TYPE}")  # 打印当前配置，便于验证
message(STATUS "运行时输出目录：${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "调试工作目录：$<TARGET_FILE_DIR:${PROJECT_NAME}>")

# 在文件末尾、install 之前插入以下内容即可
# ----------- 运行时 DLL 整包平铺拷贝（调试阶段） -----------
set(_RUN_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")

message(STATUS "安装 libzmq 运行库")

# 1. libzmq 全部 dll 直接扔输出目录
install(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq/bin/"
        DESTINATION "${_RUN_DIR}"
        FILES_MATCHING PATTERN "*.dll"
        PATTERN "*/" EXCLUDE)

message(STATUS "安装 PostgreSQL 运行库")

# 2. PostgreSQL
install(FILES "${PostgreSQL_ROOT}/bin/libpq.dll" DESTINATION "${_RUN_DIR}")
install(FILES "${PostgreSQL_ROOT}/bin/libintl-9.dll" DESTINATION "${_RUN_DIR}")
install(FILES "${PostgreSQL_ROOT}/bin/libcrypto-3-x64.dll" DESTINATION "${_RUN_DIR}")
install(FILES "${PostgreSQL_ROOT}/bin/libssl-3-x64.dll" DESTINATION "${_RUN_DIR}")
install(FILES "${PostgreSQL_ROOT}/bin/libiconv-2.dll" DESTINATION "${_RUN_DIR}")
install(FILES "${PostgreSQL_ROOT}/bin/libwinpthread-1.dll" DESTINATION "${_RUN_DIR}")

message(STATUS "安装 CTP 运行库")

# 3. CTP（有就拷，没有也不报错）
install(DIRECTORY "${CTP_ROOT}/bin/x64/"
        DESTINATION "${_RUN_DIR}"
        FILES_MATCHING PATTERN "*.dll"
        PATTERN "*/" EXCLUDE)

# # 4. TALib（有就拷，没有也不报错）
# install(DIRECTORY "${TALIB_ROOT}/bin/"
#         DESTINATION "${_RUN_DIR}"
#         FILES_MATCHING PATTERN "*.dll"
#         PATTERN "*/" EXCLUDE)

# 原有 install 命令保持不变
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION "${_RUN_DIR}")