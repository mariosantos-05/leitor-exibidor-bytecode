#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "jvm/Value.hpp"

struct ClassRuntime; // Definida em MethodArea.hpp

/*
 * Runtime.hpp
 * Objetos da "heap" sintética: objetos Java, arrays, Strings e StringBuilders.
 *
 * Não há gerenciador de heap nem GC: tudo que é alocado (new, newarray,
 * anewarray, multianewarray, Strings) permanece vivo até o fim do processo.
 * Cada objeto é um HeapObj registrado na tabela global de referências
 * (Value.hpp) e identificado por um HeapKind.
 */

/** Tipos de objeto existentes na heap sintética. */
enum HeapKind {
    HK_OBJECT,        ///< Instância de classe Java (campos em `fields`).
    HK_ARRAY,         ///< Array unidimensional (primitivo ou de referências).
    HK_STRING,        ///< java/lang/String sintética (valor em `value`).
    HK_STRINGBUILDER, ///< java/lang/StringBuilder sintética (valor em `value`).
    HK_CLASS          ///< Objeto sintético que representa uma classe (ldc de Class).
};

/**
 * @brief  Cabeçalho comum a todo objeto da heap sintética.
 *
 * @details `kind` discrimina a estrutura concreta (Object, Array, JString,
 *          JStringBuilder ou ClassObj) e `cls` aponta para a ClassRuntime
 *          da classe do objeto — usada em despacho dinâmico, checkcast,
 *          instanceof e na impressão do tipo em exceções.
 */
struct HeapObj {
    HeapKind kind;        ///< Discriminante da estrutura concreta.
    ClassRuntime *cls;    ///< Classe do objeto (da exceção, para exceções).

    /**
     * @brief  Constrói o cabeçalho comum.
     * @param[in] k  Tipo do objeto na heap.
     * @param[in] c  ClassRuntime da classe do objeto (pode ser nullptr p/ arrays).
     */
    HeapObj(HeapKind k, ClassRuntime *c)
        : kind(k), cls(c) {}
};

/**
 * @brief  Instância de classe Java com seus campos de instância.
 *
 * @details `fields` tem tamanho igual a instanceSlotCount da classe
 *          (slots herdados + próprios; long/double ocupam 2 slots). O
 *          índice absoluto de cada campo é definido pela classe que o
 *          declara, então o mesmo vetor serve para subclasses.
 */
struct Object : HeapObj {
    std::vector<Slot> fields; ///< Slots de instância (mãe + filha), zerados no new.

    /**
     * @brief  Aloca objeto com `nSlots` campos zerados.
     * @param[in] c       Classe do objeto.
     * @param[in] nSlots  Total de slots de instância da hierarquia.
     */
    Object(ClassRuntime *c, int nSlots)
        : HeapObj(HK_OBJECT, c), fields(static_cast<std::size_t>(nSlots < 0 ? 0 : nSlots), 0) {}
};

/**
 * @brief  Array unidimensional com elementos no tamanho real do tipo.
 *
 * @details `data` guarda length * tamanho-do-tipo bytes: 1 para
 *          boolean/byte, 2 para char/short, 4 para int/float/ref, 8 para
 *          long/double. Arrays de referência ('L' e '[') guardam Refs de
 *          4 bytes. Arrays multidimensionais são arrays de Refs para
 *          arrays internos (multianewarray).
 */
struct Array : HeapObj {
    char elemType;           ///< 'Z','B','C','S','I','F','J','D','L','['
    std::string elemClass;   ///< Para 'L'/'[': descritor/nome do tipo do elemento.
    int32_t length;          ///< Número de elementos.
    std::vector<uint8_t> data; ///< Bytes dos elementos (little-endian na máquina).

    /**
     * @brief  Aloca array zerado com o tamanho de elemento adequado.
     * @param[in] et   Tipo do elemento ('Z'..'[').
     * @param[in] ec   Nome/descritor do elemento para 'L'/'['; vazio nos demais.
     * @param[in] len  Número de elementos (>= 0; validado pelo handler).
     */
    Array(char et, const std::string &ec, int32_t len);
};

/**
 * @brief  java/lang/String sintética: o valor é guardado como std::string.
 *
 * @details Literais internados (ldc de CONSTANT_String) compartilham o
 *          mesmo Ref para conteúdo igual, de modo que `==` entre literais
 *          funciona como na JVM real. Strings criadas em runtime
 *          (concat, valueOf, toString) não são internadas.
 */
struct JString : HeapObj {
    std::string value; ///< Conteúdo UTF-8 da string.

    /**
     * @brief  Cria string sintética com o valor dado.
     * @param[in] c  ClassRuntime de java/lang/String.
     * @param[in] v  Conteúdo inicial.
     */
    JString(ClassRuntime *c, const std::string &v)
        : HeapObj(HK_STRING, c), value(v) {}
};

/**
 * @brief  java/lang/StringBuilder sintética usada na concatenação do javac.
 *
 * @details O javac (até o release 8) compila "a" + x para
 *          new StringBuilder().append("a").append(x).toString().
 *          O valor acumulado fica em `value`.
 */
struct JStringBuilder : HeapObj {
    std::string value; ///< Texto acumulado pelos append.

    /**
     * @brief  Cria StringBuilder sintética com valor inicial.
     * @param[in] c  ClassRuntime de java/lang/StringBuilder.
     * @param[in] v  Valor inicial ("" no construtor padrão).
     */
    JStringBuilder(ClassRuntime *c, const std::string &v)
        : HeapObj(HK_STRINGBUILDER, c), value(v) {}
};

