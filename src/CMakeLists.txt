add_library(bytecode_viewer STATIC
  bytecode_viewer/ConstantPool.cpp
  bytecode_viewer/BytecodeDecoder.cpp
  bytecode_viewer/ClassReader.cpp
  bytecode_viewer/Printer.cpp
)

target_include_directories(bytecode_viewer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_executable(bytecode_viewer_cli
  cli/main.cpp
)
target_link_libraries(bytecode_viewer_cli PRIVATE bytecode_viewer)

add_library(jvm_core STATIC
  jvm/Value.cpp
  jvm/Runtime.cpp
  jvm/MethodArea.cpp
  jvm/Frame.cpp
  jvm/Interpreter.cpp
  jvm/Instructions_Const.cpp
  jvm/Instructions_LoadStore.cpp
  jvm/Instructions_Stack.cpp
  jvm/Instructions_Math.cpp
  jvm/Instructions_Conv.cpp
  jvm/Instructions_Compare.cpp
  jvm/Instructions_Control.cpp
  jvm/Instructions_Object.cpp
  jvm/Instructions_Invoke.cpp
  jvm/Instructions_Array.cpp
  jvm/Natives.cpp
)
target_link_libraries(jvm_core PUBLIC bytecode_viewer)
target_compile_options(jvm_core PRIVATE -Wall -Wextra)

add_executable(jvm
  cli/jvm_main.cpp
)
target_link_libraries(jvm PRIVATE jvm_core)
target_compile_options(jvm PRIVATE -Wall -Wextra)

# No Windows/MinGW, liga o runtime C++ estaticamente: o .exe roda sem
# depender de libstdc++-6.dll/libgcc_s_dw2-1.dll no PATH da máquina.
if(WIN32 AND NOT MSVC)
  target_link_options(jvm PRIVATE -static -static-libgcc -static-libstdc++)
  target_link_options(bytecode_viewer_cli PRIVATE -static -static-libgcc -static-libstdc++)
endif()

install(TARGETS bytecode_viewer EXPORT bytecode_viewerTargets
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib)
install(TARGETS bytecode_viewer_cli RUNTIME DESTINATION bin)
install(TARGETS jvm RUNTIME DESTINATION bin)
