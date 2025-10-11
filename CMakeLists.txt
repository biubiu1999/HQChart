cmake_minimum_required(VERSION 3.21)
project(Hundun
        VERSION 1.0.0
        DESCRIPTION "Modern C++20 project with proper header include"
        LANGUAGES CXX)

# 基础配置
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CURRENT_LIST_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# 强制 Install 目录为 build/install
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install 根目录" FORCE)

# ------------------------------ 1. 扫描源码和头文件 ------------------------------
# 扫描所有源文件
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_LIST_DIR}/src/*.cpp
)

# 扫描所有头文件（包括 include 和 src 中的头文件）
file(GLOB_RECURSE ALL_HEADER_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_LIST_DIR}/include/*.h
)

# ------------------------------ 2. 创建可执行文件 ------------------------------
add_executable(${PROJECT_NAME} 
    ${SRC_FILES} 
    ${ALL_HEADER_FILES}
)

# ------------------------------ 3. 配置头文件搜索路径 ------------------------------
# 提取所有头文件的父目录
set(INCLUDE_DIRS "")
foreach(header ${ALL_HEADER_FILES})
    get_filename_component(dir "${header}" DIRECTORY)
    list(APPEND INCLUDE_DIRS "${dir}")
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)

message(STATUS "INCLUDE_DIR ${INCLUDE_DIRS}")
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${INCLUDE_DIRS}
        ${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/include
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/include
)

# ------------------------------ 4. VS 目录结构映射（保持头文件目录层级） ------------------------------
# 源文件按实际目录结构显示
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/src
             PREFIX "src"
             FILES ${SRC_FILES}
)

# include 目录下的头文件按实际目录结构显示
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/include
             PREFIX "include"
             FILES ${ALL_HEADER_FILES}
)


# ------------------------------ 5. 编译产物路径配置 ------------------------------
set_target_properties(${PROJECT_NAME} PROPERTIES
    # 直接使用配置名称作为目录（如 bin/debug、bin/release、bin/relwithdebinfo）
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
    PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>/pdb"
)

# MSVC 中间文件目录
if(MSVC)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OBJECT_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/intermediate/Debug"
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OBJECT_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/intermediate/Release"
    )
endif()

# ------------------------------ 6. 第三方库链接 ------------------------------
# 设置库目录
target_link_directories(${PROJECT_NAME}
    PRIVATE
        $<$<CONFIG:Debug>:${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/build/Debug>
        $<$<CONFIG:Release>:${CMAKE_CURRENT_LIST_DIR}/3rd/spdlog/build/Release>
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/lib
)

# 只指定库文件名，不用绝对路径
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        $<$<CONFIG:Debug>:spdlogd.lib thostmduserapi_se.lib thosttraderapi_se.lib>
        $<$<CONFIG:Release>:spdlog.lib thostmduserapi_se.lib thosttraderapi_se.lib>
)

# ------------------------------ 7. MSVC 编译选项 ------------------------------
if(MSVC)
    set_property(TARGET ${PROJECT_NAME} PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )

    target_compile_options(${PROJECT_NAME} PRIVATE
        /utf-8               # 支持 UTF-8 编码
        /MP                  # 多线程编译
        /W4                  # 警告等级
        $<$<CONFIG:Debug>:/Od>  # Debug 禁用优化
        $<$<CONFIG:Release>:/O2> # Release 优化
    )
endif()

# ------------------------------ 8. Install 配置 ------------------------------
# 复制依赖的动态库到输出目录
if(WIN32)
    # Windows 系统：显式获取所有 DLL 文件
    file(GLOB CTP_BINS
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/bin/x64/*.dll
    )
elseif(UNIX AND NOT APPLE)
    # Linux 系统：显式获取所有 .so 文件
    file(GLOB CTP_BINS
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/bin/linux/*.so
    )
endif()

# 构建时自动复制动态库到输出目录（仅当存在文件时执行）
if(CTP_BINS)  # 检查是否找到文件，避免空列表导致的错误
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CTP_BINS}  # 这里已经是具体的文件路径列表，无通配符
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "复制 CTP 动态库到输出目录"
    )
else()
    message(WARNING "未找到 CTP 动态库文件，请检查路径是否正确")
endif()

# ------------------------------ 9. 拷贝 config 目录到输出目录 ------------------------------
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_LIST_DIR}/config"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
    COMMENT "复制 config 目录到输出目录"
)

# ------------------------------ 10. 设置 VS 启动项目 ------------------------------
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

# ------------------------------ 11. 调试工作目录设为输出目录 ------------------------------
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)

# ------------------------------ 12. 配置信息 ------------------------------
message(STATUS "==================================================")
message(STATUS "【${PROJECT_NAME} 配置完成】")
message(STATUS "头文件搜索路径:")
message(STATUS "  - ${CMAKE_CURRENT_LIST_DIR}/include")
message(STATUS "  - ${CMAKE_CURRENT_LIST_DIR}/src")
message(STATUS "构建目录: ${CMAKE_BINARY_DIR}")
message(STATUS "==================================================")