/**
 * @brief  Objeto sintético que representa uma classe carregada (ldc de Class).
 *
 * @details A partir do Java 5, ldc pode empilhar CONSTANT_Class. O valor
 *          empilhado é um objeto simples que apenas carrega o nome da
 *          classe — suficiente para não quebrar programas que fazem
 *          getClass()/Class Literals sem usar reflexão.
 */
struct ClassObj : HeapObj {
    std::string name; ///< Nome interno da classe (ex. "pkg/Nome").

    /**
     * @brief  Cria objeto-classe sintético.
     * @param[in] c  ClassRuntime de java/lang/Class.
     * @param[in] n  Nome interno da classe representada.
     */
    ClassObj(ClassRuntime *c, const std::string &n)
        : HeapObj(HK_CLASS, c), name(n) {}
};

/*
 * Funções de runtime (implementadas em Runtime.cpp).
 */

/**
 * @brief  Registra as ClassRuntime sintéticas usadas para criar Strings.
 *
 * @details Chamada uma vez na inicialização do interpretador, depois que
 *          a MethodArea criou java/lang/String e java/lang/StringBuilder.
 *
 * @param[in] stringClass  ClassRuntime sintética de java/lang/String.
 * @param[in] sbClass       ClassRuntime sintética de java/lang/StringBuilder.
 */
void runtimeSetStringClasses(ClassRuntime *stringClass, ClassRuntime *sbClass);

/**
 * @brief  Registra a ClassRuntime usada como classe dos arrays.
 *
 * @details Arrays são Objects na JVM: clone/getClass/hashCode/equals/
 *          toString despacham pela classe java/lang/Object. O Array é
 *          criado antes de a MethodArea existir em alguns caminhos, então
 *          a classe é injetada por este setter na inicialização do
 *          interpretador (depois de Natives::registerAll).
 *
 * @param[in] arrayClass  ClassRuntime de java/lang/Object.
 */
void runtimeSetArrayClass(ClassRuntime *arrayClass);

/**
 * @brief  Cria (ou recupera) o objeto-classe de um nome, internado.
 *
 * @details A JVM real devolve o MESMO objeto Class para o mesmo tipo em
 *          getClass()/ldc de classe, de modo que `a.getClass() ==
 *          b.getClass()` e `x.getClass() == Foo.class` funcionam. A
 *          tabela de interning garante a mesma semântica.
 *
 * @param[in] classClass  ClassRuntime sintética de java/lang/Class.
 * @param[in] name        Nome interno da classe ou descritor de array.
 * @return     Ref do ClassObj internado.
 */
Ref classObject(ClassRuntime *classClass, const std::string &name);

/**
 * @brief  Cria (ou recupera) a string internada correspondente ao literal.
 *
 * @details Literais iguais devolvem o mesmo Ref (tabela de interning),
 *          reproduzindo o pool de strings da JVM para que `==` entre
 *          literais compile para if_acmpeq e funcione.
 *
 * @param[in] value  Conteúdo do literal (UTF-8 do constant pool).
 * @return     Ref da JString internada.
 */
Ref internString(const std::string &value);

/**
 * @brief  Cria uma string sintética NÃO internada (runtime).
 * @param[in] value  Conteúdo inicial.
 * @return     Ref da nova JString.
 */
Ref newString(const std::string &value);

/**
 * @brief  Cria um StringBuilder/StringBuffer sintético com valor inicial.
 * @param[in] cls    ClassRuntime sintética (StringBuilder ou StringBuffer).
 * @param[in] value  Conteúdo inicial (normalmente "").
 * @return     Ref da nova JStringBuilder.
 */
Ref newStringBuilder(ClassRuntime *cls, const std::string &value);

/**
 * @brief  Devolve o tamanho em bytes de um elemento do tipo dado.
 *
 * @param[in] elemType  'Z','B','C','S','I','F','J','D','L','['
 * @return     1, 2, 4 ou 8 bytes por elemento.
 */
std::size_t arrayElemSize(char elemType);

/*
 * Acesso a elementos de array. Os helpers assumem índice válido e tipo
 * compatível (as verificações de null/bounds ficam nos handlers, que
 * precisam lançar as exceções Java apropriadas).
 */
int8_t arrayGetB(const Array &a, int32_t i);   ///< Lê byte/boolean com extensão de sinal.
uint16_t arrayGetC(const Array &a, int32_t i);  ///< Lê char com extensão zero.
int16_t arrayGetS(const Array &a, int32_t i);  ///< Lê short com extensão de sinal.
int32_t arrayGetI(const Array &a, int32_t i);  ///< Lê int.
float arrayGetF(const Array &a, int32_t i);    ///< Lê float.
int64_t arrayGetJ(const Array &a, int32_t i);  ///< Lê long.
double arrayGetD(const Array &a, int32_t i);  ///< Lê double.
Ref arrayGetRef(const Array &a, int32_t i);   ///< Lê referência (4 bytes).

void arraySetB(Array &a, int32_t i, int8_t v);   ///< Escreve byte/boolean.
void arraySetC(Array &a, int32_t i, uint16_t v); ///< Escreve char.
void arraySetS(Array &a, int32_t i, int16_t v);  ///< Escreve short.
void arraySetI(Array &a, int32_t i, int32_t v);  ///< Escreve int.
void arraySetF(Array &a, int32_t i, float v);    ///< Escreve float.
void arraySetJ(Array &a, int32_t i, int64_t v);  ///< Escreve long.
void arraySetD(Array &a, int32_t i, double v);  ///< Escreve double.
void arraySetRef(Array &a, int32_t i, Ref v);    ///< Escreve referência (4 bytes).
