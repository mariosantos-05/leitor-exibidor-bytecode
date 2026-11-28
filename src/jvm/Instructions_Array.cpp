#include "jvm/Interpreter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>

/*
 * Instructions_Array.cpp
 * Criação e manipulação de arrays.
 *
 * Elementos são guardados no tamanho real do tipo (1, 2, 4 ou 8 bytes);
 * referências ocupam 4 bytes (Ref). Na carga, byte/short estendem o sinal
 * e char estende com zero. Exceções: NegativeArraySizeException,
 * ArrayIndexOutOfBoundsException (mensagem = índice) e NPE para array
 * nulo. multianewarray constrói as dimensões recursivamente.
 */

/**
 * @brief  Valida ref de array não nula (lança NullPointerException).
 * @param[in] r  Referência desempilhada.
 * @return     Ponteiro do Array (nunca null ao retornar).
 */
Array *Interpreter::checkArray(Ref r) {
    HeapObj *obj = fromRef(r);
    if (obj == nullptr || obj->kind != HK_ARRAY) {
        throwJava("java/lang/NullPointerException", "");
    }
    return static_cast<Array *>(obj);
}

/**
 * @brief  Valida índice dentro do array (lança ArrayIndexOutOfBounds).
 * @details A mensagem é o índice inválido em decimal, como no Java 8.
 * @param[in] a  Array acessado.
 * @param[in] i  Índice desempilhado.
 */
void Interpreter::checkArrayIndex(const Array *a, int32_t i) {
    if (i < 0 || i >= a->length) {
        throwJava("java/lang/ArrayIndexOutOfBoundsException", std::to_string(i));
    }
}

/**
 * @brief  Executa newarray: aloca array de tipo primitivo.
 *
 * @details Algoritmo: lê o atype (4..11), desempilha o comprimento
 *          (negativo → NegativeArraySizeException com o valor) e aloca
 *          o Array com o tamanho de elemento adequado, zerado.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (referência empilhada).
 */
void Interpreter::op_newarray(Frame &f) {
    const u1 atype = readU1(f);
    const int32_t n = f.popInt();
    if (n < 0) {
        throwJava("java/lang/NegativeArraySizeException", std::to_string(n));
        return;
    }
    char type = 0;
    switch (atype) {
        case 4:  type = 'Z'; break;
        case 5:  type = 'C'; break;
        case 6:  type = 'F'; break;
        case 7:  type = 'D'; break;
        case 8:  type = 'B'; break;
        case 9:  type = 'S'; break;
        case 10: type = 'I'; break;
        case 11: type = 'J'; break;
        default:
            std::cout.flush();
            std::fprintf(stderr, "Erro: newarray com atype invalido %u\n", static_cast<unsigned>(atype));
            std::exit(4);
    }
    f.pushRef(toRef(new Array(type, "", n)));
}

/**
 * @brief  Executa anewarray: aloca array de referências.
 *
 * @details Algoritmo: lê o índice da classe do elemento (pode ser um
 *          descritor de array, ex. "[I", para arrays de arrays),
 *          desempilha o comprimento (negativo → NegativeArraySize) e
 *          aloca o array de Refs zerado.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (referência empilhada).
 */
void Interpreter::op_anewarray(Frame &f) {
    const u2 index = readU2(f);
    const std::string elemName = f.cp->className(index);
    const int32_t n = f.popInt();
    if (n < 0) {
        throwJava("java/lang/NegativeArraySizeException", std::to_string(n));
        return;
    }
    const char type = elemName[0] == '[' ? '[' : 'L';
    f.pushRef(toRef(new Array(type, elemName, n)));
}

/**
 * @brief  Constrói recursivamente as dimensões de um multianewarray.
 *
 * @details Algoritmo: a dimensão externa é um array de Refs para os
 *          arrays internos (elemClass = descritor do subarray). Com
 *          dims == 1, cria o array do tipo final do descritor. As
 *          dimensões não informadas ficam null naturalmente (o vetor
 *          data nasce zerado).
 *
 * @param[in] desc    Descritor completo do array (ex. "[[I").
 * @param[in] dims    Número de dimensões informadas.
 * @param[in] counts  Contagens, da externa para a interna.
 * @return     Ref do array externo criado.
 */
Ref Interpreter::buildMultiArray(const std::string &desc, int dims,
                                  const std::vector<int32_t> &counts) {
    const std::string elemDesc = desc.substr(1);
    Array *outer = nullptr;
    if (dims <= 1) {
        if (elemDesc[0] == 'L') {
            outer = new Array('L', elemDesc.substr(1, elemDesc.size() - 2), counts[0]);
        } else if (elemDesc[0] == '[') {
            outer = new Array('[', elemDesc, counts[0]);
        } else {
            outer = new Array(elemDesc[0], "", counts[0]);
        }
    } else {
        outer = new Array('[', elemDesc, counts[0]);
        std::vector<int32_t> inner(counts.begin() + 1, counts.end());
        for (int32_t i = 0; i < counts[0]; ++i) {
            arraySetRef(*outer, i, buildMultiArray(elemDesc, dims - 1, inner));
        }
    }
    return toRef(outer);
}

