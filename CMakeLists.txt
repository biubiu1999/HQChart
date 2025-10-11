cmake_minimum_required(VERSION 3.21)

# ---------- 自动用子模块里的 vcpkg ----------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/3rd/vcpkg/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/3rd/vcpkg/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain" FORCE)
endif()

message(STATUS "CMAKE_TOOLCHAIN_FILE = ${CMAKE_TOOLCHAIN_FILE}")

project(Hundun
        VERSION 1.0.0
        DESCRIPTION "Modern C++20 project with ZeroMQ + vcpkg"
        LANGUAGES CXX)

# ========== ① 自动找 ZeroMQ + cppzmq ==========
find_package(cppzmq CONFIG REQUIRED)   # 头文件 + 导入目标

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 强制 Install 目录为 build/install
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install 根目录" FORCE)


# ========== ② 统一输出目录 ==========
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

# ========== ③ 扫描源码 ==========
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h)

add_executable(${PROJECT_NAME} ${SRC_FILES} ${ALL_HEADER_FILES})

# ========== ④ 头文件路径 ==========
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/spdlog/include
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd/ctp/include
)

# ========== ⑤ 链接库 ==========
# 注意顺序：vcpkg 提供的 cppzmq::cppzmq 已自带 libzmq
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        cppzmq::cppzmq            # ZeroMQ + cppzmq 一站式
        $<$<CONFIG:Debug>:spdlogd>
        $<$<CONFIG:Release>:spdlog>
        thostmduserapi_se
        thosttraderapi_se
)

# ========== ⑥ 运行时库拷贝（跨平台） ==========
# Windows DLL
if(WIN32)
    # 先把 vcpkg 的 bin 目录加入搜索
    set(ZMQ_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rd/vcpkg/installed/x64-windows/bin")
    file(GLOB ZMQ_DLLS CONFIGURE_DEPENDS
         "${ZMQ_BIN_DIR}/zmq*.dll"
         "${ZMQ_BIN_DIR}/cppzmq*.dll")
    if(ZMQ_DLLS)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${ZMQ_DLLS}
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制 ZeroMQ 运行时 DLL"
        )
    endif()

    # CTP DLL 保持你原来逻辑
    file(GLOB CTP_DLLS CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/3rd/ctp/bin/x64/*.dll")
    if(CTP_DLLS)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CTP_DLLS}
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制 CTP 运行时 DLL"
        )
    endif()
endif()

# Linux .so（若 vcpkg 产出共享库）
if(UNIX AND NOT APPLE)
    set(ZMQ_SO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rd/vcpkg/installed/x64-linux/lib")
    file(GLOB ZMQ_SOS CONFIGURE_DEPENDS
         "${ZMQ_SO_DIR}/libzmq.so*")
    if(ZMQ_SOS)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${ZMQ_SOS}
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制 ZeroMQ 运行时 so"
        )
    endif()
endif()

# ========== ⑦ 安装规则（可选） ==========
install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION bin)