cmake_minimum_required(VERSION 3.21)
project(Hundun
        VERSION 1.0.0
        DESCRIPTION "Modern C++20 project with ZeroMQ + vcpkg"
        LANGUAGES CXX)

# 基础编译选项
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
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/include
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

# ---------- 4. 库目录（保持不变，已正确区分 Debug/Release） ----------
target_link_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/3rd/ctp/lib
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/spdlog/lib
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq/lib
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/libpqxx/lib
        ${CMAKE_CURRENT_LIST_DIR}/3rd/install/questdb_client/lib
)

# ---------- 5. 链接库文件名 ----------
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        # CTP 库（CTP不区分Debug/Release
        thostmduserapi_se.lib
        thosttraderapi_se.lib
    
        # spdlog：Debug用 spdlogd.lib，Release用 spdlog.lib
        $<$<CONFIG:Debug>:spdlogd.lib>
        $<$<CONFIG:Release>:spdlog.lib>
        # libzmq：修复拼写错误 DebReleaseug → Release
        $<$<CONFIG:Debug>:libzmq-v143-mt-gd-4_3_6.lib>
        $<$<CONFIG:Release>:libzmq-v143-mt-s-4_3_6.lib>

        pqxx.lib
        questdb_client.lib
)

# ---------- 6. 运行时 DLL 拷贝（保持正确，确保 Debug/Release DLL 对应） ----------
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

# libzmq DLL（Debug/Release 路径严格对应）
set(ZMQ_DLL_DEBUG   "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq/bin/libzmq-v143-mt-gd-4_3_6.dll")
set(ZMQ_DLL_RELEASE "${CMAKE_CURRENT_LIST_DIR}/3rd/install/libzmq/bin/libzmq-mt-4_3_5.dll")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${ZMQ_DLL_DEBUG},${ZMQ_DLL_RELEASE}>"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMENT "复制 libzmq 运行时 DLL"
)

# questdb_client DLL（Debug/Release 路径严格对应）
set(QDBC_DLL_DEBUG   "${CMAKE_CURRENT_LIST_DIR}/3rd/install/questdb_client/bin/questdb_client.dll")
set(QDBC_DLL_RELEASE "${CMAKE_CURRENT_LIST_DIR}/3rd/install/questdb_client/bin/questdb_client.dll")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${QDBC_DLL_DEBUG},${QDBC_DLL_RELEASE}>"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMENT "复制 questdb client 运行时 DLL"
)


# ---------- 7. 拷贝 config 目录（显式区分配置目录，避免混放） ----------
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_LIST_DIR}/config"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"  # 与运行时目录绑定，确保正确
    COMMENT "复制 config 目录到 $<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
)

# ---------- 8. VS 启动项目 & 调试目录（确保调试目录为当前配置的 bin 目录） ----------
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>"  # 调试目录与运行时目录一致，避免找不到DLL
)
message(STATUS "当前编译配置：${CMAKE_BUILD_TYPE}")  # 打印当前配置，便于验证
message(STATUS "运行时输出目录：${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "调试工作目录：$<TARGET_FILE_DIR:${PROJECT_NAME}>")

# ---------- 9. 安装规则 ----------
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)