add_library(sql_engine_lib INTERFACE)
target_include_directories(sql_engine_lib INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(sql_engine_lib INTERFACE sql_engine_flags)

add_executable(sql_engine main.cpp)
target_link_libraries(sql_engine PRIVATE sql_engine_lib)