/**
 * @brief  Executa multianewarray: aloca array multidimensional.
 *
 * @details Algoritmo: lê o descritor e o número de dimensões, desempilha
 *          as contagens (a mais interna está no topo; a ordem é
 *          restaurada para counts[0] = externa), valida cada uma
 *          (negativa → NegativeArraySizeException) e constrói
 *          recursivamente.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (referência empilhada).
 * @see Interpreter::buildMultiArray
 */
void Interpreter::op_multianewarray(Frame &f) {
    const u2 index = readU2(f);
    const std::string desc = f.cp->className(index);
    const u1 dims = readU1(f);
    std::vector<int32_t> counts(dims);
    for (int i = dims - 1; i >= 0; --i) {
        counts[static_cast<std::size_t>(i)] = f.popInt();
    }
    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (counts[i] < 0) {
            throwJava("java/lang/NegativeArraySizeException", std::to_string(counts[i]));
            return;
        }
    }
    f.pushRef(buildMultiArray(desc, dims, counts));
}

/**
 * @brief  Executa arraylength: empilha o comprimento do array.
 * @details Array nulo → NullPointerException.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (comprimento empilhado).
 */
void Interpreter::op_arraylength(Frame &f) {
    const Ref r = f.popRef();
    Array *a = checkArray(r);
    f.pushInt(a->length);
}

/**
 * @brief  Executa iaload: carrega int do array.
 * @details Desempilha índice e arrayref (NPE/bounds), lê 4 bytes.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado).
 */
void Interpreter::op_iaload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushInt(arrayGetI(*a, i));
}

/**
 * @brief  Executa laload: carrega long do array (categoria 2).
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado em 2 slots).
 */
void Interpreter::op_laload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushLong(arrayGetJ(*a, i));
}

/**
 * @brief  Executa faload: carrega float do array.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado).
 */
void Interpreter::op_faload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushFloat(arrayGetF(*a, i));
}

/**
 * @brief  Executa daload: carrega double do array (categoria 2).
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado em 2 slots).
 */
void Interpreter::op_daload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushDouble(arrayGetD(*a, i));
}

/**
 * @brief  Executa aaload: carrega referência do array de objetos.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (referência empilhada).
 */
void Interpreter::op_aaload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushRef(arrayGetRef(*a, i));
}

/**
 * @brief  Executa baload: carrega byte/boolean com extensão de sinal.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado como int).
 */
void Interpreter::op_baload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushInt(static_cast<int32_t>(arrayGetB(*a, i)));
}

/**
 * @brief  Executa caload: carrega char com extensão zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado como int).
 */
void Interpreter::op_caload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushInt(static_cast<int32_t>(arrayGetC(*a, i)));
}

/**
 * @brief  Executa saload: carrega short com extensão de sinal.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (valor empilhado como int).
 */
void Interpreter::op_saload(Frame &f) {
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    f.pushInt(static_cast<int32_t>(arrayGetS(*a, i)));
}

/**
 * @brief  Executa iastore: grava int no array.
 * @details Desempilha valor, índice e arrayref (NPE/bounds), nesta ordem.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iastore(Frame &f) {
    const int32_t v = f.popInt();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetI(*a, i, v);
}

/**
 * @brief  Executa lastore: grava long no array.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lastore(Frame &f) {
    const int64_t v = f.popLong();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetJ(*a, i, v);
}

/**
 * @brief  Executa fastore: grava float no array.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fastore(Frame &f) {
    const float v = f.popFloat();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetF(*a, i, v);
}

/**
 * @brief  Executa dastore: grava double no array.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dastore(Frame &f) {
    const double v = f.popDouble();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetD(*a, i, v);
}

/**
 * @brief  Executa aastore: grava referência no array de objetos.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aastore(Frame &f) {
    const Ref v = f.popRef();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetRef(*a, i, v);
}

/**
 * @brief  Executa bastore: grava byte/boolean (trunca para 8 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_bastore(Frame &f) {
    const int32_t v = f.popInt();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetB(*a, i, static_cast<int8_t>(v));
}

/**
 * @brief  Executa castore: grava char (trunca para 16 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_castore(Frame &f) {
    const int32_t v = f.popInt();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetC(*a, i, static_cast<uint16_t>(v));
}

/**
 * @brief  Executa sastore: grava short (trunca para 16 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_sastore(Frame &f) {
    const int32_t v = f.popInt();
    const int32_t i = f.popInt();
    Array *a = checkArray(f.popRef());
    checkArrayIndex(a, i);
    arraySetS(*a, i, static_cast<int16_t>(v));
}
