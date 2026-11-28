# Alvo de documentação Doxygen.
#
# Depende de Doxygen e do utilitário dot (graphviz). O Doxyfile é gerado a
# partir do template Doxyfile.in pela ação do configure_file, substituindo
# @CMAKE_SOURCE_DIR@ e @CMAKE_BINARY_DIR@.
find_package(Doxygen REQUIRED dot)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
               ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)

add_custom_target(docs
  COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMENT "Gerando documentacao Doxygen"
  VERBATIM)
