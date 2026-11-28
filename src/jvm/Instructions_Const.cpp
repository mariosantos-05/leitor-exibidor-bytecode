#include "jvm/Interpreter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>

/*
 * Instructions_Const.cpp
 * Instruções de empilhamento de constantes.
 *
 * ldc/ldc_w carregam Integer, Float, String (internada) e Class do
 * constant pool; ldc2_w carrega long/double (categoria 2, 2 slots).
 */

/**
 * @brief  Executa nop: não faz nada (o laço já avançou o pc).
 * @param[in,out] f  Frame corrente (não alterado).
 * @return     Nada.
 */
void Interpreter::op_nop(Frame &) {}

/**
 * @brief  Executa aconst_null: empilha null.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (ref 0 empilhada).
 */
void Interpreter::op_aconst_null(Frame &f) {
    f.pushRef(0);
}

/**
 * @brief  Executa iconst_m1: empilha o int -1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_m1(Frame &f) {
    f.pushInt(-1);
}

/**
 * @brief  Executa iconst_0: empilha o int 0.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_0(Frame &f) {
    f.pushInt(0);
}

/**
 * @brief  Executa iconst_1: empilha o int 1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_1(Frame &f) {
    f.pushInt(1);
}

/**
 * @brief  Executa iconst_2: empilha o int 2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_2(Frame &f) {
    f.pushInt(2);
}

/**
 * @brief  Executa iconst_3: empilha o int 3.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_3(Frame &f) {
    f.pushInt(3);
}

/**
 * @brief  Executa iconst_4: empilha o int 4.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_4(Frame &f) {
    f.pushInt(4);
}

/**
 * @brief  Executa iconst_5: empilha o int 5.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iconst_5(Frame &f) {
    f.pushInt(5);
}

/**
 * @brief  Executa lconst_0: empilha o long 0 (2 slots).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lconst_0(Frame &f) {
    f.pushLong(0);
}

/**
 * @brief  Executa lconst_1: empilha o long 1 (2 slots).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lconst_1(Frame &f) {
    f.pushLong(1);
}

/**
 * @brief  Executa fconst_0: empilha o float 0.0f.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fconst_0(Frame &f) {
    f.pushFloat(0.0f);
}

/**
 * @brief  Executa fconst_1: empilha o float 1.0f.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fconst_1(Frame &f) {
    f.pushFloat(1.0f);
}

/**
 * @brief  Executa fconst_2: empilha o float 2.0f.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fconst_2(Frame &f) {
    f.pushFloat(2.0f);
}

/**
 * @brief  Executa dconst_0: empilha o double 0.0 (2 slots).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dconst_0(Frame &f) {
    f.pushDouble(0.0);
}

/**
 * @brief  Executa dconst_1: empilha o double 1.0 (2 slots).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dconst_1(Frame &f) {
    f.pushDouble(1.0);
}

/**
 * @brief  Executa bipush: empilha byte com sinal estendido.
 * @details Lê 1 byte de operando e empilha como int.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_bipush(Frame &f) {
    f.pushInt(static_cast<int32_t>(readS1(f)));
}

/**
 * @brief  Executa sipush: empilha short com sinal estendido.
 * @details Lê 2 bytes big-endian e empilha como int.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_sipush(Frame &f) {
    f.pushInt(static_cast<int32_t>(readS2(f)));
}

/**
 * @brief  Carrega uma constante do CP na pilha (ldc/ldc_w).
 *
 * @details Algoritmo: confere a tag da entrada — Integer empilha int,
 *          Float empilha float, String empilha a JString INTERNADA
 *          (mesmo conteúdo → mesmo Ref, para `==` de literais) e Class
 *          empilha um objeto sintético com o nome da classe.
 *
 * @param[in,out] f      Frame corrente.
 * @param[in] index  Índice 1-based no constant pool.
 */
void Interpreter::loadConstant(Frame &f, u2 index) {
    const CpInfo &entry = f.cp->at(index);
    switch (entry.tag) {
        case 3: // CONSTANT_Integer
            f.pushInt(f.cp->getInt(index));
            return;
        case 4: // CONSTANT_Float
            f.pushFloat(f.cp->getFloat(index));
            return;
        case 8: // CONSTANT_String (internada)
            f.pushRef(internString(f.cp->utf8(entry.index1)));
            return;
        case 7: { // CONSTANT_Class (objeto sintético)
            ClassRuntime *classClass = area_.load("java/lang/Class");
            f.pushRef(toRef(new ClassObj(classClass, f.cp->className(index))));
            return;
        }
        default:
            std::cout.flush();
            std::fprintf(stderr, "Erro: ldc de tipo nao suportado (tag %u)\n",
                         static_cast<unsigned>(entry.tag));
            std::exit(4);
    }
}

/**
 * @brief  Executa ldc: carrega constante com índice de 1 byte.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 * @see Interpreter::loadConstant
 */
void Interpreter::op_ldc(Frame &f) {
    loadConstant(f, readU1(f));
}

/**
 * @brief  Executa ldc_w: carrega constante com índice de 2 bytes.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 * @see Interpreter::loadConstant
 */
void Interpreter::op_ldc_w(Frame &f) {
    loadConstant(f, readU2(f));
}

/**
 * @brief  Executa ldc2_w: carrega long/double (categoria 2).
 * @details Lê o índice de 2 bytes e empilha o valor de 8 bytes em dois
 *          slots (hi primeiro).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ldc2_w(Frame &f) {
    const u2 index = readU2(f);
    const CpInfo &entry = f.cp->at(index);
    if (entry.tag == 5) { // CONSTANT_Long
        f.pushLong(f.cp->getLong(index));
    } else if (entry.tag == 6) { // CONSTANT_Double
        f.pushDouble(f.cp->getDouble(index));
    } else {
        std::cout.flush();
        std::fprintf(stderr, "Erro: ldc2_w de tipo nao suportado (tag %u)\n",
                     static_cast<unsigned>(entry.tag));
        std::exit(4);
    }
}
