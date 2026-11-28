add_executable(test_bytecode_viewer
  test_bytecode_viewer.cpp
)

target_link_libraries(test_bytecode_viewer PRIVATE bytecode_viewer)

add_test(NAME bytecode_viewer_test COMMAND test_bytecode_viewer
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_jvm
  test_jvm.cpp
)

target_link_libraries(test_jvm PRIVATE jvm_core)

add_test(NAME jvm_unit_test COMMAND test_jvm
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_test(NAME java_programs
  COMMAND bash ${CMAKE_SOURCE_DIR}/tests/run_java_tests.sh $<TARGET_FILE:jvm>
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
