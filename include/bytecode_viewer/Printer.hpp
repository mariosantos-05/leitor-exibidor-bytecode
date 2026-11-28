#pragma once

#include "bytecode_viewer/ClassReader.hpp"

/*
 * Printer.hpp
 * Impressão detalhada do ClassFile (saída do leitor-exibidor).
 *
 * A função printDetailedClassFile produz a saída aprovada pelo professor.
 * Ela é usada tanto pelo bytecode_viewer_cli quanto pelo modo `jvm -e`,
 * garantindo saída idêntica nos dois executáveis.
 */

/**
 * @brief  Imprime o ClassFile completo no formato aprovado.
 * @details Exibe informações gerais, constant pool, campos e métodos
 *          (com bytecode decodificado e tabela de exceções).
 * @param[in] class_file  Estrutura já lida pelo ClassReader.
 */
void printDetailedClassFile(const ClassFile &class_file);
