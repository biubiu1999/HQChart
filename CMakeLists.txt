cmake_minimum_required(VERSION 3.21)
project(Hundun
        VERSION 1.0.0
        DESCRIPTION "Modern C++20 project with ZeroMQ + vcpkg"
        LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "" FORCE)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

# ---------- 1. 扫描源码 ----------
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h)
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
        ${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/vcpkg/installed/x64-windows/include
)

# ---------- 4. 库目录 ----------
target_link_directories(${PROJECT_NAME}
    PRIVATE
        # spdlog 静态库
        $<$<CONFIG:Debug>:${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/build/Debug>
        $<$<CONFIG:Release>:${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/build/Release>
        # ZeroMQ 导入库
        $<$<CONFIG:Debug>:${CMAKE_CURRENT_LIST_DIR}/3rd/vcpkg/installed/x64-windows/debug/lib>
        $<$<CONFIG:Release>:${CMAKE_CURRENT_LIST_DIR}/3rd/vcpkg/installed/x64-windows/lib>
        # CTP
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/lib
)

# ---------- 5. 只写库文件名 ----------
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        $<$<CONFIG:Debug>:spdlogd.lib>
        $<$<CONFIG:Release>:spdlog.lib>
        $<$<CONFIG:Debug>:libzmq-mt-gd-4_3_5.lib>
        $<$<CONFIG:DebReleaseug>:libzmq-mt-4_3_5.lib>
        thostmduserapi_se.lib
        thosttraderapi_se.lib
)

# ---------- 6. 运行时 DLL 拷贝 ----------
# ZeroMQ
set(ZMQ_DLL_DEBUG   "${CMAKE_CURRENT_LIST_DIR}/3rd/vcpkg/installed/x64-windows/debug/bin/libzmq-mt-gd-4_3_5.dll")
set(ZMQ_DLL_RELEASE "${CMAKE_CURRENT_LIST_DIR}/3rd/vcpkg/installed/x64-windows/bin/libzmq-mt-4_3_5.dll")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${ZMQ_DLL_DEBUG},${ZMQ_DLL_RELEASE}>"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMENT "复制 ZeroMQ 运行时 DLL"
)

# CTP
file(GLOB CTP_DLLS CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/bin/x64/*.dll")
if(CTP_DLLS)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CTP_DLLS}
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "复制 CTP 运行时 DLL"
    )
endif()

# ---------- 7. 拷贝 config ----------
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_LIST_DIR}/config"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
    COMMENT "复制 config 目录"
)

# ---------- 8. VS 启动项目 & 调试目录 ----------
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)

# ---------- 9. 安装规则 ----------
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)