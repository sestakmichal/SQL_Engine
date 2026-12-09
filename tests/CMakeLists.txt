include(FetchContent)
FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.2)
FetchContent_MakeAvailable(Catch2)

add_executable(tests
  test_column.cpp
  test_data_gen.cpp
  test_row.cpp
  test_equivalence.cpp
  test_table.cpp
  test_schema.cpp
)
target_include_directories(tests PRIVATE ${PROJECT_SOURCE_DIR}/bench)
target_link_libraries(tests PRIVATE sql_engine_lib Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(tests)