# QuestDBClientConfig.cmake
# 手动安装版本，供 find_package(QuestDBClient CONFIG REQUIRED) 使用

add_library(QuestDB::client SHARED IMPORTED GLOBAL)

if(WIN32)
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_IMPLIB "${CMAKE_CURRENT_LIST_DIR}/../lib/c_questdb_client.lib"
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../bin/c_questdb_client.dll"
  )
elseif(APPLE)
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../lib/libc_questdb_client.dylib"
  )
else()  # Linux
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../lib/libc_questdb_client.so"
  )
endif()

target_include_directories(QuestDB::client INTERFACE
  "${CMAKE_CURRENT_LIST_DIR}/../include"
)