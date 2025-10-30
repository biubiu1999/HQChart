# 假设 _root 指向你的安装前缀：.../3rd/install/ta-lib
get_filename_component(_root "${CMAKE_CURRENT_LIST_DIR}/../3rd/install/ta-lib" ABSOLUTE)

# 1) 头文件
find_path(TALib_INCLUDE_DIR NAMES ta_libc.h ta_lib.h
  PATHS "${_root}/include" NO_DEFAULT_PATH)

# 2) import lib（用于链接）
find_library(TALib_IMPORTLIB
  NAMES ta_lib ta_libc ta-lib ta_libc_csr ta_lib_static
  PATHS "${_root}/lib" "${_root}/lib64" NO_DEFAULT_PATH)

# 3) runtime dll（用于运行时拷贝）
find_file(TALib_RUNTIME
  NAMES ta-lib.dll ta_lib.dll ta_libc.dll
  PATHS "${_root}/bin" NO_DEFAULT_PATH)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(TALib DEFAULT_MSG
  TALib_INCLUDE_DIR TALib_IMPORTLIB)

# 创建“共享库”导入目标（关键：SHARED + 正确的两个属性）
if(TALib_FOUND AND NOT TARGET TALib::TALib)
  add_library(TALib::TALib SHARED IMPORTED)
  set_target_properties(TALib::TALib PROPERTIES    
    IMPORTED_CONFIGURATIONS "Release;Debug"   # 告诉 CMake 我有这些配置
    IMPORTED_LOCATION_DEBUG             "${TALib_RUNTIME}"
    IMPORTED_IMPLIB_DEBUG               "${TALib_IMPORTLIB}"
    INTERFACE_INCLUDE_DIRECTORIES "${TALib_INCLUDE_DIR}"
  )

  # 可选：多配置更稳
  if(MSVC)
    get_filename_component(_cfg "${CMAKE_BUILD_TYPE}" NAME) # 单配置时
    # 如果有调试版 DLL/Lib，可再设 IMPORTED_LOCATION_DEBUG/RELEASE 等
  endif()
endif()

# 调试输出，确认真的找到了
message(STATUS "TALib_INCLUDE_DIR=${TALib_INCLUDE_DIR}")
message(STATUS "TALib_IMPORTLIB=${TALib_IMPORTLIB}")
message(STATUS "TALib_RUNTIME=${TALib_RUNTIME}")
