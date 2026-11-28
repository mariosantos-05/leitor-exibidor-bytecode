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

# O teste java_programs compila os programas de tests/java com javac e
# compara a saída com a da JVM real (java), via bash. Sem JDK no PATH
# (ex.: runner do Windows), o teste é PULADO em vez de falhar.
find_program(BASH_EXECUTABLE bash)
find_program(JAVAC_EXECUTABLE javac)
find_program(JAVA_EXECUTABLE java)
if(BASH_EXECUTABLE AND JAVAC_EXECUTABLE AND JAVA_EXECUTABLE)
  add_test(NAME java_programs
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_java_tests.sh $<TARGET_FILE:jvm>
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
else()
  message(STATUS "java_programs: pulado (requer bash, javac e java no PATH)")
endif()
