# questdb client cmake
# add by self
add_library(QuestDB::client SHARED IMPORTED GLOBAL)

if(WIN32)
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_IMPLIB "${CMAKE_CURRENT_LIST_DIR}/../lib/questdb_client.lib"
  )
else()  # Linux
  set_target_properties(QuestDB::client PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../lib/libquestdb_client.so"
  )
endif()

target_include_directories(QuestDB::client INTERFACE
  "${CMAKE_CURRENT_LIST_DIR}/../include"
)