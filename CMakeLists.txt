cmake_minimum_required(VERSION 3.21)
project(Hundun
        VERSION 1.0.0
        DESCRIPTION "Modern C++20 project (one-click VS2022)"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------- 可调参数 ----------
set(EXTRA_SRCS
    # src/extra/foo.cpp
)

set(EXCLUDE_PATTERNS
    # */test*.cpp
)

set(THIRD_INC_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/3rd/spdlog/include
    ${CMAKE_CURRENT_SOURCE_DIR}/3rd/ctp/include
)

set(THIRD_LIB_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/3rd/lib
)

set(THIRD_LIBS_DEBUG
    mylibd
)

set(THIRD_LIBS_RELEASE
    mylib
)
# ------------------------------

file(GLOB_RECURSE AUTO_SRCS CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

foreach(pattern ${EXCLUDE_PATTERNS})
    file(GLOB_RECURSE TO_EXCL CONFIGURE_DEPENDS ${pattern})
    list(REMOVE_ITEM AUTO_SRCS ${TO_EXCL})
endforeach()

list(APPEND AUTO_SRCS ${EXTRA_SRCS})
list(REMOVE_DUPLICATES AUTO_SRCS)

add_executable(${PROJECT_NAME} ${AUTO_SRCS})

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${THIRD_INC_DIRS}
)

target_link_directories(${PROJECT_NAME}
    PRIVATE
        ${THIRD_LIB_DIRS}
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        $<$<CONFIG:Debug>:${THIRD_LIBS_DEBUG}>
        $<$<CONFIG:Release>:${THIRD_LIBS_RELEASE}>
)

if(MSVC)
    set_property(TARGET ${PROJECT_NAME} PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG   ${CMAKE_BINARY_DIR}/bin/Debug
        RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin/Release)
endif()
