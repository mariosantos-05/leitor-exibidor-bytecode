#pragma once

#include <string>

#include "jvm/MethodArea.hpp"
#include "jvm/Value.hpp"

struct HeapObj; // Definida em Runtime.hpp

/*
 * Natives.hpp
 * Simulação das classes java/lang que o projeto pode usar.
 *
 * Da API Java, somente Object é permitido; println/print e as demais
 * facilidades são simuladas por funções C++ registradas como métodos de
 * classes sintéticas (ClassRuntime com synthetic = true). Cada nativa
 * recebe o interpretador e o frame do CHAMADOR: desempilha os argumentos
 * e empilha o retorno.
 */

/**
 * @brief  Namespace com o registro e os utilitários das nativas.
 */
namespace Natives {

/**
 * @brief  Cria e registra todas as classes sintéticas na área de métodos.
 * @details Cria java/lang/Object, Class, String, StringBuilder,
 *          StringBuffer, System (com os campos static out/err apontando
 *          para PrintStreams sintéticos), java/io/PrintStream, Math,
 *          Enum (superclasse dos enums do usuário), os wrappers Integer,
 *          Character e Boolean (com TRUE/FALSE), java/util/Objects e a
 *          hierarquia de exceções (Throwable, Exception,
 *          RuntimeException, Error e as filhas), cada uma com seus
 *          métodos nativos.
 * @param[in] area  Área de métodos que receberá as classes.
 */
void registerAll(MethodArea &area);

/**
 * @brief  Formata um float exatamente como Float.toString da JVM.
 * @details NaN, infinitos e zeros recebem tratamento especial; para os
 *          demais, procura a menor precisão (1..9 dígitos) cuja leitura de
 *          volta reproduz os bits, e usa notação decimal em [1e-3, 1e7)
 *          ou científica (1.0E7, 1.234E-5) fora dessa faixa.
 * @param[in] v  Valor a formatar.
 * @return     Texto idêntico ao que o Java imprime.
 */
std::string javaToString(float v);

/**
 * @brief  Formata um double exatamente como Double.toString da JVM.
 * @details Mesmo algoritmo de javaToString(float), com precisão 1..17.
 * @param[in] v  Valor a formatar.
 * @return     Texto idêntico ao que o Java imprime.
 */
std::string javaToString(double v);

/**
 * @brief  Devolve o texto de impressão padrão de um objeto sem toString.
 * @details Formato Java: `Nome.Com.Pontos@hash`, onde o hash é o
 *          índice da referência em hex. Arrays usam o descritor
 *          (`[I@1a2b`); Strings devolvem o próprio valor.
 * @param[in] r  Referência do objeto.
 * @return     Texto padrão do Object.toString.
 */
std::string defaultToString(Ref r);

/**
 * @brief  Anexa o caractere (code point) em UTF-8 ao final da string.
 * @details Usado ao imprimir valores char: o stdout do projeto é UTF-8.
 * @param[in,out] out  String destino.
 * @param[in] cp    Code point Unicode (0..0xFFFF para char Java).
 */
void appendUtf8(std::string &out, uint32_t cp);

} // namespace Natives
